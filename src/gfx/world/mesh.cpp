#include "gfx/world/mesh.hpp"
#include "gfx/gpu/gpu.hpp"
#include "core/log.hpp"

using namespace fluffy_fox::gfx;

Mesh::Mesh(
	const std::string& gltf_file_path,
	const Params& params
) :
	Resource(gltf_file_path, params),
	device_(params.device),
	gltf_file_(nullptr),
	mesh_idx_(params.mesh_idx),
	primitive_idx_(params.primitive_idx),
	vertex_buffer_(GpuBuffer::empty()),
	index_buffer_(GpuBuffer::empty())
{ }

bool Mesh::do_load()
{
	gltf_file_ = ResourceManager::instance().load<GltfFile>(path());
	if (!gltf_file_) return false;

	tg3_primitive primitive;
	gltf_file_->get_primitive(mesh_idx_, primitive_idx_, primitive);

	if (primitive.mode != TG3_MODE_TRIANGLES && primitive.mode != -1)
	{
		return false;
		// log::fatal("Mesh: unknown mode");
	}

	std::vector<glm::vec3> vertices;
	std::vector<u32> indices;
	std::vector<glm::vec2> uvs;
	std::vector<glm::vec3> colors;

	if (!read_vertices(*gltf_file_, primitive, vertices, indices)) return false;
	if (!read_uvs(*gltf_file_, primitive, uvs))
	{
		log::info("Mesh: no uvs found");
	}
	if (!read_colors(*gltf_file_, primitive, colors))
	{
		log::info("Mesh: no colors found");
	}

	std::vector<glm::vec3> normals = get_normals(vertices, indices);

	std::vector<Vertex> vertex_data = get_vertex_data(vertices, normals, uvs, colors);

	index_count_ = indices.size();
	vertex_buffer_ = Gpu::upload<Vertex>(
		device_,
		vertex_data,
		vk::BufferUsageFlagBits::eVertexBuffer,
		vk::MemoryPropertyFlagBits::eDeviceLocal,
		vk::PipelineStageFlagBits2::eVertexShader
	);
	index_buffer_ = Gpu::upload<u32>(
		device_,
		indices,
		vk::BufferUsageFlagBits::eIndexBuffer,
		vk::MemoryPropertyFlagBits::eDeviceLocal,
		vk::PipelineStageFlagBits2::eVertexShader
	);

	return true;
}

bool Mesh::read_vertices(
	GltfFile& gltf_file,
	const tg3_primitive& primitive,
	std::vector<glm::vec3>& vertices,
	std::vector<u32>& indices
)
{
	i32 pos_accessor = gltf_file.find_attribute(primitive, "POSITION");
	if (pos_accessor < 0) return false;

	std::vector<f32> positions;
	i32 pos_num_components = 0;

	if (!gltf_file.read_accessor<f32>(pos_accessor, positions, pos_num_components) ||
		pos_num_components != 3
	) return false;

	if (!add_vertices(gltf_file, primitive, positions, vertices, indices)) return false;

	// log::info("loaded primitive");
	// log::info("\tvertices: " + std::to_string(vertices.size()));
	// log::info("\tindices: " + std::to_string(indices.size()));

	return true;
}

bool Mesh::add_vertices(
	GltfFile& gltf_file,
	const tg3_primitive& primitive,
	const std::vector<f32>& positions,
	std::vector<glm::vec3>& vertices,
	std::vector<u32>& indices
)
{
	const u64 vertex_count = positions.size() / 3;
	indices.reserve(vertex_count);

	std::unordered_map<glm::vec3, u32> unique_vertices;
	const bool has_indices = primitive.indices != TG3_INDEX_NONE;

	for (u64 i = 0; i < vertex_count; i++)
	{
		glm::vec3 pos;
		memcpy(&pos, &positions[i * 3], 3 * sizeof(f32));

		if (has_indices)
		{
			vertices.push_back(pos);
			continue;
		}

		auto [it, inserted] = unique_vertices.insert({
			pos, static_cast<u32>(vertices.size())
		});

		if (inserted)
		{
			vertices.push_back(pos);
		}

		indices.push_back(it->second);
	}

	if (has_indices)
	{
		if (!read_indices(gltf_file, primitive, indices)) return false;
	}

	return true;
}

bool Mesh::read_indices(
	GltfFile& gltf_file,
	const tg3_primitive& primitive,
	std::vector<u32>& indices
)
{
	i32 idx_num_components;
	if (!gltf_file.read_accessor<u32>(primitive.indices, indices, idx_num_components)) return false;
	return true;
}

