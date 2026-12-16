#pragma once

#include "rendering/window.hpp"
#include "rendering/command.hpp"
#include "rendering/instance.hpp"
#include "rendering/pipeline.hpp"
#include "rendering/swapchain.hpp"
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

		Window window_;
		Instance instance_;
		Swapchain swapchain_;
		Pipeline pipeline_;

		std::vector<Command> commands_;
		std::vector<vk::raii::Semaphore> present_complete_semaphores_;
		std::vector<vk::raii::Semaphore> render_finished_semaphores_;
		std::vector<vk::raii::Fence> in_flight_fences_;

		bool framebuffer_resized_;

		Pipeline create_pipeline(Swapchain& swapchain) const;
		std::vector<Command> create_commands(u8 max_frames_in_flight) const;
		std::vector<vk::raii::Semaphore> create_present_complete_semaphores(u64 swapchain_image_count);
		std::vector<vk::raii::Semaphore> create_render_finished_semaphores(u8 max_frames_in_flight);
		std::vector<vk::raii::Fence> create_in_flight_fences(u8 max_frames_in_flight);

		void recreate_swapchain();
		void record_command_buffer(u64 image_index);
		void update_uniform_buffers();
		void set_window_settings();

		void on_window_resize(i32, i32);
		void on_window_focus(bool focus);

	public:
		Renderer(
			Window&& window,
			const std::string& app_name,
			Instance::Version version,
			u8 max_frames_in_flight,
			bool enable_validation_layers = false
		);
		~Renderer();

		static Instance::Version make_version(u32 major, u32 minor, u32 patch);

		void draw();
	};
}
