#pragma once

#include "gfx/instance.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class SingleTimeCommand;

	// TODO maybe separate into physical and logical devices. (HardwareDevice / VirtualDevice)
	class Device
	{
	private:
		struct FeatureChain
		{
			vk::StructureChain<
				vk::PhysicalDeviceFeatures2,
				vk::PhysicalDeviceVulkan11Features,
				vk::PhysicalDeviceVulkan13Features,
				vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
			> feature_chain;

			inline void* get()
			{
				return &feature_chain.get<vk::PhysicalDeviceFeatures2>();
			}
		};

		struct QueueInfo
		{
			u32 family;
			u32 index;
			f32 priority;
			std::optional<vk::raii::Queue> queue;
		};

		QueueInfo graphics_;
		QueueInfo present_;
		QueueInfo transfer_;
		QueueInfo compute_;

		vk::raii::PhysicalDevice physical_device_;
		vk::raii::Device device_;

		vk::SampleCountFlagBits msaa_sample_count_;
		vk::raii::CommandPool graphics_command_pool_;
		vk::Format depth_format_;

		static vk::raii::PhysicalDevice choose_physical_device(vk::raii::Instance& instance);
		static bool is_physical_device_suitable(vk::raii::PhysicalDevice& device);
		static bool supports_vulkan_version(vk::raii::PhysicalDevice& device, u32 version);
		static bool supports_queue_type(vk::raii::PhysicalDevice& device, vk::QueueFlags queue_flags);
		static bool supports_required_extensions(vk::raii::PhysicalDevice& device);
		static bool supports_required_features(vk::raii::PhysicalDevice& device);
		static std::vector<std::string> get_physical_device_required_extensions();
		static i32 device_score(vk::raii::PhysicalDevice& device);

		vk::raii::Device create_logical_device(vk::raii::PhysicalDevice& physical_device, vk::SurfaceKHR surface);
		static i32 find_graphics_queue_index(vk::raii::PhysicalDevice& physical_device, vk::SurfaceKHR surface);
		static i32 find_present_queue_index(vk::raii::PhysicalDevice& physical_device, vk::SurfaceKHR surface);
		static i32 find_transfer_queue_index(vk::raii::PhysicalDevice& physical_device);
		static i32 find_compute_queue_index(vk::raii::PhysicalDevice& physical_device);
		static FeatureChain get_desired_feature_chain();
		static std::vector<const char*> get_logical_device_required_extensions();
		std::vector<vk::DeviceQueueCreateInfo> get_queue_create_infos(vk::SurfaceKHR surface);
		void create_graphics_queues(std::vector<vk::DeviceQueueCreateInfo>& out, vk::SurfaceKHR surface);
		void create_present_queues(std::vector<vk::DeviceQueueCreateInfo>& out, vk::SurfaceKHR surface);
		void create_transfer_queues(std::vector<vk::DeviceQueueCreateInfo>& out);
		void create_compute_queues(std::vector<vk::DeviceQueueCreateInfo>& out);
		static void init_queue(QueueInfo& queue, vk::raii::Device& device);

		vk::SampleCountFlagBits get_max_usable_msaa_sample_count() const;
		vk::raii::CommandPool create_command_pool(u32 family) const;
		vk::Format find_depth_format() const;
		vk::Format find_supported_format(
			const std::vector<vk::Format>& candidates,
			vk::ImageTiling tiling,
			vk::FormatFeatureFlags features
		) const;

	public:
		Device(Instance& instance, vk::SurfaceKHR surface);

		Device& operator=(const Device&) = delete;
		Device& operator=(Device&&) = delete;

		inline vk::raii::PhysicalDevice& physical() { return physical_device_; }
		inline const vk::raii::PhysicalDevice& physical() const { return physical_device_; }
		inline vk::raii::Device& logical() { return device_; }
		inline const vk::raii::Device& logical() const { return device_; }

		inline const vk::raii::Queue& graphics() const { return graphics_.queue.value(); }
		inline const vk::raii::Queue& present() const { return present_.queue.value(); }
		inline const vk::raii::Queue& transfer() const { return transfer_.queue.value(); }
		inline const vk::raii::Queue& compute() const { return compute_.queue.value(); }
		const vk::raii::Queue& single_time_commands() const;

		inline u32 graphics_family() const { return graphics_.family; }
		inline u32 present_family() const { return present_.family; }
		inline u32 transfer_family() const { return transfer_.family; }
		inline u32 compute_family() const { return compute_.family; }

		inline vk::SampleCountFlagBits msaa_sample_count() const { return msaa_sample_count_; }
		inline vk::Format depth_format() const { return depth_format_; }

		inline const vk::raii::CommandPool& graphics_command_pool() const { return graphics_command_pool_; }
		const vk::raii::CommandPool& single_time_commands_command_pool() const;
		// TODO others

		u32 find_memory_type(u32 type_filter, vk::MemoryPropertyFlags properties) const;
	};
}
