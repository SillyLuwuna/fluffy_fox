#pragma once

#include "rendering/device.hpp"
#include "rendering/gpu_buffer.hpp"
#include "rendering/gpu_image.hpp"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::rendering
{
	class Command
	{
	protected:
		vk::raii::CommandBuffer command_buffer_;

	private:
		vk::raii::CommandBuffer create_command_buffer(
			vk::raii::CommandPool& command_pool
		);

	public:
		Command(vk::raii::CommandPool& command_pool);
		virtual ~Command();
		Command(Command&& other);

		inline vk::raii::CommandBuffer& command_buffer() { return command_buffer_; }

		void copy_buffer(
			GpuBuffer& dst_buffer,
			const GpuBuffer& src_buffer,
			vk::DeviceSize size
		);

		void copy_buffer_to_image(const GpuBuffer& buffer, GpuImage& image);

		void transition_image_layout(
			vk::Image image,
			vk::ImageLayout old_layout,
			vk::ImageLayout new_layout,
			vk::AccessFlags2 src_access_mask,
			vk::AccessFlags2 dst_access_mask,
			vk::PipelineStageFlags2 src_stage_mask,
			vk::PipelineStageFlags2 dst_stage_mask,
			vk::ImageAspectFlags image_aspect_flags,
			u32 mip_levels
		);

		void generate_mipmaps(GpuImage& image);

		void begin();
		void end();
	};
}
