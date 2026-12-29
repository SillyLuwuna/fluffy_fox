#pragma once

#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::gfx
{
	struct GpuImage
	{
		vk::raii::Image image;
		vk::raii::DeviceMemory memory;
		vk::raii::ImageView view;
		vk::Format format;
		u32 width;
		u32 height;
		u32 mip_levels;
		vk::ImageUsageFlags usage;
		// vk::ImageLayout layout;
		// vk::PipelineStageFlags2 stage;
		// vk::AccessFlags2 access;

		static GpuImage empty()
		{
			return {
				.image = nullptr,
				.memory = nullptr,
				.view = nullptr,
				.format = vk::Format::eUndefined,
				.width = 0,
				.height = 0,
				.mip_levels = 0,
				.usage = static_cast<vk::ImageUsageFlags>(0),
				// .layout = vk::ImageLayout::eUndefined,
				// .stage = vk::PipelineStageFlagBits2::eNone,
				// .access = vk::AccessFlagBits2::eNone
			};
		}

		inline operator bool() const
		{
			return image != nullptr;
		}

		inline GpuImage& operator=(std::nullptr_t)
		{
			image = nullptr;
			memory = nullptr;
			view = nullptr;
			return *this;
		}

		inline vk::Extent2D extent() { return {width, height}; }
	};
}
