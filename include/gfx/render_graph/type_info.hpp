#pragma once

#include <fluff/types.hpp>
#include <glm/glm.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	enum class Scalar : u8
	{
		Float,
		Int,
		Uint,
		Bool
	};

	struct TypeInfo
	{
		Scalar scalar;
		u32 width; // bits
		u32 rows;
		u32 cols;

		bool operator==(const TypeInfo&) const = default;
	};

	template<class T> constexpr TypeInfo type_id_of();

	template<> constexpr TypeInfo type_id_of<float>() { return {Scalar::Float, 32, 1, 1}; }
	template<> constexpr TypeInfo type_id_of<glm::vec2>() { return {Scalar::Float, 32, 2, 1}; }
	// TODO continue...
	// TODO get TypeInfo from shader reflection
}
