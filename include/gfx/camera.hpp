#pragma once

#include <glm/glm.hpp>

namespace fluffy_fox::gfx
{
	struct Camera
	{
		glm::mat4 view;
		glm::mat4 proj;
	};
}
