import common.bindless;
import common.fullscreen;

struct PushConstants
{
    uint index;
    uint mip;
    float2 resolution;
};

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

struct FSOutput
{
	float4 color : SV_Target0;
};

[shader("fragment")]
FSOutput main_frag(fullscreen::VSOutput input)
{
	FSOutput output;

    float2 sourceTexelSize = 1.0 / pc.resolution;
    float x = sourceTexelSize.x;
    float y = sourceTexelSize.y;

    // . . . . . . .
    // . A . B . C .
    // . . J . K . .
    // . D . E . F .
    // . . L . M . .
    // . G . H . I .
    // . . . . . . .
    float3 a = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - 2 * x, input.texCoord.y + 2 * y), pc.mip).rgb;
    float3 b = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,         input.texCoord.y + 2 * y), pc.mip).rgb;
    float3 c = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + 2 * x, input.texCoord.y + 2 * y), pc.mip).rgb;

    float3 d = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - 2 * x, input.texCoord.y), pc.mip).rgb;
    float3 e = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,         input.texCoord.y), pc.mip).rgb;
    float3 f = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + 2 * x, input.texCoord.y), pc.mip).rgb;

    float3 g = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - 2 * x, input.texCoord.y - 2 * y), pc.mip).rgb;
    float3 h = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x,         input.texCoord.y - 2 * y), pc.mip).rgb;
    float3 i = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + 2 * x, input.texCoord.y - 2 * y), pc.mip).rgb;

    float3 j = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - x, input.texCoord.y + y), pc.mip).rgb;
    float3 k = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + x, input.texCoord.y + y), pc.mip).rgb;
    float3 l = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x - x, input.texCoord.y - y), pc.mip).rgb;
    float3 m = bindless_color_textures[pc.index].SampleLevel(float2(input.texCoord.x + x, input.texCoord.y - y), pc.mip).rgb;

    output.color.rgb = e * 0.125;
    output.color.rgb += (a + c + g + i) * 0.03125;
    output.color.rgb += (b + d + f + h) * 0.0625;
    output.color.rgb += (j + k + l + m) * 0.125;

	return output;
}
