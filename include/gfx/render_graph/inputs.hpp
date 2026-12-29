#pragma once

#include "gfx/render_graph/render_data.hpp"
#include "gfx/render_graph/render_target.hpp"
#include <string>
#include <unordered_map>
#include <variant>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	using Inputs = std::unordered_map<std::string, std::variant<RenderData, RenderTarget>>;
	using DrawInputs = std::unordered_map<std::string, std::variant<RenderData>>;
}
