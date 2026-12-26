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

ui::Rect GpuAssets::load_rect(
	const std::string& texture_path,
	float width,
	float height
)
{
	return ui::Rect(
		renderer_.device(),
		**renderer_.ui_allocator(),
		renderer_.frames_in_flight(),
		texture_path,
		width,
		height
	);
}
