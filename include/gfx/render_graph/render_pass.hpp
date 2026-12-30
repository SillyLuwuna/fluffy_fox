#pragma once

#include "gfx/render_graph/inputs.hpp"
#include "gfx/resources/shader.hpp"
#include "gfx/world/mesh.hpp"

#include <fluff/types.hpp>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct RenderDraw
	{
		const Mesh* mesh;
		ResourceHandle<Shader> shader;
		DrawInputs inputs;
	};

	class RenderPass
	{
	private:
		friend class RenderGraph;

		std::string name_;
		std::optional<RenderTarget> color_target_;
		std::optional<glm::vec4> color_clear_color_;
		std::optional<RenderTarget> depth_target_;
		std::optional<float> depth_clear_color_;
		vk::SampleCountFlagBits msaa_samples_ = vk::SampleCountFlagBits::e1;
		Inputs inputs_;
		std::vector<RenderDraw> draws_;
		DrawInputs curr_draw_inputs_;
	
		static vk::SampleCountFlagBits get_sample_count(u32 msaa_samples);

	public:
		RenderPass(std::string name);

		bool validate();

		bool has_output_to(const RenderPass& other) const;

		// TODO take as input graph.screen() as target
		RenderPass& color(RenderTarget target, std::optional<glm::vec4> clear_color = std::nullopt);
		RenderPass& depth(RenderTarget target, std::optional<float> clear_depth = std::nullopt);
		RenderPass& depth(float clear_depth);
		RenderPass& msaa(u32 sample_count); // FIXME the RenderPass should be immutable after creation
		RenderPass& set(std::string var_name, RenderData data);
		RenderPass& draw(const Mesh& mesh, ResourceHandle<Shader>& shader);
	};
}
