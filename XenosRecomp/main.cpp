#include "shader.h"
#include "shader_recompiler.h"
#include "dxc_compiler.h"

#include <mutex>
#include <vector>

static std::unique_ptr<uint8_t[]> readAllBytes(const char* filePath, size_t& fileSize)
{
    FILE* file = fopen(filePath, "rb");
    fseek(file, 0, SEEK_END);
    fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    auto data = std::make_unique<uint8_t[]>(fileSize);
    fread(data.get(), 1, fileSize, file);
    fclose(file);
    return data;
}

static void writeAllBytes(const char* filePath, const void* data, size_t dataSize)
{
    FILE* file = fopen(filePath, "wb");
    fwrite(data, 1, dataSize, file);
    fclose(file);
}

struct ShaderVariant
{
    IDxcBlob* dxil = nullptr;
    std::vector<uint8_t> spirv;
};

struct RecompiledShader
{
    uint8_t* data = nullptr;
    // Index 1 is a pixel shader that discards on the alpha test.
    ShaderVariant variants[2];
    uint32_t specConstantsMask = 0;
    std::string sourceName;
};

// Per-shader recompile failures, collected from the parallel loop and reported before exit.
struct ShaderFailure
{
    XXH64_hash_t hash;
    std::string reason;
};

static std::mutex g_failureMutex;
static std::vector<ShaderFailure> g_failures;

