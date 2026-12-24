#include "gfx/resources/font.hpp"
#include "core/log.hpp"
#include "hb-ft.h"

using namespace fluffy_fox::gfx;

Font::Font(const std::string& path, const Params& params) :
	Resource(path, params),
	device_(params.device),
	pixel_size_(params.pixel_size),
	atlas_(device_)
{ }

bool Font::ft_check(FT_Error err)
{
	if (err) log::error("Font: " + std::string(FT_Error_String(err)));
	return !err;
}

bool Font::do_load()
{
	if (!ft_check(FT_Init_FreeType(&ft_lib_))) return false;

	if (!ft_check(FT_New_Face(ft_lib_, path().c_str(), 0, &ft_face_)))
	{
		FT_Done_FreeType(ft_lib_);
		return false;
	}
	if (!ft_check(FT_Set_Pixel_Sizes(ft_face_, 0, pixel_size_)))
	{
		FT_Done_Face(ft_face_);
		FT_Done_FreeType(ft_lib_);
		return false;
	}

	font_ = hb_ft_font_create_referenced(ft_face_);

	return true;
}

void Font::do_unload()
{
	font_ = nullptr;
	FT_Done_Face(ft_face_);
	FT_Done_FreeType(ft_lib_);
}

hb_buffer_t* Font::shape(const std::string& text) const
{
	// hb recommends not to error check for text rendering
	hb_buffer_t* buffer = hb_buffer_create();
	hb_buffer_add_utf8(buffer, text.c_str(), text.size(), 0, text.size());
	hb_buffer_guess_segment_properties(buffer);
	hb_shape(font_, buffer, nullptr, 0);
	return buffer;
}

u32 Font::num_channels(FT_Pixel_Mode pixel_mode)
{
	switch (pixel_mode)
	{
		case FT_PIXEL_MODE_MONO:
		case FT_PIXEL_MODE_GRAY:
			return 1;
		case FT_PIXEL_MODE_BGRA:
			return 3;
		case FT_PIXEL_MODE_LCD:
		case FT_PIXEL_MODE_LCD_V:
		case FT_PIXEL_MODE_GRAY2:
		case FT_PIXEL_MODE_GRAY4:
			log::warn("Font: unsupported pixel mode");
			return 0;
		case FT_PIXEL_MODE_NONE:
			return 0;
		default:
			log::warn("Font: unknown pixel mode");
			return 0;
	}
}

void Font::fill_bitmap_mono(FT_Bitmap glyph_bm, Image& out)
{
	for (u32 i = 0; i < glyph_bm.rows; i++)
	{
		const u8* src = glyph_bm.buffer + i * glyph_bm.pitch;
		u8* dst = out.pixels.get() + i * glyph_bm.width;

		for (u32 j = 0; j < glyph_bm.width; j++)
		{

			u32 bucket = j >> 3;
			u8 bit_num = j & 7;
			u32 bit = (src[bucket] >> (7 - bit_num)) & 1;
			dst[j] = bit * 255;
		}
	}
}

void Font::fill_bitmap_gray(FT_Bitmap glyph_bm, Image& out)
{
	for (u32 i = 0; i < glyph_bm.rows; i++)
	{
		const u8* src = glyph_bm.buffer + i * glyph_bm.pitch;
		u8* dst = out.pixels.get() + i * glyph_bm.width;
		std::memcpy(dst, src, glyph_bm.width);
	}
}

