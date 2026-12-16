struct VSInput {
	float3 inPosition;
	float3 inColor;
	float2 inTexCoord;
};

struct Camera {
	float4x4 view;
	float4x4 proj;
};
[[vk::binding(0, 0)]] ConstantBuffer<Camera> camera; // set 0, binding 0

[[vk::binding(0, 1)]] Sampler2D baseColor; // set 1, binding 0

struct PushConstant {
	float4x4 model;
};
[[vk::push_constant]] ConstantBuffer<PushConstant> pushConstant;

struct VSOutput {
	float4 pos : SV_Position;
	float3 color;
	float2 fragTexCoord;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
	VSOutput output;
	output.pos = mul(camera.proj, mul(camera.view, mul(pushConstant.model, float4(input.inPosition, 1.0))));
	output.color = input.inColor;
	output.fragTexCoord = input.inTexCoord;
	return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
	return baseColor.Sample(vertIn.fragTexCoord);
}