int main(int argc, char** argv)
{
#ifndef XENOS_RECOMP_INPUT
    if (argc < 4)
    {
        printf("Usage: XenosRecomp [input path] [output path] [shader common header file path] [optional: HLSL dump dir]");
        return 0;
    }
#endif

    const char* input =
#ifdef XENOS_RECOMP_INPUT 
        XENOS_RECOMP_INPUT
#else
        argv[1]
#endif
    ;

    const char* output =
#ifdef XENOS_RECOMP_OUTPUT 
        XENOS_RECOMP_OUTPUT
#else
        argv[2]
#endif
        ;
    
    const char* includeInput =
#ifdef XENOS_RECOMP_INCLUDE_INPUT
        XENOS_RECOMP_INCLUDE_INPUT
#else
        argv[3]
#endif
        ;

    std::string hlslDumpDir;
    if (argc > 4)
        hlslDumpDir = argv[4];
    else if (const char* env = std::getenv("XENOS_RECOMP_HLSL_DUMP"))
        hlslDumpDir = env;

    size_t includeSize = 0;
    auto includeData = readAllBytes(includeInput, includeSize);
    std::string_view include(reinterpret_cast<const char*>(includeData.get()), includeSize);

    if (std::filesystem::is_directory(input))
    {
        std::vector<std::unique_ptr<uint8_t[]>> files;
        std::map<XXH64_hash_t, RecompiledShader> shaders;

        for (auto& file : std::filesystem::recursive_directory_iterator(input))
        {
            if (std::filesystem::is_directory(file))
            {
                continue;
            }
            
            size_t fileSize = 0;
            auto fileData = readAllBytes(file.path().string().c_str(), fileSize);
            bool foundAny = false;
            int containerIndex = 0;

            for (size_t i = 0; fileSize > sizeof(ShaderContainer) && i < fileSize - sizeof(ShaderContainer) - 1;)
            {
                auto shaderContainer = reinterpret_cast<const ShaderContainer*>(fileData.get() + i);
                size_t dataSize = shaderContainer->virtualSize + shaderContainer->physicalSize;

                if ((shaderContainer->flags & 0xFFFFFF00) == 0x102A1100 &&
                    dataSize <= (fileSize - i) &&
                    shaderContainer->field1C == 0 &&
                    shaderContainer->field20 == 0)
                {
                    XXH64_hash_t hash = XXH3_64bits(shaderContainer, dataSize);
                    auto shader = shaders.try_emplace(hash);
                    if (shader.second)
                    {
                        shader.first->second.data = fileData.get() + i;
                        std::string stem = file.path().stem().string();
                        if (containerIndex > 0)
                            stem += fmt::format(".{}", containerIndex);
                        shader.first->second.sourceName = std::move(stem);
                        foundAny = true;
                    }

                    ++containerIndex;
                    i += dataSize;
                }
                else
                {
                    i += sizeof(uint32_t);
                }
            }

            if (foundAny)
                files.emplace_back(std::move(fileData));
        }

        if (!hlslDumpDir.empty())
            std::filesystem::create_directories(hlslDumpDir);

        std::atomic<uint32_t> progress = 0;

        std::for_each(std::execution::par_unseq, shaders.begin(), shaders.end(), [&](auto& hashShaderPair)
            {
                auto& shader = hashShaderPair.second;
                const XXH64_hash_t hash = hashShaderPair.first;

                auto recordFailure = [hash](const char* reason)
                {
                    std::lock_guard<std::mutex> lock(g_failureMutex);
                    g_failures.push_back({hash, reason});
                };

                thread_local ShaderRecompiler recompiler;
                recompiler = {};
                recompiler.recompile(shader.data, include);

                shader.specConstantsMask = recompiler.specConstantsMask;

                if (!hlslDumpDir.empty())
                {
                    auto path = std::filesystem::path(hlslDumpDir) /
                        (shader.sourceName.empty()
                            ? fmt::format("{}_{:016X}", recompiler.isPixelShader ? "ps" : "vs", hash)
                            : shader.sourceName);
                    path += ".hlsl";

                    std::string contents = fmt::format(
                        "// {} shader  hash=0x{:016X}  specConstants=0x{:X}\n",
                        recompiler.isPixelShader ? "pixel" : "vertex",
                        hash, recompiler.specConstantsMask);
                    contents.append(recompiler.out);
                    writeAllBytes(path.string().c_str(), contents.data(), contents.size());
                }

                if (recompiler.hasUnknownVertexInput)
                {
                    recordFailure("vertex-input-without-location");
                    return;
                }

                thread_local DxcCompiler dxcCompiler;

                auto compileVariant = [&](ShaderVariant& variant, bool alphaTest)
                {
#ifdef XENOS_RECOMP_DXIL
                    variant.dxil = dxcCompiler.compile(recompiler.out, recompiler.isPixelShader, recompiler.specConstantsMask != 0, false, alphaTest);
                    if (variant.dxil == nullptr)
                    {
                        recordFailure("dxc-dxil-compile-failed");
                        return false;
                    }
                    if (*(reinterpret_cast<uint32_t*>(variant.dxil->GetBufferPointer()) + 1) == 0)
                    {
                        recordFailure("dxil-not-signed");
                        return false;
                    }
#endif

                    IDxcBlob* spirv = dxcCompiler.compile(recompiler.out, recompiler.isPixelShader, false, true, alphaTest);
                    if (spirv == nullptr)
                    {
                        recordFailure("dxc-spirv-compile-failed");
                        return false;
                    }

                    const bool encoded = smolv::Encode(spirv->GetBufferPointer(), spirv->GetBufferSize(), variant.spirv, smolv::kEncodeFlagStripDebugInfo);
                    spirv->Release();
                    if (!encoded)
                        recordFailure("smolv-encode-failed");

                    return encoded;
                };

                if (!compileVariant(shader.variants[0], false))
                    return;

#ifdef REBLUE_RECOMP
                if (recompiler.isPixelShader && !compileVariant(shader.variants[1], true))
                    return;
#endif

                size_t currentProgress = ++progress;
                if ((currentProgress % 10) == 0 || (currentProgress == shaders.size() - 1))
                    fmt::println("Recompiling shaders... {}%", currentProgress / float(shaders.size()) * 100.0f);
            });

        if (!g_failures.empty())
        {
            fmt::println(stderr, "Recompile failures ({}):", g_failures.size());
            for (const auto& failure : g_failures)
                fmt::println(stderr, "  hash=0x{:016X} reason={}", failure.hash, failure.reason);
            return 2;
        }

        fmt::println("Creating shader cache...");

        StringBuffer f;
#ifdef REBLUE_RECOMP
        f.println("#include \"gpu/shaders/shader_cache.h\"");
#else
        f.println("#include \"shader_cache.h\"");
#endif
        f.println("ShaderCacheEntry g_shaderCacheEntries[] = {{");

        std::vector<uint8_t> dxil;
        std::vector<uint8_t> spirv;

        for (auto& [hash, shader] : shaders)
        {
            size_t dxilOffsets[2]{};
            size_t dxilSizes[2]{};
            size_t spirvOffsets[2]{};
            size_t spirvSizes[2]{};

            for (size_t i = 0; i < std::size(shader.variants); i++)
            {
                const ShaderVariant& variant = shader.variants[i];

                if (variant.dxil != nullptr)
                {
                    auto dxilData = reinterpret_cast<const uint8_t*>(variant.dxil->GetBufferPointer());
                    dxilOffsets[i] = dxil.size();
                    dxilSizes[i] = variant.dxil->GetBufferSize();
                    dxil.insert(dxil.end(), dxilData, dxilData + dxilSizes[i]);
                }

                if (!variant.spirv.empty())
                {
                    spirvOffsets[i] = spirv.size();
                    spirvSizes[i] = variant.spirv.size();
                    spirv.insert(spirv.end(), variant.spirv.begin(), variant.spirv.end());
                }
            }

#ifdef REBLUE_RECOMP
            f.println("\t{{ 0x{:X}, {{ {{ {}, {} }}, {{ {}, {} }} }}, {{ {{ {}, {} }}, {{ {}, {} }} }} }},",
                hash, dxilOffsets[0], dxilSizes[0], dxilOffsets[1], dxilSizes[1], spirvOffsets[0], spirvSizes[0], spirvOffsets[1], spirvSizes[1]);
#else
            f.println("\t{{ 0x{:X}, {}, {}, {}, {}, {} }},",
                hash, dxilOffsets[0], dxilSizes[0], spirvOffsets[0], spirvSizes[0], shader.specConstantsMask);
#endif
        }

        f.println("}};");

        fmt::println("Compressing DXIL cache...");

        int level = ZSTD_maxCLevel();

#ifdef XENOS_RECOMP_DXIL
        std::vector<uint8_t> dxilCompressed(ZSTD_compressBound(dxil.size()));
        dxilCompressed.resize(ZSTD_compress(dxilCompressed.data(), dxilCompressed.size(), dxil.data(), dxil.size(), level));

        f.print("const uint8_t g_compressedDxilCache[] = {{");

        for (auto data : dxilCompressed)
            f.print("{},", data);

        f.println("}};");
        f.println("const size_t g_dxilCacheCompressedSize = {};", dxilCompressed.size());
        f.println("const size_t g_dxilCacheDecompressedSize = {};", dxil.size());
#endif

        fmt::println("Compressing SPIRV cache...");

        std::vector<uint8_t> spirvCompressed(ZSTD_compressBound(spirv.size()));
        spirvCompressed.resize(ZSTD_compress(spirvCompressed.data(), spirvCompressed.size(), spirv.data(), spirv.size(), level));

        f.print("const uint8_t g_compressedSpirvCache[] = {{");

        for (auto data : spirvCompressed)
            f.print("{},", data);

        f.println("}};");

        f.println("const size_t g_spirvCacheCompressedSize = {};", spirvCompressed.size());
        f.println("const size_t g_spirvCacheDecompressedSize = {};", spirv.size());
        f.println("const size_t g_shaderCacheEntryCount = {};", shaders.size());

        writeAllBytes(output, f.out.data(), f.out.size());
    }
    else
    {
        ShaderRecompiler recompiler;
        size_t fileSize;
        recompiler.recompile(readAllBytes(input, fileSize).get(), include);
        writeAllBytes(output, recompiler.out.data(), recompiler.out.size());
    }

    return 0;
}
