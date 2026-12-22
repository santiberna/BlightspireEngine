module clusters;

public struct AABB
{
    public float4 min;
    public float4 max;
};

public struct LightCell
{
    public uint offset;
    public uint count;
};