import common.scene;
import common.octahedron;
import particles.particle;

[vk::binding(0, 0)]
ConstantBuffer<Camera> cameraUBO; // TODO: Rename after we fully move to slang

[vk::binding(0, 1)]
RWStructuredBuffer<DepthSampleParticle> Particles[2];

[vk::binding(1, 1)]
RWStructuredBuffer<Atomic<int32_t>>[2] counter;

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

struct PushConstant {
    uint particleBufferIndex;
}

struct VS_OUT {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;

    float3 normal;
};

struct PIXEL_OUT {
    float4 armAttachment : SV_Target0;
    float2 normalAttachment : SV_Target1;
};

[shader("vertex")]
VS_OUT main_vert(uniform PushConstant pushConstant, uint vertexId : SV_VertexId, uint instanceId : SV_InstanceID)
{
    VS_OUT out;

    float2 offset = quadOffsets[vertexId] * float2(0.2f);

    float3 cameraRight = float3(cameraUBO.view[0][0], cameraUBO.view[0][1], cameraUBO.view[0][2]);
    float3 cameraUp = float3(cameraUBO.view[1][0], cameraUBO.view[1][1], cameraUBO.view[1][2]);
    float3 cameraBack = float3(cameraUBO.view[2][0], cameraUBO.view[2][1], cameraUBO.view[2][2]);

    float3 quadUp = float3(0.0f, 1.0f, 0.0f);
    float3 quadRight = cameraRight;
    float3 quadForward = cross(quadRight, quadUp);

    float3 particlePosition = 
        cameraUBO.cameraPosition - (cameraBack * 15.0f);

    particlePosition = float3(-9.041f, 8.674f, 82.712f);
    particlePosition = Particles[pushConstant.particleBufferIndex][instanceId].ParticlePosition;

    float3 worldVertexPosition = 
        particlePosition +  
        (quadRight * offset.x) +
        (quadUp * offset.y);

    out.position = mul(cameraUBO.VP, float4(worldVertexPosition, 1.0f));
    out.uv = offset + 0.5f;
    out.normal = quadForward;

    return out;
}

[shader("fragment")]
PIXEL_OUT main_frag(VS_OUT vs_out)
{
    PIXEL_OUT out = {};

    out.armAttachment = float4(float3(0.6f), 0.2);
    out.normalAttachment = OctEncode(vs_out.normal);

    return out;
}