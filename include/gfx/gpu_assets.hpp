#pragma once

#include "gfx/renderer.hpp"
#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class GpuAssets
	{
	private:
		const Device& device_;

	public:
		explicit GpuAssets(const Renderer& renderer);

		ResourceHandle<Mesh> load_mesh(const std::string& path, u32 mesh_idx = 0);
		std::vector<ResourceHandle<Mesh>> load_all_meshes(const std::string& path);
	};
}
