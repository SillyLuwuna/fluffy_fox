#pragma once

#include "gfx/descriptor_allocator.hpp"
#include "gfx/device.hpp"
#include "gfx/ui/material.hpp"
#include "gfx/ui/quad.hpp"
#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx::ui
{
	class Rect
	{
	private:
		std::shared_ptr<ui::Material> material_;
		std::shared_ptr<Quad> quad_;
		float width_;
		float height_;

	public:
		Rect(
			const Device& device,
			DescriptorAllocator& allocator,
			u32 frames_in_flight,
			const std::string& texture_path,
			float width,
			float height
		);

		constexpr std::shared_ptr<const Quad> quad() const { return quad_; }
		constexpr std::shared_ptr<const ui::Material> material() const { return material_; }

		constexpr std::shared_ptr<Quad> quad() { return quad_; }
		constexpr std::shared_ptr<ui::Material> material() { return material_; }

		constexpr float width() const { return width_; }
		constexpr float height() const { return height_; }
	};
}

