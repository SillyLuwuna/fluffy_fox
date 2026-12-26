#pragma once

#include "gfx/command.hpp"
#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/image.hpp"
#include "hb.h"
#include "gfx/ui/vertex.hpp"

#include <deque>
#include <freetype/freetype.h>

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>
#include <stb_image.h>

#include "engine/resource.hpp"

namespace fluffy_fox::gfx::ui
{
	struct GlyphLocation
	{
		u32 page;
		u32 x;
		u32 y;
		u32 width;
		u32 height;
	};

	class FontAtlas
	{
	private:
		const Device& device_;
		std::array<u32, 2> page_size_;

		std::vector<GpuImage> atlas_;
		vk::raii::Sampler sampler_;

		std::deque<GpuBuffer> buffer_keep_alive_;
		std::unordered_map<u32, GlyphLocation> glyph_locations_;
		u32 curr_page_;
		u32 write_x_;
		u32 write_y_;
		u32 curr_height_;

		vk::raii::Sampler create_sampler(const Device& device) const;
		GpuImage create_atlas_page() const;
		bool glyph_fits_row(const Image& glyph) const;
		bool glyph_fits_page(const Image& glyph) const;
		void move_next_row();
		void move_next_page();
		void move_next_glyph(const Image& glyph);
		void write_to_command(
			Command& command,
			const Image& glyph,
			const GlyphLocation& location
		);
		void write_glyph(const Image& glyph, const GlyphLocation& location);
		void write_glyphs_bulk(
			const std::vector<Image>& glyphs,
			const std::vector<GlyphLocation*>& locations
		);
		GlyphLocation& register_glyph(const Image& glyph, u32 id);

	public:
		static constexpr u32 max_pages = 8;

		FontAtlas(
			const Device& device,
			std::array<u32, 2> page_size = {1024, 1024} // width, height
		);

		void add_glyph(const Image& glyph, u32 id);
		void add_glyphs_bulk(
			const std::vector<Image>& glyphs,
			const std::vector<u32>& ids
		);
		bool has_glyph(u32 id) const;
		std::optional<const GlyphLocation*> location(u32 id) const;

		std::vector<vk::DescriptorImageInfo> descriptor_infos() const;
		constexpr vk::DescriptorType descriptor_type() const
		{
			return vk::DescriptorType::eCombinedImageSampler;
		}

		const std::array<u32, 2>& page_size() const { return page_size_; }
	};
}
