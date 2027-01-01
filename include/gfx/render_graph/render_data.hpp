#pragma once

#include "gfx/render_graph/type_info.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct RenderData
	{
		std::vector<std::byte> bytes;
		TypeInfo type;
	};
}
