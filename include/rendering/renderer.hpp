#pragma once

#include "rendering/command.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
#include <vector>

using namespace fluff::types;


namespace fluffy_fox::rendering
{
	class Renderer
	{
	private:
		u8 max_frames_in_flight_;
		u8 curr_frame_;
		std::vector<Command> commands_;
		std::vector<vk::raii::Semaphore> present_complete_semaphores_;
		std::vector<vk::raii::Semaphore> render_finished_semaphores_;
		std::vector<vk::raii::Fence> in_flight_fences_;

		std::vector<Command> create_commands(u8 max_frames_in_flight) const;
		std::vector<vk::raii::Semaphore> create_present_complete_semaphores(u64 swapchain_image_count);
		std::vector<vk::raii::Semaphore> create_render_finished_semaphores(u8 max_frames_in_flight);
		std::vector<vk::raii::Fence> create_in_flight_fences(u8 max_frames_in_flight);

		bool recreate_swapchain();
		void record_command_buffer(u64 image_index);
		void update_uniform_buffers();

	public:
		Renderer(u8 max_frames_in_flight);

		bool is_valid() const;

		bool draw();
	};
}
