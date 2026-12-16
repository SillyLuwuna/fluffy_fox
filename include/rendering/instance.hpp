#pragma once

#include <iostream>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::rendering
{
	class Instance
	{
	public:
		using Version = u32;

	private:
		vk::raii::Context context_;
		vk::raii::Instance instance_;
		vk::raii::DebugUtilsMessengerEXT debug_messenger_;

		std::vector<const char*> get_required_layers(bool enable_validation_layers);
		std::vector<const char*> get_required_extensions(bool enable_validation_layers);
		bool has_required_layers(const std::vector<const char*>& required_layers);
		bool has_required_extensions(const std::vector<const char*>& required_extensions);

		vk::raii::Instance create_instance(const std::string& app_name, Version version, bool enable_validation_layers);
		vk::raii::DebugUtilsMessengerEXT create_debug_messenger(const vk::raii::Instance& instance, bool enable_validation_layers);
		static VKAPI_ATTR vk::Bool32 VKAPI_CALL debug_callback(
			vk::DebugUtilsMessageSeverityFlagBitsEXT, // severity
			vk::DebugUtilsMessageTypeFlagsEXT type,
			const vk::DebugUtilsMessengerCallbackDataEXT* p_callback_data,
			void* // pUserData
		);

	public:
		Instance(const std::string& app_name, Version version, bool enable_validation_layers = false);

		constexpr vk::raii::Instance& instance() { return instance_; }
	};
}
