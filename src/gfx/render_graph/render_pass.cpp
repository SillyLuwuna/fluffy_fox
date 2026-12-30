#include "gfx/render_graph/render_pass.hpp"

namespace fluffy_fox::gfx
{

RenderPass::RenderPass(std::string name) :
	name_(std::move(name))
{ }

bool RenderPass::validate()
{
	if (!color_target_.has_value() && !depth_target_.has_value())
	{
		log::error("RenderGraph: render pass has neither a color or depth target");
		return false;
	}

	return true;
}

bool RenderPass::has_output_to(const RenderPass& other) const
{
	for (const auto& [name, value] : other.inputs_)
	{
		const RenderTarget* target = std::get_if<RenderTarget>(&value);
		if (target && (color_target_ == *target || depth_target_ == *target))
		{
			return true;
		}
	}
	return false;
}

// TODO take as input graph.screen() as target
RenderPass& RenderPass::color(RenderTarget target, std::optional<glm::vec4> clear_color)
{
	// TODO check if it is already set and warn
	// TODO if clear_color is std::nullopt, eLoad instead of eClear
	color_target_ = target;
	color_clear_color_ = clear_color;

	return *this;
}

RenderPass& RenderPass::depth(RenderTarget target, std::optional<float> clear_depth)
{
	// TODO check if it is already set and warn
	// TODO if clear_color is std::nullopt, eLoad instead of eClear
	depth_target_ = target;
	depth_clear_color_ = clear_depth;

	return *this;
}

RenderPass& RenderPass::depth(float clear_depth)
{
	// TODO check if it is already set and warn
	
	depth_target_ = std::nullopt;
	depth_clear_color_ = clear_depth;

	// TODO make a depth target

	return *this;
}

vk::SampleCountFlagBits RenderPass::get_sample_count(u32 msaa_samples)
{
	if (msaa_samples == 1) return vk::SampleCountFlagBits::e1;
	else if (msaa_samples == 2) return vk::SampleCountFlagBits::e2;
	else if (msaa_samples == 4) return vk::SampleCountFlagBits::e4;
	else if (msaa_samples == 8) return vk::SampleCountFlagBits::e8;
	else if (msaa_samples == 16) return vk::SampleCountFlagBits::e16;
	else if (msaa_samples == 32) return vk::SampleCountFlagBits::e32;
	else if (msaa_samples == 64) return vk::SampleCountFlagBits::e64;

	log::fatal("RenderGraph: unknown sample count: " + std::to_string(msaa_samples));
}

RenderPass& RenderPass::msaa(u32 sample_count)
{
	// TODO check if it is already set and warn
	// TODO validate if power of 2 up to 64
	// TODO validate if PC supports it
	msaa_samples_ = get_sample_count(sample_count);

	return *this;
}

RenderPass& RenderPass::set(std::string var_name, RenderData data)
{
	curr_draw_inputs_[var_name] = data;

	return *this;
}

RenderPass& RenderPass::draw(const Mesh& mesh, ResourceHandle<Shader>& shader)
{
	// TODO instead of Mesh, generic way to pass vertexes
	draws_.emplace_back<RenderDraw>({
		.mesh = &mesh,
		.shader = shader,
		.inputs = std::move(curr_draw_inputs_)
	});

	curr_draw_inputs_.clear();

	return *this;
}

}
