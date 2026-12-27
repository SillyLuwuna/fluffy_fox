#pragma once

#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace fluffy_fox::gfx
{
	struct DirectionalLight
	{
		alignas(16) glm::vec3 direction;
		alignas(16) glm::vec3 color;
		float intensity;
	};
}
