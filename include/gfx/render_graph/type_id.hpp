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

	struct TypeId
	{
		Scalar scalar;
		u32 width; // bits
		u32 rows;
		u32 cols;

		bool operator==(const TypeId&) const = default;
	};

	template<class T> constexpr TypeId type_id_of();

	template<> constexpr TypeId type_id_of<float>() { return {Scalar::Float, 32, 1, 1}; }
	template<> constexpr TypeId type_id_of<glm::vec2>() { return {Scalar::Float, 32, 2, 1}; }
	// TODO continue...
	// TODO get TypeId from shader reflection
}
