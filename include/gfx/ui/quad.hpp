#pragma once

#include "gfx/device.hpp"
#include "gfx/gpu/gpu_buffer.hpp"
#include "gfx/ui/vertex.hpp"
#include "vulkan/vulkan.hpp"
#include <glm/glm.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx::ui
{
	constexpr std::array<glm::vec2, 6> make_quad(float x, float y, float w, float h)
	{
		float x_w = x + w;
		float y_h = y - h;
		return {{
			{x, y},
			{x, y_h},
			{x_w, y},
			{x_w, y},
			{x, y_h},
			{x_w, y_h},
		}};
	}

	struct QuadFrame
	{
		mutable GpuBuffer vertex_buffer;
		mutable bool vertex_dirty;
	};

	class Quad
	{
	private:
		const Device& device_;
		u8 frames_in_flight_;

		std::vector<ui::Vertex> mesh_;
		std::vector<QuadFrame> frames_;

		std::vector<ui::Vertex> create_mesh(glm::vec2 top_left, glm::vec2 bottom_right) const;
		std::vector<QuadFrame> init_frames() const;

	public:
		Quad(
			const Device& device,
			u8 frames_in_flight,
			glm::vec2 top_left,
			glm::vec2 bottom_right
		);

		const GpuBuffer& vertex_buffer(u8 frame) const;
		constexpr u64 vertex_count() const { return 6; }
	};
}

