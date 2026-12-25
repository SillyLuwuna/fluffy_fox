#pragma once

#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct UIPushConstants
	{
		glm::mat3x2 model;
		glm::vec2 screen_size;

		// glm::vec2 screen_size;
		// glm::vec2 pos;
		// glm::vec4 color;
		// glm::float32 scale;
	};
}
