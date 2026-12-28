#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/buffers/uniform_buffer.hpp"
#include "gfx/descriptor_allocator.hpp"
#include "gfx/resources/texture.hpp"
#include "gfx/ui/font.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

#include <vulkan/vulkan_raii.hpp>

namespace fluffy_fox::gfx::ui
{
	struct MaterialFrame
	{
		vk::DescriptorSet descriptor;
		mutable UniformBuffer<glm::vec4> color;
		mutable bool color_dirty;
	};

	// TODO use Quad class?
	class Material
	{
	private:
		const Device& device_;
		DescriptorAllocator& allocator_;
		u32 frames_in_flight_;
		ResourceHandle<Texture> texture_;

		glm::vec4 color_;
		std::vector<MaterialFrame> frames_;

		std::vector<MaterialFrame> init_frames() const;

	public:
		Material(
			const Device& device,
			DescriptorAllocator& allocator,
			u32 frames_in_flight,
			ResourceHandle<Texture> texture,
			glm::vec4 color = {1, 1, 1, 1}
		);

		void set_color(glm::vec4 color);

		vk::DescriptorSet descriptor_set(u32 frame) const;
	};
}
