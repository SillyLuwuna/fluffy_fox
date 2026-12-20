struct Camera
{
	float4x4 view;
	float4x4 proj;
	float3 pos;
};

struct PushConstant
{
	float4x4 model;
};

struct PointLight
{
	float3 pos;
	float3 color;
	float intensity;
	float padding;
};

struct VSInput
{
	[[vk::location(0)]] float3 pos;
	[[vk::location(1)]] float3 normal;
	[[vk::location(2)]] float3 color;
	[[vk::location(3)]] float2 texture_coord;
};

struct FSInput
{
	float4 pos : SV_Position;
	[[vk::location(0)]] float3 world_pos;
	[[vk::location(1)]] float3 normal;
	[[vk::location(2)]] float2 texture_coord;
	[[vk::location(3)]] float3 color;
};

[[vk::binding(0, 0)]] ConstantBuffer<Camera> camera; // set 0, binding 0
[[vk::binding(1, 0)]] StructuredBuffer<PointLight> point_lights; // set 0, binding 1
[[vk::binding(2, 0)]] ConstantBuffer<uint32_t> point_lights_count; // set 0, binding 2

[[vk::binding(0, 1)]] Sampler2D texture_color; // set 1, binding 0
[[vk::binding(1, 1)]] ConstantBuffer<float3> tint_color; // set 1, binding 1

[[vk::push_constant]] ConstantBuffer<PushConstant> push_constant;

[shader("vertex")]
FSInput vert_main(VSInput input)
{
	FSInput output;

	float4 world = mul(push_constant.model, float4(input.pos, 1.0));

	output.pos = mul(camera.proj, mul(camera.view, world));
	output.world_pos = world.xyz;
	output.color = input.color;
	output.texture_coord = input.texture_coord;
	output.normal = normalize(mul(float3x3(push_constant.model), input.normal));
	return output;
}

[shader("fragment")]
float4 frag_main(FSInput input) : SV_TARGET
{
	float4 tex_color = texture_color.Sample(input.texture_coord);
	float3 albedo = tex_color.rgb * tint_color * input.color;

	float shininess = 16; // TODO bind shininess to model
	float3 ambient = {0.1, 0.1, 0.1}; // TODO UniformBuffer of ambient light

	float3 color = ambient * albedo;

	float3 N = normalize(input.normal); // because input.normal gets interpolated
	float3 V = normalize(camera.pos - input.world_pos);
	for (int i = 0; i < point_lights_count; i++)
	{
		PointLight light = point_lights[i];

		float3 L = normalize(light.pos - input.world_pos);
		float3 H = normalize(L + V);

		float NdotL = max(dot(N, L), 0.0);
		float NdotH = max(dot(N, H), 0.0);

		float3 diffuse = albedo * light.color * NdotL;
		float3 specular = light.color * pow(NdotH, shininess) * (NdotL > 0.0 ? 1.0 : 0.0);

		color += (diffuse + specular) * light.intensity;
	}

	return float4(color, 1.0);
	// return float4(point_lights[0].intensity / 100, 0, 0, 1);
	//return float4(point_lights[0].pos / 2, 1);
	//return float4(N * 0.5 + 0.5, 1);
}
