#include "gfx/swapchain.hpp"

#include "gfx/vulkan_image.hpp"
#include "gfx/gpu/gpu.hpp"

using namespace fluffy_fox::gfx;

Swapchain::Swapchain(
	const Device& device,
	u32& desired_image_count,
	std::pair<i32, i32> framebuffer_size,
	vk::SurfaceKHR surface
) :
	extent_(choose_extent(device, framebuffer_size, surface)),
	surface_format_(choose_surface_format(device, surface)),
	swapchain_(create_swapchain(desired_image_count, device, surface)),
	images_(swapchain_.getImages()),
	image_views_(create_image_views(device)),
	color_(create_color_image(device)),
	depth_(create_depth_image(device))
{ }

vk::Extent2D Swapchain::choose_extent(
	const Device& device,
	std::pair<i32, i32> framebuffer_size,
	vk::SurfaceKHR surface
)
{
	vk::SurfaceCapabilitiesKHR capabilities = device.physical().getSurfaceCapabilitiesKHR(surface);
	if (capabilities.currentExtent.width != std::numeric_limits<u32>::max())
	{
		// if not allowed to specify resolution
		return capabilities.currentExtent;
	}

	auto [width, height] = framebuffer_size;

	return {
		std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
		std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
	};
}

vk::SurfaceFormatKHR Swapchain::choose_surface_format(const Device& device, vk::SurfaceKHR surface)
{
	std::vector<vk::SurfaceFormatKHR> available_formats = device.physical().getSurfaceFormatsKHR(surface);

	for (u64 i = 0; i < available_formats.size(); i++)
	{
		vk::SurfaceFormatKHR& format = available_formats[i];
		bool has_format = format.format == vk::Format::eB8G8R8A8Srgb;
		bool has_color = format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;

		if (has_format && has_color)
		{
			return format;
		}
	}

	return available_formats[0]; // fallback
}

vk::PresentModeKHR Swapchain::choose_present_mode(const Device& device, vk::SurfaceKHR surface)
{
	std::vector<vk::PresentModeKHR> available_present_modes = device.physical().getSurfacePresentModesKHR(surface);

	vk::PresentModeKHR best_present_mode = vk::PresentModeKHR::eFifo;

	for (const vk::PresentModeKHR& present_mode : available_present_modes)
	{
		if (present_mode == vk::PresentModeKHR::eImmediate)
		{
			best_present_mode = present_mode;
			break;
		}

		if (best_present_mode != vk::PresentModeKHR::eImmediate && present_mode == vk::PresentModeKHR::eMailbox)
		{
			best_present_mode = present_mode;
			break;
		}
	}

	return best_present_mode;
}

u32 Swapchain::choose_min_image_count(u32& desired_image_count, const Device& device, vk::SurfaceKHR surface)
{
	vk::SurfaceCapabilitiesKHR surface_capabilities = device.physical().getSurfaceCapabilitiesKHR(surface);

	u32 min_image_count = std::max(desired_image_count, surface_capabilities.minImageCount);
	if ((0 < surface_capabilities.maxImageCount) && (surface_capabilities.maxImageCount < min_image_count))
	{
		min_image_count = surface_capabilities.maxImageCount;
	}

	desired_image_count = min_image_count;
	return min_image_count;
}

vk::raii::SwapchainKHR Swapchain::create_swapchain(u32& desired_image_count, const Device& device, vk::SurfaceKHR surface)
{
	vk::SurfaceCapabilitiesKHR surface_capabilities = device.physical().getSurfaceCapabilitiesKHR(surface);
	u32 min_image_count = choose_min_image_count(desired_image_count, device, surface);
	vk::PresentModeKHR present_mode = choose_present_mode(device, surface);

	vk::SwapchainCreateInfoKHR swapchain_create_info {
		.surface = surface,
		.minImageCount = min_image_count,
		.imageFormat = surface_format_.format,
		.imageColorSpace = surface_format_.colorSpace,
		.imageExtent = extent_,
		.imageArrayLayers = 1,
		.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
		.imageSharingMode = vk::SharingMode::eExclusive,
		.preTransform = surface_capabilities.currentTransform,
		.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
		.presentMode = present_mode,
		.clipped = true,
	};

	return vk::raii::SwapchainKHR(device.logical(), swapchain_create_info);
}

std::vector<vk::raii::ImageView> Swapchain::create_image_views(const Device& device)
{
	std::vector<vk::raii::ImageView> image_views;

	image_views.reserve(images_.size());

	for (vk::Image& image : images_)
	{
		image_views.emplace_back(vulkan_image::create_image_view(
			device,
			image,
			surface_format_.format,
			vk::ImageAspectFlagBits::eColor,
			1
		));
	}

	return image_views;
}

void Swapchain::recreate(const Device& device, std::pair<i32, i32> framebuffer_size, vk::SurfaceKHR surface)
{
	image_views_.clear();
	swapchain_ = nullptr;
	u32 desired_size = images_.size();

	extent_ = choose_extent(device, framebuffer_size, surface);
	surface_format_ = choose_surface_format(device, surface);
	swapchain_ = create_swapchain(desired_size, device, surface);
	images_ = swapchain_.getImages();
	image_views_ = create_image_views(device);
	color_ = create_color_image(device);
	depth_ = create_depth_image(device);
}

GpuImage Swapchain::create_color_image(const Device& device) const
{
	return Gpu::create_image(
		device,
		extent_.width,
		extent_.height,
		1,
		device.msaa_sample_count(),
		surface_format_.format,
		vk::ImageTiling::eOptimal,
		vk::ImageUsageFlagBits::eTransientAttachment | vk::ImageUsageFlagBits::eColorAttachment,
		vk::ImageAspectFlagBits::eColor,
		vk::MemoryPropertyFlagBits::eDeviceLocal
	);
}

GpuImage Swapchain::create_depth_image(const Device& device) const
{
	return Gpu::create_image(
		device,
		extent_.width,
		extent_.height,
		1,
		device.msaa_sample_count(),
		device.depth_format(),
		vk::ImageTiling::eOptimal,
		vk::ImageUsageFlagBits::eDepthStencilAttachment,
		vk::ImageAspectFlagBits::eDepth,
		vk::MemoryPropertyFlagBits::eDeviceLocal
	);
}
