import common.scene;
import particles.particle;

[vk::binding(0, 0)]
ConstantBuffer<Camera> cameraUBO; // TODO: Rename after we fully move to slang

// Reduce bandwidth by creating the quad directly on the GPU
// Need to profile if creating quads is worth the tradeoff.
static const float2 quadOffsets[6] = {
    float2(-0.5f, -0.5f),
    float2( 0.5f, -0.5f),
    float2(-0.5f,  0.5f),
    float2(-0.5f,  0.5f),
    float2( 0.5f, -0.5f),
    float2( 0.5f,  0.5f)
};

struct VS_OUT {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

[shader("vertex")]
VS_OUT main_vert(uint vertexId : SV_VertexId)
{
    VS_OUT out;

    float2 offset = quadOffsets[vertexId];

    float3 cameraRight = float3(cameraUBO.view[0][0], cameraUBO.view[0][1], cameraUBO.view[0][2]);
    float3 cameraUp = float3(cameraUBO.view[1][0], cameraUBO.view[1][1], cameraUBO.view[1][2]);
    float3 cameraBack = float3(cameraUBO.view[2][0], cameraUBO.view[2][1], cameraUBO.view[2][2]);

    float3 particlePosition = 
        cameraUBO.cameraPosition - (cameraBack * 15.0f);

    float3 worldVertexPosition = 
        particlePosition +  
        (cameraRight * offset.x) +
        (cameraUp * offset.y);

    out.position = mul(cameraUBO.VP, float4(worldVertexPosition, 1.0f));
    out.uv = offset + 0.5f;

    return out;
}

[shader("fragment")]
float4 main_frag()
{
    return float4(float3(1.0f), 1.0f);
}