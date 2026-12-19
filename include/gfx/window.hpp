#pragma once

#include "gfx/instance.hpp"
#include "input/input_data.hpp"
#include "input/cursor_mode.hpp"
#include <fluff/events.hpp>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <GLFW/glfw3.h>
#include <string>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	class Window
	{
	private:
		i32 width_;
		i32 height_;
		GLFWwindow* window_;

		fluff::Event<i32, i32> resize_event_;
		fluff::Event<bool> focus_event_;
		fluff::Event<input::KeyInput> key_pressed_event_;
		fluff::Event<bool> cursor_enter_event_;
		fluff::Event<double, double> cursor_move_event_;
		fluff::Event<input::CursorKeyInput> cursor_key_pressed_event_;
		fluff::Event<double, double> scroll_event_;

		bool waiting_for_focus_;

		void setup_events();
		static void resize_callback(GLFWwindow* window_ptr, i32 width, i32 height);
		static void focus_callback(GLFWwindow* window_ptr, i32 focused);
		static void key_callback(GLFWwindow* window_ptr, i32 key, i32 scancode, i32 action, i32 mods);
		static void cursor_enter_callback(GLFWwindow* window_ptr, int entered);
		static void cursor_position_callback(GLFWwindow* window_ptr, double xpos, double ypos);
		static void mouse_button_callback(GLFWwindow* window_ptr, i32 button, i32 action, i32 mods);
		static void scroll_callback(GLFWwindow* window_ptr, double xoffset, double yoffset);

	public:
		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

		Window(const std::string& name, i32 width, i32 height);
		~Window();

		Window(Window&&);
		Window& operator=(Window&&);

		inline GLFWwindow* get_handle() const { return window_; }
		inline i32 width() const { return width_; }
		inline i32 height() const { return height_; }

		void start_event_loop();

		inline fluff::Event<i32, i32>& resize_event() { return resize_event_; }
		inline fluff::Event<bool>& focus_event() { return focus_event_; }
		inline fluff::Event<input::KeyInput>& key_pressed_event() { return key_pressed_event_; }
		inline fluff::Event<bool>& cursor_enter_event() { return cursor_enter_event_; }
		inline fluff::Event<double, double>& cursor_move_event() { return cursor_move_event_; }
		inline fluff::Event<input::CursorKeyInput>& cursor_key_pressed_event() { return cursor_key_pressed_event_; }
		inline fluff::Event<double, double>& scroll_event() { return scroll_event_; }

		void block_while_minimized();
		void block_while_unfocused();

		static std::vector<std::string> get_required_extensions();

		vk::raii::SurfaceKHR create_surface(Instance& vulkan_instance);

		bool should_close() const;
		void poll_events() const;

		void set_cursor_mode(input::CursorMode mode);

		// width and height
		std::pair<i32, i32> framebuffer_size() const;
	};
}
