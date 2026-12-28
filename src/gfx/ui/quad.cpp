#include "gfx/ui/quad.hpp"
#include "gfx/gpu/gpu.hpp"

namespace fluffy_fox::gfx::ui
{
Quad::Quad(
	const Device& device,
	u32 frames_in_flight,
	float width,
	float height
) :
	device_(device),
	frames_in_flight_(frames_in_flight),
	mesh_(create_mesh(width, height)),
	frames_(init_frames())
{

}

std::vector<ui::Vertex> Quad::create_mesh(float width, float height) const
{
	float x = 0;
	float y = height;
	float w = width;
	float h = height;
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

	for (u32 i = 0; i < frames_in_flight_; i++)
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

const GpuBuffer& Quad::vertex_buffer(u32 frame_num) const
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
