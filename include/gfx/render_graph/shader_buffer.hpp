#pragma once

#include "gfx/render_graph/render_data.hpp"
#include "gfx/render_graph/type_id.hpp"
#include "vulkan/vulkan.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class ShaderBuffer
	{
	private:
		vk::DescriptorSet descriptor_set_;
		GpuMemory gpu_memory_;
		bool persistent_;
		std::vector<u64> dirty_;
		std::vector<TypeId> types_;
		std::vector<RenderData> replica_;

	public:
	};
}
