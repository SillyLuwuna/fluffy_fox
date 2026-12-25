#pragma once

#include "gfx/buffers/local_storage_buffer.hpp"
#include "gfx/resources/font_atlas.hpp"
#include "gfx/resources/texture.hpp"
#include "gfx/buffers/storage_buffer.hpp"
#include "gfx/buffers/uniform_buffer.hpp"
#include <deque>
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class DescriptorWriter
	{
	private:
		std::deque<vk::DescriptorBufferInfo> buffer_keep_alive_; // deque for stable addresses
		std::deque<vk::DescriptorImageInfo> image_keep_alive_;
		std::vector<vk::WriteDescriptorSet> writes_;

	public:
		// TODO repeated code on every function, just make it accept an interface

		template <typename T>
		DescriptorWriter& write(u32 binding, const UniformBuffer<T>& uniform)
		{
			vk::DescriptorBufferInfo& info = buffer_keep_alive_.emplace_back(uniform.descriptor_info());

			writes_.emplace_back(vk::WriteDescriptorSet {
				.dstBinding = binding,
				.descriptorCount = 1,
				.descriptorType = uniform.descriptor_type(),
				.pBufferInfo = &info
			});

			return *this;
		}

		template <typename T>
		DescriptorWriter& write(u32 binding, const StorageBuffer<T>& storage)
		{
			vk::DescriptorBufferInfo& info = buffer_keep_alive_.emplace_back(storage.descriptor_info());

			writes_.emplace_back(vk::WriteDescriptorSet {
				.dstBinding = binding,
				.descriptorCount = 1,
				.descriptorType = storage.descriptor_type(),
				.pBufferInfo = &info
			});

			return *this;
		}

		template <typename T>
		DescriptorWriter& write(u32 binding, const LocalStorageBuffer<T>& local_storage)
		{
			vk::DescriptorBufferInfo& info = buffer_keep_alive_.emplace_back(local_storage.descriptor_info());

			writes_.emplace_back(vk::WriteDescriptorSet {
				.dstBinding = binding,
				.descriptorCount = 1,
				.descriptorType = local_storage.descriptor_type(),
				.pBufferInfo = &info
			});

			return *this;
		}

		DescriptorWriter& write(u32 binding, const Texture& texture)
		{
			vk::DescriptorImageInfo& info = image_keep_alive_.emplace_back(texture.descriptor_info());

			writes_.emplace_back(vk::WriteDescriptorSet {
				.dstBinding = binding,
				.descriptorCount = 1,
				.descriptorType = texture.descriptor_type(),
				.pImageInfo = &info
			});

			return *this;
		}

		DescriptorWriter& write(u32 binding, const FontAtlas& atlas)
		{
			std::vector<vk::DescriptorImageInfo> descriptor_infos = atlas.descriptor_infos();

			for (u32 i = 0; i < descriptor_infos.size(); i++)
			{
				vk::DescriptorImageInfo& info = image_keep_alive_.emplace_back(descriptor_infos[i]);

				writes_.emplace_back(vk::WriteDescriptorSet {
					.dstBinding = binding,
					.dstArrayElement = i,
					.descriptorCount = 1,
					.descriptorType = atlas.descriptor_type(),
					.pImageInfo = &info
				});
			}

			return *this;
		}

		void update(const Device& device, vk::DescriptorSet set)
		{
			for (vk::WriteDescriptorSet& write : writes_)
			{
				write.dstSet = set;
				// write.dstArrayElement = 0;
			}

			device.logical().updateDescriptorSets(writes_, {});
		}
	};
}
