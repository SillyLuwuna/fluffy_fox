#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/image.hpp"
#include "gfx/resources/font_atlas.hpp"
#include "hb.h"
#include "gfx/ui_vertex.hpp"

#include <freetype/freetype.h>

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>
#include <stb_image.h>

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	class Font : public Resource
	{
	private:
		const Device& device_;
		u8 pixel_size_;

		FT_Library ft_lib_;
		FT_Face ft_face_;
		hb_font_t* font_;

		FontAtlas atlas_;
		// GpuBuffer vertex_buffer_;

		static bool ft_check(FT_Error err);

		// update_atlas();
		hb_buffer_t* shape(const std::string& text) const;

		std::optional<Image> gen_bitmap(FT_GlyphSlot glyph);

		void fill_bitmap_mono(FT_Bitmap glyph_bm, Image& out);
		void fill_bitmap_gray(FT_Bitmap glyph_bm, Image& out);

		void fill_pixels(
			Image& bitmap,
			FT_Bitmap glyph_bm,
			FT_Pixel_Mode pixel_mode
		);

		static std::array<glm::vec2, 6> quad(float x, float y, float w, float h);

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

		std::vector<UIVertex> gen_mesh(const std::string& text);
		inline const FontAtlas& atlas() const { return atlas_; }
	};
}
