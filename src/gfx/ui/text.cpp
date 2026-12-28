#include "gfx/ui/text.hpp"
#include "gfx/descriptor_writer.hpp"
#include "gfx/gpu/gpu.hpp"

namespace fluffy_fox::gfx::ui
{

Text::Text(
	const Device& device,
	DescriptorAllocator& allocator,
	u32 frames_in_flight,
	const std::string& font_path,
	std::string text,
	glm::vec4 color
) :
	device_(device),
	allocator_(allocator),
	frames_in_flight_(frames_in_flight),
	font_(ResourceManager::load<Font>(font_path, {
		.device = device_,
		.pixel_size = 128
	})),
	vertex_data_(font_->gen_mesh(text)),
	color_(color),
	frames_(init_frames())
{ }

std::vector<TextFrame> Text::init_frames() const
{
	std::vector<TextFrame> frames;
	frames.reserve(frames_in_flight_);

	for (u32 i = 0; i < frames_in_flight_; i++)
	{
		frames.push_back({
			.descriptor = allocator_.allocate(),
			.vertex_buffer = Gpu::upload<ui::Vertex>(
				device_,
				vertex_data_,
				vk::BufferUsageFlagBits::eVertexBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
				vk::PipelineStageFlagBits2::eVertexShader
			),
			.color = UniformBuffer<glm::vec4>(device_),
			.vertex_dirty = false,
			.color_dirty = false
		});

		DescriptorWriter()
			.write(0, font_->atlas())
			.write(1, frames[i].color)
			.update(device_, frames[i].descriptor);

		frames[i].color.set(color_);
	}

	return frames;
}

void Text::set_text(std::string text)
{
	// PERF if text hasn't changed, don't do anything
	for (u32 i = 0; i < frames_in_flight_; i++)
	{
		frames_[i].vertex_dirty = true;
	}

	vertex_data_ = font_->gen_mesh(text);
}

void Text::set_color(glm::vec4 color)
{
	for (u32 i = 0; i < frames_in_flight_; i++)
	{
		frames_[i].color_dirty = true;
	}

	color_ = color;
}

const GpuBuffer& Text::vertex_buffer(u32 frame_num) const
{
	const TextFrame& frame = frames_[frame_num];
	if (frame.vertex_dirty)
	{
		// PERF instead of replacing it, just rewrite the contents
		// and expand when necessary
		frame.vertex_buffer = Gpu::upload<ui::Vertex>(
			device_,
			vertex_data_,
			vk::BufferUsageFlagBits::eVertexBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vk::PipelineStageFlagBits2::eVertexShader
		);
		frame.vertex_dirty = false;
	}

	return frame.vertex_buffer;
}

vk::DescriptorSet Text::descriptor_set(u32 frame_num) const
{
	const TextFrame& frame = frames_[frame_num];
	if (frame.color_dirty)
	{
		frame.color.set(color_);
		frame.color_dirty = false;
	}

	return frame.descriptor;
}

u64 Text::vertex_count() const
{
	return vertex_data_.size();
}

}
