#include "gfx/renderer.hpp"
#include "gfx/descriptor_writer.hpp"
#include "gfx/device.hpp"
#include "core/log.hpp"

using namespace fluffy_fox::gfx;

// TODO device is singleton but instance isn't!? wrong.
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
	pipeline_(create_pipeline(device_, swapchain_)),
	global_allocator_(device_, pipeline_.global_set_layout(), pipeline_.global_bindings(), frames_in_flight),
	material_allocator_(device_, pipeline_.material_set_layout(), pipeline_.material_bindings()),
	frames_(create_frames(frames_in_flight)),
	render_finished_semaphores_(create_render_finished_semaphores(device_, swapchain_.images().size())),
	clear_color_(0, 0, 0),
	framebuffer_resized_(false)
{
	set_window_settings();
}

Pipeline Renderer::create_pipeline(const Device& device, Swapchain& swapchain) const
{
	// ResourceHandle<Shader> shader = ResourceManager::instance().load<Shader>("shaders/slang.spv", {
	ResourceHandle<Shader> shader = ResourceManager::instance().load<Shader>("shaders/shaders.slang", {
			.device = device,
			.shader_stage = vk::ShaderStageFlagBits::eAllGraphics
		}
	);

	if (!shader) log::fatal("Pipeline: could not get shader.");

	return Pipeline(device, shader, swapchain);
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
			.global_set = global_allocator_.allocate(),
			.draws = {}
		};

		DescriptorWriter()
			.write(0, frame.camera)
			.write(1, frame.point_lights)
			.write(2, frame.point_lights_count)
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
		.pDepthAttachment = &depth_attachment_info
	};

	cmd_bfr.beginRendering(gfx_info);
	cmd_bfr.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline_.pipeline());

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
		pipeline_.layout(),
		0, // set 0
		frame.global_set,
		nullptr
	);

	for (const DrawCmd& draw : frame.draws)
	{
		const Mesh& mesh = *draw.mesh;
		const Material& material = *draw.material;

		cmd_bfr.pushConstants<glm::mat4>(
			pipeline_.layout(),
			vk::ShaderStageFlagBits::eVertex,
			0,
			draw.model
		);

		cmd_bfr.bindDescriptorSets(
			vk::PipelineBindPoint::eGraphics,
			pipeline_.layout(),
			1, // set 1
			material.descriptor_set(curr_frame_),
			nullptr
		);

		cmd_bfr.bindVertexBuffers(0, *mesh.vertex_buffer().buffer, {0});
		cmd_bfr.bindIndexBuffer(*mesh.index_buffer().buffer, 0, vk::IndexTypeValue<u32>::value);
		cmd_bfr.drawIndexed(mesh.index_count(), 1, 0, 0, 0);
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

	frame.draws = std::move(pending_draws_);
	pending_draws_.clear();
	frame.camera.set(camera_);
	frame.point_lights_count.set(point_lights_.size());
	for (u32 i = 0; i < point_lights_.size(); i++)
	{
		frame.point_lights.set(i, point_lights_[i]);
	}
	point_lights_.clear();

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

void Renderer::add_point_light(const PointLight& point_light)
{
	point_lights_.emplace_back(point_light);
}
