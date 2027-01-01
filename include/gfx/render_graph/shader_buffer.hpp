#pragma once

#include "vulkan/vulkan.hpp"
#include "gfx/render_graph/shader_binding.hpp"

#include <fluff/containers/bit_array.hpp>
#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class RenderGraph;

	class ShaderBuffer
	{
	private:
		RenderGraph* owner_;
		ShaderSetFrameKey key_;
		std::vector<u8>& cpu_memory_;

	public:
		ShaderBuffer(
			RenderGraph* owner,
			ShaderSetFrameKey key,
			std::vector<u8>& cpu_memory
		) :
			owner_(owner),
			key_(std::move(key)),
			cpu_memory_(cpu_memory)
		{ }
	};

	// on buffer.set(Buffer), check if the buffer size fits the target shader buffer
	// including all array members. Create automatically then?

	// on buffer.set(Image), detect format automatically?

	// create image views

	// compile() should make the descriptor sets (for all frames, or single if is_persistent)
	// however, the layout is in the shader

	// on destructor, free from owner
}

#include "gfx/render_graph/render_graph.hpp"

namespace fluffy_fox::gfx
{
}
