#pragma once

#include "gfx/gpu/gpu_memory.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct GpuImage2
	{
		GpuMemory memory;
		vk::raii::Image image = nullptr;

		GpuImage2() = default;

		GpuImage2(GpuMemory mem, vk::raii::Image img) :
			memory(std::move(mem)),
			image(std::move(img))
		{ }

		GpuImage2(GpuImage2&&) = default;

		GpuImage2& operator=(GpuImage2&& other)
		{
			if (this == &other) return *this;

			image = nullptr;
			memory = std::move(other.memory);
			image = std::move(other.image);

			return *this;
		}
	};
}
