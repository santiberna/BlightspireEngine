import common.scene;
import particles.particle;
import common.bindless;

#define WAVE_INTRINSIC

struct PushConstant {
    uint32_t backBufferIndex;
    uint32_t bufferIndex;
    uint32_t depthImageIndex;
    uint32_t frameIndex;
}

[vk::binding(0, 1)]
ConstantBuffer<Camera> cameraUBO; // TODO: Rename after we fully move to slang

[vk::binding(0, 2)]
RWStructuredBuffer<DepthSampleParticle>[2] particleBuffer;

[vk::binding(1, 2)]
RWStructuredBuffer<Atomic<int32_t>>[2] counter;

struct DrawIndirect {
    uint32_t VertexCount;
    uint32_t InstanceCount;
    uint32_t FirstVertex;
    uint32_t FirstInstance;
}

uint32_t pcg_hash(uint32_t input);
uint32_t pcg_hash_next(inout uint32_t input);
float NormalizeRawHash(uint32_t rawHash);

float3 WorldPositionFromDepth(float2 uv, float depth, float4x4 invViewProj);

static const float3 HALF_QUAD_Y_OFFSET = float3(0.0f, 0.1f, 0.0f);
static const int32_t MAX_PARTICLES = 256;

[numthreads(64, 1, 1)]
[shader("compute")]
void main_comp(uniform PushConstant pushConstant, uint3 ID : SV_DispatchThreadID)
{
    uint hash = pcg_hash(ID.x + pcg_hash(pushConstant.frameIndex));

    float k = 4.0f;

    float2 uv = {
        NormalizeRawHash(pcg_hash_next(hash)),
        pow(NormalizeRawHash(pcg_hash_next(hash)), k)
    };

    float depthSample = bindless_depth_textures[pushConstant.depthImageIndex].SampleLevelZero(uv).r;
#ifdef WAVE_INTRINSIC

    bool valid = true;

    DepthSampleParticle particle = {};
    particle.ParticlePosition = WorldPositionFromDepth(uv, depthSample, cameraUBO.inverseVP) + HALF_QUAD_Y_OFFSET;
    particle.RemainingTime = lerp(200.0f, 600.0f, NormalizeRawHash(pcg_hash_next(hash)));
    particle.OriginalDepthSample = depthSample;

    if (depthSample < 0.0001f) // Hit the sky
        valid = false;

    if (length(particle.ParticlePosition - cameraUBO.cameraPosition) < 1.5f) // Too close to the camera. Hits the revolver in-game
        valid = false;

    uint count = WaveActiveCountBits(valid);
    uint prefix = WavePrefixCountBits(valid);

    int32_t base = 0;
    if (WaveIsFirstLane() && count > 0)
        base = counter[pushConstant.bufferIndex][0].add((int32_t)count);

    base = WaveReadLaneFirst(base);

    if (valid)
    {
        int32_t index = base + (int32_t)prefix;
        if (index < MAX_PARTICLES)
        {
            particleBuffer[pushConstant.bufferIndex][index] = particle;
        }
    }

#else
    float3 rand_min = float3(-7.041f, 8.674f, 82.712f);
    float3 rand_max = float3(-12.041f, 12.674f, 82.712f);
    
    
    float3 position = WorldPositionFromDepth(uv, depthSample, cameraUBO.inverseVP) + HALF_QUAD_Y_OFFSET;

    
    if (depthSample < 0.001f || depthSample > 0.999f)
        position = float3(200.0f);

    if (length(position - cameraUBO.cameraPosition) < 1.5f)
        position = float3(0.0f);

    int32_t index = counter[pushConstant.bufferIndex][0].increment();
    if (index >= 64)
        return;

    DepthSampleParticle particle = {};
    particle.ParticlePosition = position;
    particle.RemainingTime = lerp(200.f, 600.f, NormalizeRawHash(pcg_hash_next(hash)));
    particle.OriginalDepthSample = depthSample;
    particleBuffer[pushConstant.bufferIndex][index] = particle;
    #endif
}

uint pcg_hash(uint32_t input)
{
    uint32_t state = input * 747796405u + 2891336453u;
    uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

uint32_t pcg_hash_next(inout uint32_t input)
{
    input = pcg_hash(input);
    return input;
}

float NormalizeRawHash(uint32_t rawHash)
{
    return (float)rawHash / (float)0xffffffff;
}

float3 WorldPositionFromDepth(float2 uv, float depth, float4x4 invViewProj)
{
    float4 ndc = float4(uv * 2.0f - 1.0f, depth, 1.0f);
    float4 world = mul(invViewProj, ndc);
    return world.xyz / world.w;
}