#include "input/cursor_mode.hpp"

using namespace fluffy_fox;

const char* input::cursor_mode_name(input::CursorMode mode)
{
	switch (mode)
	{
		case (CursorMode::normal):
			return "normal";
		case (CursorMode::hidden):
			return "hidden";
		case (CursorMode::captured):
			return "captured";
		case (CursorMode::endless):
			return "endless";
	}

	return "unknown";
}
