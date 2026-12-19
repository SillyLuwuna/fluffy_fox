#include <fluff/events.hpp>

#include "gfx/window.hpp"
#include "core/log.hpp"

using namespace fluffy_fox::gfx;

Window::Window(const std::string& name, i32 width, i32 height) :
	width_(width),
	height_(height),
	window_(nullptr),
	waiting_for_focus_(false)
{
	glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11); // FIXME remove this line, for renderdoc
	if (!glfwInit())
	{
		log::fatal("could not initialize glfw");
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	window_ = glfwCreateWindow(width, height, name.c_str(), nullptr, nullptr);
	if (!window_)
	{
		glfwTerminate();
		log::fatal("could not create window");
	}

	setup_events();
}

void Window::setup_events()
{
	glfwSetWindowUserPointer(window_, this);

	glfwSetFramebufferSizeCallback(window_, resize_callback);
	glfwSetWindowFocusCallback(window_, focus_callback);

	// glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	if (glfwRawMouseMotionSupported())
	{
		log::info("using raw mouse input");
		glfwSetInputMode(window_, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}
	glfwSetKeyCallback(window_, key_callback);
	glfwSetCursorEnterCallback(window_, cursor_enter_callback);
	glfwSetCursorPosCallback(window_, cursor_position_callback);
	glfwSetMouseButtonCallback(window_, mouse_button_callback);
	glfwSetScrollCallback(window_, scroll_callback);
}

void Window::resize_callback(GLFWwindow* window_ptr, i32 width, i32 height)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.resize_event_.invoke(width, height);
}

void Window::focus_callback(GLFWwindow* window_ptr, i32 focused)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));

	window.waiting_for_focus_ = false;
	window.focus_event_.invoke(focused);
}

void Window::key_callback(GLFWwindow* window_ptr, i32 key, i32, i32 action, i32)
{
	if (action == GLFW_REPEAT) return;

	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.key_pressed_event_.invoke({
		.key_code = input::key_code_from_glfw_id(key),
		.pressed = (action == GLFW_PRESS)
	});
}

void Window::cursor_enter_callback(GLFWwindow* window_ptr, int entered)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.cursor_enter_event_.invoke(entered);
}

void Window::cursor_position_callback(GLFWwindow* window_ptr, double xpos, double ypos)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.cursor_move_event_.invoke(xpos, ypos);
}

void Window::mouse_button_callback(GLFWwindow* window_ptr, i32 button, i32 action, i32)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.cursor_key_pressed_event_.invoke({
		.key_code = input::cursor_key_code_from_glfw_id(button),
		.pressed = (action == GLFW_PRESS)
	});
}

void Window::scroll_callback(GLFWwindow* window_ptr, double xoffset, double yoffset)
{
	Window& window = *reinterpret_cast<Window*>(glfwGetWindowUserPointer(window_ptr));
	window.scroll_event_.invoke(xoffset, yoffset);
}

Window::~Window()
{
	glfwDestroyWindow(window_);
	glfwTerminate();
}

Window::Window(Window&& other) :
	width_(other.width_),
	height_(other.height_),
	window_(other.window_),
	resize_event_(std::move(other.resize_event_)),
	focus_event_(std::move(other.focus_event_)),
	waiting_for_focus_(other.waiting_for_focus_)
{
	other.window_ = nullptr;
}

Window& Window::operator=(Window&& other)
{
	width_ = other.width_;
	height_ = other.height_;
	window_ = other.window_;
	resize_event_ = std::move(other.resize_event_);
	focus_event_ = std::move(other.focus_event_);
	waiting_for_focus_ = other.waiting_for_focus_;

	other.window_ = nullptr;

	return *this;
}

void Window::start_event_loop()
{
	while (!glfwWindowShouldClose(window_))
	{
		glfwPollEvents();
	}

	log::info("closing window");
}

void Window::block_while_minimized()
{
	i32 width = 0;
	i32 height = 0;
	glfwGetFramebufferSize(window_, &width, &height);

	while (width == 0 || height == 0)
	{
		glfwWaitEvents();
		glfwGetFramebufferSize(window_, &width, &height);
	}
}

void Window::block_while_unfocused()
{
	waiting_for_focus_ = true;
	while (waiting_for_focus_)
	{
		glfwWaitEvents();
	}
	// if (!waiting_for_focus)
}

std::vector<std::string> Window::get_required_extensions()
{
	u32 glfw_extension_count = 0;
	const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);

	std::vector<std::string> required_extensions;

	for (u32 i = 0; i < glfw_extension_count; i++)
	{
		required_extensions.emplace_back(glfw_extensions[i]);
	}

	return required_extensions;
}

// returns nullptr when surface
vk::raii::SurfaceKHR Window::create_surface(Instance& vulkan_instance)
{
	VkSurfaceKHR surface;
	bool success = glfwCreateWindowSurface(*vulkan_instance.instance(), window_, nullptr, &surface) == 0;

	if (!success)
	{
		log::fatal("Window: could not create surface");
	}

	return vk::raii::SurfaceKHR(vulkan_instance.instance(), surface);
}

bool Window::should_close() const
{
	return glfwWindowShouldClose(window_);
}

void Window::poll_events() const
{
	glfwPollEvents();
}

std::pair<i32, i32> Window::framebuffer_size() const
{
	i32 width, height;
	glfwGetFramebufferSize(window_, &width, &height);
	return { width, height };
}

void Window::set_cursor_mode(input::CursorMode mode)
{
	glfwSetInputMode(window_, GLFW_CURSOR, input::cursor_mode_glfw_id(mode));
}
