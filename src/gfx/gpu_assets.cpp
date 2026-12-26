#include "gfx/gpu_assets.hpp"

using namespace fluffy_fox;
using namespace fluffy_fox::gfx;

GpuAssets::GpuAssets(Renderer& renderer) :
	renderer_(renderer)
{ }

ResourceHandle<Mesh> GpuAssets::load_mesh(const std::string& path, u32 mesh_idx, u32 primitive_idx)
{
	return ResourceManager::load<Mesh>(path, {
		.device = renderer_.device(),
		.mesh_idx = mesh_idx,
		.primitive_idx = primitive_idx
	});
}

std::vector<ResourceHandle<Mesh>> GpuAssets::load_meshes(const std::string& path, u32 mesh_idx)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file) return {};
	if (gltf_file->mesh_count() <= mesh_idx)
	{
		log::error("GpuAssets: tried to access mesh outside of bounds");
		return {};
	}

	std::vector<ResourceHandle<Mesh>> meshes;

	u32 primitive_count = gltf_file->primitive_count(mesh_idx);
	for (u32 i = 0; i < primitive_count; i++)
	{
		meshes.emplace_back(load_mesh(path, mesh_idx, i));
		if (!meshes[i])
		{
			log::fatal("GpuAssets: Could not load mesh at " +
				path +
				" (mesh: " +
				std::to_string(mesh_idx + 1) + "/" + std::to_string(gltf_file->mesh_count()) +
				" primitive:" +
				std::to_string(i + 1) + "/" + std::to_string(primitive_count) + ").");
		}
	}

	return meshes;
}

std::vector<ResourceHandle<Mesh>> GpuAssets::load_all_meshes(const std::string& path)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file) return {};
	std::vector<ResourceHandle<Mesh>> meshes;

	u32 mesh_count = gltf_file->mesh_count();
	for (u32 i = 0; i < mesh_count; i++)
	{
		u32 primitive_count = gltf_file->primitive_count(i);
		for (u32 j = 0; j < primitive_count; j++)
		{
			meshes.emplace_back(load_mesh(path, i, j));
			if (!meshes[i])
			{
				log::fatal("GpuAssets: Could not load mesh at " +
					path +
					" (mesh: " +
					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
					" primitive:" +
					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");
			}
		}
	}

	return meshes;
}

// ResourceHandle<Texture> GpuAssets::load_texture(const std::string& path, u32 mesh_idx, u32 primitive_idx)
// {
// 	return ResourceManager::load<Texture>(path, {
// 		.device = renderer_.device(),
// 		.mesh_idx = mesh_idx,
// 		.primitive_idx = primitive_idx
// 	});
// }

// std::vector<ResourceHandle<Texture>> GpuAssets::load_textures(const std::string& path, u32 mesh_idx)
// {
// 	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
// 	if (!gltf_file) return {};
// 	if (gltf_file->mesh_count() <= mesh_idx)
// 	{
// 		log::error("GpuAssets: tried to access mesh outside of bounds");
// 		return {};
// 	}
//
// 	std::vector<ResourceHandle<Texture>> textures;
//
// 	u32 primitive_count = gltf_file->primitive_count(mesh_idx);
// 	for (u32 i = 0; i < primitive_count; i++)
// 	{
// 		textures.emplace_back(load_texture(path, mesh_idx, i));
// 		if (!textures[i])
// 		{
// 			log::fatal("GpuAssets: Could not load texture at " +
// 				path +
// 				" (mesh: " +
// 				std::to_string(mesh_idx + 1) + "/" + std::to_string(gltf_file->mesh_count()) +
// 				" primitive:" +
// 				std::to_string(i + 1) + "/" + std::to_string(primitive_count) + ").");
// 		}
// 	}
//
// 	return textures;
// }
//
// std::vector<ResourceHandle<Texture>> GpuAssets::load_all_textures(const std::string& path)
// {
// 	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
// 	if (!gltf_file) return {};
// 	std::vector<ResourceHandle<Texture>> textures;
//
// 	u32 mesh_count = gltf_file->mesh_count();
// 	for (u32 i = 0; i < mesh_count; i++)
// 	{
// 		u32 primitive_count = gltf_file->primitive_count(i);
// 		for (u32 j = 0; j < primitive_count; j++)
// 		{
// 			textures.emplace_back(load_texture(path, i, j));
// 			if (!textures[i])
// 			{
// 				log::fatal("GpuAssets: Could not load texture at " +
// 					path +
// 					" (mesh: " +
// 					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
// 					" primitive:" +
// 					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");
// 			}
// 		}
// 	}
//
// 	return textures;
// }

