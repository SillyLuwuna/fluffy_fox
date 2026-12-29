#pragma once

#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/gpu/gpu_image.hpp"
#include "gfx/device.hpp"
#include "gfx/image.hpp"
#include "gfx/single_time_command.hpp"
#include "gfx/vulkan_image.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class Gpu
	{
		// TODO
		// - make upload function be asynchronous
		// - use VMA instead of directly allocating

		// TODO
		// shouldn't this function just be Device? since the Device represents the GPU?
	private:

	public:

		static vk::raii::DeviceMemory alloc(
			const Device& device,
			vk::MemoryRequirements requirements,
			vk::MemoryPropertyFlags properties
		)
		{
			u32 mem_type = device.find_memory_type(
				requirements.memoryTypeBits,
				properties
			);
			if (mem_type == ~0u) return nullptr;

			vk::MemoryAllocateInfo alloc_info {
				.allocationSize = requirements.size,
				.memoryTypeIndex = mem_type
			};

			return vk::raii::DeviceMemory(
				device.logical(),
				alloc_info
			);
		}

		static GpuBuffer create_buffer(
			const Device& device,
			vk::DeviceSize size,
			vk::BufferUsageFlags usage,
			vk::MemoryPropertyFlags properties
		)
		{
			vk::BufferCreateInfo buffer_info {
				.size = size,
				.usage = usage,
				.sharingMode = vk::SharingMode::eExclusive
			};
			vk::raii::Buffer buffer(device.logical(), buffer_info);

			vk::MemoryRequirements mem_requirements = buffer.getMemoryRequirements();
			vk::raii::DeviceMemory device_memory = alloc(device, mem_requirements, properties);

			buffer.bindMemory(device_memory, 0); // second parameter is the offset within the region of memory

			return {
				.buffer = std::move(buffer),
				.memory = std::move(device_memory)
			};
		}

		static GpuImage create_image(
			const Device& device,
			u32 width,
			u32 height,
			u32 mip_levels,
			vk::SampleCountFlagBits num_samples,
			vk::Format format,
			vk::ImageTiling tiling,
			vk::ImageUsageFlags usage,
			vk::ImageAspectFlags aspect,
			vk::MemoryPropertyFlags mem_properties
		)
		{
			vk::ImageCreateInfo image_info {
				.imageType = vk::ImageType::e2D,
				.format = format,
				.extent = {width, height, 1},
				.mipLevels = mip_levels,
				.arrayLayers = 1,
				.samples = num_samples,
				.tiling = tiling,
				.usage = usage,
				.sharingMode = vk::SharingMode::eExclusive
			};

			vk::raii::Image image(device.logical(), image_info);

			vk::MemoryRequirements mem_requirements = image.getMemoryRequirements();
			vk::raii::DeviceMemory memory = alloc(device, mem_requirements, mem_properties);
			image.bindMemory(memory, 0);

			vk::raii::ImageView image_view = vulkan_image::create_image_view(device, image, format, aspect, mip_levels);

			return {
				.image = std::move(image),
				.memory = std::move(memory),
				.view = std::move(image_view),
				.format = format,
				.width = width,
				.height = height,
				.mip_levels = mip_levels,
				.usage = usage,
				// .layout = vk::ImageLayout::eUndefined,
				// .stage = vk::PipelineStageFlagBits2::eNone,
				// .access = vk::AccessFlagBits2::eNone,
			};
		}

		template <typename T>
		static GpuBuffer upload(
			const Device& device,
			std::span<const T> arr,
			vk::BufferUsageFlags usage,
			vk::MemoryPropertyFlags properties,
			vk::PipelineStageFlags2 stage
		)
		{
			assert(
				(properties & vk::MemoryPropertyFlagBits::eDeviceLocal) ||
				(
				 (properties & vk::MemoryPropertyFlagBits::eHostCoherent) &&
				 (properties & vk::MemoryPropertyFlagBits::eHostVisible)
				)
			); // TODO add support for just HostVisible, which is faster

			vk::DeviceSize buffer_size = sizeof(T) * arr.size();

			vk::BufferUsageFlags dst_usage = usage;
			if (properties & vk::MemoryPropertyFlagBits::eDeviceLocal)
			{
				dst_usage |= vk::BufferUsageFlagBits::eTransferDst;
			}

			GpuBuffer dst_buffer = create_buffer(
				device,
				buffer_size,
				dst_usage,
				properties
			);

			if (properties & vk::MemoryPropertyFlagBits::eDeviceLocal)
			{
				GpuBuffer staging_buffer = create_buffer(
					device,
					buffer_size,
					vk::BufferUsageFlagBits::eTransferSrc,
					vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
				);

				void* data_staging = staging_buffer.memory.mapMemory(0, buffer_size);
				memcpy(data_staging, arr.data(), buffer_size);
				staging_buffer.memory.unmapMemory();

				SingleTimeCommand command(device);
				command.copy_buffer(dst_buffer, staging_buffer, buffer_size);
				command.buffer_barrier(
					dst_buffer.buffer,
					vk::AccessFlagBits2::eTransferWrite,
					vk::AccessFlagBits2::eShaderStorageRead,
					vk::PipelineStageFlagBits2::eTransfer,
					stage
				);
				command.submit();
			}
			else if (
				(properties & vk::MemoryPropertyFlagBits::eHostCoherent) &&
				(properties & vk::MemoryPropertyFlagBits::eHostVisible)
			)
			{
				void* dst_data = dst_buffer.memory.mapMemory(0, buffer_size);
				memcpy(dst_data, arr.data(), buffer_size);
				dst_buffer.memory.unmapMemory();
			}

			return dst_buffer;
		}

		static GpuImage upload_image(
			const Device& device,
			const Image& image,
			u32 mip_levels = 1,
			bool rgba_target_format = true // FIXME hidden parameter
		)
		{
			assert(image.channels <= 4);
			assert(image.channels > 0);
			assert(rgba_target_format || (mip_levels == 1));

			GpuBuffer staging = create_buffer(
				device,
				image.bytes,
				vk::BufferUsageFlagBits::eTransferSrc,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			);

			void* data_staging = staging.memory.mapMemory(0, image.bytes);
			memcpy(data_staging, image.pixels.get(), image.bytes);
			staging.memory.unmapMemory();

			std::array<vk::Format, 4> formats {
				vk::Format::eR8Srgb,
				vk::Format::eR8G8Srgb,
				vk::Format::eR8G8B8Srgb,
				vk::Format::eR8G8B8A8Srgb,
			};

			GpuImage gpu_image = create_image(
				device,
				image.width,
				image.height,
				mip_levels,
				vk::SampleCountFlagBits::e1,
				rgba_target_format ? vk::Format::eR8G8B8A8Srgb : formats[image.channels - 1],
				// FIXME should adjust from image.channels better
				vk::ImageTiling::eOptimal,
				vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
				vk::ImageAspectFlagBits::eColor,
				vk::MemoryPropertyFlagBits::eDeviceLocal
			);

			SingleTimeCommand command(device);
			command.transition_image_layout(
				*gpu_image.image,
				vk::ImageLayout::eUndefined,
				vk::ImageLayout::eTransferDstOptimal,
				{},
				vk::AccessFlagBits2::eTransferWrite,
				vk::PipelineStageFlagBits2::eTopOfPipe,
				vk::PipelineStageFlagBits2::eTransfer,
				vk::ImageAspectFlagBits::eColor,
				gpu_image.mip_levels
			);
			command.copy_buffer_to_image(staging, gpu_image);
			// FIXME (this isn't obvious) transitioned to eShaderReadOnlyOptimal while generating mipmaps
			if (mip_levels > 1)
			{
				command.generate_mipmaps(gpu_image);
			}
			else
			{
				command.transition_image_layout(
					*gpu_image.image,
					vk::ImageLayout::eTransferDstOptimal,
					vk::ImageLayout::eShaderReadOnlyOptimal,
					vk::AccessFlagBits2::eTransferWrite,
					vk::AccessFlagBits2::eShaderRead, // TODO change to sampled read
					vk::PipelineStageFlagBits2::eTransfer,
					vk::PipelineStageFlagBits2::eFragmentShader,
					vk::ImageAspectFlagBits::eColor,
					gpu_image.mip_levels
				);
			}
			command.submit();

			return gpu_image;
		}
	};
}
