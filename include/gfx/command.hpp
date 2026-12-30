#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/pipeline.hpp"
#include "gfx/render_graph/render_target.hpp"

#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class Command
	{
	protected:
		const Device& device_;
		vk::raii::CommandBuffer command_buffer_;

	private:

		vk::raii::CommandBuffer create_command_buffer(
			const Device& device,
			const vk::raii::CommandPool& command_pool
		);

	public:
		Command(
			const Device& device,
			const vk::raii::CommandPool& command_pool
		);
		virtual ~Command();
		Command(Command&& other);

		inline vk::raii::CommandBuffer& command_buffer() { return command_buffer_; }

		void end_rendering();

		void copy_buffer(
			GpuBuffer& dst_buffer,
			const GpuBuffer& src_buffer,
			vk::DeviceSize size
		);

		void copy_buffer_to_image(
			const GpuBuffer& buffer,
			GpuImage& image,
			std::optional<vk::Offset3D> offset = std::nullopt,
			std::optional<vk::Extent3D> extent = std::nullopt
		);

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

		void transition_image_layout(
			const RenderTargetNode& target,
			vk::ImageLayout new_layout,
			vk::AccessFlags2 dst_access_mask,
			vk::PipelineStageFlags2 dst_stage_mask
		);

		void buffer_barrier(
			vk::Buffer buffer,
			vk::AccessFlags2 src_access_mask,
			vk::AccessFlags2 dst_access_mask,
			vk::PipelineStageFlags2 src_stage_mask,
			vk::PipelineStageFlags2 dst_stage_mask
		);

		void generate_mipmaps(GpuImage& image);

		void begin_rendering(const vk::RenderingInfo& render_info);
		void set_viewport(const vk::Viewport& viewport);
		void set_scissor(const vk::Rect2D& scissor);
		void bind_pipeline(const Pipeline& pipeline);

		void begin();
		void end();
	};
}
