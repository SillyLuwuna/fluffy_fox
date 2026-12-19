#include <GLFW/glfw3.h>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::input
{
	enum class CursorMode : i32
	{
		normal = GLFW_CURSOR_NORMAL,
		hidden = GLFW_CURSOR_HIDDEN,
		captured = GLFW_CURSOR_CAPTURED,
		endless = GLFW_CURSOR_DISABLED,
	};

	constexpr CursorMode cursor_mode_from_glfw_id(i32 glfw_mode) { return (CursorMode)glfw_mode; }
	constexpr i32 cursor_mode_glfw_id(CursorMode mode) { return (i32)mode; }
	const char* cursor_mode_name(CursorMode mode);
}
