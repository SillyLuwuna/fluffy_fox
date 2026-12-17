struct Camera
{
	float4x4 view;
	float4x4 proj;
};

struct PushConstant
{
	float4x4 model;
};

struct VSInput
{
	float3 pos;
	float3 color;
	float2 texture_coord;
};

struct FSInput
{
	float4 pos : SV_Position;
	float3 color;
	float2 texture_coord;
};

[[vk::binding(0, 0)]] ConstantBuffer<Camera> camera; // set 0, binding 0
[[vk::binding(0, 1)]] Sampler2D texture_color; // set 1, binding 0
[[vk::binding(1, 1)]] ConstantBuffer<float3> tint_color; // set 1, binding 1
[[vk::push_constant]] ConstantBuffer<PushConstant> push_constant;

[shader("vertex")]
FSInput vertMain(VSInput input)
{
	FSInput output;
	output.pos = mul(camera.proj, mul(camera.view, mul(push_constant.model, float4(input.pos, 1.0))));
	output.color = input.color;
	output.texture_coord = input.texture_coord;
	return output;
}

[shader("fragment")]
float4 fragMain(FSInput input) : SV_TARGET
{
	return texture_color.Sample(input.texture_coord) + float4(tint_color, 0.0);
}
