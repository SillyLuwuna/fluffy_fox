#pragma once

#include "gfx/device.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	// TODO could be merged into one class with DescriptorAllocator / DescriptorWriter
	class DescriptorAllocator
	{
	private:
		const Device& device_;
		const vk::raii::DescriptorSetLayout& layout_;
		std::vector<vk::DescriptorSetLayoutBinding> bindings_;
		u32 curr_set_count_;
		vk::raii::DescriptorPool curr_pool_;

		std::vector<vk::raii::DescriptorPool> full_pools_;

		vk::raii::DescriptorPool create_pool(
			u32 set_count
		) const;

		std::optional<vk::DescriptorSet> try_allocate(
			vk::raii::DescriptorPool& pool
		) const;

		static std::vector<vk::DescriptorPoolSize> sizes_for(
			std::span<const vk::DescriptorSetLayoutBinding> bindings,
			u32 set_count
		);

	public:
		DescriptorAllocator(
			const Device& device,
			const vk::raii::DescriptorSetLayout& layout,
			std::span<const vk::DescriptorSetLayoutBinding> bindings,
			u32 initial_set_count = 64
		);

		vk::DescriptorSet allocate();
	};
}
