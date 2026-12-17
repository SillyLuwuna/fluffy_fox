#include "gfx/resources/mesh.hpp"
#include "gfx/gpu.hpp"

#include <iostream>

using namespace fluffy_fox;

Mesh::Mesh(
	const std::string& id,
	const Device& device,
	ResourceHandle<GltfFile> gltf_file,
	u32 mesh_idx
) :
	Resource(id),
	device_(device),
	gltf_file_(std::move(gltf_file)),
	mesh_idx_(mesh_idx),
	material_tint_(device)
{
	material_tint_.set({0, 0, 0});
}

Mesh::~Mesh()
{
	unload();
}

bool Mesh::do_load()
{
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


		const std::string idx = get_id() + "#texture/" + std::to_string(primitive_idx);
		const std::string base_dir = "models";
		ResourceHandle<Texture> texture = ResourceManager::instance().load<Texture>(
			idx,
			device_,
			base_dir,
			gltf_file_,
			mesh_idx_,
			primitive_idx
		);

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
