#include "gfx/text.hpp"
#include "gfx/gpu/gpu.hpp"

using namespace fluffy_fox::gfx;

Text::Text(
	Renderer& renderer,
	const std::string& font_path,
	std::string text
) :
	renderer_(renderer),
	font_(ResourceManager::load<Font>(font_path, {
		.device = renderer.device(),
		.pixel_size = 32
	})),
	vertex_data_(font_->gen_mesh(text)),
	vertex_buffers_(create_vertex_buffers()),
	dirty_(renderer.frames_in_flight(), false)
{ }

std::vector<GpuBuffer> Text::create_vertex_buffers() const
{
	std::vector<GpuBuffer> vertex_buffers;

	for (u8 i = 0; i < renderer_.frames_in_flight(); i++)
	{
		vertex_buffers.emplace_back(Gpu::upload<UIVertex>(
			renderer_.device(),
			vertex_data_,
			vk::BufferUsageFlagBits::eVertexBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vk::PipelineStageFlagBits2::eVertexShader
		));
	}

	return vertex_buffers;
}

void Text::set_text(std::string text)
{
	// PERF if text hasn't changed, don't do anything
	for (u8 i = 0; i < renderer_.frames_in_flight(); i++)
	{
		dirty_[i] = true;
	}

	vertex_data_ = font_->gen_mesh(text);
}

const GpuBuffer& Text::vertex_buffer(u8 frame) const
{
	if (dirty_[frame])
	{
		// PERF instead of replacing it, just rewrite the contents
		// and expand when necessary
		vertex_buffers_[frame] = Gpu::upload<UIVertex>(
			renderer_.device(),
			vertex_data_,
			vk::BufferUsageFlagBits::eVertexBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vk::PipelineStageFlagBits2::eVertexShader
		);
		dirty_[frame] = false;
	}

	return vertex_buffers_[frame];
}
