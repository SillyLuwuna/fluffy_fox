#pragma once

#include <glm/glm.hpp>
#include "engine/resource_handle.hpp"
#include "gfx/device.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/resources/gltf_file.hpp"
#include "gfx/image.hpp"
#include <vulkan/vulkan.hpp>
#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>

#include <stb_image.h>

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	using namespace fluffy_fox::gfx;

	// TODO should work for .png / .jpg / etc... files
	// TODO merge image and gltf loading?
	class Texture : public Resource
	{
	private:
		const Device& device_;
		ResourceHandle<GltfFile> gltf_file_;
		i32 texture_idx_;

		GpuImage gpu_image_;
		vk::raii::Sampler sampler_;

		Image image_;
		bool should_load_;
		bool load_gltf_;

		const tg3_image* get_texture_image(const tg3_model& model, u32 texture_idx);
		std::string get_base_dir();
		bool decode_image(const tg3_model& model, const tg3_image& image, Image& out_image);
		u32 get_mip_levels(i32 width, i32 height) const;
		vk::raii::Sampler create_sampler(const Device& device, bool repeat) const;

		bool load_gltf();
		bool load_image();

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct GltfParams
		{
			const Device& device;
			i32 texture_idx;

			std::string key() const {
				return "#texture" + std::to_string(texture_idx);
			}
		};

		struct ImageParams
		{
			const Device& device;

			std::string key() const { return {}; }
		};

		struct Params
		{
			const Device& device;
			const Image& image;

			std::string key() const { return {}; }
		};

		explicit Texture(const std::string& id, const Params& params);
		explicit Texture(const std::string& gltf_file_path, const GltfParams& params);
		explicit Texture(const std::string& gltf_file_path, const ImageParams& params);
		~Texture() override { unload(); }

		vk::DescriptorImageInfo descriptor_info() const;
		constexpr vk::DescriptorType descriptor_type() const
		{
			return vk::DescriptorType::eCombinedImageSampler;
		}

		constexpr const Image& image() const { return image_; }
	};
}
