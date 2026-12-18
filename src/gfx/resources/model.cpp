#include "gfx/resources/model.hpp"
#include "core/log.hpp"
#include "gfx/renderer.hpp"

using namespace fluffy_fox;
using namespace fluffy_fox::gfx;

Model::Model(
	Renderer& renderer,
	const std::string& path
) :
	renderer_(renderer),
	meshes_(load_meshes(path)),
	materials_(load_materials(path)),
	draw_data_(build_draw_data())
{ }

std::vector<ResourceHandle<Mesh>> Model::load_meshes(const std::string& path)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file)
	{
		log::error("Model: could not load gltf file: " + path + ".");
		return {};
	}

	std::vector<ResourceHandle<Mesh>> meshes;

	u32 mesh_count = gltf_file->mesh_count();
	for (u32 i = 0; i < mesh_count; i++)
	{
		u32 primitive_count = gltf_file->primitive_count(i);
		for (u32 j = 0; j < primitive_count; j++)
		{
			ResourceHandle<Mesh> mesh = load_mesh(path, i, j);
			if (!mesh)
			{
				log::fatal("Model: Could not load mesh at " +
					path +
					" (mesh: " +
					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
					" primitive:" +
					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");
			}

			meshes.emplace_back(std::move(mesh));
		}
	}

	return meshes;
}

std::vector<std::shared_ptr<Material>> Model::load_materials(const std::string& path)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file)
	{
		log::error("Model: could not load gltf file: " + path + ".");
		return {};
	}

	std::vector<std::shared_ptr<Material>> materials;
	std::unordered_map<std::string, u32> seen_textures_indices;

	u32 mesh_count = gltf_file->mesh_count();
	for (u32 i = 0; i < mesh_count; i++)
	{
		u32 primitive_count = gltf_file->primitive_count(i);
		for (u32 j = 0; j < primitive_count; j++)
		{
			ResourceHandle<Texture> texture = load_texture(path, i, j);
			if (!texture)
			{
				log::info("Model: Could not load texture / texture not found at " +
					path +
					" (mesh: " +
					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
					" primitive:" +
					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");
			}

			// PERF rehashing twice
			if (seen_textures_indices.contains(texture.resource_id()))
			{
				mesh_material_indices_.emplace_back(seen_textures_indices[texture.resource_id()]);
			}
			else
			{
				seen_textures_indices[texture.resource_id()] = materials.size();
				mesh_material_indices_.emplace_back(materials.size());
				materials.emplace_back(std::make_shared<Material>(
					renderer_.device(),
					renderer_.material_allocator(),
					renderer_.frames_in_flight(),
					std::move(texture)
				));
			}
		}
	}

	return materials;
}

std::vector<std::pair<const ResourceHandle<Mesh>&, const std::shared_ptr<Material>&>> Model::build_draw_data()
{
	std::vector<std::pair<const ResourceHandle<Mesh>&, const std::shared_ptr<Material>&>> draw_data;

	for (u32 i = 0; i < meshes_.size(); i++)
	{
		draw_data.emplace_back(
			meshes_[i],
			materials_[mesh_material_indices_[i]]
		);
	}

	return draw_data;
}

ResourceHandle<Mesh> Model::load_mesh(const std::string& path, u32 mesh_idx, u32 primitive_idx)
{
	return ResourceManager::load<Mesh>(path, {
		.device = renderer_.device(),
		.mesh_idx = mesh_idx,
		.primitive_idx = primitive_idx
	});
}

ResourceHandle<Texture> Model::load_texture(const std::string& path, u32 mesh_idx, u32 primitive_idx)
{
	return ResourceManager::load<Texture>(path, {
		.device = renderer_.device(),
		.mesh_idx = mesh_idx,
		.primitive_idx = primitive_idx
	});
}

void Model::set_tint(glm::vec3 tint)
{
	for (const std::shared_ptr<Material>& material : materials_)
	{
		material->set_tint(renderer_.frame(), tint);
	}
}