std::vector<Vertex> Mesh::get_vertex_data(
	const std::vector<glm::vec3>& vertices,
	const std::vector<glm::vec3>& normals,
	const std::vector<glm::vec2>& uvs,
	const std::vector<glm::vec3>& colors
)
{
	std::vector<Vertex> vertex_data;
	vertex_data.reserve(vertices.size());

	bool has_uvs = !uvs.empty();
	bool has_colors = !colors.empty();

	for (u64 i = 0; i < vertices.size(); i++)
	{
		Vertex vertex {
			.pos = vertices[i],
			.normal = normals[i],
			.color = has_colors ? colors[i] : glm::vec3{1, 1, 1},
			.uv = has_uvs ? uvs[i] : glm::vec3{0, 0, 0}
		};
		vertex_data.emplace_back(std::move(vertex));
	}

	return vertex_data;
}

void Mesh::do_unload()
{
	if (!is_loaded()) return;
}

bool Mesh::read_uvs(
	GltfFile& gltf_file,
	const tg3_primitive& primitive,
	std::vector<glm::vec2>& out_uvs
)
{
	i32 uv_accessor = gltf_file.find_attribute(primitive, "TEXCOORD_0");
	if (uv_accessor < 0) return false;

	std::vector<f32> uv_data;
	i32 num_components = 0;

	if (!gltf_file.read_accessor<f32>(uv_accessor, uv_data, num_components) ||
		num_components != 2
	) return false;

	if (!add_uvs(uv_data, out_uvs)) return false;

	return true;
}

bool Mesh::add_uvs(
	const std::vector<f32>& uv_data,
	std::vector<glm::vec2>& out_uvs
)
{
	const u64 uv_count = uv_data.size() / 2;
	out_uvs.reserve(uv_count);

	for (u64 i = 0; i < uv_count; i++)
	{
		glm::vec2 uv;
		memcpy(&uv, &uv_data[i * 2], 2 * sizeof(f32));

		out_uvs.push_back(uv);
	}

	return true;
}

bool Mesh::read_colors(
	GltfFile& gltf_file,
	const tg3_primitive& primitive,
	std::vector<glm::vec3>& out_color
)
{
	i32 color_accessor = gltf_file.find_attribute(primitive, "COLOR_0");
	if (color_accessor < 0) return false;

	std::vector<f32> color_data;
	i32 num_components = 0;

	if (!gltf_file.read_accessor<f32>(color_accessor, color_data, num_components) ||
		(num_components != 3 && num_components != 4)
	) return false;

	if (!add_colors(color_data, num_components, out_color)) return false;

	return true;
}

bool Mesh::add_colors(
	const std::vector<f32>& color_data,
	i32 num_components,
	std::vector<glm::vec3>& out_color
)
{
	const u64 color_count = color_data.size() / 4;
	out_color.reserve(color_count);

	for (u64 i = 0; i < color_count; i++)
	{
		glm::vec4 color;
		memcpy(&color, &color_data[i * num_components], num_components * sizeof(f32));
		out_color.push_back(glm::vec3(color));
	}

	return true;
}

std::vector<glm::vec3> Mesh::get_normals(
	const std::vector<glm::vec3>& vertices,
	const std::vector<u32>& indices
)
{
	std::vector<glm::vec3> normals(vertices.size(), glm::vec3(0.0f));

	for (u64 i = 0; i < indices.size(); i += 3)
	{
		u32 i0 = indices[i];
		u32 i1 = indices[i + 1];
		u32 i2 = indices[i + 2];

		glm::vec3 normal = glm::cross(vertices[i1] - vertices[i0], vertices[i2] - vertices[i0]);

		normals[i0] += normal;
		normals[i1] += normal;
		normals[i2] += normal;
	}

	for (glm::vec3& normal : normals)
	{
		// deal with degenerate triangles + normalize
		normal = (glm::dot(normal, normal) > 1e-20f) ? glm::normalize(normal) : glm::vec3(0, 1, 0);
	}

	return normals;
}

i32 Mesh::material_id() const
{
	tg3_primitive primitive;
	gltf_file_->get_primitive(mesh_idx_, primitive_idx_, primitive);
	return primitive.material;
}

i32 Mesh::texture_id() const
{
	i32 mat_id = material_id();
	if (mat_id < 0) return -1;

	const tg3_material& material = gltf_file_->get_model().materials[mat_id];
	return material.pbr_metallic_roughness.base_color_texture.index;
}
