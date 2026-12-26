#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/world/vertex.hpp"
#include "gfx/device.hpp"
#include "gfx/resources/gltf_file.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include <fluff/types.hpp>

using namespace fluff::types;

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	using namespace fluffy_fox::gfx;

	class Mesh : public Resource
	{

	private:
		const Device& device_;
		ResourceHandle<GltfFile> gltf_file_;
		u32 mesh_idx_;
		u32 primitive_idx_;

		u32 index_count_;
		GpuBuffer vertex_buffer_;
		GpuBuffer index_buffer_;

		static bool read_vertices(
			GltfFile& gltf_file,
			const tg3_primitive& primitive,
			std::vector<glm::vec3>& vertices,
			std::vector<u32>& indices
		);

		static bool add_vertices(
			GltfFile& gltf_file,
			const tg3_primitive& primitive,
			const std::vector<f32>& positions,
			std::vector<glm::vec3>& vertices,
			std::vector<u32>& indices
		);

		static bool read_indices(
			GltfFile& gltf_file,
			const tg3_primitive& primitive,
			std::vector<u32>& indices
		);

		static bool read_uvs(
			GltfFile& gltf_file,
			const tg3_primitive& primitive,
			std::vector<glm::vec2>& out_uvs
		);

		static bool add_uvs(
			const std::vector<f32>& uv_data,
			std::vector<glm::vec2>& out_uvs
		);

		static bool read_colors(
			GltfFile& gltf_file,
			const tg3_primitive& primitive,
			std::vector<glm::vec3>& out_color
		);

		static bool add_colors(
			const std::vector<f32>& color_data,
			i32 num_components,
			std::vector<glm::vec3>& out_color
		);

		std::vector<glm::vec3> get_normals(
			const std::vector<glm::vec3>& vertices,
			const std::vector<u32>& indices
		);

		std::vector<Vertex> get_vertex_data(
			const std::vector<glm::vec3>& vertices,
			const std::vector<glm::vec3>& normals,
			const std::vector<glm::vec2>& uvs,
			const std::vector<glm::vec3>& colors
		);

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			u32 mesh_idx;
			u32 primitive_idx;

			std::string key() const { return "#mesh" + std::to_string(mesh_idx) + "#primitive" + std::to_string(primitive_idx); }
		};

		explicit Mesh(
			const std::string& gltf_file_path,
			const Params& params
		);

		~Mesh() override { unload(); }

		inline const GpuBuffer& vertex_buffer() const { return vertex_buffer_; }
		inline const GpuBuffer& index_buffer() const { return index_buffer_; }
		inline u32 index_count() const { return index_count_; }
		i32 material_id() const;
		i32 texture_id() const;
	};
}

