#pragma once

#include "engine/resources/mesh.hpp"
#include "rendering/swapchain.hpp"
#include <iostream>

// #define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <glm/glm.hpp>
#include <glm/gtx/hash.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <chrono>

#include "rendering/window.hpp"
#include "rendering/device.hpp"
#include "rendering/pipeline.hpp"
#include "rendering/uniform_buffer.hpp"
#include "rendering/descriptor_writer.hpp"
#include "rendering/descriptor_allocator.hpp"
#include "rendering/renderer.hpp"

// TODO push constants
// TODO instancing
// TODO batch draw calls
// TODO indirect drawing

// TODO imports for vulkan and other libraries

namespace fluffy_fox::rendering
{
	constexpr uint32_t WIDTH = 800;
	constexpr uint32_t HEIGHT = 600;
	constexpr int MAX_OBJECTS = 3;

	const std::string MODEL_PATH = "models/source/kiu_1015162433_texture.glb";

	const std::vector<char const*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};

#ifdef DEBUG
		constexpr bool enableValidationLayers = true;
#else
		constexpr bool enableValidationLayers = false;
#endif

	struct UniformBufferObject
	{
		alignas(16) glm::mat4 model;
		alignas(16) glm::mat4 view;
		alignas(16) glm::mat4 proj;
	};

	struct GameObject
	{
		// transform properties
		glm::vec3 position = { 0.0f, 0.0f, 0.0f };
		glm::vec3 rotation = { 0.0f, 0.0f, 0.0f };
		glm::vec3 scale = { 1.0f, 1.0f, 1.0f };

		// uniform buffer for this object (one per frame in flight)
		std::vector<UniformBuffer<UniformBufferObject>> uniformBuffers;

		// descriptor sets for this object (one per frame in flight)
		std::vector<vk::raii::DescriptorSet> descriptorSets;

		// calculate model matrix based on position, rotation and scale
		glm::mat4 getModelMatrix() const
		{
			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, position);
			model = glm::rotate(model, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
			model = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
			model = glm::rotate(model, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
			model = glm::scale(model, scale);
			return model;
		}
	};
}

namespace fluffy_fox::rendering
{
	class VulkanTutorial
	{
	private:
		Window& window;

		vk::raii::Context context;
		vk::raii::Instance instance = nullptr;
		vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;

		std::unique_ptr<ResourceManager> resource_manager;
		vk::raii::SurfaceKHR surface = nullptr; // FIXME
		std::unique_ptr<Swapchain> swapchain;
		std::unique_ptr<Pipeline> pipeline;
		ResourceHandle<Mesh> mesh;
		std::unique_ptr<DescriptorAllocator> descriptor_allocator;

		std::unique_ptr<Renderer> renderer;

		std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
		std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
		std::vector<vk::raii::Fence> inFlightFences;
		uint32_t frameIndex = 0;

		bool framebufferResized = false;

		std::vector<GameObject> gameObjects;

		static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
			vk::DebugUtilsMessageSeverityFlagBitsEXT, // severity
			vk::DebugUtilsMessageTypeFlagsEXT type,
			const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* // pUserData
		)
		{
			std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
			return vk::False;
		}

		void setWindowSettings()
		{
			window.resize_event().subscribe(&VulkanTutorial::framebufferResizeCallback, this);
			window.focus_event().subscribe(&VulkanTutorial::onFocusEvent, this);
		}

		void setupDebugMessenger()
		{
			if constexpr (!enableValidationLayers) return;

			vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
				vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
				vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
			);

			vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
				vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
				vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
				vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
			);

			vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT {
				.messageSeverity = severityFlags,
				.messageType = messageTypeFlags,
				.pfnUserCallback = &debugCallback
			};

			debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
		}

		std::vector<const char *> getRequiredInstanceExtensions()
		{
			uint32_t glfwExtensionCount = 0;
			const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

			std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

			if constexpr (enableValidationLayers)
			{
				extensions.push_back(vk::EXTDebugUtilsExtensionName);
			}

			return extensions;
		}

		void createInstance()
		{
			constexpr vk::ApplicationInfo appInfo
			{
				.pApplicationName = "Vulkan Tutorial",
				.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
				.pEngineName = "No Engine",
				.engineVersion = VK_MAKE_VERSION(1, 0, 0),
				.apiVersion = vk::ApiVersion14
			};

			std::vector<char const *> requiredLayers;
			if constexpr (enableValidationLayers)
			{
				requiredLayers.assign(validationLayers.begin(), validationLayers.end());
			}

			auto layerProperties = context.enumerateInstanceLayerProperties();
			auto unsupportedLayerIt = std::ranges::find_if(requiredLayers,
				[&layerProperties](auto const &requiredLayer) {
					return std::ranges::none_of(layerProperties,
						[requiredLayer](auto const &layerProperty) { return strcmp(layerProperty.layerName, requiredLayer) == 0; });
			});

			if (unsupportedLayerIt != requiredLayers.end())
			{
				throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
			}

			std::vector<const char *> requiredExtensions = getRequiredInstanceExtensions();
			auto extensionProperties = context.enumerateInstanceExtensionProperties(); // available extensions

			for (uint32_t i = 0; i < requiredExtensions.size(); i++)
			{
				if (std::ranges::none_of(extensionProperties,
					[glfwExtension = requiredExtensions[i]](auto const& extensionProperty)
					{
						return strcmp(extensionProperty.extensionName, glfwExtension) == 0;
					}
				))
				{
					throw std::runtime_error("Required extension not supported: " + std::string(requiredExtensions[i]));
				}
			}

			vk::InstanceCreateInfo createInfo
			{
				.pApplicationInfo = &appInfo,
				.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
				.ppEnabledLayerNames = requiredLayers.data(),
				.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
				.ppEnabledExtensionNames = requiredExtensions.data()
			};

			instance = vk::raii::Instance(context, createInfo); // TODO check for errors
		}

		void setupGameObjects()
		{
			gameObjects.emplace_back(GameObject());
			gameObjects.emplace_back(GameObject());
			gameObjects.emplace_back(GameObject());

			gameObjects[0].position = {0.0f, 0.0f, 0.0f};
			gameObjects[0].rotation = {0.0f, 0.0f, 0.0f};
			gameObjects[0].scale = {1.0f, 1.0f, 1.0f};

			gameObjects[1].position = {-2.0f, 0.0f, -1.0f};
			gameObjects[1].rotation = {0.0f, glm::radians(45.0f), 0.0f};
			gameObjects[1].scale = {0.75f, 0.75f, 0.75f};

			gameObjects[2].position = {0.5f, -1.8f, 0.5f};
			gameObjects[2].rotation = {0.0f, glm::radians(-45.0f), 0.0f};
			gameObjects[2].scale = {0.75f, 0.75f, 0.75f};

			for (auto& gameObject : gameObjects)
			{
				gameObject.descriptorSets = descriptor_allocator->allocate(
					*pipeline->descriptor_set_layout(),
					MAX_FRAMES_IN_FLIGHT
				);

				for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
				{
					gameObject.uniformBuffers.emplace_back(UniformBuffer<UniformBufferObject>());

					DescriptorWriter()
						.write(0, gameObject.uniformBuffers[i])
						.write(1, *mesh->textures()[0]) // FIXME only for primitive 0
						.update(gameObject.descriptorSets[i]);
				}
			}
		}

		void framebufferResizeCallback(int , int )
		{
			framebufferResized = true;
		}

		void onFocusEvent(bool focus)
		{
			if (!focus)
			{
				window.block_while_unfocused();
			}
		}

	public:
		VulkanTutorial(Window& window) : window(window)
		{
			u8 max_frames_in_flight = 2;

			// FIXME load time
			setWindowSettings();
			createInstance();
			setupDebugMessenger();

			// FIXME the vulkan instance should be the singleton
			// Device shouldn't be a singleton, it should be
			// accessed through something like Instance::instance().device()
			// either that or make Device hold the instance

			resource_manager = std::make_unique<ResourceManager>();

			// TODO make an overarching base class for render components, which has is_valid() method
			if (!window.create_surface(instance)) { throw std::runtime_error("failed to create window surface!"); }

			Device::create(instance, *window.surface());
			if (!Device::instance().is_valid()) { throw std::runtime_error("failed to create device!"); }

			swapchain = std::make_unique<Swapchain>(window);
			if (!swapchain->is_valid()) { throw std::runtime_error("failed to create swapchain!"); }

			pipeline = std::make_unique<Pipeline>(*resource_manager, *swapchain);
			if (!pipeline->is_valid()) { throw std::runtime_error("failed to create pipeline!"); }

			ResourceHandle<GltfFile> gltf_file = resource_manager->load<GltfFile>(MODEL_PATH);
			mesh = resource_manager->load<Mesh>(MODEL_PATH, *resource_manager, std::move(gltf_file), 0); // FIXME only mesh 0
			if (!mesh) { throw std::runtime_error("failed to load mesh!"); } // FIXME if this errors where it was erroring, the program freaks out

			descriptor_allocator = std::make_unique<DescriptorAllocator>(
				MAX_OBJECTS * max_frames_in_flight,
				*pipeline
			);

			setupGameObjects();

			renderer = std::make_unique<Renderer>(max_frames_in_flight);
			if (!renderer->is_valid()) { throw std::runtime_error("failed to create renderer!"); }
		}

		~VulkanTutorial()
		{
			gameObjects.clear();

			surface = window.take_surface(); // FIXME

			// FIXME
			descriptor_allocator = nullptr;
			presentCompleteSemaphores.clear();
			renderFinishedSemaphores.clear();
			inFlightFences.clear();
			mesh = nullptr;
			pipeline = nullptr;
			swapchain = nullptr;
			resource_manager = nullptr;
			Device::release(); // FIXME not very clean

			// window.destroy_surface();
		}

		void run()
		{
			while (!glfwWindowShouldClose(window.get_handle()))
			{
				glfwPollEvents();
				renderer->draw();
			}

			Device::instance().logical().waitIdle();
		}
	};
}
