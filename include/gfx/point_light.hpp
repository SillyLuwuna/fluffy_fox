#pragma once

#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace fluffy_fox::gfx
{
	struct PointLight
	{
		alignas(16) glm::vec3 pos;
		alignas(16) glm::vec3 color;
		glm::float32 intensity;
		float padding = 0;
	};
}
