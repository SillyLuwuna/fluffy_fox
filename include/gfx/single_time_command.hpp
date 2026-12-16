#pragma once

#include "gfx/command.hpp"
#include "gfx/device.hpp"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class SingleTimeCommand : public Command
	{
	// PERF use a separate command pool for these short-lived buffers, for optimizations.
	// vk::CommandPoolCreateFlagBits::eTransient would be needed in command pool generation, in that case.
	// PERF we can use vk::raii::waitForFences instead if we want to schedule multiple transfers simultaneously
	public:
		SingleTimeCommand(const Device& device) : Command(device, device.single_time_commands_command_pool())
		{

			vk::CommandBufferBeginInfo begin_info {
				.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
			};
			command_buffer_.begin(begin_info);
		}

		void submit()
		{
			command_buffer_.end();

			vk::SubmitInfo submit_info {
				.commandBufferCount = 1,
				.pCommandBuffers = &*command_buffer_
			};

			device_.single_time_commands().submit(submit_info, nullptr);
			// FIXME might not be the best idea to wait idle on every command...
			device_.single_time_commands().waitIdle();
		}
	};
}
