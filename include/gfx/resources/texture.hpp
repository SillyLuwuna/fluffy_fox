#pragma once

#include <glm/glm.hpp>
#include "engine/resource_handle.hpp"
#include "gfx/device.hpp"
#include "gfx/gpu_image.hpp"
#include "gfx/resources/gltf_file.hpp"
#include "gfx/resources/image.hpp"
#include <vulkan/vulkan.hpp>
#include <fluff/types.hpp>
using namespace fluff::types;

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>
#include <stb_image.h>

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	using namespace fluffy_fox::gfx;

	// TODO should work for .png / .jpg / etc... files
	class Texture : public Resource
	{
	private:
		const Device& device_;
		ResourceHandle<GltfFile> gltf_file_;
		u32 mesh_idx_;
		u32 primitive_idx_;

		GpuImage gpu_image_;
		vk::raii::Sampler sampler_;

		const tg3_image* get_texture_image(const tg3_model& model, const tg3_primitive& primitive);
		std::string get_base_dir();
		bool decode_image(const tg3_model& model, const tg3_image& image, Image& out_image);
		u32 get_mip_levels(i32 width, i32 height) const;
		vk::raii::Sampler create_sampler(const Device& device) const;

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			u32 mesh_idx;
			u32 primitive_idx;

			std::string key(const std::string& path) const {
				// PERF might be inneficient to possibly load, unload and load again the gltf file
				ResourceHandle<GltfFile> gltf_file = ResourceManager::instance().load<GltfFile>(path);
				if (!gltf_file) return {};

				tg3_primitive primitive;
				gltf_file->get_primitive(mesh_idx, primitive_idx, primitive);
				if (primitive.material < 0) return {};

				const tg3_material& material = gltf_file->get_model().materials[primitive.material];
				i32 texture_index = material.pbr_metallic_roughness.base_color_texture.index;
				return "#texture" + std::to_string(texture_index);
			}
		};

		explicit Texture(const std::string& gltf_file_path, const Params& params);
		~Texture() override { unload(); }

		vk::DescriptorImageInfo descriptor_info() const;
		constexpr vk::DescriptorType descriptor_type() const
		{
			return vk::DescriptorType::eCombinedImageSampler;
		}
	};
}
