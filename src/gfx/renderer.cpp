#include "gfx/renderer.hpp"
#include "gfx/descriptor_writer.hpp"
#include "gfx/device.hpp"
#include "core/log.hpp"
#include "gfx/ui/push_constants.hpp"

using namespace fluffy_fox;
using namespace fluffy_fox::gfx;

Renderer::Renderer(
	Window& window,
	const std::string& app_name,
	Instance::Version version,
	u8 frames_in_flight,
	bool enable_validation_layers
) :
	frames_in_flight_(frames_in_flight),
	curr_frame_(0),
	window_(window),
	instance_(app_name, version, enable_validation_layers),
	surface_(window.create_surface(instance_)),
	device_(instance_, surface_),
	swapchain_(device_, window_, surface_),
	gfx_shader_(create_gfx_shader(device_)),
	gfx_pipeline_(create_gfx_pipeline(device_, swapchain_, gfx_shader_)),
	ui_shader_(create_ui_shader(device_)),
	ui_pipeline_(create_ui_pipeline(device_, swapchain_, ui_shader_)),
	global_allocator_(
		device_,
		gfx_shader_->description().descriptor_sets[global_set],
		gfx_shader_->description().descriptor_set_bindings[global_set],
		frames_in_flight
	),
	material_allocator_(
		device_,
		gfx_shader_->description().descriptor_sets[material_set],
		gfx_shader_->description().descriptor_set_bindings[material_set],
		frames_in_flight
	),
	ui_allocator_(create_allocator(device_, *ui_shader_, frames_in_flight)),
	frames_(create_frames(frames_in_flight)),
	render_finished_semaphores_(create_render_finished_semaphores(
		device_,
		swapchain_.images().size()
	)),
	clear_color_(0, 0, 0),
	framebuffer_resized_(false)
{
	set_window_settings();
}

ResourceHandle<Shader> Renderer::create_gfx_shader(const Device& device)
{
	ResourceHandle<Shader> shader = ResourceManager::instance().load<Shader>("shaders/gfx_shader.slang", {
		.device = device,
		.shader_stage = vk::ShaderStageFlagBits::eAllGraphics,
		.entry_points = {
			{
				.stage = vk::ShaderStageFlagBits::eVertex,
				.name = "vert_main"
			},
			{
				.stage = vk::ShaderStageFlagBits::eFragment,
				.name = "frag_main"
			},
		}
	});

	if (!shader) log::fatal("Pipeline: could not get graphics shader.");
	
	return shader;
}

ResourceHandle<Shader> Renderer::create_ui_shader(const Device& device)
{
	ShaderSetSizeMap binding_map;
	binding_map[std::make_pair(0, 0)] = ui::FontAtlas::max_pages;
	ShaderSetOptionalMap optionals;
	optionals[std::make_pair(0, 0)] = true;
	optionals[std::make_pair(0, 2)] = true;

	ResourceHandle<Shader> shader = ResourceManager::instance().load<Shader>("shaders/ui_shader.slang", {
		.device = device,
		.shader_stage = vk::ShaderStageFlagBits::eAllGraphics,
		.entry_points = {
			{
				.stage = vk::ShaderStageFlagBits::eVertex,
				.name = "vert_main"
			},
			{
				.stage = vk::ShaderStageFlagBits::eFragment,
				.name = "frag_main"
			},
		},
		.runtime_array_sizes = &binding_map,
		.optionals = &optionals
	});

	if (!shader) log::fatal("Pipeline: could not get UI shader.");
	
	return shader;
}

std::optional<DescriptorAllocator> Renderer::create_allocator(
	const Device& device,
	const Shader& shader,
	u8 frames_in_flight
)
{
	if (shader.description().descriptor_sets.empty()) return std::nullopt;
	return DescriptorAllocator(
		device,
		shader.description().descriptor_sets[ui_set],
		shader.description().descriptor_set_bindings[ui_set],
		frames_in_flight
	);
}


