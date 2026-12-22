module fullscreen;

namespace fullscreen
{

struct VSInput
{
	uint vertexID : SV_VertexID;
};

public struct VSOutput
{
	public float4 position : SV_Position;
    public [vk::location(0)] float2 texCoord;
};

}

[shader("vertex")]
fullscreen::VSOutput main_vert(fullscreen::VSInput input)
{
	fullscreen::VSOutput output;

    float x = float(((2 - input.vertexID) & 1) << 2);
    float y = float(((2 - input.vertexID) & 2) << 1);
    output.texCoord.x = x * 0.5;
    output.texCoord.y = y * 0.5;
    output.position = float4(x - 1.0, y - 1.0, 0, 1);
	
	return output;
}