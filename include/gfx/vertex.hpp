#pragma once

#include <vulkan/vulkan_raii.hpp>
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct Vertex
	{
		glm::vec3 pos;
		glm::vec3 normal;
		glm::vec3 color;
		glm::vec2 uv;
		//
		// bool operator==(const Vertex& other) const
		// {
		// 	// change to memcmp?
		// 	return
		// 		pos == other.pos &&
		// 		color == other.color &&
		// 		uv == other.uv;
		// }
	};
}
