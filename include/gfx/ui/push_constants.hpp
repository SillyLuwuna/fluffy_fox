#pragma once

#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx::ui
{
	struct PushConstants
	{
		glm::mat3x2 model;
		glm::vec2 screen_size;
	};
}
