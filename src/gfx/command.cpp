#include "gfx/command.hpp"
#include "core/log.hpp"
using namespace fluffy_fox::gfx;

Command::Command(const Device& device, const vk::raii::CommandPool& command_pool) :
	device_(device),
	command_buffer_(create_command_buffer(device, command_pool))
{ }

vk::raii::CommandBuffer Command::create_command_buffer(
	const Device& device,
	const vk::raii::CommandPool& command_pool
)
{
	vk::CommandBufferAllocateInfo alloc_info {
		.commandPool = command_pool,
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = 1
	};

	vk::raii::CommandBuffer command_buffer = std::move(
		vk::raii::CommandBuffers(device.logical(), alloc_info).front()
	);

	return command_buffer;
}

Command::~Command()
{
}

Command::Command(Command&& other) :
	device_(other.device_),
	command_buffer_(std::move(other.command_buffer_))
{ }

void Command::end_rendering()
{
	command_buffer_.endRendering();
}

void Command::copy_buffer(
	GpuBuffer& dst_buffer,
	const GpuBuffer& src_buffer,
	vk::DeviceSize size
)
{
	command_buffer_.copyBuffer(
		*src_buffer.buffer,
		*dst_buffer.buffer,
		vk::BufferCopy(0, 0, size)
	);
}

// requires image to be in TransferDstOptimal image layout
void Command::copy_buffer_to_image(
	const GpuBuffer& buffer,
	GpuImage& image,
	std::optional<vk::Offset3D> offset,
	std::optional<vk::Extent3D> extent
)
{
	vk::BufferImageCopy region {
		.bufferOffset = 0,
		.bufferRowLength = 0,
		.bufferImageHeight = 0,
		.imageSubresource = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = 1
		},
		.imageOffset = offset.value_or({0, 0, 0}),
		.imageExtent = extent.value_or({image.width, image.height, 1})
	};

	command_buffer_.copyBufferToImage(
		buffer.buffer,
		image.image,
		vk::ImageLayout::eTransferDstOptimal,
		region
	);
}

void Command::transition_image_layout(
	vk::Image image,
	vk::ImageLayout old_layout,
	vk::ImageLayout new_layout,
	vk::AccessFlags2 src_access_mask,
	vk::AccessFlags2 dst_access_mask,
	vk::PipelineStageFlags2 src_stage_mask,
	vk::PipelineStageFlags2 dst_stage_mask,
	vk::ImageAspectFlags image_aspect_flags,
	u32 mip_levels
)
{
	vk::ImageMemoryBarrier2 barrier {
		.srcStageMask = src_stage_mask,
		.srcAccessMask = src_access_mask,
		.dstStageMask = dst_stage_mask,
		.dstAccessMask = dst_access_mask,
		.oldLayout = old_layout,
		.newLayout = new_layout,
		.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		.image = image,
		.subresourceRange = {
			.aspectMask = image_aspect_flags,
			.baseMipLevel = 0,
			.levelCount = mip_levels,
			.baseArrayLayer = 0,
			.layerCount = 1
		}
	};

	vk::DependencyInfo dependency_info {
		.dependencyFlags = {},
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &barrier
	};

	command_buffer_.pipelineBarrier2(dependency_info);
}

void Command::transition_image_layout(
	const RenderTargetNode& target,
	vk::ImageLayout new_layout,
	vk::AccessFlags2 dst_access_mask,
	vk::PipelineStageFlags2 dst_stage_mask
)
{
	transition_image_layout(
		target.image,
		target.layout,
		new_layout,
		target.access,
		dst_access_mask,
		target.stage,
		dst_stage_mask,
		target.aspect,
		1
	);
}

void Command::buffer_barrier(
	vk::Buffer buffer,
	vk::AccessFlags2 src_access_mask,
	vk::AccessFlags2 dst_access_mask,
	vk::PipelineStageFlags2 src_stage_mask,
	vk::PipelineStageFlags2 dst_stage_mask
)
{
	// TODO just a barrier, technically doesn't transition anything
	vk::BufferMemoryBarrier2 barrier {
		.srcStageMask = src_stage_mask,
		.srcAccessMask = src_access_mask,
		.dstStageMask = dst_stage_mask,
		.dstAccessMask = dst_access_mask,
		.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		.buffer = buffer,
		.size = vk::WholeSize
	};

	vk::DependencyInfo dependency_info {
		.dependencyFlags = {},
		.bufferMemoryBarrierCount= 1,
		.pBufferMemoryBarriers = &barrier
	};

	command_buffer_.pipelineBarrier2(dependency_info);
}

