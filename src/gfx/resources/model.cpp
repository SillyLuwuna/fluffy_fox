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
				log::error("Model: Could not load mesh at " +
					path +
					" (mesh: " +
					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
					" primitive:" +
					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");

				return {};
			}

			if (mesh->material_id() < 0)
			{
				log::error("Model: Mesh did not have material id at " +
					path +
					" (mesh: " +
					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
					" primitive:" +
					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");

				return {};
			}

			meshes.emplace_back(std::move(mesh));
		}
	}

	return meshes;
}

std::vector<ResourceHandle<Material>> Model::load_materials(const std::string& path)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file)
	{
		log::error("Model: could not load gltf file: " + path + ".");
		return {};
	}

	std::vector<ResourceHandle<Material>> materials;

	u32 material_count = gltf_file->material_count();
	for (u32 i = 0; i < material_count; i++)
	{
		materials.emplace_back(ResourceManager::load<Material>(path, {
			.device = renderer_.device(),
			.allocator = renderer_.material_allocator(),
			.material_idx = (i32)i,
			.frames_in_flight = renderer_.frames_in_flight()
		}));

		if (!materials[i])
		{
			log::error("Model: error loading material at " +
				path +
				" (material: " +
				std::to_string(i + 1) + "/" + std::to_string(material_count) +
				").");

			return {};
		}
	}

	return materials;
}

std::vector<std::pair<const ResourceHandle<Mesh>&, const ResourceHandle<Material>&>> Model::build_draw_data()
{
	std::vector<std::pair<const ResourceHandle<Mesh>&, const ResourceHandle<Material>&>> draw_data;

	for (u32 i = 0; i < meshes_.size(); i++)
	{
		draw_data.emplace_back(
			meshes_[i],
			materials_[meshes_[i]->material_id()]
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

// ResourceHandle<Texture> Model::load_texture(const std::string& path, u32 mesh_idx, u32 primitive_idx)
// {
// 	return ResourceManager::load<Texture>(path, {
// 		.device = renderer_.device(),
// 		.mesh_idx = mesh_idx,
// 		.primitive_idx = primitive_idx
// 	});
// }

void Model::set_tint(glm::vec3 tint)
{
	for (const ResourceHandle<Material>& material : materials_)
	{
		material->set_tint(renderer_.frame(), tint);
	}
}
