#pragma once

// #define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
// #include <vulkan/vulkan_raii.hpp>
//
// #include <fluff/types.hpp>
// using namespace fluff::types;

#include <glm/glm.hpp>


namespace fluffy_fox::gfx
{
	struct Transform
	{
		alignas(16) glm::vec3 position;
		alignas(16) glm::vec3 rotation;
		alignas(16) glm::vec3 scale;
	};
}
