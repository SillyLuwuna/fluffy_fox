#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer2.hpp"
#include "gfx/gpu/gpu_image2.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	enum class ResourceKind : u8
	{
		Linear, // Buffers and linear images
		Optimal // optimal-tiling images
	};

	struct Range
	{
		vk::DeviceSize offset;
		vk::DeviceSize size;
	};

	struct Block
	{
		vk::raii::DeviceMemory memory = nullptr;
		vk::DeviceSize size = 0;
		u32 memory_type = 0;
		ResourceKind kind = ResourceKind::Linear;
		bool dedicated = false; // holds exactly one resource
		void* mapped = nullptr; // for host-visible memory
		std::vector<Range> free; // (sorted by offset)
	};

	class Gpu2 // TODO change to GpuAllocator
	{
	private:
		friend class GpuMemory;

		const Device& device_;
		vk::PhysicalDeviceMemoryProperties memory_properties_;
		vk::DeviceSize non_coherent_atom_size_;
		vk::DeviceSize block_size_;
		std::vector<std::unique_ptr<Block>> blocks_;

		// vulkan alignments are always powers of 2
		static vk::DeviceSize align_up(vk::DeviceSize value, vk::DeviceSize alignment);

		void free(Block& block, Range range);

		u32 find_memory_type(u32 type_bits, vk::MemoryPropertyFlags properties) const;

		Block& create_block(
			vk::DeviceSize size,
			u32 memory_type,
			ResourceKind kind,
			bool dedicated,
			const void* next
		);

		static constexpr bool is_big_allocation(
			vk::DeviceSize size,
			vk::DeviceSize block_size
		)
		{
			return size > block_size / 2;
		}

		static bool try_fit_in_block(
			Block& out_block,
			vk::DeviceSize& out_offset,
			vk::DeviceSize alignment,
			vk::DeviceSize size
		);

	public:
		Gpu2(
			const Device& device,
			vk::DeviceSize block_size = 64ull * 1024 * 1024
		);

		Gpu2(const Gpu2&) = delete;
		Gpu2& operator=(const Gpu2&) = delete;

		GpuBuffer2 create_buffer(
			const vk::BufferCreateInfo& info,
			vk::MemoryPropertyFlags memory_properties
		);

		GpuImage2 create_image(
			const vk::ImageCreateInfo& info,
			vk::MemoryPropertyFlags memory_properties
		);

		GpuMemory alloc(
			const vk::MemoryRequirements& requirements,
			vk::MemoryPropertyFlags memory_properties,
			ResourceKind kind,
			const vk::MemoryDedicatedAllocateInfo* dedicated = nullptr
		);

	};
}
