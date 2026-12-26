struct UIVertex
{
	float2 pos;
	float2 uv;
	int32_t page;
}

struct FSInput
{
	float4 pos : SV_Position;
	float2 uv;
	nointerpolation int32_t page;
};

struct PushConstants
{
	row_major float3x2 model;
	float2 screen_size;
	// float2 screen_size;
	// float2 pos;
	// float4 color;
	// float scale;
};

// change to SampledTexture2D
// [[vk::binding(0, 0)]] vk::SampledTexture2D<float> atlas;
[[vk::binding(0, 0)]] Sampler2D<float> atlas_pages[];
[[vk::binding(1, 0)]] ConstantBuffer<float4> color;
[[vk::binding(2, 0)]] Sampler2D<float3> texture;

[[vk::push_constant]] ConstantBuffer<PushConstants> push_constants;

[shader("vertex")]
FSInput vert_main(UIVertex vertex)
{
	FSInput output;
	float2 pixel = mul(float3(vertex.pos, 1.0), push_constants.model);
	float2 scaled_pos = (pixel / push_constants.screen_size) * 2.0 - 1.0;
	output.pos = float4(scaled_pos, 0.0, 1.0);
	output.uv = vertex.uv;
	output.page = vertex.page;
	return output;
}

[shader("fragment")]
float4 frag_main(FSInput input) : SV_TARGET
{
	float4 tex_color;
	if (input.page < 0) tex_color = float4(texture.Sample(input.uv), 1.0);
	else tex_color = atlas_pages[input.page].Sample(input.uv);

	return tex_color * color;
}
