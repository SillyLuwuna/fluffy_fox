#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/window.hpp"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::gfx
{
	class Swapchain
	{
	private:
		vk::Extent2D extent_;
		vk::SurfaceFormatKHR surface_format_;
		vk::raii::SwapchainKHR swapchain_;
		std::vector<vk::Image> images_;
		std::vector<vk::raii::ImageView> image_views_;
		GpuImage color_;
		GpuImage depth_;

		static vk::Extent2D choose_extent(const Device& device, const Window& window, vk::SurfaceKHR surface);
		static vk::SurfaceFormatKHR choose_surface_format(const Device& device, vk::SurfaceKHR surface);
		static vk::PresentModeKHR choose_present_mode(const Device& device, vk::SurfaceKHR surface);
		static u32 choose_min_image_count(const Device& device, vk::SurfaceKHR surface);
		vk::raii::SwapchainKHR create_swapchain(const Device& device, vk::SurfaceKHR surface);
		std::vector<vk::raii::ImageView> create_image_views(const Device& device);
		GpuImage create_color_image(const Device& device) const;
		GpuImage create_depth_image(const Device& device) const;

	public:
		Swapchain(const Device& device, const Window& window, vk::SurfaceKHR surface);

		// TODO make everything const? like surface_format()
		inline vk::Extent2D& extent() { return extent_; }
		inline const vk::SurfaceFormatKHR& surface_format() const { return surface_format_; }
		inline vk::raii::SwapchainKHR& swapchain() { return swapchain_; }
		inline std::vector<vk::Image>& images() { return images_; }
		inline std::vector<vk::raii::ImageView>& image_views() { return image_views_; }

		void recreate(const Device& device, const Window& window, vk::SurfaceKHR surface);

		inline GpuImage& color() { return color_; }
		inline GpuImage& depth() { return depth_; }
	};
}
