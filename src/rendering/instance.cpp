#include "rendering/instance.hpp"

#include <iostream>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

using namespace fluffy_fox::rendering;

Instance::Instance(const std::string& app_name, Version version, bool enable_validation_layers) :
	is_valid_(true),
	instance_(create_instance(app_name, version, enable_validation_layers)),
	debug_messenger_(create_debug_messenger(instance_, enable_validation_layers))
{

}

vk::raii::Instance Instance::create_instance(const std::string& app_name, Version version, bool enable_validation_layers)
{
	std::vector<const char*> required_layers = get_required_layers(enable_validation_layers);
	std::vector<const char*> required_extensions = get_required_extensions(enable_validation_layers);
	if (!has_required_layers(required_layers) || !has_required_extensions(required_extensions))
	{
		is_valid_ = false;
		return nullptr;
	}

	vk::ApplicationInfo app_info {
		.pApplicationName = app_name.c_str(),
		.applicationVersion = version,
		.pEngineName = "Fluffy Fox",
		.engineVersion = VK_MAKE_VERSION(0, 2, 0),
		.apiVersion = vk::ApiVersion14
	};

	vk::InstanceCreateInfo create_info {
		.pApplicationInfo = &app_info,
		.enabledLayerCount = static_cast<u32>(required_layers.size()),
		.ppEnabledLayerNames = required_layers.data(),
		.enabledExtensionCount = static_cast<u32>(required_extensions.size()),
		.ppEnabledExtensionNames = required_extensions.data()
	};

	return vk::raii::Instance(context_, create_info);
}

std::vector<const char*> Instance::get_required_layers(bool enable_validation_layers)
{
	std::vector<char const *> required_layers;

	if (enable_validation_layers)
	{
		required_layers.emplace_back("VK_LAYER_KHRONOS_validation");
	}

	return required_layers;
}

std::vector<const char*> Instance::get_required_extensions(bool enable_validation_layers)
{
	std::vector<const char*> required_extensions;
	u32 glfw_extension_count = 0;
	const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

	for (u32 i = 0; i < glfw_extension_count; i++)
	{
		required_extensions.emplace_back(glfw_extensions[i]);
	}

	if (enable_validation_layers)
	{
		required_extensions.emplace_back(vk::EXTDebugUtilsExtensionName);
	}

	return required_extensions;
}

bool Instance::has_required_layers(const std::vector<const char*>& required_layers)
{
	std::vector<vk::LayerProperties> available_layers = context_.enumerateInstanceLayerProperties();

	std::vector<const char*> missing_layers;
	for (u64 i = 0; i < required_layers.size(); i++)
	{
		bool has_required_layer = false;
		for (u64 j = 0; j < available_layers.size(); j++)
		{
			if (std::strcmp(required_layers[i], available_layers[j].layerName) == 0)
			{
				has_required_layer = true;
				break;
			}
		}

		if (!has_required_layer)
		{
			missing_layers.emplace_back(required_layers[i]);
		}
	}

	if (!missing_layers.empty())
	{
		std::cerr << "Required layer(s) not supported: " + std::string(missing_layers[0]);
		for (u64 i = 1; i < missing_layers.size(); i++)
		{
			std::cerr << ", " + std::string(missing_layers[i]);
		}
		std::cerr << ".\n";

		return false;
	}

	return true;
}

bool Instance::has_required_extensions(const std::vector<const char*>& required_extensions)
{
	std::vector<vk::ExtensionProperties> available_extensions = context_.enumerateInstanceExtensionProperties();

	std::vector<const char*> missing_extensions;
	for (u64 i = 0; i < required_extensions.size(); i++)
	{
		bool has_required_extension = false;
		for (u64 j = 0; j < available_extensions.size(); j++)
		{
			if (strcmp(required_extensions[i], available_extensions[j].extensionName) == 0)
			{
				has_required_extension = true;
				break;
			}
		}

		if (!has_required_extension)
		{
			missing_extensions.emplace_back(required_extensions[i]);
		}
	}

	if (!missing_extensions.empty())
	{
		std::cerr << "Required extension(s) not supported: " + std::string(missing_extensions[0]);
		for (u64 i = 1; i < missing_extensions.size(); i++)
		{
			std::cerr << ", " + std::string(missing_extensions[i]);
		}
		std::cerr << ".\n";

		return false;
	}

	return true;
}

vk::raii::DebugUtilsMessengerEXT Instance::create_debug_messenger(
	const vk::raii::Instance& instance,
	bool enable_validation_layers
)
{
	if (!enable_validation_layers) return nullptr;

	vk::DebugUtilsMessageSeverityFlagsEXT severity_flags(
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
		vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
	);

	vk::DebugUtilsMessageTypeFlagsEXT message_type_flags(
		vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
		vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
		vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
	);

	vk::DebugUtilsMessengerCreateInfoEXT debug_utils_messenger_create_info {
		.messageSeverity = severity_flags,
		.messageType = message_type_flags,
		.pfnUserCallback = &debug_callback
	};

	return instance.createDebugUtilsMessengerEXT(debug_utils_messenger_create_info);
}

VKAPI_ATTR vk::Bool32 VKAPI_CALL Instance::debug_callback(
	vk::DebugUtilsMessageSeverityFlagBitsEXT, // severity
	vk::DebugUtilsMessageTypeFlagsEXT type,
	const vk::DebugUtilsMessengerCallbackDataEXT* p_callback_data,
	void* // pUserData
)
{
	std::cerr << "validation layer: type " << to_string(type)
		<< " msg: " << p_callback_data->pMessage << "\n";
	return vk::False;
}

Instance::Version Instance::make_version(u32 major, u32 minor, u32 patch)
{
	return VK_MAKE_VERSION(major, minor, patch);
}