Pipeline Renderer::create_gfx_pipeline(
	const Device& device,
	const Swapchain& swapchain,
	ResourceHandle<Shader> shader
)
{
	PipelineOpts opts {
		.depth_testing = true,
		.multisampling = true, // TODO can't actually turn it off since the swapchain color image expects multisampling
		.color_blending_mode = ColorBlendingMode::Transparent,
		.cull_mode = CullMode::Back,
		.polygon_mode = PolygonMode::Fill,
		.front_face = FrontFace::CounterClockwise,
		.mesh_topology = MeshTopology::Triangles,
		.line_width = 1.0
	};

	return Pipeline(device, swapchain, std::move(shader), opts);
}

Pipeline Renderer::create_ui_pipeline(
	const Device& device,
	const Swapchain& swapchain,
	ResourceHandle<Shader> shader
)
{
	PipelineOpts opts {
		.depth_testing = false,
		.multisampling = true,
		.color_blending_mode = ColorBlendingMode::Transparent,
		.cull_mode = CullMode::None,
		.polygon_mode = PolygonMode::Fill,
		.front_face = FrontFace::CounterClockwise,
		.mesh_topology = MeshTopology::Triangles,
		.line_width = 1.0
	};

	log::info("pipeline!");

	return Pipeline(device, swapchain, std::move(shader), opts);
}

std::vector<FrameData> Renderer::create_frames(u8 count)
{
	std::vector<FrameData> frames;
	frames.reserve(count);

	vk::FenceCreateInfo fence_info {
		.flags = vk::FenceCreateFlagBits::eSignaled
	};

	for (u8 i = 0; i < count; i++)
	{
		FrameData frame {
			.in_flight_fence = vk::raii::Fence(device_.logical(), fence_info),
			.present_complete_semaphor = vk::raii::Semaphore(device_.logical(), vk::SemaphoreCreateInfo()),
			.command = Command(device_, device_.graphics_command_pool()),
			.camera = UniformBuffer<Camera>(device_),
			.point_lights = StorageBuffer<PointLight>(device_, max_lights), // TODO make way to dynamically add more lights (sync and resize to double)
			.point_lights_count = UniformBuffer<u32>(device_),
			.directional_lights = StorageBuffer<DirectionalLight>(device_, max_lights),
			.directional_lights_count = UniformBuffer<u32>(device_),
			.global_set = global_allocator_.allocate(),
			.draws = {},
			.ui_draws = {}
		};

		DescriptorWriter()
			.write(0, frame.camera)
			.write(1, frame.point_lights)
			.write(2, frame.point_lights_count)
			.write(3, frame.directional_lights)
			.write(4, frame.directional_lights_count)
			.update(device_, frame.global_set);

		frames.emplace_back(std::move(frame));
	}

	return frames;
}

std::vector<vk::raii::Semaphore> Renderer::create_render_finished_semaphores(const Device& device, u64 swapchain_image_count)
{
	std::vector<vk::raii::Semaphore> semaphores;
	semaphores.reserve(swapchain_image_count);

	for (u64 i = 0; i < swapchain_image_count; i++)
	{
		semaphores.emplace_back(device.logical(), vk::SemaphoreCreateInfo());
	}

	return semaphores;
}

Renderer::~Renderer()
{
	device_.logical().waitIdle();
}

void Renderer::recreate_swapchain()
{
	log::info("recreating swapchain");
	window_.block_while_minimized();
	// PERF slow, instead of waiting, just pass the old swapchain as oldSwapchain in the new swapchain
	// and destroy the old swapchain as soon as we're finished using it
	device_.logical().waitIdle();
	swapchain_.recreate(device_, window_, surface_);
	render_finished_semaphores_ = create_render_finished_semaphores(device_, swapchain_.images().size());
}

