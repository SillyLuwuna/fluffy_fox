#pragma once

#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct UIVertex
	{
		glm::vec2 pos;
		glm::vec2 uv;
		u32 page;
	};
}
