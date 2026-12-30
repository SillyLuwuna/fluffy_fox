#pragma once

#include "gfx/gpu/gpu_image.hpp"
#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct RenderTarget // handle
	{
		u32 id;

		bool operator==(const RenderTarget&) const = default;
	};

	// TODO think about implementing a size rule instead of absolute size
	// TODO need to recompile if swapchain is reconstructed
	struct RenderTargetNode
	{
		std::string name;

		vk::Image image;
		vk::ImageView view;
		vk::Extent2D extent;
		vk::Format format;

		vk::ImageUsageFlags usage;
		vk::ImageAspectFlags aspect;

		vk::ImageLayout layout;
		vk::PipelineStageFlags2 stage;
		vk::AccessFlags2 access;

		std::optional<GpuImage> msaa_image;

		std::optional<GpuImage> discard_depth_buffer_cache; // TODO better solution for saving depth image when none is provided?

		static RenderTargetNode empty()
		{
			return {
				.name = "",
				.image = nullptr,
				.view = nullptr,
				.extent = {},
				.format = vk::Format::eUndefined,
				.usage = static_cast<vk::ImageUsageFlags>(0),
				.aspect = vk::ImageAspectFlagBits::eNone,
				.layout = vk::ImageLayout::eUndefined,
				.stage = vk::PipelineStageFlagBits2::eNone,
				.access = vk::AccessFlagBits2::eNone,
				.msaa_image = std::nullopt,
				.discard_depth_buffer_cache = std::nullopt
			};
		}

		// TODO usage filled by compile()
		// TODO image, view, memory filled by compile()
		// TODO default layout, stage, access
	};
}
