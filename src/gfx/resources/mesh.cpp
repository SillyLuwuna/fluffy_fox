#include "gfx/resources/mesh.hpp"
#include "gfx/gpu.hpp"
#include "core/log.hpp"

#include <iostream>

using namespace fluffy_fox;

Mesh::Mesh(
	const std::string& gltf_file_path,
	const Params& params
) :
	Resource(gltf_file_path),
	device_(params.device),
	gltf_file_path_(gltf_file_path),
	gltf_file_(nullptr),
	mesh_idx_(params.mesh_idx),
	material_tint_(params.device)
{
	material_tint_.set({0, 0, 0});
}

Mesh::~Mesh()
{
	unload();
}

bool Mesh::do_load()
{
	log::info(gltf_file_path_);
	gltf_file_ = ResourceManager::instance().load<GltfFile>(gltf_file_path_);
	if (!gltf_file_) return false;

	const tg3_model& model = *(*gltf_file_).model().get();

	if (model.meshes_count <= 0) return false;

	const tg3_mesh& mesh = model.meshes[mesh_idx_];
	geometry_.reserve(mesh.primitives_count);
	textures_.reserve(mesh.primitives_count);

	for (u32 primitive_idx = 0; primitive_idx < mesh.primitives_count; primitive_idx++)
	{
		const tg3_primitive& mesh_primitive = mesh.primitives[primitive_idx];

		Geometry geometry(device_, *gltf_file_, mesh_primitive);
		if (!geometry.is_valid()) return false;


		// const std::string idx = get_id() + "#texture/" + std::to_string(primitive_idx);
		const std::string base_dir = "models"; // FIXME constant
		ResourceHandle<Texture> texture = ResourceManager::instance().load<Texture>(get_id(), {
			.device = device_,
			.base_dir = base_dir,
			.gltf_file = gltf_file_,
			.mesh_idx = mesh_idx_,
			.primitive_idx = primitive_idx
		});

		if (!texture) return false;


		std::vector<Vertex> vertex_data = get_vertex_data(geometry, *texture);

		GpuBuffer vertex_buffer = Gpu::upload(device_, vertex_data, vk::BufferUsageFlagBits::eVertexBuffer);

		geometry_.emplace_back(std::move(geometry));
		textures_.emplace_back(std::move(texture));
		vertex_buffers_.emplace_back(std::move(vertex_buffer));
	}

	return true;
}

std::vector<Vertex> Mesh::get_vertex_data(const Geometry& geometry, const Texture& texture)
{
	std::vector<Vertex> vertex_data;
	u64 vertex_count = geometry.vertex_count();
	vertex_data.reserve(vertex_count);

	for (u64 i = 0; i < vertex_count; i++)
	{
		Vertex vertex {
			.pos = geometry.vertices()[i],
			.color = glm::vec3(1.0f, 1.0f, 1.0f),
			.uv = texture.uvs()[i]
		};
		vertex_data.emplace_back(std::move(vertex));
	}

	return vertex_data;
}

void Mesh::do_unload()
{
	if (!is_loaded()) return;

	geometry_.clear();
}
