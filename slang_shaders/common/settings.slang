module settings;

public struct BloomSettings
{
    public float3 colorWeights;
    public float strength;

    public float gradientStrength;
    public float maxBrightnessExtraction;
    public float filterRadius;
    float _padding;
};