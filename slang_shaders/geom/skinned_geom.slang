import common.scene;
import common.skinning;

[vk::binding(0, 1)]
StructuredBuffer<scene::Instance> InstanceData; // TODO: Rename to instanceData

[vk::binding(0, 2)]
ConstantBuffer<scene::Camera> CameraUBO; // TODO: Rename to camera

[vk::binding(0, 3)]
StructuredBuffer<uint> RedirectBuffer; // TODO: Rename to redirect

[vk::binding(1, 3)]
StructuredBuffer<uint> RedirectCountBuffer; // TODO: Rename to redirectCount

[vk::binding(1, 4)]
StructuredBuffer<float2x4> SkinningTransforms; // TODO: Rename to skinningTransforms

struct PushConstants
{
    uint isDirectCommand;
    uint directInstanceIndex;
};

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

struct VSInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 texCoord : TEXCOOORD0;
	uint4 inJoints : TEXCOORD1;
	float4 inWeights : TEXCOORD2;
    uint drawID : SV_DrawIndex;
};

struct VSOutput
{
    float4 position : SV_Position;
    [vk::location(0)] float3 viewPosition; // TODO: was position
    [vk::location(1)] float3 normal;
    [vk::location(2)] float2 texCoord;
    [vk::location(3)] nointerpolation uint drawID;

    [vk::location(4)] float3 T;
    [vk::location(5)] float3 B;
    [vk::location(6)] float3 N;
};

struct FSOutput
{
    float4 albedoRM : SV_Target0; // RGB: Albedo, A: Roughness Metallic
    float4 normal : SV_Target1;   // RG:  Normal
}

float3x3 Adjoint(in float4x4 m)
{
    return float3x3(
    cross(m[1].xyz, m[2].xyz),
    cross(m[2].xyz, m[0].xyz),
    cross(m[0].xyz, m[1].xyz)
    );
}

float2x4 GetJointTransform(uint4 joints, float4 weights, uint boneOffset)
{
    float2x4 dq0 = SkinningTransforms[joints.x + boneOffset];
    float2x4 dq1 = SkinningTransforms[joints.y + boneOffset];
    float2x4 dq2 = SkinningTransforms[joints.z + boneOffset];
    float2x4 dq3 = SkinningTransforms[joints.w + boneOffset];

    weights.y *= sign(dot(dq0[0], dq1[0]));
    weights.z *= sign(dot(dq0[0], dq2[0]));
    weights.w *= sign(dot(dq0[0], dq3[0]));

    float2x4 result =
    weights.x * dq0 +
    weights.y * dq1 +
    weights.z * dq2 +
    weights.w * dq3;

    float norm = length(result[0]);
    return result / norm;
}

[shader("vertex")]
VSOutput main(VSInput input)
{
	VSOutput output;
    scene::Instance instance;

    if (pc.isDirectCommand == 1)
    {
        instance = InstanceData[pc.directInstanceIndex];
    }
    else
    {
        instance = InstanceData[RedirectBuffer[input.drawID]];
        output.drawID = RedirectBuffer[input.drawID];
    }

    float2x4 bone = GetJointTransform(input.inJoints, input.inWeights, instance.boneOffset);
    float4x4 skinMatrix = instance.model * GetSkinMatrix(bone);

    output.viewPosition = (mul(skinMatrix, float4(input.position, 1.0))).xyz;

    float3x3 normalTransform = Adjoint(skinMatrix);
    output.normal = normalize(mul(normalTransform, input.normal)).xyz;
    float3 tangent = normalize((mul(normalTransform, input.tangent.xyz)).xyz);
    float3 bitangent = normalize(mul(normalTransform, (input.tangent.w * cross(input.normal, input.tangent.xyz))));
	output.T = tangent;
	output.B = bitangent;
	output.N = output.normal;
    output.texCoord = input.texCoord;

    output.position = mul(CameraUBO.VP, float4(output.viewPosition, 1.0));
    float3 viewPos = mul(CameraUBO.view, float4(output.viewPosition, 1.0)).xyz;
    output.viewPosition = viewPos;

    if (pc.isDirectCommand == 1)
    {
        output.position = float4(output.position.x, output.position.y, 1.0, output.position.w);
    }

	return output;
}