void Command::generate_mipmaps(GpuImage& image)
{
	// TODO cleanup
	// PERF usually done once and stored. Not generated each time.

	vk::FormatProperties format_properties = device_.physical().getFormatProperties(image.format);
	if (!(format_properties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eSampledImageFilterLinear))
	{
		log::fatal("Command: texture image format does not support linear blitting!");
	}

	vk::ImageMemoryBarrier barrier = {
		.srcAccessMask = vk::AccessFlagBits::eTransferWrite,
		.dstAccessMask = vk::AccessFlagBits::eTransferRead,
		.oldLayout = vk::ImageLayout::eTransferDstOptimal,
		.newLayout = vk::ImageLayout::eTransferSrcOptimal,
		.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		.image = image.image,
		.subresourceRange = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.levelCount = 1,
			.layerCount = 1
		}
	};

	int32_t mip_width = image.width;
	int32_t mip_height = image.height;

	for (uint32_t i = 1; i < image.mip_levels; i++)
	{
		barrier.subresourceRange.baseMipLevel = i - 1;
		barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
		barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;

		command_buffer_.pipelineBarrier(
			vk::PipelineStageFlagBits::eTransfer,
			vk::PipelineStageFlagBits::eTransfer,
			{},
			nullptr,
			nullptr,
			barrier
		);

		vk::ImageBlit blit = {
			.srcSubresource = {
				.aspectMask = vk::ImageAspectFlagBits::eColor,
				.mipLevel = i - 1,
				.layerCount = 1
			},
			.srcOffsets = std::array<vk::Offset3D, 2>({ { }, {
					mip_width,
					mip_height,
					1
				}
			}),
			.dstSubresource = {
				.aspectMask = vk::ImageAspectFlagBits::eColor,
				.mipLevel = i,
				.layerCount = 1
			},
			.dstOffsets = std::array<vk::Offset3D, 2>({
				{ },
				{
					1 < mip_width ? mip_width / 2 : 1,
					1 < mip_height ? mip_height / 2 : 1,
					1
				}
			})
		};

		command_buffer_.blitImage(
			image.image,
			vk::ImageLayout::eTransferSrcOptimal,
			image.image,
			vk::ImageLayout::eTransferDstOptimal,
			blit,
			vk::Filter::eLinear
		);

		barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
		barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

		command_buffer_.pipelineBarrier(
			vk::PipelineStageFlagBits::eTransfer,
			vk::PipelineStageFlagBits::eFragmentShader,
			{},
			nullptr,
			nullptr,
			barrier
		);

		if (1 < mip_width)
		{
			mip_width /= 2;
		}
		if (1 < mip_height)
		{
			mip_height /= 2;
		}
	}

	barrier.subresourceRange.baseMipLevel = image.mip_levels - 1;
	barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
	barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
	barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead; // PERF change to sampled read

	command_buffer_.pipelineBarrier(
		vk::PipelineStageFlagBits::eTransfer,
		vk::PipelineStageFlagBits::eFragmentShader,
		{},
		nullptr,
		nullptr,
		barrier
	);

}

void Command::begin()
{
	vk::CommandBufferBeginInfo begin_info {};
	command_buffer_.begin(begin_info);
}

void Command::end()
{
	command_buffer_.end();
}

void Command::begin_rendering(const vk::RenderingInfo& render_info)
{
	command_buffer_.beginRendering(render_info);
}

void Command::set_viewport(const vk::Viewport& viewport)
{
	command_buffer_.setViewport(0, viewport);
}

void Command::set_scissor(const vk::Rect2D& scissor)
{
	command_buffer_.setScissor(0, scissor);
}

void Command::bind_pipeline(const Pipeline& pipeline)
{
	command_buffer_.bindPipeline(
		vk::PipelineBindPoint::eGraphics,
		*pipeline.pipeline()
	);
}
