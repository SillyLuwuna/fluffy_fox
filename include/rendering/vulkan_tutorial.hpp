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

#include "rendering/window.hpp"
#include "rendering/device.hpp"
#include "rendering/uniform_buffer.hpp"
#include "rendering/descriptor_writer.hpp"
#include "rendering/descriptor_allocator.hpp"
#include "rendering/renderer.hpp"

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
		ResourceHandle<Mesh> mesh;
		std::unique_ptr<DescriptorAllocator> descriptor_allocator;
		std::unique_ptr<Renderer> renderer;

		std::vector<GameObject> gameObjects;

		void setupGameObjects()
		{
		}

	public:
		VulkanTutorial(Window&& window)
		{
			u8 max_frames_in_flight = 2;
			bool validation_layers = true;

			renderer = std::make_unique<Renderer>(
				std::move(window),
				"demo",
				Renderer::make_version(0, 1, 0),
				max_frames_in_flight,
				validation_layers
			);

			ResourceHandle<GltfFile> gltf_file = resource_manager->load<GltfFile>(MODEL_PATH);
			mesh = resource_manager->load<Mesh>(MODEL_PATH, *resource_manager, std::move(gltf_file), 0); // FIXME only mesh 0
			if (!mesh) { throw std::runtime_error("failed to load mesh!"); } // FIXME if this errors where it was erroring, the program freaks out

			descriptor_allocator = std::make_unique<DescriptorAllocator>(
				MAX_OBJECTS * max_frames_in_flight,
				*pipeline
			);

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
					max_frames_in_flight
				);

				for (size_t i = 0; i < max_frames_in_flight; i++)
				{
					gameObject.uniformBuffers.emplace_back(UniformBuffer<UniformBufferObject>());

					DescriptorWriter()
						.write(0, gameObject.uniformBuffers[i])
						.write(1, *mesh->textures()[0]) // FIXME only for primitive 0
						.update(gameObject.descriptorSets[i]);
				}
			}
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
