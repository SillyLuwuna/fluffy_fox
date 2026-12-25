#pragma once

#include "gfx/gpu/gpu_buffer.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include "gfx/gpu/gpu.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	// TODO fix severely overlapped code with UniformBuffer / StorageBuffer
	template <typename T>
	class LocalStorageBuffer
	{
	private:
		GpuBuffer buffer_;
		u64 count_;

	public:
		LocalStorageBuffer(const LocalStorageBuffer&) = delete;
		LocalStorageBuffer& operator=(const LocalStorageBuffer&) = delete;

		LocalStorageBuffer(
			const Device& device,
			const std::vector<T>& arr,
			vk::MemoryPropertyFlags properties,
			vk::PipelineStageFlags2 stage
		) :
			buffer_(Gpu::upload<T>(
				device,
				arr,
				vk::BufferUsageFlagBits::eStorageBuffer,
				properties,
				stage
			)),
			count_(arr.size())
		{
			static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable to memcpy into a GPU buffer");
			static_assert(std::is_standard_layout_v<T>, "T must be standard layout so its field offsets are predictable");
			// static_assert(sizeof(T) % 16 == 0, "T should be padded to a multiple of 16 bytes");

		}

		LocalStorageBuffer(LocalStorageBuffer&& other) :
			buffer_(std::move(other.buffer_)),
			count_(other.count_)
		{
			other.buffer_ = nullptr;
			other.count_ = 0;
		}

		LocalStorageBuffer& operator=(LocalStorageBuffer&& other)
		{
			buffer_ = std::move(other.buffer_);
			count_ = other.count_;

			other.buffer_ = nullptr;
			other.count_ = 0;

			return *this;
		}

		vk::DescriptorBufferInfo descriptor_info() const
		{
			return {
				.buffer = buffer_.buffer,
				.offset = 0,
				.range = sizeof(T) * count_
			};
		}

		constexpr vk::DescriptorType descriptor_type() const
		{
			return vk::DescriptorType::eStorageBuffer;
		}
	};
}
