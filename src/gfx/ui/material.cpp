#include "gfx/ui/material.hpp"
#include "gfx/descriptor_writer.hpp"

namespace fluffy_fox::gfx::ui
{

Material::Material(
	const Device& device,
	DescriptorAllocator& allocator,
	u32 frames_in_flight,
	ResourceHandle<Texture> texture,
	glm::vec4 color
) :
	device_(device),
	allocator_(allocator),
	frames_in_flight_(frames_in_flight),
	texture_(std::move(texture)),
	color_(color),
	frames_(init_frames())
{ }

std::vector<MaterialFrame> Material::init_frames() const
{
	std::vector<MaterialFrame> frames;
	frames.reserve(frames_in_flight_);

	for (u32 i = 0; i < frames_in_flight_; i++)
	{
		frames.push_back({
			.descriptor = allocator_.allocate(),
			.color = UniformBuffer<glm::vec4>(device_),
			.color_dirty = false
		});

		DescriptorWriter()
			.write(1, frames[i].color)
			.write(2, *texture_)
			.update(device_, frames[i].descriptor);

		frames[i].color.set(color_);
	}

	return frames;
}

void Material::set_color(glm::vec4 color)
{
	for (u32 i = 0; i < frames_in_flight_; i++)
	{
		frames_[i].color_dirty = true;
	}

	color_ = color;
}

vk::DescriptorSet Material::descriptor_set(u32 frame_num) const
{
	const MaterialFrame& frame = frames_[frame_num];
	if (frame.color_dirty)
	{
		frame.color.set(color_);
		frame.color_dirty = false;
	}

	return frame.descriptor;
}

}
