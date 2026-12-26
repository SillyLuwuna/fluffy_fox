#pragma once

#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx::ui
{
	struct Vertex
	{
		glm::vec2 pos;
		glm::vec2 uv;
		i32 page;
	};
}
