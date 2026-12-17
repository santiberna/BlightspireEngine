import particles.particle;

//#define WAVE_INTRINSIC

struct PushConstant {
    float deltaTime;
    uint32_t backBufferIndex;
    uint32_t bufferIndex;
}

[vk::binding(0, 0)]
RWStructuredBuffer<DepthSampleParticle>[2] particleBuffer;

[vk::binding(1, 0)]
RWStructuredBuffer<Atomic<int32_t>>[2] counter;

[numthreads(64, 1, 1)]
[shader("compute")]
void main_comp(uniform PushConstant pushConstant, uint3 ID : SV_DispatchThreadID)
{
    const int32_t MAX_PARTICLES = 64;

    int32_t backBufferCount =  min(counter[pushConstant.backBufferIndex][0].load(), MAX_PARTICLES);
    
#ifdef WAVE_INTRINSIC
    bool alive = false;
    DepthSampleParticle particle = {};
    if (ID.x < backBufferCount)
    {
        particle = particleBuffer[pushConstant.backBufferIndex][ID.x];
        particle.RemainingTime -= pushConstant.deltaTime;
        alive = particle.RemainingTime > 0.0f;
    }

    uint count = WaveActiveCountBits(alive);
    uint prefix = WavePrefixCountBits(alive);

    int32_t base = 0;
    if (WaveIsFirstLane() && count > 0)
        base = counter[pushConstant.bufferIndex][0].add((int32_t)count);

    base = WaveReadLaneFirst(base);

    if (alive)
    {
        int32_t index = base + (int32_t)prefix;
        if (index < MAX_PARTICLES)
        {
            particleBuffer[pushConstant.bufferIndex][index] = particle;
        }
    }

#else

    if (ID.x < backBufferCount) // ID does not fall outside of total particle buffer range
    {
        DepthSampleParticle Particle = particleBuffer[pushConstant.backBufferIndex][ID.x];
        
        float newRemainingTime = particleBuffer[pushConstant.backBufferIndex][ID.x].RemainingTime;
        newRemainingTime -= pushConstant.deltaTime;
        if (newRemainingTime > 0.0f)
        {
            int32_t index = counter[pushConstant.bufferIndex][0].increment();
            if (index < 64)
            {
                particleBuffer[pushConstant.bufferIndex][index].ParticlePosition = Particle.ParticlePosition;
                particleBuffer[pushConstant.bufferIndex][index].RemainingTime = newRemainingTime;
                particleBuffer[pushConstant.bufferIndex][index].OriginalDepthSample = Particle.OriginalDepthSample;
            }
        }
    }
#endif
}