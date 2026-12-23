#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "hb.h"

#include <freetype/freetype.h>

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>
#include <stb_image.h>

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	using namespace fluffy_fox::gfx;

	class Font : public Resource
	{
	private:
		const Device& device_;
		u8 pixel_size_;

		GpuBuffer vertex_buffer_;
		GpuImage atlas_;
		vk::raii::Sampler atlas_sampler_;

		FT_Library ft_lib_;
		FT_Face ft_face_;
		hb_font_t* font_;

		static bool ft_check(FT_Error err);

		// update_atlas();
		// shape();
		// gen_vertexes();
		// gen_mesh(str);

		// Text object which takes a Font in constructor (or string path), holds the actual GpuBuffer with the vertex_buffer
		// the Text object should be mutable, and have a ResourceHandle<Font> member variable

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			u8 pixel_size;

			std::string key() const { return {}; }
		};

		explicit Font(const std::string& path, const Params& params);
		~Font() override { unload(); }
	};
}
