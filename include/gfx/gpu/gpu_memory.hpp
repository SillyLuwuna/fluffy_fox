#pragma once

#include <vulkan/vulkan.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class Gpu2;
	struct Block;

	class GpuMemory
	{
	private:
		friend class Gpu2;

		Gpu2* owner_;
		Block* block_;
		vk::DeviceSize offset_;
		vk::DeviceSize size_;

		GpuMemory(
			Gpu2& owner,
			Block& block,
			vk::DeviceSize offset,
			vk::DeviceSize size
		);

	public:

		GpuMemory();
		~GpuMemory();

		GpuMemory(GpuMemory&& other);
		GpuMemory& operator=(GpuMemory&& other);

		GpuMemory(const GpuMemory&) = delete;
		GpuMemory& operator=(const GpuMemory&) = delete;

		constexpr vk::DeviceSize offset() const { return offset_; }
		constexpr vk::DeviceSize size() const { return size_; }

		vk::DeviceMemory memory() const;
		void* mapped() const;

		// for non-coherent memory
		void flush() const;
		void invalidate() const;
	};
}
