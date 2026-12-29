#pragma once

#include "gfx/render_graph/type_id.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct RenderData
	{
		std::vector<std::byte> bytes;
		TypeId type;
	};
}