std::optional<Image> Font::gen_bitmap(FT_GlyphSlot glyph)
{
	FT_Bitmap glyph_bm = glyph->bitmap;
	if (glyph_bm.width == 0 || glyph_bm.rows == 0) return std::nullopt;

	Image bitmap = Image::create(glyph_bm.width, glyph_bm.rows, 1);

	FT_Pixel_Mode pixel_mode = static_cast<FT_Pixel_Mode>(glyph_bm.pixel_mode);
	switch (pixel_mode)
	{
		case FT_PIXEL_MODE_MONO:
			fill_bitmap_mono(glyph_bm, bitmap);
		case FT_PIXEL_MODE_GRAY:
			fill_bitmap_gray(glyph_bm, bitmap);
		case FT_PIXEL_MODE_BGRA: // make gray and add color later in tint
		case FT_PIXEL_MODE_LCD:
		case FT_PIXEL_MODE_LCD_V:
		case FT_PIXEL_MODE_GRAY2:
		case FT_PIXEL_MODE_GRAY4:
			log::warn("Font: unsupported pixel mode");
			return std::nullopt;
		case FT_PIXEL_MODE_NONE:
			return std::nullopt;
		default:
			log::warn("Font: unknown pixel mode");
			return std::nullopt;
	}

	return bitmap;
}

// TODO cleanup
std::vector<UIVertex> Font::gen_mesh(const std::string& text)
{
	hb_buffer_t* buffer = shape(text);

	u32 glyph_count;
	hb_glyph_info_t* glyph_info = hb_buffer_get_glyph_infos(buffer, &glyph_count);
	hb_glyph_position_t* glyph_pos = hb_buffer_get_glyph_positions(buffer, &glyph_count);

	std::vector<Image> new_glyphs;
	std::vector<u32> new_glyphs_ids;

	// PERF tons of duplicated logic/data
	std::vector<std::array<glm::vec2, 6>> quads;
	std::vector<u32> ids;
	quads.reserve(glyph_count);
	ids.reserve(glyph_count);

	float pen_x = 0;
	float pen_y = 0;
	for (u32 i = 0; i < glyph_count; i++)
	{
		u32 id = glyph_info[i].codepoint;

		if (!ft_check(
			FT_Load_Glyph(ft_face_, id, FT_LOAD_RENDER)
		)) continue;
		FT_GlyphSlot glyph = ft_face_->glyph;

		float x = pen_x + (glyph_pos[i].x_offset / 64.0f) + glyph->bitmap_left;
		float y = pen_y + (glyph_pos[i].y_offset / 64.0f) + glyph->bitmap_top;
		pen_x += glyph_pos[i].x_advance / 64.0f;
		pen_y += glyph_pos[i].y_advance / 64.0f;

		if (!atlas_.has_glyph(id))
		{
			std::optional<Image> bitmap = gen_bitmap(glyph);
			if (!bitmap) continue;

			new_glyphs.emplace_back(std::move(*bitmap));
			new_glyphs_ids.emplace_back(id);
		}

		ids.emplace_back(id);
		quads.emplace_back(quad(x, y, glyph->bitmap.width, glyph->bitmap.rows));
	}

	atlas_.add_glyphs_bulk(new_glyphs, new_glyphs_ids);

	std::vector<UIVertex> vertexes;
	vertexes.reserve(glyph_count * 6);
	for (u32 i = 0; i < ids.size(); i++)
	{
		const GlyphLocation& uv_info = **atlas_.location(ids[i]);
		const std::array<glm::vec2, 6>& quad = quads[i];

		float x = uv_info.x;
		float y = uv_info.y;
		float x_w = uv_info.x + uv_info.width;
		float y_h = uv_info.y - uv_info.height;
		vertexes.push_back({ .pos = quad[0], .uv = { x, y } });
		vertexes.push_back({ .pos = quad[1], .uv = { x, y_h } });
		vertexes.push_back({ .pos = quad[2], .uv = { x_w , y } });
		vertexes.push_back({ .pos = quad[3], .uv = { x_w, y } });
		vertexes.push_back({ .pos = quad[4], .uv = { x, y_h } });
		vertexes.push_back({ .pos = quad[5], .uv = { x_w, y_h } });
	}

	hb_buffer_destroy(buffer); // NOTE careful with early returns

	return vertexes;
}

std::array<glm::vec2, 6> quad(float x, float y, float w, float h)
{
	float x_w = x + w;
	float y_h = y - h;
	return {{
		{x, y},
		{x, y_h},
		{x_w, y},
		{x_w, y},
		{x, y_h},
		{x_w, y_h},
	}};
}
