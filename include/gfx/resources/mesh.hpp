#pragma once

#include "gfx/resources/geometry.hpp"
#include "gfx/resources/texture.hpp"
#include "gfx/uniform_buffer.hpp"
#include "gfx/vertex.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>

#include <fluff/types.hpp>

using namespace fluff::types;

#include "engine/resource.hpp"

namespace fluffy_fox
{
	// FIXME
	// target topology (each primitive should be a draw call):
	// Mesh
	// |-- VertexBuffer (shared)
	// |-- IndexBuffer (shared)
	// |-- Primitives[]
	//     |-- indexOffset
	//     |-- indexCount
	//     |-- Material* -> Material
	//                      |-- Shader/Pipeline (?)
	//                      |-- Textures
	//                      |-- Parameters (albedo, normal, ...)

	class Mesh : public Resource
	{
	private:
		const Device& device_;
		std::string gltf_file_path_;
		ResourceHandle<GltfFile> gltf_file_;
		u32 mesh_idx_;
		std::vector<Geometry> geometry_;
		std::vector<ResourceHandle<Texture>> textures_;
		std::vector<GpuBuffer> vertex_buffers_;

		std::vector<vk::DescriptorSet> material_sets_; // handles to gpu memory with references the primitive's texture
		UniformBuffer<glm::vec3> material_tint_;
	
		std::vector<Vertex> get_vertex_data(const Geometry& geometry, const Texture& texture);

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			u32 mesh_idx;

			std::string key() const { return "#mesh" + std::to_string(mesh_idx); }
		};

		explicit Mesh(
			const std::string& gltf_file_path,
			const Params& params
		);

		~Mesh() override;

		inline const std::vector<vk::DescriptorSet>& material_sets() const { return material_sets_; }
		inline void set_material_sets(std::vector<vk::DescriptorSet>&& sets) { material_sets_ = std::move(sets); }
		inline const UniformBuffer<glm::vec3>& material_tint() const { return material_tint_; }
		inline void set_material_tint(glm::vec3 tint) { material_tint_.set(tint); }

		inline const std::vector<Geometry>& geometry() const { return geometry_; }
		inline const std::vector<ResourceHandle<Texture>>& textures() const { return textures_; }
		inline const std::vector<GpuBuffer>& vertex_buffers() const { return vertex_buffers_; }
	};
}

