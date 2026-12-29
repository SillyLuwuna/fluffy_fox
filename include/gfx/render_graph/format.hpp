#pragma once

#include "vulkan/vulkan.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	enum class Format : u32
	{
		Depth32 = static_cast<u32>(vk::Format::eD32Sfloat),
		RGBA8 = static_cast<u32>(vk::Format::eR8G8B8A8Srgb),
		RGB8 = static_cast<u32>(vk::Format::eR8G8B8Srgb),
		RG8 = static_cast<u32>(vk::Format::eR8G8Srgb),
		R8 = static_cast<u32>(vk::Format::eR8Srgb),
	};
}
