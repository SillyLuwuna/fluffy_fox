#pragma once

#include "engine/resource_handle.hpp"
#include "gfx/render_graph/shader_binding.hpp"
#include "gfx/resources/shader.hpp"
#include <vector>

#include <vulkan/vulkan.hpp>
#include <fluff/containers.hpp>
#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct ShaderSet
	{
		ResourceHandle<Shader> shader;
		std::vector<ShaderBinding> bindings;
		bool is_persistent;

		bool gpu_dirty; // for the whole thing
		std::vector<fluff::BitArray<u64, 64>> cpu_dirty; // for each binding

		vk::raii::DescriptorSet descriptor_set;
	};
}
