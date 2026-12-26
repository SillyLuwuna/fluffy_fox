#pragma once

#include "gfx/renderer.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class GpuAssets
	{
		// TODO make code clean, rework
	private:
		Renderer& renderer_;

	public:
		explicit GpuAssets(Renderer& renderer);

		ResourceHandle<Mesh> load_mesh(
			const std::string& path,
			u32 mesh_idx = 0,
			u32 primitive_idx = 0
		);

		std::vector<ResourceHandle<Mesh>> load_meshes(
			const std::string& path,
			u32 mesh_idx = 0
		);

		std::vector<ResourceHandle<Mesh>> load_all_meshes(
			const std::string& path
		);

		Model load_model(
			const std::string& path
		);

		std::shared_ptr<ui::Text> load_text(
			const std::string& path,
			const std::string& str
		);

		ui::Rect load_rect(
			const std::string& texture_path,
			float width,
			float height
		);
	};
}
