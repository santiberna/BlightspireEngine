import common.bindless;
import common.settings;
import common.fullscreen;

struct PushConstants
{
    uint index;
    uint mip;
};

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

[vk::binding(0, 1)]
ConstantBuffer<BloomSettings> BloomSettingsUBO; // TODO: Rename to bloomSettings

struct FSOutput
{
	float4 color : SV_Target0;
};

[shader("fragment")]
FSOutput main_frag(fullscreen::VSOutput input)
{
	FSOutput output;

    float x = BloomSettingsUBO.filterRadius;
    float y = BloomSettingsUBO.filterRadius;

    // Take 9 samples around current texel:
    // . . . . . . .
    // . A . B . C .
    // . D . E . F .
    // . G . H . I .
    // . . . . . . .
    float3 a = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - x, input.texCoord.y + y), pc.mip).rgb;
    float3 b = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,     input.texCoord.y + y), pc.mip).rgb;
    float3 c = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + x, input.texCoord.y + y), pc.mip).rgb;

    float3 d = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - x, input.texCoord.y), pc.mip).rgb;
    float3 e = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,     input.texCoord.y), pc.mip).rgb;
    float3 f = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + x, input.texCoord.y), pc.mip).rgb;

    float3 g = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - x, input.texCoord.y - y), pc.mip).rgb;
    float3 h = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,     input.texCoord.y - y), pc.mip).rgb;
    float3 i = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + x, input.texCoord.y - y), pc.mip).rgb;

    // 3x3 tent filter
    output.color.rgb = e * 4.0;
    output.color.rgb += (b + d + f + h) * 2.0;
    output.color.rgb += (a + c + g + i);
    output.color.rgb *= 1.0 / 16.0;

	return output;
}
