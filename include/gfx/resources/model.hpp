#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/resources/material.hpp"
#include "gfx/resources/mesh.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>

#include <fluff/types.hpp>

using namespace fluff::types;

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	class Renderer;

	class Model
	{

	private:
		Renderer& renderer_;
		std::vector<u32> mesh_material_indices_;

		// there should be as many meshes as there are materials
		std::vector<ResourceHandle<Mesh>> meshes_;
		std::vector<std::shared_ptr<Material>> materials_;

		std::vector<
			std::pair<
				const ResourceHandle<Mesh>&,
				const std::shared_ptr<Material>&
			>
		> draw_data_;

		ResourceHandle<Mesh> load_mesh(const std::string& path, u32 mesh_idx, u32 primitive_idx);
		ResourceHandle<Texture> load_texture(const std::string& path, u32 mesh_idx, u32 primitive_idx);

		std::vector<ResourceHandle<Mesh>> load_meshes(const std::string& path);
		std::vector<std::shared_ptr<Material>> load_materials(const std::string& path);

		std::vector<
			std::pair<
				const ResourceHandle<Mesh>&,
				const std::shared_ptr<Material>&
			>
		> build_draw_data();

	public:
		explicit Model(
			Renderer& renderer,
			const std::string& path
		);

		Model(const Model& other) = delete; // TODO could do in the future, but easy footgun if you forget the copy is a bit expensive

		inline const std::vector<ResourceHandle<Mesh>>& meshes() const { return meshes_; }
		inline const std::vector<std::shared_ptr<Material>>& materials() const { return materials_; }

		inline const std::vector<
			std::pair<
				const ResourceHandle<Mesh>&,
				const std::shared_ptr<Material>&
			>
		>& draw_data() const { return draw_data_; }

		void set_tint(glm::vec3 tint);
	};
}

