#ifndef SHADER_COMMON_H_INCLUDED
#define SHADER_COMMON_H_INCLUDED

#define SPEC_CONSTANT_R11G11B10_NORMAL  (1 << 0)
#define SPEC_CONSTANT_ALPHA_TEST        (1 << 1)

#ifdef UNLEASHED_RECOMP
    #define SPEC_CONSTANT_BICUBIC_GI_FILTER (1 << 2)
    #define SPEC_CONSTANT_ALPHA_TO_COVERAGE (1 << 3)
    #define SPEC_CONSTANT_REVERSE_Z         (1 << 4)
#endif

// SPIR-V vertex input locations, shared with reblue's host input-layout
// builder. A semantic missing here gets no location from the emitter.
#define REBLUE_VERTEX_INPUT_LOCATIONS(X) \
    X(Position,  0,  0) \
    X(Position,  1,  1) \
    X(Position,  2,  2) \
    X(Position,  3,  3) \
    X(Position,  4,  4) \
    X(Normal,    0,  5) \
    X(Tangent,   0,  6) \
    X(TexCoord,  0,  7) \
    X(TexCoord,  1,  8) \
    X(TexCoord,  2,  9) \
    X(Color,     0, 10)

// SPEC_CONSTANTS_ONLY keeps the HLSL below out of host C++ TUs, which IntelliSense would otherwise parse.
#if (!defined(__cplusplus) || defined(__INTELLISENSE__)) && !defined(SHADER_COMMON_SPEC_CONSTANTS_ONLY)

#define FLT_MIN asfloat(0xff7fffff)
#define FLT_MAX asfloat(0x7f7fffff)

#ifdef __spirv__

