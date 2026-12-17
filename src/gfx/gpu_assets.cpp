#include "gfx/gpu_assets.hpp"

using namespace fluffy_fox;

GpuAssets::GpuAssets(const Renderer& renderer) :
	device_(renderer.device())
{ }

ResourceHandle<Mesh> GpuAssets::load_mesh(const std::string& path, u32 mesh_idx)
{
	return ResourceManager::load<Mesh>(path, {
		.device = device_,
		.mesh_idx = mesh_idx
	});
}

std::vector<ResourceHandle<Mesh>> GpuAssets::load_all_meshes(const std::string& path)
{
	ResourceHandle<GltfFile> gltf_file = ResourceManager::load<GltfFile>(path);
	if (!gltf_file) return {};
	std::vector<ResourceHandle<Mesh>> meshes;

	for (u32 i = 0; i < gltf_file->mesh_count(); i++)
	{
		meshes.emplace_back(load_mesh(path, i));
		if (!meshes[i]) log::fatal("Could not load mesh at " + path + ".");
	}

	return meshes;
}
