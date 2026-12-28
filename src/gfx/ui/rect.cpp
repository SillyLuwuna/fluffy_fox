#include "gfx/ui/rect.hpp"

namespace fluffy_fox::gfx::ui
{

Rect::Rect(
	const Device& device,
	DescriptorAllocator& allocator,
	u32 frames_in_flight,
	const std::string& texture_path,
	float width,
	float height
) :
	material_(std::make_shared<ui::Material>(
		device,
		allocator,
		frames_in_flight,
		ResourceManager::load<Texture>(texture_path,
			gfx::Texture::ImageParams { device }
		)
	)),
	quad_(std::make_shared<Quad>(
		device,
		frames_in_flight,
		width,
		height
	)),
	width_(width),
	height_(height)
{ }

}
