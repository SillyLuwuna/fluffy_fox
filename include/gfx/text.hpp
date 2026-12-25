#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/buffers/uniform_buffer.hpp"
#include "gfx/descriptor_allocator.hpp"
#include "gfx/resources/font.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>

namespace fluffy_fox::gfx
{
	struct TextFrame
	{
		vk::DescriptorSet descriptor;
		mutable GpuBuffer vertex_buffer;
		mutable UniformBuffer<glm::vec4> color;
		mutable bool vertex_dirty;
		mutable bool color_dirty;
	};

	class Text
	{
	private:
		const Device& device_;
		DescriptorAllocator& allocator_;
		u8 frames_in_flight_;
		ResourceHandle<Font> font_;

		std::vector<UIVertex> vertex_data_;
		glm::vec4 color_;
		std::vector<TextFrame> frames_;

		std::vector<TextFrame> init_frames() const;
		std::vector<GpuBuffer> create_vertex_buffers() const;

	public:
		Text(
			const Device& device,
			DescriptorAllocator& allocator,
			u8 frames_in_flight,
			const std::string& font_path,
			std::string text,
			glm::vec4 color = {1, 1, 1, 1}
		);

		void set_text(std::string text);
		void set_color(glm::vec4 color);

		vk::DescriptorSet descriptor_set(u8 frame) const;
		const GpuBuffer& vertex_buffer(u8 frame) const;
		u64 vertex_count() const;
	};
}
