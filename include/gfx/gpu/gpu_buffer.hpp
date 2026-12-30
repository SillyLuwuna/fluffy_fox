#pragma once

#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct GpuBuffer
	{
		vk::raii::Buffer buffer;
		vk::raii::DeviceMemory memory;

		static GpuBuffer empty()
		{
			return {
				.buffer = nullptr,
				.memory = nullptr
			};
		}

		inline operator bool() const
		{
			return buffer != nullptr;
		}

		inline GpuBuffer& operator=(std::nullptr_t)
		{
			buffer = nullptr;
			memory = nullptr;
			return *this;
		}
	};
}
