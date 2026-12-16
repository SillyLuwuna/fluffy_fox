#include "gfx/renderer.hpp"
#include "gfx/descriptor_writer.hpp"
#include "gfx/device.hpp"
#include "core/log.hpp"

using namespace fluffy_fox::gfx;

// TODO device is singleton but instance isn't!? wrong.
Renderer::Renderer(
	// Window&& window,
	Window& window,
	const std::string& app_name,
	Instance::Version version,
	u8 max_frames_in_flight,
	bool enable_validation_layers
) :
	max_frames_in_flight_(max_frames_in_flight),
	curr_frame_(0),
	window_(window),
	instance_(app_name, version, enable_validation_layers),
	surface_(window.create_surface(instance_)),
	device_(instance_, surface_),
	swapchain_(device_, window_, surface_),
	pipeline_(create_pipeline(device_, swapchain_)),
	global_allocator_(device_, pipeline_.global_set_layout(), pipeline_.global_bindings(), max_frames_in_flight),
	material_allocator_(device_, pipeline_.material_set_layout(), pipeline_.material_bindings()),
	frames_(create_frames(max_frames_in_flight)),
	commands_(create_commands(device_, max_frames_in_flight)),
	present_complete_semaphores_(create_present_complete_semaphores(device_, max_frames_in_flight)),
	render_finished_semaphores_(create_render_finished_semaphores(device_, swapchain_.images().size())),
	in_flight_fences_(create_in_flight_fences(device_, max_frames_in_flight)),
	framebuffer_resized_(false)
{
	set_window_settings();
}

Pipeline Renderer::create_pipeline(const Device& device, Swapchain& swapchain) const
{
	ResourceHandle<Shader> shader = ResourceManager::instance().load<Shader>(
		"shaders/slang.spv",
		device,
		vk::ShaderStageFlagBits::eAllGraphics
	);

	if (!shader) log::fatal("Pipeline: could not get shader.");

	return Pipeline(device, shader, swapchain);
}

std::vector<FrameData> Renderer::create_frames(u8 count)
{
	std::vector<FrameData> frames;
	frames.reserve(count);

	for (u8 i = 0; i < count; i++)
	{
		FrameData frame {
			.camera = UniformBuffer<Camera>(device_),
			.global_set = global_allocator_.allocate(),
			.draws = {}
		};

		DescriptorWriter()
			.write(0, frame.camera)
			.update(device_, frame.global_set);

		frames.emplace_back(std::move(frame));
	}

	return frames;
}

std::vector<Command> Renderer::create_commands(const Device& device, u8 max_frames_in_flight) const
{
	std::vector<Command> commands;
	commands.reserve(max_frames_in_flight);

	for (i8 i = 0; i < max_frames_in_flight; i++)
	{
		commands.emplace_back(device, device.graphics_command_pool());
	}

	if (commands.empty()) log::fatal("Renderer: could not create commands.");

	return commands;
}

