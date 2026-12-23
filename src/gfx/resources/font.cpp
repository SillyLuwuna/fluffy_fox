#include "gfx/resources/font.hpp"
#include "core/log.hpp"
#include "hb-ft.h"

using namespace fluffy_fox::gfx;

Font::Font(const std::string& path, const Params& params) :
	Resource(path, params),
	device_(params.device),
	pixel_size_(params.pixel_size)
{

}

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

	hb_buffer_t* buffer = hb_buffer_create();
	hb_buffer_destroy(buffer);

	return true;
}

void Font::do_unload()
{
	font_ = nullptr;
	FT_Done_Face(ft_face_);
	FT_Done_FreeType(ft_lib_);
}
