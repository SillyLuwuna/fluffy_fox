#include "core/log.hpp"
#include <spdlog/spdlog.h>

using namespace fluffy_fox;

void log::fatal(std::string_view message)
{
	spdlog::critical(message);
	std::abort();
}

void log::error(std::string_view message)
{
	spdlog::error(message);
}

void log::warn(std::string_view message)
{
	spdlog::warn(message);
}

void log::info(std::string_view message)
{
	spdlog::info(message);
}