std::vector<vk::raii::Semaphore> Renderer::create_present_complete_semaphores(const Device& device, u8 max_frames_in_flight)
{
	std::vector<vk::raii::Semaphore> semaphores;
	semaphores.reserve(max_frames_in_flight);

	for (u64 i = 0; i < max_frames_in_flight; i++)
	{
		semaphores.emplace_back(device.logical(), vk::SemaphoreCreateInfo());
	}

	return semaphores;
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

std::vector<vk::raii::Fence> Renderer::create_in_flight_fences(const Device& device, u8 max_frames_in_flight)
{
	std::vector<vk::raii::Fence> fences;
	fences.reserve(max_frames_in_flight);

	vk::FenceCreateInfo fence_info {
		.flags = vk::FenceCreateFlagBits::eSignaled
	};

	for (u64 i = 0; i < max_frames_in_flight; i++)
	{
		fences.emplace_back(device.logical(), fence_info);
	}

	return fences;
}

Renderer::~Renderer()
{
	device_.logical().waitIdle();
}

void Renderer::recreate_swapchain()
{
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
	Command& command = commands_[curr_frame_];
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

	vk::ClearValue clear_color = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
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

	const FrameData& frame = frames_[curr_frame_];

	cmd_bfr.bindDescriptorSets(
		vk::PipelineBindPoint::eGraphics,
		pipeline_.layout(),
		0, // set 0
		frame.global_set,
		nullptr
	);

	for (const DrawCmd& draw : frame.draws)
	{
		const Mesh& mesh = *draw.mesh;

		cmd_bfr.pushConstants<glm::mat4>(
			pipeline_.layout(),
			vk::ShaderStageFlagBits::eVertex,
			0,
			draw.model
		);

		for (u64 i = 0; i < mesh.geometry().size(); i++)
		{
			cmd_bfr.bindDescriptorSets(
				vk::PipelineBindPoint::eGraphics,
				pipeline_.layout(),
				1, // set 1
				mesh.material_sets()[i],
				nullptr
			);

			cmd_bfr.bindVertexBuffers(0, *mesh.vertex_buffers()[i].buffer, {0});
			cmd_bfr.bindIndexBuffer(mesh.geometry()[i].index_buffer(), 0, vk::IndexTypeValue<u32>::value);
			cmd_bfr.drawIndexed(mesh.geometry()[i].index_count(), 1, 0, 0, 0);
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

void Renderer::update_uniform_buffers()
{
	// FIXME change variable names and make it into a working function
	// TODO

	// PERF using a UBO this way is not the most efficient way to pass frequently changing values to the shader.
	// a more efficient way to pass a small buffer of data to shaders is "push constants".
	// static auto startTime = std::chrono::high_resolution_clock::now();
	// auto currentTime = std::chrono::high_resolution_clock::now();
	// float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
	//
	// glm::mat4 view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	// glm::mat4 proj = glm::perspective(glm::radians(45.0f), static_cast<float>(swapchain->extent().width) / static_cast<float>(swapchain->extent().height), 0.1f, 10.0f);
	//
	// for (auto& gameObject : gameObjects)
	// {
	// 	// gameObject.rotation.y += 0.001f;
	//
	// 	glm::mat4 initialRotation = glm::rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	// 	glm::mat4 model = gameObject.getModelMatrix() * initialRotation;
	//
	// 	UniformBufferObject ubo {
	// 		.model = model,
	// 		.view = view,
	// 		.proj = proj
	// 	};
	//
	// 	gameObject.uniformBuffers[frameIndex].set(ubo);
	// }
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

void Renderer::on_window_focus(bool focus)
{
	if (!focus)
	{
		window_.block_while_unfocused();
	}
}

Instance::Version Renderer::make_version(u32 major, u32 minor, u32 patch)
{
	return VK_MAKE_VERSION(major, minor, patch);
}

void Renderer::set_camera(const glm::mat4& view, const glm::mat4& proj)
{
	camera_ = { view, proj };
}

void Renderer::prepare_materials(Mesh& mesh)
{
	if (!mesh.material_sets().empty()) return;

	std::vector<vk::DescriptorSet> sets;
	sets.reserve(mesh.textures().size());

	for (const ResourceHandle<Texture>& texture : mesh.textures())
	{
		vk::DescriptorSet set = material_allocator_.allocate();

		DescriptorWriter()
			.write(0, *texture)
			.update(device_, set);

		sets.push_back(set);
	}

	mesh.set_material_sets(std::move(sets));
}

void Renderer::draw(const ResourceHandle<Mesh>& mesh, const Transform& transform)
{
	prepare_materials(*mesh);

	DrawCmd draw_cmd {
		.mesh = mesh,
		.model = transform.matrix()
	};

	pending_draws_.emplace_back(draw_cmd);
}

void Renderer::draw_frame()
{
	// NOTE: when early returning, frame doesn't get incremented.
	auto fence_result = device_.logical().waitForFences(
		*in_flight_fences_[curr_frame_],
		true,
		std::numeric_limits<u64>::max()
	);
	if (fence_result != vk::Result::eSuccess)
	{
		log::warn("Renderer: error while waiting for fence.");
		return;
	}
	FrameData& frame = frames_[curr_frame_];

	frame.draws = std::move(pending_draws_);
	pending_draws_.clear();
	frame.camera.set(camera_);

	auto [result, image_index] = swapchain_.swapchain().acquireNextImage(
		std::numeric_limits<u64>::max(),
		present_complete_semaphores_[curr_frame_],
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

	update_uniform_buffers(); // TODO make function that can dynamically update uniform buffers

	device_.logical().resetFences(*in_flight_fences_[curr_frame_]);

	commands_[curr_frame_].command_buffer().reset();
	record_command_buffer(image_index);

	vk::PipelineStageFlags wait_destination_stage_mask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
	const vk::SubmitInfo submit_info {
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*present_complete_semaphores_[curr_frame_],
		.pWaitDstStageMask = &wait_destination_stage_mask,
		.commandBufferCount = 1,
		.pCommandBuffers = &*commands_[curr_frame_].command_buffer(),
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &*render_finished_semaphores_[image_index]
	};

	device_.graphics().submit(submit_info, *in_flight_fences_[curr_frame_]);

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

	curr_frame_ = (curr_frame_ + 1) % max_frames_in_flight_;
}


// void Renderer::render_frame()
// {
// // FIXME doesn't actually cap fps correctly, setting higher fps makes the program have more fps under limit
// 	auto frame_start_time = std::chrono::high_resolution_clock::now();
// 	uint64_t delta_us = std::chrono::duration_cast<std::chrono::microseconds>(frame_start_time - last_frame_time_).count();
// 	last_frame_time_ = frame_start_time;
//
// 	// call update with delta time_buffers_
//
// 	stat_fps_elapsed_ += delta_us;
// 	stat_fps_elapsed_curr_ += delta_us;
// 	if (stat_fps_elapsed_ >= stat_fps_cooldown_us_)
//
// 	stat_fps_elapsed_ += delta_us;
// 	stat_fps_elapsed_curr_ += delta_us;
// 	if (stat_fps_elapsed_ >= stat_fps_cooldown_us_)
// 	{
// 		spdlog::info("fps: {:.2f}", (double)frames_ / ((double)stat_fps_elapsed_curr_ / 1000000.0));
// 		stat_fps_elapsed_ -= stat_fps_cooldown_us_;
// 		stat_fps_elapsed_curr_ = 0;
// 		frames_ = 0;
// 	}
//
// 	auto update_start_time = std::chrono::high_resolution_clock::now();
//
// 	bgfx::setViewRect(0, 0, 0, window_->width(), window_->height());
// 	bgfx::touch(0);
// 	bgfx::frame();
//
// 	frames_++;
//
// 	auto frame_end_time = std::chrono::high_resolution_clock::now();
//
// 	uint64_t target_delta_us = 1000000 / target_fps_;
// 	delta_t_correction_ += target_delta_us - delta_us;
// 	delta_t_correction_ = std::clamp(delta_t_correction_, -(int64_t)target_delta_us, (int64_t)target_delta_us);
// 	uint64_t wait_us = (int64_t)(target_delta_us + delta_t_correction_) < (int64_t)delta_us ? 0 : (target_delta_us - delta_us + delta_t_correction_);
// 	std::this_thread::sleep_for(std::chrono::microseconds(wait_us));
// }
