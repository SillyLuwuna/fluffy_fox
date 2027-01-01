#include "gfx/render_graph/render_graph.hpp"
#include "gfx/gpu/gpu_image2.hpp"
#include "gfx/gpu/gpu.hpp"
#include "gfx/render_graph/shader_set.hpp"
#include <queue>

namespace fluffy_fox::gfx
{

RenderGraph::RenderGraph(
	Window& window,
	vk::raii::SurfaceKHR& surface,
	Swapchain& swapchain,
	const Device& device,
	u32 frames_in_flight
) :
	frames_in_flight_(frames_in_flight),
	window_(window),
	surface_(surface),
	device_(device),
	swapchain_(swapchain),
	targets_(),
	swapchain_target_(create_swapchain_target()),
	render_finished_semaphores_(create_render_finished_semaphores(
		device_,
		swapchain_.images().size()
	)),
	frames_(create_frames()),
	curr_frame_(0)
{ }

RenderTarget RenderGraph::create_swapchain_target()
{
	RenderTargetNode swapchain_node = RenderTargetNode::empty();
	swapchain_node.name = "swapchain";
	targets_.emplace_back(std::move(swapchain_node));

	return { static_cast<u32>(targets_.size() - 1) };
}

bool RenderGraph::topological_sort(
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

void RenderGraph::add_usage_flags(const RenderPass& pass)
{
	if (pass.color_target_)
	{
		targets_[pass.color_target_->id].usage |= vk::ImageUsageFlagBits::eColorAttachment;
		// TODO add eTransientAttachment if swapchain image (add anyways?)
	}

	if (pass.depth_target_)
	{
		targets_[pass.depth_target_->id].usage |= vk::ImageUsageFlagBits::eDepthStencilAttachment;
	}

	// FIXME inputs got already created, this is too late
	auto input_render_targets = pass.inputs_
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
		targets_[input_target->id].usage |= vk::ImageUsageFlagBits::eSampled;
	}
}

void RenderGraph::create_images(const RenderPass& pass)
{
	// TODO when MSAA is enabled, these are the actual written to images. Make intermediate images.
	// TODO when depth isn't given as target but depth testing is enabled, make a depth target.
	// TODO images currently never get destroyed, even if they stop being used as targets
	if (pass.color_target_ && pass.color_target_ != swapchain_target_)
	{
		RenderTargetNode& node = targets_[pass.color_target_->id];

		vk::ImageAspectFlags aspect = vk::ImageAspectFlagBits::eColor;
		GpuImage& target = target_images_.emplace_back(Gpu::create_image(
			device_,
			node.extent.width,
			node.extent.height,
			1,
			// pass.msaa_samples_,
			vk::SampleCountFlagBits::e1, // if msaa, buffer has the samples
			node.format,
			vk::ImageTiling::eOptimal,
			node.usage,
			aspect,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		));

		node.image = *target.image;
		node.view = *target.view;
		node.aspect = aspect;
	}

	if (pass.depth_target_ && pass.depth_target_ != swapchain_target_)
	{
		RenderTargetNode& node = targets_[pass.depth_target_->id];

		vk::ImageAspectFlags aspect = vk::ImageAspectFlagBits::eDepth;
		GpuImage& target = target_images_.emplace_back(Gpu::create_image(
			device_,
			node.extent.width,
			node.extent.height,
			1,
			pass.msaa_samples_,
			node.format,
			vk::ImageTiling::eOptimal,
			node.usage,
			aspect,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		));

		node.image = *target.image;
		node.view = *target.view;
		node.aspect = aspect;
	}
}

RenderPass& RenderGraph::pass(std::string name)
{
	RenderPass& pass = *passes_.emplace_back(std::make_unique<RenderPass>(std::move(name)));

	return pass;
}

RenderTarget RenderGraph::target(std::string name, vk::Extent2D size, Format format)
{
	RenderTargetNode target = RenderTargetNode::empty();
	target.name = std::move(name);
	target.extent = size;
	target.format = static_cast<vk::Format>(format);

	targets_.emplace_back(std::move(target));

	return {
		.id = static_cast<u32>(targets_.size() - 1)
	};
}

RenderTarget RenderGraph::screen()
{
	return swapchain_target_;
}

bool RenderGraph::compile()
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

bool RenderGraph::is_drawing_to_screen()
{
	for (const std::unique_ptr<RenderPass>& pass : passes_)
	{
		if ((pass->color_target_ && pass->color_target_ == swapchain_target_) ||
			(pass->depth_target_ && pass->depth_target_ == swapchain_target_)
		)
		{
			return true;
		}
	}
	return false;
}

std::vector<vk::raii::Semaphore> RenderGraph::create_render_finished_semaphores(
	const Device& device,
	u64 swapchain_image_count
)
{
	std::vector<vk::raii::Semaphore> semaphores;
	semaphores.reserve(swapchain_image_count);

	for (u64 i = 0; i < swapchain_image_count; i++)
	{
		semaphores.emplace_back(device.logical(), vk::SemaphoreCreateInfo());
	}

	return semaphores;
}

void RenderGraph::recreate_swapchain()
{
	log::info("RenderGraph: recreating swapchain");
	window_.block_while_minimized();
	// PERF slow, instead of waiting, just pass the old swapchain as oldSwapchain in the new swapchain
	// and destroy the old swapchain as soon as we're finished using it
	device_.logical().waitIdle();
	swapchain_.recreate(device_, window_.framebuffer_size(), surface_);
	// FIXME give the swapchain image again to the pipeline
	render_finished_semaphores_ = create_render_finished_semaphores(device_, swapchain_.images().size());
}

bool RenderGraph::acquire_next_swapchain_image(FrameData& frame)
{
	auto [result, image_index] = swapchain_.swapchain().acquireNextImage(
		std::numeric_limits<u64>::max(),
		frame.present_complete_semaphore,
		nullptr
	);
	if (result == vk::Result::eErrorOutOfDateKHR)
	{
		recreate_swapchain();
		return false;
	}
	else if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
	{
		log::error("Renderer: could not acquire next swapchain image.");
		return false;
	}

	RenderTargetNode& swapchain_node = targets_[swapchain_target_.id];
	swapchain_node.image = swapchain_.images()[image_index];
	swapchain_node.view = *swapchain_.image_views()[image_index];
	swapchain_node.extent = swapchain_.extent();
	swapchain_node.format = swapchain_.format();
	swapchain_node.layout = vk::ImageLayout::eUndefined;
	swapchain_node.stage = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
	swapchain_node.access = vk::AccessFlagBits2::eNone;

	// TODO would be important to know which images use the screen size, then
	// the sets for those would just be dropped and redone as well.

	curr_swapchain_image_ = image_index;
	return true;
}

bool RenderGraph::wait_fence(const FrameData& frame)
{
	auto fence_result = device_.logical().waitForFences(
		*frame.in_flight_fence,
		true,
		std::numeric_limits<u64>::max()
	);
	if (fence_result != vk::Result::eSuccess)
	{
		log::warn("RenderGraph: error while waiting for fence.");
		return false;
	}

	return true;
}

void RenderGraph::reset_fence(const FrameData& frame)
{
	device_.logical().resetFences(*frame.in_flight_fence);
}

FrameData& RenderGraph::get_curr_frame()
{
	return frames_[curr_frame_];
}

void RenderGraph::next_frame()
{
	curr_frame_ = (curr_frame_ + 1) & frames_in_flight_;
}

bool RenderGraph::draw_to_screen(FrameData& frame)
{
	vk::PipelineStageFlags wait_destination_stage_mask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
	const vk::SubmitInfo submit_info {
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*frame.present_complete_semaphore,
		.pWaitDstStageMask = &wait_destination_stage_mask,
		.commandBufferCount = 1,
		.pCommandBuffers = &*frame.command.command_buffer(),
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &*render_finished_semaphores_[curr_swapchain_image_]
	};

	device_.graphics().submit(submit_info, *frame.in_flight_fence);

	const vk::PresentInfoKHR present_info_khr {
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*render_finished_semaphores_[curr_swapchain_image_],
		.swapchainCount = 1,
		.pSwapchains = &*swapchain_.swapchain(),
		.pImageIndices = &curr_swapchain_image_,
		.pResults = nullptr
	};

	vk::Result result = device_.graphics().presentKHR(present_info_khr);
	if ((result == vk::Result::eSuboptimalKHR) ||
		(result == vk::Result::eErrorOutOfDateKHR))
	{
		recreate_swapchain();
	}
	else if (result != vk::Result::eSuccess)
	{
		log::error("Renderer: error presenting.");
		return false;
	}

	return true;
}

GpuImage& RenderGraph::msaa_image(
	RenderTargetNode& node,
	bool is_color,
	vk::SampleCountFlagBits msaa_samples
)
{
	static constexpr vk::ImageUsageFlags color_usage =
		vk::ImageUsageFlagBits::eTransientAttachment | vk::ImageUsageFlagBits::eColorAttachment;
	static constexpr vk::ImageUsageFlags depth_usage =
		vk::ImageUsageFlagBits::eDepthStencilAttachment;
	static constexpr vk::ImageAspectFlags color_aspect =
		vk::ImageAspectFlagBits::eColor;
	static constexpr vk::ImageAspectFlags depth_aspect =
		vk::ImageAspectFlagBits::eDepth;

	if (!node.msaa_image)
	{
		vk::ImageCreateInfo info {
			.imageType = vk::ImageType::e2D,
			.format = node.format,
			.extent = {node.extent.width, node.extent.height, 1},
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = msaa_samples,
			.tiling = vk::ImageTiling::eOptimal,
			.usage = is_color ? color_usage : depth_usage,
			.sharingMode = vk::SharingMode::eExclusive
		};
		GpuImage2 msaa_image = gpu_.create_image(
			info,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		);
		node.msaa_image = Gpu::create_image(
			device_,
			node.extent.width,
			node.extent.height,
			1,
			msaa_samples,
			node.format,
			vk::ImageTiling::eOptimal,
			is_color ? color_usage : depth_usage,
			is_color ? color_aspect : depth_aspect,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		);
	}

	return *node.msaa_image;
}

std::optional<vk::RenderingAttachmentInfo> RenderGraph::attachment_info(
	std::unordered_set<u32>& seen_targets,
	Command& cmd,
	RenderPass& pass,
	AttachmentType type
)
{
	static constexpr vk::ImageLayout color_layout =
		vk::ImageLayout::eColorAttachmentOptimal;
	static constexpr vk::ImageLayout depth_layout =
		vk::ImageLayout::eDepthAttachmentOptimal;
	static constexpr vk::AccessFlags2 color_access =
		vk::AccessFlagBits2::eColorAttachmentWrite;
	static constexpr vk::AccessFlags2 depth_access =
		vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
	static constexpr vk::PipelineStageFlags2 color_stage =
		vk::PipelineStageFlagBits2::eColorAttachmentOutput;
	static constexpr vk::PipelineStageFlags2 depth_stage =
		vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests;
	static constexpr vk::ImageAspectFlags color_aspect =
		vk::ImageAspectFlagBits::eColor;
	static constexpr vk::ImageAspectFlags depth_aspect =
		vk::ImageAspectFlagBits::eDepth;


	vk::RenderingAttachmentInfo info;
	bool msaa_enabled = pass.msaa_samples_ != vk::SampleCountFlagBits::e1;
	bool is_color = type == AttachmentType::Color;
	bool is_discard = type == AttachmentType::DepthDiscard;

	vk::ImageLayout layout = is_color ? color_layout : depth_layout;
	vk::AccessFlags2 access = is_color ? color_access : depth_access;
	vk::PipelineStageFlags2 stage = is_color ? color_stage : depth_stage;
	vk::ImageAspectFlags aspect = is_color ? color_aspect : depth_aspect;

	std::optional<RenderTarget> maybe_target = (type == AttachmentType::Depth)
		? pass.depth_target_
		: pass.color_target_;

	if (!maybe_target) return std::nullopt;
	if (is_discard && !pass.depth_clear_color_) return std::nullopt;

	RenderTarget& target = *maybe_target;
	RenderTargetNode& node = targets_[target.id]; 

	GpuImage* msaa_copy = nullptr;
	if (is_discard && !node.discard_depth_buffer_cache)
	{
		node.discard_depth_buffer_cache = Gpu::create_image(
			device_,
			node.extent.width,
			node.extent.height,
			1,
			pass.msaa_samples_,
			node.format,
			vk::ImageTiling::eOptimal,
			vk::ImageUsageFlagBits::eDepthStencilAttachment,
			aspect,
			vk::MemoryPropertyFlagBits::eDeviceLocal
		);
	}
	else if (msaa_enabled)
	{
		msaa_copy = &msaa_image(node, is_color, pass.msaa_samples_);

		cmd.transition_image_layout(msaa_copy->image,
			vk::ImageLayout::eUndefined, layout, access, access, stage, stage, aspect, 1);
	}

	if (is_discard)
	{
		cmd.transition_image_layout( node.discard_depth_buffer_cache->image,
			vk::ImageLayout::eUndefined, layout, access, access, stage, stage, aspect, 1);
	}
	else
	{
		cmd.transition_image_layout(node, layout, access, stage);
	}

	vk::ClearValue clear_color;
	if (is_color)
	{
		clear_color = vk::ClearColorValue(
			(*pass.color_clear_color_)[0],
			(*pass.color_clear_color_)[1],
			(*pass.color_clear_color_)[2],
			(*pass.color_clear_color_)[3]
		);
	}
	else
	{
		clear_color = vk::ClearDepthStencilValue(
			*pass.depth_clear_color_
		);
	}

	bool first = seen_targets.contains(target.id);
	if (first && type != AttachmentType::DepthDiscard)
	{
		seen_targets.emplace(target.id);
	}


	vk::ImageView view = is_discard ? node.discard_depth_buffer_cache->view
		: (msaa_enabled ? msaa_copy->view : node.view);
	vk::ResolveModeFlagBits resolve_mode = is_discard ? vk::ResolveModeFlagBits::eNone
		: (msaa_enabled ? vk::ResolveModeFlagBits::eAverage : vk::ResolveModeFlagBits::eNone);
	vk::ImageView resolve_view = is_discard ? nullptr
		: (msaa_enabled ? node.view : nullptr);
	vk::AttachmentLoadOp load_op = is_discard ? vk::AttachmentLoadOp::eClear
		: (first ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad);
	vk::AttachmentStoreOp store_op = is_discard ? vk::AttachmentStoreOp::eDontCare
		: vk::AttachmentStoreOp::eStore;

	info = {
		.imageView = view,
		.imageLayout = layout,
		.resolveMode = resolve_mode,
		.resolveImageView = resolve_view,
		.resolveImageLayout = layout,
		.loadOp = load_op,
		.storeOp = store_op,
		.clearValue = clear_color
	};

	return info;
}

void RenderGraph::record_command(FrameData& frame)
{
	Command& cmd = frame.command;
	cmd.begin();

	// once per shader: reflect -> sets, bindings, push constants
	std::unordered_set<u32> seen_targets;

	for (RenderPass* pass_ptr : order_)
	{
		RenderPass& pass = *pass_ptr;

		if (!pass.color_target_ && !pass.depth_target_)
		{
			log::error("RenderGraph: malformed render pass \"" + pass.name_ + "\". \
				Must have at least a color or depth target.");
			continue;
		}

		bool has_color = pass.color_target_.has_value();
		bool has_explicit_depth = pass.depth_target_.has_value();
		bool has_depth = has_explicit_depth || pass.depth_clear_color_.has_value();

		std::optional<vk::RenderingAttachmentInfo> color_info = attachment_info(
			seen_targets,
			cmd,
			pass,
			AttachmentType::Color
		);

		AttachmentType depth_attachment = AttachmentType::Depth;
		if (pass.depth_clear_color_ && !pass.depth_target_)
		{
			depth_attachment = AttachmentType::DepthDiscard;
		}

		// will return nullopt if doesn't actually have depth
		std::optional<vk::RenderingAttachmentInfo> depth_info = attachment_info(
			seen_targets,
			cmd,
			pass,
			depth_attachment
		);

		if (has_color && has_explicit_depth)
		{
			if (targets_[pass.color_target_->id].extent !=
				targets_[pass.depth_target_->id].extent)
			{
				log::error("RenderGraph: malformed render pass \"" + pass.name_ + "\". \
					color and depth targets must have same extent");
				continue;
			}
		}

		vk::Extent2D extent = has_color 
			? targets_[pass.color_target_->id].extent
			: targets_[pass.depth_target_->id].extent;

		vk::RenderingInfo render_info {
			.renderArea = {
				.offset = {0, 0},
				.extent = extent
			},
			.layerCount = 1,
			.colorAttachmentCount = has_color ? 1u : 0u,
			.pColorAttachments = has_color ? &*color_info : nullptr,
			.pDepthAttachment = has_depth ? &*depth_info : nullptr
		};

		vk::Viewport viewport {
			.x = 0.0f,
			.y = static_cast<float>(extent.height), // because of glm, to flip Y coordinate
			.width = static_cast<float>(extent.width),
			.height = -static_cast<float>(extent.height), // minus sign because of glm, which assumes Y coordinate is flipped
			.minDepth = 0.0f,
			.maxDepth = 1.0f // TODO option to change?
		};

		vk::Rect2D scissor { // TODO option to change
			.offset = vk::Offset2D {0, 0},
			.extent = extent
		};

		cmd.begin_rendering(render_info);
		cmd.set_viewport(viewport);
		cmd.set_scissor(scissor);

		Pipeline* bound_pipeline = nullptr;

		RenderTargetNode* color_node = pass.color_target_ ? &targets_[pass.color_target_->id] : nullptr;
		RenderTargetNode* depth_node = pass.depth_target_ ? &targets_[pass.depth_target_->id] : nullptr;
		for (RenderDraw& draw : pass.draws_)
		{
			const Mesh& mesh = *draw.mesh;
			Shader& shader = *draw.shader;

			PipelineOpts opts {
				.shader = draw.shader,
				// .color_format = color_node ? color_node->format : vk::Format::eUndefined,
				// .depth_format = depth_node ? depth_node->format : vk::Format::eUndefined,
				.color_format = color_node ? std::make_optional(color_node->format) : std::nullopt,
				.depth_format = depth_node ? std::make_optional(depth_node->format) : std::nullopt,
				.sample_count = pass.msaa_samples_,
				.color_blending_mode = ColorBlendingMode::Transparent, // TODO make these an option for the caller
				.cull_mode = CullMode::Back,
				.polygon_mode = PolygonMode::Fill,
				.front_face = FrontFace::CounterClockwise,
				.mesh_topology = MeshTopology::Triangles,
				.line_width = 1.0f
			};

			auto [it, inserted] = pipelines_.try_emplace(opts, device_, opts);
			if (inserted || (&it->second != bound_pipeline))
			{
				bound_pipeline = &it->second;
				cmd.bind_pipeline(*bound_pipeline);
			}

			// look up each draw input (draw -> pass -> graph)

			// copy values to uniform buffers / buffers

			// for each set (from reflection):
			//		build key
			//		get or create & write the set
			//		bind if the set or offset differs

			// push constants

			// bind vertex/index buffers if different
			// draw
		}
		pass.draws_.clear();

		cmd.end_rendering();
	}

	cmd.end();
}

void RenderGraph::execute()
{
	FrameData& frame = get_curr_frame();

	if (!wait_fence(frame)) return;
	bool is_drawing_screen = is_drawing_to_screen();
	if (is_drawing_screen && !acquire_next_swapchain_image(frame)) return;
	reset_fence(frame);

	frame.command.command_buffer().reset();

	record_command(frame);

	if (is_drawing_screen && !draw_to_screen(frame)) return;

	next_frame();
}

ShaderResource RenderGraph::make_empty_shader_resource(
	const ShaderTypeInfo& binding_info
) const
{
	switch (binding_info.type)
	{
		case ShaderBindingType::Buffer:
			return ShaderResourceBuffer();
		case ShaderBindingType::Image:
			return ShaderResourceImage();
		case ShaderBindingType::Sampler:
			return ShaderResourceSampler{nullptr};
		case ShaderBindingType::CombinedImageSampler:
			return ShaderResourceCombined{{}, nullptr};
		case ShaderBindingType::Other:
			log::fatal("RenderGraph: received shader binding of unknown type");
			break;
	}
}

ShaderSet RenderGraph::create_shader_set(
	ResourceHandle<Shader>& shader,
	u64 set,
	bool persistent
) const
{
	const std::vector<std::vector<ShaderTypeInfo>>& binding_set_infos =
		shader->description().binding_info;

	ShaderSet shader_set {
		.shader = shader, // don't move, or binding_set_infos might become dangling
		.bindings = {},
		.is_persistent = persistent,
		.gpu_dirty = true,
		.cpu_dirty = {},
		.descriptor_set = nullptr
	};

	const std::vector<ShaderTypeInfo>& binding_infos = binding_set_infos[set];

	for (u32 i = 0; i < binding_infos.size() ; i++)
	{
		if (i % 64 == 0)
		{
			shader_set.cpu_dirty.emplace_back();
		}

		const ShaderTypeInfo& binding_info = binding_infos[i];
		ShaderBinding binding {
			.units = {},
			.buffer_info = binding_info.buffer_info
		};

		for (u32 j = 0; j < binding_info.element_count; j++)
		{
			binding.units.emplace_back(make_empty_shader_resource(binding_info));
		}

		shader_set.bindings.emplace_back(std::move(binding));
	}

	return shader_set;
}

ShaderBuffer RenderGraph::allocate(
	ResourceHandle<Shader> shader,
	u64 set,
	bool persistent
)
{
	if (set >= shader->description().binding_info.size())
	{
		log::fatal("Trying to allocate for unexistant set");
	}

	ShaderSetKey set_key {
		.shader_id = shader->id(),
		.set_number = set,
	};

	std::vector<u8>* cpu_memory;

	ShaderSetFrameKey frame_key {
		.set_key = set_key,
		.persistent = persistent,
		.id = persistent ? persistent_sets_.size() : frame_sets_.size()
	};

	if (persistent)
	{
		ShaderSet shader_set = create_shader_set(shader, set, persistent);
		persistent_sets_[frame_key] = std::move(shader_set);

		cpu_memory = &(cpu_memory_[frame_key] = {});
	}
	else
	{
		std::vector<ShaderSet> set_frames;
		set_frames.reserve(frames_in_flight_);
		for (u32 i = 0; i < frames_in_flight_; i++)
		{
			set_frames.emplace_back(create_shader_set(shader, set, persistent));
		}
		frame_sets_[frame_key] = std::move(set_frames);

		cpu_memory = &(cpu_memory_[frame_key] = {});
	}

	return ShaderBuffer(this, frame_key, *cpu_memory);
	// TODO mipmaps
}

}

