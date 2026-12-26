import common.scene;
import common.bindless;
import common.settings;

[vk::binding(0, 1)]
ConstantBuffer<scene::Camera> CameraUBO; // TODO: Rename to camera

[vk::binding(0, 2)]
ConstantBuffer<BloomSettings> BloomSettingsUBO; // TODO: Rename to bloomSettings

struct PushConstants
{
	uint index;
}

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

struct VSInput
{
	float3 position : POSITION;
	float3 normal : NORMAL;
	float4 tangent : TANGENT;
	float2 texCoord : TEXCOORD0;
};

struct VSOutput
{
	float4 position : SV_Position;
	[vk::location(0)] float2 texCoord;
};

struct FSOutput
{
	float4 color : SV_Target0;
	float4 brightness : SV_Target1;
};

[shader("vertex")]
VSOutput main_vert(VSInput input)
{
	VSOutput output;

	output.texCoord = input.texCoord;

	float4x4 transform = CameraUBO.view;
	transform = CameraUBO.proj * transform;

	output.position = mul(CameraUBO.skydomeMVP, float4(input.position, 1.0));

	return output;
}

[shader("fragment")]
FSOutput main_frag(VSOutput input)
{
	FSOutput output;

	output.color = bindless_color_textures[pc.index].Sample(input.texCoord);

	// We store brightness for bloom later on
	float brightnessStrength = dot(output.color.rgb, BloomSettingsUBO.colorWeights);
	float3 brightnessColor = output.color.rgb * (brightnessStrength * BloomSettingsUBO.gradientStrength);
	brightnessColor = min(brightnessColor, BloomSettingsUBO.maxBrightnessExtraction);
	output.brightness = float4(brightnessColor, 1.0);

	return output;
}
