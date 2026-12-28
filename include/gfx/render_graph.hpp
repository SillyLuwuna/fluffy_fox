#pragma once

#include "gfx/gpu/gpu_image.hpp"
#include "gfx/resources/shader.hpp"
#include "gfx/world/mesh.hpp"
#include "gfx/gpu/gpu.hpp"
#include <glm/glm.hpp>
#include <optional>
#include <queue>
#include <string>

#include <fluff/types.hpp>
#include <variant>
#include <vector>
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

	struct RenderData
	{
		std::vector<std::byte> bytes;
		TypeId type;
	};

	struct RenderTarget // handle
	{
		u32 id;

		bool operator==(const RenderTarget&) const = default;
	};

	using Inputs = std::unordered_map<std::string, std::variant<RenderData, RenderTarget>>;
	using DrawInputs = std::unordered_map<std::string, std::variant<RenderData>>;

	// TODO think about implementing a size rule instead of absolute size
	// TODO need to recompile if swapchain is reconstructed
	struct RenderTargetNode // internal render_graph struct
	{
		std::string name;
		GpuImage target;
		// TODO usage filled by compile()
		// TODO image, view, memory filled by compile()
		// TODO default layout, stage, access
	};

	struct RenderDraw
	{
		const Mesh* mesh;
		Shader* shader;
		DrawInputs inputs;
	};

	struct RenderPass
	{
		std::string name;
		std::optional<RenderTarget> color_target;
		std::optional<glm::vec4> color_clear_color;
		std::optional<RenderTarget> depth_target;
		std::optional<float> depth_clear_color;
		vk::SampleCountFlagBits msaa_samples = vk::SampleCountFlagBits::e1;
		Inputs inputs;
		std::vector<RenderDraw> draws;

		bool validate()
		{
			if (!color_target.has_value() && !depth_target.has_value())
			{
				log::error("RenderGraph: render pass has neither a color or depth target");
				return false;
			}

			return true;
		}

		bool has_output_to(const RenderPass& other) const
		{
			for (const auto& [name, value] : other.inputs)
			{
				const RenderTarget* target = std::get_if<RenderTarget>(&value);
				if (target && (color_target == *target || depth_target == *target))
				{
					return true;
				}
			}
			return false;
		}

		// TODO take as input graph.screen() as target
		RenderPass& color(RenderTarget target, std::optional<glm::vec4> clear_color = std::nullopt)
		{
			// TODO check if it is already set and warn
			// TODO if clear_color is std::nullopt, eLoad instead of eClear
			color_target = target;
			color_clear_color = clear_color;

			return *this;
		}

		RenderPass& depth(RenderTarget target, std::optional<float> clear_depth = std::nullopt)
		{
			// TODO check if it is already set and warn
			// TODO if clear_color is std::nullopt, eLoad instead of eClear
			depth_target = target;
			depth_clear_color = clear_depth;

			return *this;
		}

		RenderPass& depth(float clear_depth)
		{
			// TODO check if it is already set and warn
			
			depth_target = std::nullopt;
			depth_clear_color = clear_depth;

			// TODO make a depth target

			return *this;
		}

		static vk::SampleCountFlagBits get_sample_count(u32 msaa_samples)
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

		RenderPass& msaa(u32 sample_count)
		{
			// TODO check if it is already set and warn
			// TODO validate if power of 2 up to 64
			// TODO validate if PC supports it
			msaa_samples = get_sample_count(sample_count);

			return *this;
		}
	};

	enum class Format : u32
	{
		Depth32 = static_cast<u32>(vk::Format::eD32Sfloat),
		RGBA8 = static_cast<u32>(vk::Format::eR8G8B8A8Srgb),
		RGB8 = static_cast<u32>(vk::Format::eR8G8B8Srgb),
		RG8 = static_cast<u32>(vk::Format::eR8G8Srgb),
		R8 = static_cast<u32>(vk::Format::eR8Srgb),
	};

	class RenderGraph
	{
	private:
		const Device& device_;
		std::vector<RenderTargetNode> targets_;
		std::vector<std::unique_ptr<RenderPass>> passes_; // Pass& stays valid
		std::vector<RenderPass*> order_;
		Inputs globals_;

		bool topological_sort(
			std::vector<u32>& dependency_counts,
			const std::vector<std::vector<u32>>& pass_dependents
		)
		{
			order_.reserve(passes_.size());

			std::queue<u32> ready;
			for (u32 i = 0; i < dependency_counts.size(); i++)
			{
				if (dependency_counts[i] == 0)
				{
					ready.push(i);
				}
			}

			while(!ready.empty())
			{
				u32 pass = ready.front();
				ready.pop();

				order_.emplace_back(passes_[pass].get());
				for (u32 dependent : pass_dependents[pass])
				{
					dependency_counts[dependent]--;
					if (dependency_counts[dependent] == 0)
					{
						ready.push(dependent);
					}
				}
			}

			if (order_.size() != passes_.size())
			{
				log::error("RenderGraph: compilation error: passes have a dependency cycle");
				return false;
			}

			return true;
		}

		void add_usage_flags(const RenderPass& pass)
		{
			if (pass.color_target)
			{
				GpuImage& target = targets_[pass.color_target->id].target;
				target.usage |= vk::ImageUsageFlagBits::eColorAttachment;
				// TODO add eTransientAttachment if swapchain image (add anyways?)
			}

			if (pass.depth_target)
			{
				GpuImage& target = targets_[pass.depth_target->id].target;
				target.usage |= vk::ImageUsageFlagBits::eDepthStencilAttachment;
			}

			// FIXME inputs got already created, this is too late
			auto input_render_targets = pass.inputs
				| std::views::values
				| std::views::transform([](auto& input) {
					return std::get_if<RenderTarget>(&input);
				})
				| std::views::filter([](const RenderTarget* input_ptr) {
					return input_ptr != nullptr;
				});

			for (const RenderTarget* input_target : input_render_targets)
			{
				// TODO might not be sampled if it's a read/write image?
				GpuImage& target = targets_[input_target->id].target;
				target.usage |= vk::ImageUsageFlagBits::eSampled;
			}
		}

		void create_images(const RenderPass& pass)
		{
			// TODO (not related to this function) Texture should ask for mip levels
			if (pass.color_target)
			{
				// TODO save variables outside of the GpuImage before uploading to gpu
				GpuImage& target = targets_[pass.color_target->id].target;
				target = Gpu::create_image(
					device_,
					target.width,
					target.height,
					1,
					pass.msaa_samples,
					target.format,
					vk::ImageTiling::eOptimal,
					target.usage,
					vk::ImageAspectFlagBits::eColor,
					vk::MemoryPropertyFlagBits::eDeviceLocal
				);
			}

			if (pass.depth_target)
			{
				// TODO save variables outside of the GpuImage before uploading to gpu
				GpuImage& target = targets_[pass.depth_target->id].target;
				target = Gpu::create_image(
					device_,
					target.width,
					target.height,
					1,
					pass.msaa_samples,
					target.format,
					vk::ImageTiling::eOptimal,
					target.usage,
					vk::ImageAspectFlagBits::eDepth,
					vk::MemoryPropertyFlagBits::eDeviceLocal
				);
			}
		}

	public:
		RenderGraph(const Device& device) :
			device_(device)
		{ }

		RenderPass& pass(std::string name)
		{
			RenderPass& pass = *passes_.emplace_back(std::make_unique<RenderPass>());
			pass.name = std::move(name);

			return pass;
		}

		RenderTarget target(std::string name, vk::Extent2D size, Format format)
		{
			GpuImage image = GpuImage::empty();
			image.width = size.width;
			image.height = size.height;
			image.format = static_cast<vk::Format>(format);

			RenderTargetNode target {
				.name = std::move(name),
				.target = std::move(image)
			};

			targets_.emplace_back(std::move(target));

			return {
				.id = static_cast<u32>(targets_.size() - 1)
			};
		}

		bool compile()
		{
			// TODO validate if RenderPass is correct: each shader must
			// have correct depth & color formats

			std::vector<u32> dependency_counts(passes_.size(), 0);
			std::vector<std::vector<u32>> pass_dependents(passes_.size());

			for (u32 i = 0; i < passes_.size(); i++)
			{
				const std::unique_ptr<RenderPass>& pass_a = passes_[i];
				if (!pass_a->validate()) return false;

				for (u32 j = 0; j < passes_.size(); j++)
				{
					const std::unique_ptr<RenderPass>& pass_b = passes_[j];
					if (pass_a == pass_b) continue;
					if (!pass_a->has_output_to(*pass_b)) continue;

					dependency_counts[j]++;
					pass_dependents[i].emplace_back(j);
				}
			}

			if (!topological_sort(dependency_counts, pass_dependents)) return false;

			for (RenderPass* pass : order_)
			{
				add_usage_flags(*pass);
			}

			for (RenderPass* pass : order_)
			{
				create_images(*pass);
			}

			return true;
		}


	};

}
