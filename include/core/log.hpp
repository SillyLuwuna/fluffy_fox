#pragma once

#include <string_view>

namespace fluffy_fox::log
{
	[[noreturn]] void fatal(std::string_view message);
	void error(std::string_view message);
	void warn(std::string_view message);
	void info(std::string_view message);
}
