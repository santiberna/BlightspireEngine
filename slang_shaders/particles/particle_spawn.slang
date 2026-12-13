import particles.particle;
import common.bindless;


struct PushConstant {
    uint32_t backBufferIndex;
    uint32_t bufferIndex;
    uint32_t depthImageIndex;
    uint32_t frameIndex;
}

[vk::binding(0, 1)]
RWStructuredBuffer<DepthSampleParticle>[2] particleBuffer;

[vk::binding(1, 1)]
RWStructuredBuffer<Atomic<int32_t>>[2] counter;

uint pcg_hash(uint input)
{
    uint state = input * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float NormalizeRawHash(uint rawHash)
{
    return (float)rawHash / (float)0xffffffff;
}

[numthreads(64, 1, 1)]
[shader("compute")]
void main_comp(uniform PushConstant pushConstant, uint3 ID : SV_DispatchThreadID)
{
    int32_t index = counter[pushConstant.bufferIndex][0].increment();
    if(index < 64)
    {
        //float depthSample = bindless_depth_textures[pushConstant.depthImageIndex].SampleLevelZero(float2(random_hash)).r;

        uint hash = pcg_hash(ID.x + pcg_hash(pushConstant.frameIndex));

        DepthSampleParticle particle = {};
        particle.ParticlePosition = float3(
            NormalizeRawHash(hash), 
            NormalizeRawHash(pcg_hash(hash)), 
            NormalizeRawHash(pcg_hash(hash))
        );
        particle.RemainingTime = 2500.0f;

        particleBuffer[pushConstant.bufferIndex][index] = particle;
    }
}