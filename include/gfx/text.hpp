#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/renderer.hpp"
#include "gfx/resources/font.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>

namespace fluffy_fox::gfx
{
	class Text
	{
	private:
		Renderer& renderer_;
		ResourceHandle<Font> font_;

		std::vector<UIVertex> vertex_data_;

		mutable std::vector<GpuBuffer> vertex_buffers_;
		mutable std::vector<bool> dirty_;

		std::vector<GpuBuffer> create_vertex_buffers() const;

	public:
		Text(
			Renderer& renderer,
			const std::string& font_path,
			std::string text
		);

		void set_text(std::string text);

		const GpuBuffer& vertex_buffer(u8 frame) const;
	};
}