struct PushConstants
{
    uint64_t VertexShaderConstants;
    uint64_t PixelShaderConstants;
    uint64_t SharedConstants;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> g_PushConstants;

#ifdef REBLUE_RECOMP
// 256-bit boolean register file (BD bool addresses reach ~158), then per-usage 16-bit-pair swap masks.
#define g_Booleans(i)              vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 256 + (i)*4)
#define g_SwappedTexcoords         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 288)
#define g_HalfPixelOffset          vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 292)
#define g_AlphaThreshold           vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 300)
#define g_SwappedNormals           vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 304)
#define g_SwappedBinormals         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 308)
#define g_SwappedTangents          vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 312)
#define g_SwappedBlendWeights      vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 316)
#define g_SwappedPositions         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 320)
#define g_SintTexcoords            vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 324)
#define g_ShadowPcfScale           vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 328)
#define g_ShadowComparisonSlots    vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 368)
#define g_ShadowPcfMode            vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 372)
#define g_ShadowPcfSamples         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 376)
#define g_ShadowPcfSize            vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 380)
#define g_ShadowPcssScale          vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 384)
#define g_ShadowNearIndex          vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 388)
#define g_ShadowNearBand           vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 392)
#define g_ShadowNearRadiusScale    vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 396)
#define g_ShadowNearUV             vk::RawBufferLoad<float4>(g_PushConstants.SharedConstants + 400)
#define g_ShadowNearDepth          vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 416)
#define g_PixelScaleInv            vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 344)
#define g_ScaledFetchSlots         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 352)
#define g_FetchScale               vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 356)
#else
#define g_Booleans                 vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 256)
#define g_SwappedTexcoords         vk::RawBufferLoad<uint>(g_PushConstants.SharedConstants + 260)
#define g_HalfPixelOffset          vk::RawBufferLoad<float2>(g_PushConstants.SharedConstants + 264)
#define g_AlphaThreshold           vk::RawBufferLoad<float>(g_PushConstants.SharedConstants + 272)
#endif

[[vk::constant_id(0)]] const uint g_SpecConstants = 0;

#define g_SpecConstants() g_SpecConstants

#else

#ifdef REBLUE_RECOMP
#define DEFINE_SHARED_CONSTANTS() \
    uint4 g_BooleansArr[2] : packoffset(c16); \
    uint g_SwappedTexcoords : packoffset(c18.x); \
    float2 g_HalfPixelOffset : packoffset(c18.y); \
    float g_AlphaThreshold : packoffset(c18.w); \
    uint g_SwappedNormals : packoffset(c19.x); \
    uint g_SwappedBinormals : packoffset(c19.y); \
    uint g_SwappedTangents : packoffset(c19.z); \
    uint g_SwappedBlendWeights : packoffset(c19.w); \
    uint g_SwappedPositions : packoffset(c20.x); \
    uint g_SintTexcoords : packoffset(c20.y); \
    float g_ShadowPcfScale : packoffset(c20.z); \
    uint g_ShadowComparisonSlots : packoffset(c23.x); \
    uint g_ShadowPcfMode : packoffset(c23.y); \
    uint g_ShadowPcfSamples : packoffset(c23.z); \
    float g_ShadowPcfSize : packoffset(c23.w); \
    float g_ShadowPcssScale : packoffset(c24.x); \
    uint g_ShadowNearIndex : packoffset(c24.y); \
    float g_ShadowNearBand : packoffset(c24.z); \
    float g_ShadowNearRadiusScale : packoffset(c24.w); \
    float4 g_ShadowNearUV : packoffset(c25); \
    float2 g_ShadowNearDepth : packoffset(c26.x); \
    float2 g_PixelScaleInv : packoffset(c21.z); \
    uint g_ScaledFetchSlots : packoffset(c22.x); \
    float2 g_FetchScale : packoffset(c22.y);

#define g_Booleans(i) (g_BooleansArr[(i) / 4][(i) % 4])
#else
#define DEFINE_SHARED_CONSTANTS() \
    uint g_Booleans : packoffset(c16.x); \
    uint g_SwappedTexcoords : packoffset(c16.y); \
    float2 g_HalfPixelOffset : packoffset(c16.z); \
    float g_AlphaThreshold : packoffset(c17.x);
#endif

uint g_SpecConstants();

#endif

#ifdef REBLUE_RECOMP
// Test Xenos boolean register N in the unified VS(0..127)/PS(128..255) file.
#define BOOL_BIT(n) ((g_Booleans((n) / 32u) & (1u << ((n) & 31u))) != 0)

// Fetch offsets are in logical texels, so a texture the host allocated larger gets them scaled up.
#define FETCH_OFFSET_SCALE(slot) (((g_ScaledFetchSlots >> (slot)) & 1u) != 0 ? g_FetchScale : float2(1.0, 1.0))
#endif

Texture2D<float4> g_Texture2DDescriptorHeap[] : register(t0, space0);
Texture3D<float4> g_Texture3DDescriptorHeap[] : register(t0, space1);
TextureCube<float4> g_TextureCubeDescriptorHeap[] : register(t0, space2);
SamplerState g_SamplerDescriptorHeap[] : register(s0, space3);

uint2 getTexture2DDimensions(Texture2D<float4> texture)
{
    uint2 dimensions;
    texture.GetDimensions(dimensions.x, dimensions.y);
    return dimensions;
}

float4 tfetch2D(uint resourceDescriptorIndex, uint samplerDescriptorIndex, float2 texCoord, float2 offset)
{
    Texture2D<float4> texture = g_Texture2DDescriptorHeap[resourceDescriptorIndex];
    return texture.Sample(g_SamplerDescriptorHeap[samplerDescriptorIndex], texCoord + offset / getTexture2DDimensions(texture));
}

float2 getWeights2D(uint resourceDescriptorIndex, uint samplerDescriptorIndex, float2 texCoord, float2 offset)
{
    Texture2D<float4> texture = g_Texture2DDescriptorHeap[resourceDescriptorIndex];
    return select(isnan(texCoord), 0.0, frac(texCoord * getTexture2DDimensions(texture) + offset - 0.5));
}

#ifdef REBLUE_RECOMP
#ifdef __spirv__
[[vk::binding(0, 5)]]
#endif
SamplerComparisonState g_ShadowSampler : register(s0, space4);

// Bilinear-filtered shadow compare over the four neighboring depth texels.
float shadowCmp2D(uint resourceDescriptorIndex, float2 texCoord, float ref, bool hardware)
{
    Texture2D<float4> texture = g_Texture2DDescriptorHeap[resourceDescriptorIndex];
    // LESS compares the reference to the stored depth, matching taps > ref.
    [branch] if (hardware)
        return texture.SampleCmpLevelZero(g_ShadowSampler, texCoord, ref);

    int2 dimensions = int2(getTexture2DDimensions(texture));
    float2 coord = texCoord * dimensions - 0.5;
    float2 weights = frac(coord);
    int2 base = int2(floor(coord));
    int2 c0 = clamp(base, int2(0, 0), dimensions - 1);
    int2 c1 = clamp(base + 1, int2(0, 0), dimensions - 1);
    float4 taps = float4(
        texture.Load(int3(c0, 0)).x,
        texture.Load(int3(c1.x, c0.y, 0)).x,
        texture.Load(int3(c0.x, c1.y, 0)).x,
        texture.Load(int3(c1, 0)).x) > ref;
    return lerp(lerp(taps.x, taps.y, weights.x), lerp(taps.z, taps.w, weights.x), weights.y);
}

// Test filters for the sun map. A receiver averages its rewritten taps with
// equal weights against one reference depth, so returning one filter result
// from every tap makes the average that result. The filter is centred on the
// mean of the receiver's taps, where the game's own kernel is centred.
struct ShadowFilterState
{
    uint mode;       // 0 game taps, 1 single tap, 2 box, 3 Poisson disk, 4 PCSS,
                     // 5 Gaussian box, 6 Gaussian Poisson disk
    uint samples;    // box: taps per side; Poisson and PCSS: tap count
    float radius;    // UV half-width: the game kernel's, times the size setting
    float size;      // shadow_pcf_size, which PCSS applies to the light size
    float pcssScale; // UV of penumbra per unit of depth difference
    // The near map: a second, smaller sun map with the far map's rotation and
    // depth range, so its UV is the far UV times nearUV.xy plus nearUV.zw and
    // its depth the far depth times nearDepth.x plus nearDepth.y. nearBand is
    // the UV band inside its edge where it fades to the far map, 0 when off.
    uint nearIndex;
    float nearBand;
    float nearRadiusScale;
    float4 nearUV;
    float2 nearDepth;
    // The mean of the receiver's taps, where the game kernel is centred.
    bool centreValid;
    float2 centre;
    bool valid;
    float ref;
    float value;
};

// The game kernel reaches about 1.5/1024 of the map from its centre at
// scale 1, and g_ShadowPcfScale holds that width constant in the world.
ShadowFilterState makeShadowFilterState(uint mode, uint samples, float size, float pcfScale, float pcssScale)
{
    ShadowFilterState state = (ShadowFilterState)0;
    state.mode = mode;
    state.samples = samples;
    state.radius = size * pcfScale * (1.5 / 1024.0);
    state.size = size;
    state.pcssScale = pcssScale;
    return state;
}

void setShadowNear(inout ShadowFilterState state, uint index, float band, float radiusScale, float4 uv, float2 depth)
{
    state.nearIndex = index;
    state.nearBand = band;
    state.nearRadiusScale = radiusScale;
    state.nearUV = uv;
    state.nearDepth = depth;
}

// How much of the near map a point at far UV uv takes: 1 well inside it, 0
// outside, fading over nearBand inside its edge.
float shadowNearWeight(ShadowFilterState state, float2 nearUV)
{
    [branch] if (state.nearBand <= 0.0)
        return 0.0;
    float2 edge = min(nearUV, 1.0 - nearUV);
    return saturate(min(edge.x, edge.y) / state.nearBand);
}

static const float2 kShadowPoisson[16] =
{
    float2(-0.94201624, -0.39906216), float2(0.94558609, -0.76890725),
    float2(-0.09418410, -0.92938870), float2(0.34495938, 0.29387760),
    float2(-0.91588581, 0.45771432), float2(-0.81544232, -0.87912464),
    float2(-0.38277543, 0.27676845), float2(0.97484398, 0.75648379),
    float2(0.44323325, -0.97511554), float2(0.53742981, -0.47373420),
    float2(-0.26496911, -0.41893023), float2(0.79197514, 0.19090188),
    float2(-0.24188840, 0.99706507), float2(-0.81409955, 0.91437590),
    float2(0.19984126, 0.78641367), float2(0.14383161, -0.14100790)
};

// Gaussian weight of a tap at offset/radius = d, with sigma at half the
// radius, so the rim weighs e^-2 of the centre and the steps fade out.
float shadowFilterWeight(float2 d, bool gaussian)
{
    return gaussian ? exp(-2.0 * dot(d, d)) : 1.0;
}

float shadowFilterBox(uint index, float2 uv, float ref, bool hardware, uint side, float radius, bool gaussian)
{
    side = clamp(side, 2u, 9u);
    float step = 2.0 * radius / float(side - 1);
    float middle = 0.5 * float(side - 1);
    float sum = 0.0;
    float total = 0.0;
    for (uint y = 0; y < side; ++y)
        for (uint x = 0; x < side; ++x)
        {
            float2 d = (float2(x, y) - middle) / middle;
            float w = shadowFilterWeight(d, gaussian);
            sum += w * shadowCmp2D(index, uv + d * radius, ref, hardware);
            total += w;
        }
    return sum / total;
}

float shadowFilterPoisson(uint index, float2 uv, float ref, bool hardware, uint count, float radius, bool gaussian)
{
    count = clamp(count, 4u, 16u);
    float sum = 0.0;
    float total = 0.0;
    for (uint i = 0; i < count; ++i)
    {
        float w = shadowFilterWeight(kShadowPoisson[i], gaussian);
        sum += w * shadowCmp2D(index, uv + kShadowPoisson[i] * radius, ref, hardware);
        total += w;
    }
    return sum / total;
}

// Percentage-closer soft shadows: the average depth of the blockers around
// the receiver sets the penumbra, so contact points stay sharp.
float shadowFilterPcss(uint index, float2 uv, float ref, bool hardware, uint count, ShadowFilterState state)
{
    Texture2D<float4> texture = g_Texture2DDescriptorHeap[index];
    int2 dimensions = int2(getTexture2DDimensions(texture));
    count = clamp(count, 4u, 16u);
    float search = state.radius * 4.0;
    float blockers = 0.0;
    float found = 0.0;
    for (uint i = 0; i < count; ++i)
    {
        int2 texel = clamp(int2((uv + kShadowPoisson[i] * search) * dimensions), int2(0, 0), dimensions - 1);
        float depth = texture.Load(int3(texel, 0)).x;
        if (depth < ref)
        {
            blockers += depth;
            found += 1.0;
        }
    }
    if (found == 0.0)
        return 1.0;
    float texelSize = 1.0 / float(dimensions.x);
    float penumbra = (ref - blockers / found) * state.pcssScale * state.size;
    float radius = clamp(penumbra, texelSize, state.radius * 8.0);
    return shadowFilterPoisson(index, uv, ref, hardware, count, radius, false);
}

// One map's filter result at uv, for modes 1 to 6.
float shadowFilterMap(uint index, float2 uv, float ref, bool hardware, ShadowFilterState state)
{
    [branch] if (state.mode == 1)
        return shadowCmp2D(index, uv, ref, hardware);
    else if (state.mode == 2 || state.mode == 5)
        return shadowFilterBox(index, uv, ref, hardware, state.samples, state.radius, state.mode == 5);
    else if (state.mode == 3 || state.mode == 6)
        return shadowFilterPoisson(index, uv, ref, hardware, state.samples, state.radius, state.mode == 6);
    return shadowFilterPcss(index, uv, ref, hardware, state.samples, state);
}

// The far map's result at uv, blended into the near map's where the filter
// centre is inside it. The near map keeps the far filter's width in its own
// texels, so the same setting is sharper there: a tap's offset from the centre
// is scaled to the near map's texels rather than carried over in the world,
// where the game's six sparse taps would print six shifted copies of an edge.
float shadowFilterBlend(uint index, float2 uv, float2 centre, float ref, bool hardware, ShadowFilterState state)
{
    float2 nearCentre = centre * state.nearUV.xy + state.nearUV.zw;
    float2 nearUV = nearCentre + (uv - centre) * state.nearRadiusScale;
    float weight = shadowNearWeight(state, nearCentre);
    float farValue = 0.0;
    [branch] if (weight < 1.0)
        farValue = state.mode == 0 ? shadowCmp2D(index, uv, ref, hardware)
                              : shadowFilterMap(index, uv, ref, hardware, state);
    [branch] if (weight <= 0.0)
        return farValue;
    float nearRef = ref * state.nearDepth.x + state.nearDepth.y;
    ShadowFilterState nearState = state;
    nearState.radius *= state.nearRadiusScale;
    nearState.pcssScale *= state.nearUV.x;
    float nearValue = state.mode == 0 ? shadowCmp2D(state.nearIndex, nearUV, nearRef, hardware)
                                 : shadowFilterMap(state.nearIndex, nearUV, nearRef, hardware, nearState);
    return lerp(farValue, nearValue, weight);
}

float shadowFilterTap(uint index, float2 taps[8], uint tapCount, uint tap, float ref, bool hardware, inout ShadowFilterState state)
{
    [branch] if (!state.centreValid)
    {
        float2 centre = 0.0;
        for (uint i = 0; i < tapCount; ++i)
            centre += taps[i];
        state.centre = centre / float(tapCount);
        state.centreValid = true;
    }
    [branch] if (state.mode == 0)
        return shadowFilterBlend(index, taps[tap], state.centre, ref, hardware, state);
    if (state.valid && state.ref == ref)
        return state.value;

    float value = shadowFilterBlend(index, state.centre, state.centre, ref, hardware, state);
    state.valid = true;
    state.ref = ref;
    state.value = value;
    return value;
}
#endif

float w0(float a)
{
    return (1.0f / 6.0f) * (a * (a * (-a + 3.0f) - 3.0f) + 1.0f);
}

float w1(float a)
{
    return (1.0f / 6.0f) * (a * a * (3.0f * a - 6.0f) + 4.0f);
}

float w2(float a)
{
    return (1.0f / 6.0f) * (a * (a * (-3.0f * a + 3.0f) + 3.0f) + 1.0f);
}

float w3(float a)
{
    return (1.0f / 6.0f) * (a * a * a);
}

float g0(float a)
{
    return w0(a) + w1(a);
}

float g1(float a)
{
    return w2(a) + w3(a);
}

float h0(float a)
{
    return -1.0f + w1(a) / (w0(a) + w1(a)) + 0.5f;
}

float h1(float a)
{
    return 1.0f + w3(a) / (w2(a) + w3(a)) + 0.5f;
}

float4 tfetch2DBicubic(uint resourceDescriptorIndex, uint samplerDescriptorIndex, float2 texCoord, float2 offset)
{
    Texture2D<float4> texture = g_Texture2DDescriptorHeap[resourceDescriptorIndex];
    SamplerState samplerState = g_SamplerDescriptorHeap[samplerDescriptorIndex];
    uint2 dimensions = getTexture2DDimensions(texture);
    
    float x = texCoord.x * dimensions.x + offset.x;
    float y = texCoord.y * dimensions.y + offset.y;

    x -= 0.5f;
    y -= 0.5f;
    float px = floor(x);
    float py = floor(y);
    float fx = x - px;
    float fy = y - py;

    float g0x = g0(fx);
    float g1x = g1(fx);
    float h0x = h0(fx);
    float h1x = h1(fx);
    float h0y = h0(fy);
    float h1y = h1(fy);

    float4 r =
        g0(fy) * (g0x * texture.Sample(samplerState, float2(px + h0x, py + h0y) / float2(dimensions)) +
            g1x * texture.Sample(samplerState, float2(px + h1x, py + h0y) / float2(dimensions))) +
        g1(fy) * (g0x * texture.Sample(samplerState, float2(px + h0x, py + h1y) / float2(dimensions)) +
            g1x * texture.Sample(samplerState, float2(px + h1x, py + h1y) / float2(dimensions)));

    return r;
}

float4 tfetch3D(uint resourceDescriptorIndex, uint samplerDescriptorIndex, float3 texCoord)
{
    return g_Texture3DDescriptorHeap[resourceDescriptorIndex].Sample(g_SamplerDescriptorHeap[samplerDescriptorIndex], texCoord);
}

struct CubeMapData
{
	#ifdef REBLUE_RECOMP
    // BD's cube-shadow PCF issues up to 9 cube ops per shader (bd_mirror_cs_ps /
    // bd_glass_cs_ps); overflowing this array drops the stored directions and
    // every tfetchCube reads OOB -> point-light shadows vanish.
    float3 cubeMapDirections[9];
    #else
    float3 cubeMapDirections[2];
    #endif
    uint cubeMapIndex;
};

float4 tfetchCube(uint resourceDescriptorIndex, uint samplerDescriptorIndex, float3 texCoord, inout CubeMapData cubeMapData)
{
    return g_TextureCubeDescriptorHeap[resourceDescriptorIndex].Sample(g_SamplerDescriptorHeap[samplerDescriptorIndex], cubeMapData.cubeMapDirections[texCoord.z]);
}

#ifdef REBLUE_RECOMP
// DEC3N normal decode; IA binds as R32_UINT so lane .x carries the raw bits (asuint recovers them).
float4 tfetchR11G11B10(float4 value)
{
    if (g_SpecConstants() & SPEC_CONSTANT_R11G11B10_NORMAL)
    {
        uint v = asuint(value.x);
        return float4(
            (v & 0x00000400 ? -1.0 : 0.0) + ((v & 0x3FF) / 1024.0),
            (v & 0x00200000 ? -1.0 : 0.0) + (((v >> 11) & 0x3FF) / 1024.0),
            (v & 0x80000000 ? -1.0 : 0.0) + (((v >> 22) & 0x1FF) / 512.0),
            0.0);
    }
    return value;
}

// Undo the engine bswap32 16-bit-pair swap (.yxwz) for any 16-bit-packed semantic flagged in the mask.
float4 swapFloats(uint swappedMask, float4 value, uint semanticIndex)
{
    return (swappedMask & (1u << semanticIndex)) != 0 ? value.yxwz : value;
}

// Recover X360 integer-cast-to-float TEXCOORDs from R16G16(B16A16)_UINT bindings (sign-extend low 16 bits).
float4 sintTexcoord(uint mask, float4 value, uint semanticIndex)
{
    if ((mask & (1u << semanticIndex)) != 0)
    {
        int4 si = (int4(asuint(value)) << 16) >> 16;
        return float4(si);
    }
    return value;
}
#else
float4 tfetchR11G11B10(uint4 value)
{
    if (g_SpecConstants() & SPEC_CONSTANT_R11G11B10_NORMAL)
    {
        return float4(
            (value.x & 0x00000400 ? -1.0 : 0.0) + ((value.x & 0x3FF) / 1024.0),
            (value.x & 0x00200000 ? -1.0 : 0.0) + (((value.x >> 11) & 0x3FF) / 1024.0),
            (value.x & 0x80000000 ? -1.0 : 0.0) + (((value.x >> 22) & 0x1FF) / 512.0),
            0.0);
    }
    else
    {
        return asfloat(value);
    }
}

float4 tfetchTexcoord(uint swappedTexcoords, float4 value, uint semanticIndex)
{
    return (swappedTexcoords & (1ull << semanticIndex)) != 0 ? value.yxwz : value;
}
#endif

float4 cube(float4 value, inout CubeMapData cubeMapData)
{
    uint index = cubeMapData.cubeMapIndex;
    cubeMapData.cubeMapDirections[index] = value.xyz;
    ++cubeMapData.cubeMapIndex;
    
    return float4(0.0, 0.0, 0.0, index);
}

float4 dst(float4 src0, float4 src1)
{
    float4 dest;
    dest.x = 1.0;
    dest.y = src0.y * src1.y;
    dest.z = src0.z;
    dest.w = src1.w;
    return dest;
}

float4 max4(float4 src0)
{
    return max(max(src0.x, src0.y), max(src0.z, src0.w));
}

float2 getPixelCoord(uint resourceDescriptorIndex, float2 texCoord)
{
    return getTexture2DDimensions(g_Texture2DDescriptorHeap[resourceDescriptorIndex]) * texCoord;
}

float computeMipLevel(float2 pixelCoord)
{
    float2 dx = ddx(pixelCoord);
    float2 dy = ddy(pixelCoord);
    float deltaMaxSqr = max(dot(dx, dx), dot(dy, dy));
    return max(0.0, 0.5 * log2(deltaMaxSqr));
}

#endif

#endif
