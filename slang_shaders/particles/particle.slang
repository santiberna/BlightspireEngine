module particle;

public struct TimedParticle {
    public float Value;
};

public struct DepthSampleParticle {
    public float3 ParticlePosition;
    public float RemainingTime;
    public float OriginalDepthSample;
}