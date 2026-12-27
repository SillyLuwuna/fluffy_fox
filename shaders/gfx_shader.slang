static const float PI = 3.14159265f;

struct Camera
{
	float4x4 view;
	float4x4 proj;
	float3 pos;
};

struct Material
{
	float roughness;
	float metallic;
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
	float radius;
};

struct DirectionalLight
{
	float3 direction;
	float3 color;
	float intensity;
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
[[vk::binding(3, 0)]] StructuredBuffer<DirectionalLight> directional_lights; // set 0, binding 3
[[vk::binding(4, 0)]] ConstantBuffer<uint32_t> directional_lights_count; // set 0, binding 4

[[vk::binding(0, 1)]] Sampler2D texture_color; // set 1, binding 0
[[vk::binding(1, 1)]] ConstantBuffer<float3> tint_color; // set 1, binding 1
[[vk::binding(2, 1)]] StructuredBuffer<Material> material; // set 1, binding 2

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

float pow5(float x)
{
	float x_squared = x * x;
	return x_squared * x_squared * x;
}

float3 get_diffuse(
	float3 albedo,
	float roughness,
	float metallic,
	float L_dot_H,
	float N_dot_L,
	float N_dot_V
)
{
	// Disney Diffuse

	float F_0 = 1.0;
	float F_90 = 0.5 + 2.0 * (roughness * (L_dot_H * L_dot_H));

	float F_diffuse = lerp(F_0, F_90, pow5(1 - N_dot_L)) * lerp(F_0, F_90, pow5(1 - N_dot_V));
	float3 diffuse = (albedo / PI) * F_diffuse;

	return diffuse * (1.0 - metallic);
}

// N = normal
// H = halfway direction between incidence direction (outwards) and viewing direction (outwards)
float D_ggx(float roughness, float N_dot_H)
{
	float r_squared = roughness * roughness;
	float N_dot_H_squared = N_dot_H * N_dot_H;
	float partial_denominator = (r_squared - 1.0) * N_dot_H_squared + 1.0;
	float denominator = PI * (partial_denominator * partial_denominator);

	return r_squared / denominator;
}

float G_1(float N_dot_X, float a)
{
	float a2 = a * a;
	return 2.0 * N_dot_X / (N_dot_X + sqrt(a2 + (1.0 - a2) * N_dot_X * N_dot_X));
}

float3 F_schlick(float3 F_0, float3 F_90, float V_dot_H)
{
	return lerp(F_0, F_90, pow5(1 - V_dot_H));
}

float3 get_specular(
	float3 albedo,
	float roughness,
	float metallic,
	float N_dot_L,
	float N_dot_V,
	float N_dot_H,
	float V_dot_H
)
{
	float3 F_0 = lerp(float3(0.04, 0.04, 0.04), albedo, metallic); // PERF doesn't need to be recalculated for each light
	float3 F_90 = float3(1, 1, 1);

	float D = D_ggx(roughness, N_dot_H);
	float G = G_1(N_dot_L , roughness) * G_1(N_dot_V , roughness);
	float3 F = F_schlick(F_0, F_90, V_dot_H);

	return (D * G * F) / (4 * N_dot_L * N_dot_V);
}

inline float3 calc_light(
	float3 albedo,
	float3 light_color,
	float light_intensity,
	float roughness,
	float metallic,
	float3 N,
	float3 V,
	float3 L,
	float N_dot_V, // for performance
	float N_dot_L
)
{
	float3 H = normalize(V + L);

	float N_dot_H = max(dot(N, H), 0);
	float V_dot_H = max(dot(V, H), 0);
	float L_dot_H = max(dot(L, H), 0);

	float3 diffuse = get_diffuse(
		albedo,
		roughness,
		metallic,
		L_dot_H,
		N_dot_L,
		N_dot_V
	);

	float3 specular = get_specular(
		albedo,
		roughness,
		metallic,
		N_dot_L,
		N_dot_V,
		N_dot_H,
		V_dot_H
	);

	return (diffuse + specular) * N_dot_L * light_color * light_intensity;
}

[shader("fragment")]
float4 frag_main(FSInput input) : SV_TARGET
{
	float4 tex_color = texture_color.Sample(input.texture_coord);
	float3 albedo = tex_color.rgb * tint_color * input.color;

	float3 color = {0, 0, 0};

	float roughness = max(material[0].roughness, 0.045);
	float metallic = material[0].metallic;
	float3 N = normalize(input.normal); // because input.normal gets interpolated
	float3 V = normalize(camera.pos - input.world_pos);
	float N_dot_V = max(dot(N, V), 1e-4);

	for (int i = 0; i < point_lights_count; i++)
	{
		PointLight light = point_lights[i];

		float radius_squared = light.radius * light.radius;

		float3 L = light.pos - input.world_pos;
		float distance_squared = dot(L, L);
		if (distance_squared >= radius_squared) continue;
		L = L * rsqrt(distance_squared); // normalization while extracting distance_squared;

		float N_dot_L = dot(N, L);
		if (N_dot_L <= 0.0) continue;

		float3 lighting = calc_light(
			albedo,
			light.color,
			light.intensity,
			roughness,
			metallic,
			N,
			V,
			L,
			N_dot_V,
			N_dot_L
		);

		// physically based attenuation mixed with radius falloff
		float window_ratio = distance_squared / radius_squared;
		float light_window = saturate(1.0 - (window_ratio * window_ratio));
		float attenuation = (light_window * light_window) / max(distance_squared, 1e-4);

		color += lighting * attenuation;
	}

	for (int i = 0; i < directional_lights_count; i++)
	{
		DirectionalLight light = directional_lights[i];

		float3 L = -normalize(light.direction);

		float N_dot_L = dot(N, L);
		if (N_dot_L <= 0.0) continue;

		float3 lighting = calc_light(
			albedo,
			light.color,
			light.intensity,
			roughness,
			metallic,
			N,
			V,
			L,
			N_dot_V,
			N_dot_L
		);

		color += lighting;
	}

	return float4(color, 1.0);
}