void Renderer::record_command_buffer(u64 image_index)
{
	// TODO cleanup
	FrameData& frame = frames_[curr_frame_];
	Command& command = frame.command;

	vk::raii::CommandBuffer& cmd_bfr = command.command_buffer();
	command.begin();

	command.transition_image_layout(
		swapchain_.images()[image_index],
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		{},
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::ImageAspectFlagBits::eColor,
		1
	);

	command.transition_image_layout(
		*swapchain_.color().image,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::ImageAspectFlagBits::eColor,
		1
	);

	command.transition_image_layout(
		*swapchain_.depth().image,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eDepthAttachmentOptimal,
		vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		vk::ImageAspectFlagBits::eDepth,
		1
	);

	vk::ClearValue clear_color = vk::ClearColorValue(clear_color_.r, clear_color_.g, clear_color_.b, 1.0f);
	vk::ClearValue clear_depth = vk::ClearDepthStencilValue(1.0f, 0);

	vk::RenderingAttachmentInfo color_attachment_info = {
		.imageView = swapchain_.color().view,
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.resolveMode = vk::ResolveModeFlagBits::eAverage,
		.resolveImageView = swapchain_.image_views()[image_index],
		.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eStore,
		.clearValue = clear_color
	};

	vk::RenderingAttachmentInfo depth_attachment_info = {
		.imageView = swapchain_.depth().view,
		.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eDontCare,
		.clearValue = clear_depth
	};

	vk::RenderingInfo gfx_info = {
		.renderArea = {
			.offset = {0, 0},
			.extent = swapchain_.extent()
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &color_attachment_info,
		.pDepthAttachment = gfx_pipeline_.opts().depth_testing ? &depth_attachment_info : nullptr
	};

	cmd_bfr.beginRendering(gfx_info);
	cmd_bfr.bindPipeline(vk::PipelineBindPoint::eGraphics, *gfx_pipeline_.pipeline());

	vk::Viewport viewport {
		.x = 0.0f,
		// .y = 0.0f,
		.y = static_cast<float>(swapchain_.extent().height), // because of glm, to flip Y coordinate
		.width = static_cast<float>(swapchain_.extent().width),
		.height = -static_cast<float>(swapchain_.extent().height), // minus sign because of glm, which assumes Y coordinate is flipped
		// .height = static_cast<float>(swapchain.extent().height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	};

	vk::Rect2D scissor {
		.offset = vk::Offset2D { 0, 0 },
		.extent = swapchain_.extent()
	};

	cmd_bfr.setViewport(0, viewport);
	cmd_bfr.setScissor(0, scissor);

	cmd_bfr.bindDescriptorSets( // PERF no need to bind this a second time if nothing changed
		vk::PipelineBindPoint::eGraphics,
		gfx_pipeline_.layout(),
		global_set,
		frame.global_set,
		nullptr
	);

	for (const DrawCmd& draw : frame.draws)
	{
		const Mesh& mesh = *draw.mesh;
		const Material& material = *draw.material;

		cmd_bfr.pushConstants<glm::mat4>(
			gfx_pipeline_.layout(),
			vk::ShaderStageFlagBits::eVertex,
			0,
			draw.model
		);

		cmd_bfr.bindDescriptorSets(
			vk::PipelineBindPoint::eGraphics,
			gfx_pipeline_.layout(),
			material_set,
			material.descriptor_set(curr_frame_),
			nullptr
		);

		cmd_bfr.bindVertexBuffers(0, *mesh.vertex_buffer().buffer, {0});
		cmd_bfr.bindIndexBuffer(*mesh.index_buffer().buffer, 0, vk::IndexTypeValue<u32>::value);
		cmd_bfr.drawIndexed(mesh.index_count(), 1, 0, 0, 0);
	}

	command.command_buffer().endRendering();

	vk::RenderingAttachmentInfo ui_color_attachment_info = {
		.imageView = swapchain_.color().view,
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.resolveMode = vk::ResolveModeFlagBits::eAverage,
		.resolveImageView = swapchain_.image_views()[image_index],
		.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eLoad, // eLoad for subsequend renders
		.storeOp = vk::AttachmentStoreOp::eStore,
		.clearValue = clear_color
	};

	vk::RenderingAttachmentInfo ui_depth_attachment_info = {
		.imageView = swapchain_.depth().view,
		.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eDontCare,
		.clearValue = clear_depth
	};

	vk::RenderingInfo ui_info = {
		.renderArea = {
			.offset = {0, 0},
			.extent = swapchain_.extent()
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &ui_color_attachment_info,
		.pDepthAttachment = ui_pipeline_.opts().depth_testing ? &ui_depth_attachment_info : nullptr
	};

	command.command_buffer().beginRendering(ui_info);

	if (ui_allocator_.has_value())
	{
		cmd_bfr.bindPipeline(vk::PipelineBindPoint::eGraphics, *ui_pipeline_.pipeline());
		cmd_bfr.setViewport(0, viewport);
		cmd_bfr.setScissor(0, scissor);
		for (const UIDrawCmd& ui_draw : frame.ui_draws)
		{
			if (ui_draw.text)
			{
			}
			else
			{
			}

			vk::DescriptorSet set = ui_draw.text
				? ui_draw.text->descriptor_set(curr_frame_)
				: ui_draw.material->descriptor_set(curr_frame_);

			u32 vertex_count = ui_draw.text
				? ui_draw.text->vertex_count()
				: ui_draw.quad->vertex_count();

			const GpuBuffer& buffer = ui_draw.text
				? ui_draw.text->vertex_buffer(curr_frame_)
				: ui_draw.quad->vertex_buffer(curr_frame_);

			cmd_bfr.bindDescriptorSets(
				vk::PipelineBindPoint::eGraphics,
				ui_pipeline_.layout(),
				ui_set,
				set,
				nullptr
			);

			cmd_bfr.pushConstants<ui::PushConstants>(
				ui_pipeline_.layout(),
				ui_shader_->description().push_constants->stageFlags,
				0,
				ui::PushConstants {
					.model = ui_draw.model,
					.screen_size = {
						swapchain_.extent().width,
						swapchain_.extent().height
					},
				}
			);

			cmd_bfr.bindVertexBuffers(0, *buffer.buffer, {0});
			cmd_bfr.draw(vertex_count, 1, 0, 0);
		}
	}

	command.command_buffer().endRendering();

	command.transition_image_layout(
		swapchain_.images()[image_index],
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::ImageLayout::ePresentSrcKHR,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		{},
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eBottomOfPipe,
		vk::ImageAspectFlagBits::eColor,
		1
	);

	command.end();
}

void Renderer::set_window_settings()
{
	window_.resize_event().subscribe(&Renderer::on_window_resize, this);
	window_.focus_event().subscribe(&Renderer::on_window_focus, this);
}

void Renderer::on_window_resize(i32, i32)
{
	framebuffer_resized_ = true;
}

void Renderer::on_window_focus(bool /* focus */)
{
	// if (!focus)
	// {
	// 	window_.block_while_unfocused();
	// }
}

Instance::Version Renderer::make_version(u32 major, u32 minor, u32 patch)
{
	return VK_MAKE_VERSION(major, minor, patch);
}

void Renderer::set_clear_color(const glm::vec3& color)
{
	clear_color_ = color;
}

void Renderer::set_camera(const Camera& camera)
{
	camera_ = camera;
	float new_aspect_ratio = (float)swapchain_.extent().width / (float)swapchain_.extent().height;
	camera_.proj[0][0] = std::abs(camera.proj[1][1]) / new_aspect_ratio;
}

void Renderer::draw(
	const ResourceHandle<Mesh> mesh,
	const ResourceHandle<Material> material,
	const Transform& transform,
	const DrawOpts& /* draw_options */
)
{
	if (!mesh) return;
	if (!material) return;

	DrawCmd draw_cmd {
		.mesh = std::move(mesh),
		.material = std::move(material),
		.model = transform.matrix()
	};

	pending_draws_.emplace_back(std::move(draw_cmd));
}

void Renderer::draw(
	const Model& model,
	const Transform& transform
)
{
	const auto& model_draw_data = model.draw_data();
	for (const auto& model_draw : model_draw_data)
	{
		draw(model_draw.first, model_draw.second, transform);
	}
}

void Renderer::draw(
	std::shared_ptr<ui::Text> text,
	const ui::Transform& transform
)
{
	if (!text) return;

	UIDrawCmd ui_draw_cmd {
		.text = std::move(text),
		.quad = nullptr,
		.material = nullptr,
		.model = transform.matrix()
	};

	pending_ui_draws_.emplace_back(std::move(ui_draw_cmd));
}

void Renderer::draw(
	std::shared_ptr<const ui::Quad> quad,
	std::shared_ptr<const ui::Material> material,
	const ui::Transform& transform
)
{
	if (!quad || !material) return;

	UIDrawCmd ui_draw_cmd {
		.text = nullptr,
		.quad = std::move(quad),
		.material = std::move(material),
		.model = transform.matrix()
	};

	pending_ui_draws_.emplace_back(std::move(ui_draw_cmd));
}

void Renderer::draw(
	const ui::Rect rect,
	const ui::Transform& transform
)
{
	draw(rect.quad(), rect.material(), transform);
}


void Renderer::draw_frame()
{
	// NOTE: when early returning, frame doesn't get incremented.
	FrameData& frame = frames_[curr_frame_];

	auto fence_result = device_.logical().waitForFences(
		*frame.in_flight_fence,
		true,
		std::numeric_limits<u64>::max()
	);
	if (fence_result != vk::Result::eSuccess)
	{
		log::warn("Renderer: error while waiting for fence.");
		return;
	}

	frame.ui_draws = std::move(pending_ui_draws_);
	frame.draws = std::move(pending_draws_);
	pending_ui_draws_.clear();
	pending_draws_.clear();

	frame.camera.set(camera_);

	frame.point_lights_count.set(point_lights_.size());
	for (u32 i = 0; i < point_lights_.size(); i++)
	{
		frame.point_lights.set(i, point_lights_[i]);
	}
	point_lights_.clear();

	frame.directional_lights_count.set(directional_lights_.size());
	for (u32 i = 0; i < directional_lights_.size(); i++)
	{
		frame.directional_lights.set(i, directional_lights_[i]);
	}
	directional_lights_.clear();

	auto [result, image_index] = swapchain_.swapchain().acquireNextImage(
		std::numeric_limits<u64>::max(),
		// present_complete_semaphores_[curr_frame_],
		frame.present_complete_semaphor,
		nullptr
	);
	if (result == vk::Result::eErrorOutOfDateKHR)
	{
		framebuffer_resized_ = false;
		recreate_swapchain();
		log::info("Renderer: recreating swapchain");
		return;
	}
	else if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
	{
		log::error("Renderer: could not acquire next swapchain image.");
		return;
	}

	device_.logical().resetFences(*frame.in_flight_fence);

	frame.command.command_buffer().reset();
	record_command_buffer(image_index);

	vk::PipelineStageFlags wait_destination_stage_mask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
	const vk::SubmitInfo submit_info {
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*frame.present_complete_semaphor,
		.pWaitDstStageMask = &wait_destination_stage_mask,
		.commandBufferCount = 1,
		.pCommandBuffers = &*frame.command.command_buffer(),
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &*render_finished_semaphores_[image_index]
	};

	device_.graphics().submit(submit_info, *frame.in_flight_fence);

	const vk::PresentInfoKHR present_info_khr {
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*render_finished_semaphores_[image_index],
		.swapchainCount = 1,
		.pSwapchains = &*swapchain_.swapchain(),
		.pImageIndices = &image_index,
		.pResults = nullptr
	};

	result = device_.graphics().presentKHR(present_info_khr);
	if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR) || framebuffer_resized_)
	{
		framebuffer_resized_ = false;
		recreate_swapchain();
	}
	else if (result != vk::Result::eSuccess)
	{
		log::error("Renderer: error presenting.");
		return;
	}

	curr_frame_ = (curr_frame_ + 1) % frames_in_flight_;
}

void Renderer::add_light(const PointLight& point_light)
{
	point_lights_.emplace_back(point_light);
}

void Renderer::add_light(const DirectionalLight& directional_light)
{
	directional_lights_.emplace_back(directional_light);
}