Model GpuAssets::load_model(const std::string& path)
{
	return Model(
		renderer_,
		path
	);
}

std::shared_ptr<ui::Text> GpuAssets::load_text(
	const std::string& font_path,
	const std::string& str
)
{
	// std::shared_ptr<gfx::Text> text = renderer.ui_allocator().has_value()
	return std::make_shared<ui::Text>(
		renderer_.device(),
		**renderer_.ui_allocator(),
		renderer_.frames_in_flight(),
		font_path,
		str
	);
}

// ResourceHandle<Material> GpuAssets::load_material(const std::string& path, u32 mesh_idx, u32 primitive_idx)
// {
// 	return ResourceManager::load<Material>(path, {
// 		.device = renderer_.device(),
// 		.allocator = renderer_.material_allocator(),
// 		.texture = load_texture(path, mesh_idx, primitive_idx)
// 	});
// }
//
// std::vector<ResourceHandle<Material>> GpuAssets::load_materials(const std::string& path, u32 mesh_idx)
// {
// 	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
// 	if (!gltf_file) return {};
// 	if (gltf_file->mesh_count() <= mesh_idx)
// 	{
// 		log::error("GpuAssets: tried to access mesh outside of bounds");
// 		return {};
// 	}
//
// 	std::vector<ResourceHandle<Material>> materials;
//
// 	u32 primitive_count = gltf_file->primitive_count(mesh_idx);
// 	for (u32 i = 0; i < primitive_count; i++)
// 	{
// 		materials.emplace_back(load_material(path, mesh_idx, i));
// 		if (!materials[i])
// 		{
// 			log::fatal("GpuAssets: Could not load material at " +
// 				path +
// 				" (mesh: " +
// 				std::to_string(mesh_idx + 1) + "/" + std::to_string(gltf_file->mesh_count()) +
// 				" primitive:" +
// 				std::to_string(i + 1) + "/" + std::to_string(primitive_count) + ").");
// 		}
// 	}
//
// 	return materials;
// }
//
// std::vector<ResourceHandle<Material>> GpuAssets::load_all_materials(const std::string& path)
// {
// 	// FIXME a lot of the materials in each primitive are the same material.
// 	// i.e. primitive 0 has material 0, primitive 1 also has material 0
// 	// this code has a ton of duplicate materials, which makes the code a lot slower
// 	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
// 	if (!gltf_file) return {};
// 	std::vector<ResourceHandle<Material>> materials;
//
// 	u32 mesh_count = gltf_file->mesh_count();
// 	for (u32 i = 0; i < mesh_count; i++)
// 	{
// 		u32 primitive_count = gltf_file->primitive_count(i);
// 		for (u32 j = 0; j < primitive_count; j++)
// 		{
// 			materials.emplace_back(load_material(path, i, j));
// 			if (!materials[i])
// 			{
// 				log::fatal("GpuAssets: Could not load material at " +
// 					path +
// 					" (mesh: " +
// 					std::to_string(i + 1) + "/" + std::to_string(mesh_count) +
// 					" primitive:" +
// 					std::to_string(j + 1) + "/" + std::to_string(primitive_count) + ").");
// 			}
// 		}
// 	}
//
// 	return materials;
// }
