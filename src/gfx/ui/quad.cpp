#include "gfx/ui/quad.hpp"
#include "gfx/gpu/gpu.hpp"

namespace fluffy_fox::gfx::ui
{
Quad::Quad(
	const Device& device,
	u8 frames_in_flight,
	glm::vec2 top_left,
	glm::vec2 bottom_right
) :
	device_(device),
	frames_in_flight_(frames_in_flight),
	mesh_(create_mesh(top_left, bottom_right)),
	frames_(init_frames())
{

}

std::vector<ui::Vertex> Quad::create_mesh(glm::vec2 top_left, glm::vec2 bottom_right) const
{
	float x = top_left[0];
	float y = top_left[1];
	float w = bottom_right[0] - top_left[0];
	float h = bottom_right[1] - top_left[1];
	float x_w = x + w;
	float y_h = y - h;
	return {
		{ .pos = {x, y}, .uv = {0, 0}, .page = -1 },
		{ .pos = {x, y_h}, .uv = {0, 1}, .page = -1 },
		{ .pos = {x_w, y}, .uv = {1, 0}, .page = -1 },
		{ .pos = {x_w, y}, .uv = {1, 0}, .page = -1 },
		{ .pos = {x, y_h}, .uv = {0, 1}, .page = -1 },
		{ .pos = {x_w, y_h}, .uv = {1, 1}, .page = -1 }
	};
}

std::vector<QuadFrame> Quad::init_frames() const
{
	std::vector<QuadFrame> frames;
	frames.reserve(frames_in_flight_);

	for (u8 i = 0; i < frames_in_flight_; i++)
	{
		frames.push_back({
			.vertex_buffer = Gpu::upload<ui::Vertex>(
				device_,
				mesh_,
				vk::BufferUsageFlagBits::eVertexBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
				vk::PipelineStageFlagBits2::eVertexShader
			),
			.vertex_dirty = false,
		});
	}

	return frames;
}

const GpuBuffer& Quad::vertex_buffer(u8 frame_num) const
{
	const QuadFrame& frame = frames_[frame_num];
	if (frame.vertex_dirty)
	{
		// PERF instead of replacing it, just rewrite the contents
		// and expand when necessary
		frame.vertex_buffer = Gpu::upload<ui::Vertex>(
			device_,
			mesh_,
			vk::BufferUsageFlagBits::eVertexBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vk::PipelineStageFlagBits2::eVertexShader
		);
		frame.vertex_dirty = false;
	}

	return frame.vertex_buffer;
}

}
