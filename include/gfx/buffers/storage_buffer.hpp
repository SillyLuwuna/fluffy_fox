#pragma once

#include "gfx/gpu/gpu_buffer.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include "gfx/gpu/gpu.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	// TODO fix severely overlapped code with UniformBuffer
	template <typename T>
	class StorageBuffer
	{
	private:
		GpuBuffer buffer_;
		T* mapped_memory_;
		u64 count_;

	public:
		StorageBuffer(const StorageBuffer&) = delete;
		StorageBuffer& operator=(const StorageBuffer&) = delete;

		StorageBuffer(const Device& device, u64 count) :
			buffer_(Gpu::create_buffer(
				device,
				sizeof(T) * count,
				vk::BufferUsageFlagBits::eStorageBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
				// PERF provide an option for eDeviceLocal for fast storage, upload to it using a staging buffer
			)),
			mapped_memory_(static_cast<T*>(
				buffer_.memory.mapMemory(0, sizeof(T) * count))
			),
			count_(count)
		{
			static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable to memcpy into a GPU buffer");
			static_assert(std::is_standard_layout_v<T>, "T must be standard layout so its field offsets are predictable");
			static_assert(sizeof(T) % 16 == 0, "T should be padded to a multiple of 16 bytes");
		}

		~StorageBuffer()
		{
			if (!buffer_) return;
			buffer_.memory.unmapMemory();
		}

		StorageBuffer(StorageBuffer&& other) :
			buffer_(std::move(other.buffer_)),
			mapped_memory_(other.mapped_memory_),
			count_(other.count_)
		{
			other.buffer_ = nullptr;
			other.mapped_memory_ = nullptr;
			other.count_ = 0;
		}

		StorageBuffer& operator=(StorageBuffer&& other)
		{
			buffer_ = std::move(other.buffer_);
			mapped_memory_ = other.mapped_memory_;
			count_ = other.count_;

			other.buffer_ = nullptr;
			other.mapped_memory_ = nullptr;
			other.count_ = 0;

			return *this;
		}

		inline void set(u64 idx, const T& obj)
		{
			memcpy(mapped_memory_ + idx, &obj, sizeof(T));
		}

		inline T get(u64 idx) const
		{
			T obj;
			memcpy(&obj, mapped_memory_ + idx, sizeof(T));
			return obj;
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
