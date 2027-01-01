#pragma once

#include "gfx/gpu/gpu2.hpp"
#include "gfx/command.hpp"
#include "gfx/pipeline.hpp"
#include "gfx/render_graph/format.hpp"
#include "gfx/render_graph/render_pass.hpp"
#include "gfx/render_graph/shader_binding.hpp"
#include "gfx/render_graph/shader_buffer.hpp"
#include "gfx/render_graph/shader_set.hpp"
#include "gfx/swapchain.hpp"
#include "vulkan/vulkan.hpp"
#include <glm/glm.hpp>
#include <string>

#include <fluff/types.hpp>
#include <vector>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct FrameData
	{
		vk::raii::Fence in_flight_fence;
		vk::raii::Semaphore present_complete_semaphore;
		Command command;
	};

	enum class AttachmentType : u8
	{
		Color,
		Depth,
		DepthDiscard
	};

	class RenderGraph
	{
	private:
		u32 frames_in_flight_;

		Window& window_;
		vk::raii::SurfaceKHR& surface_;
		const Device& device_;
		Swapchain& swapchain_;
		Gpu2 gpu_;

		std::vector<GpuImage> target_images_;
		std::vector<RenderTargetNode> targets_;
		RenderTarget swapchain_target_;

		std::vector<std::unique_ptr<RenderPass>> passes_; // Pass& stays valid
		std::vector<RenderPass*> order_;

		Inputs globals_;

		std::vector<vk::raii::Semaphore> render_finished_semaphores_;

		std::unordered_map<PipelineOpts, Pipeline> pipelines_; // TODO pipeline aren't being removed when they stop being used
		std::unordered_map<ShaderSetFrameKey, ShaderSet> persistent_sets_;
		std::unordered_map<ShaderSetFrameKey, std::vector<ShaderSet>> frame_sets_;
		std::unordered_map<ShaderSetFrameKey, std::vector<u8>> cpu_memory_;

		std::vector<FrameData> frames_;
		u32 curr_frame_;
		u32 curr_swapchain_image_;

		bool topological_sort(
			std::vector<u32>& dependency_counts,
			const std::vector<std::vector<u32>>& pass_dependents
		);

		RenderTarget create_swapchain_target();

		void add_usage_flags(const RenderPass& pass);
		void create_images(const RenderPass& pass);

		bool is_drawing_to_screen();
		bool acquire_next_swapchain_image(FrameData& frame);
		static std::vector<vk::raii::Semaphore> create_render_finished_semaphores(
			const Device& device,
			u64 swapchain_image_count
		);
		void recreate_swapchain();
		bool wait_fence(const FrameData& frame);
		void reset_fence(const FrameData& frame);
		FrameData& get_curr_frame();
		void next_frame();
		bool draw_to_screen(FrameData& frame);
		void record_command(FrameData& frame);
		GpuImage& msaa_image(
			RenderTargetNode& node,
			bool is_color,
			vk::SampleCountFlagBits msaa_samples
		);
		std::optional<vk::RenderingAttachmentInfo> attachment_info(
			std::unordered_set<u32>& seen_targets,
			Command& cmd,
			RenderPass& pass,
			AttachmentType type
		);

		ShaderResource make_empty_shader_resource(const ShaderTypeInfo& binding_info) const;
		ShaderSet create_shader_set(
			ResourceHandle<Shader>& shader,
			u64 set,
			bool persistent
		) const;

	public:
		RenderGraph(
			Window& window,
			vk::raii::SurfaceKHR& surface,
			Swapchain& swapchain,
			const Device& device,
			u32 frames_in_flight
		);

		RenderPass& pass(std::string name);

		RenderTarget target(std::string name, vk::Extent2D size, Format format);
		RenderTarget screen();

		ShaderBuffer allocate(ResourceHandle<Shader> shader, u64 set, bool persistent);

		bool compile();
		void execute();

		// TODO (not related to this class) Texture should ask for mip levels
		// TODO persistent (not per frame) storage
		// TODO instead of writing every uniform buffer every time,
		// give out a handle as requested for each value, and every time
		// that value changes, set all frames of that value to dirty
		// then change that value for each frame (on execute()) if dirty
		// keep a vector/set of variables that have to change because they're
		// dirty
		// TODO what if a pass won't be used anymore? not being destroyed
	};

}
