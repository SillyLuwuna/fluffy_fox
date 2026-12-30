#pragma once

#include "gfx/gpu/gpu_memory.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct GpuBuffer2
	{
		GpuMemory memory;
		vk::raii::Buffer buffer = nullptr;

		GpuBuffer2() = default;

		GpuBuffer2(GpuMemory mem, vk::raii::Buffer buff) :
			memory(std::move(mem)),
			buffer(std::move(buff))
		{ }

		GpuBuffer2(GpuBuffer2&&) = default;

		GpuBuffer2& operator=(GpuBuffer2&& other)
		{
			if (this == &other) return *this;

			buffer = nullptr;
			memory = std::move(other.memory);
			buffer = std::move(other.buffer);

			return *this;
		}
	};
}
