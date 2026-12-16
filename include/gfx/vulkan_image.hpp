#pragma once

#include "gfx/device.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


// TODO tie it to a class, not standalone like this.
namespace fluffy_fox::gfx::vulkan_image
{
	// FIXME put in the actual Image class
	vk::raii::ImageView create_image_view(
		const Device& device,
		const vk::Image& image,
		vk::Format format,
		vk::ImageAspectFlags aspect_flags,
		u32 mip_levels
	);
}
