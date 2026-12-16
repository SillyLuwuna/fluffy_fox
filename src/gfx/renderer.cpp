#include "gfx/renderer.hpp"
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
	// window_(std::move(window)),
	window_(window),
	instance_(app_name, version, enable_validation_layers),
	device_(create_device(window_, instance_, *window.surface())),
	swapchain_(device_, window_),
	pipeline_(create_pipeline(device_, swapchain_)),
	commands_(create_commands(device_, max_frames_in_flight)),
	present_complete_semaphores_(create_present_complete_semaphores(device_, swapchain_.images().size())),
	render_finished_semaphores_(create_render_finished_semaphores(device_, max_frames_in_flight)),
	in_flight_fences_(create_in_flight_fences(device_, max_frames_in_flight)),
	framebuffer_resized_(false)
{
	set_window_settings();
}

Device Renderer::create_device(Window& window, Instance& instance, vk::SurfaceKHR surface) const
{
	if (!window.create_surface(instance)) log::fatal("Renderer: could not create window surface.");
	return Device(instance, surface);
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

std::vector<vk::raii::Semaphore> Renderer::create_present_complete_semaphores(const Device& device, u64 swapchain_image_count)
{
	std::vector<vk::raii::Semaphore> semaphores;
	semaphores.reserve(swapchain_image_count);

	for (u64 i = 0; i < swapchain_image_count; i++)
	{
		semaphores.emplace_back(device.logical(), vk::SemaphoreCreateInfo());
	}

	return semaphores;
}

std::vector<vk::raii::Semaphore> Renderer::create_render_finished_semaphores(const Device& device, u8 max_frames_in_flight)
{
	std::vector<vk::raii::Semaphore> semaphores;
	semaphores.reserve(max_frames_in_flight);

	for (u64 i = 0; i < max_frames_in_flight; i++)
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
	swapchain_.recreate(device_, window_);
}

void Renderer::record_command_buffer(u64 image_index)
{
	// TODO cleanup
	Command& command = commands_[curr_frame_];
	command.begin();

	// TODO make generalized version
	// descriptor_allocator = std::make_unique<DescriptorAllocator>(
	// 		MAX_OBJECTS * max_frames_in_flight,
	// 		*pipeline
	// 		);
	//
	// for (auto& gameObject : gameObjects)
	// {
	// 	gameObject.descriptorSets = descriptor_allocator->allocate(
	// 			*pipeline->descriptor_set_layout(),
	// 			max_frames_in_flight
	// 			);
	//
	// 	for (size_t i = 0; i < max_frames_in_flight; i++)
	// 	{
	// 		gameObject.uniformBuffers.emplace_back(UniformBuffer<UniformBufferObject>());
	//
	// 		DescriptorWriter()
	// 			.write(0, gameObject.uniformBuffers[i])
	// 			.write(1, *mesh->textures()[0]) // FIXME only for primitive 0
	// 			.update(gameObject.descriptorSets[i]);
	// 	}
	// }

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

	command.command_buffer().beginRendering(gfx_info);
	command.command_buffer().bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline_.pipeline());

	// TODO change mesh_ so that it can hold several meshes to be drawn
	// command.command_buffer().bindVertexBuffers(0, *mesh_->vertex_buffers()[0].buffer, {0}); // FIXME only for primitive 0, literally accepts an array
	// command.command_buffer().bindIndexBuffer(mesh_->geometry()[0].index_buffer(), 0, vk::IndexTypeValue<u32>::value); // FIXME only for primitive 0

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

	command.command_buffer().setViewport(0, viewport);
	command.command_buffer().setScissor(0, scissor);

	// TODO change from game object to more general approach
	// for (const auto& game_object : game_objects_)
	// {
	// 	command.command_buffer().bindDescriptorSets(
	// 		vk::PipelineBindPoint::eGraphics,
	// 		pipeline_.layout(),
	// 		0,
	// 		*game_object.descriptorSets[curr_frame_],
	// 		nullptr
	// 	);
	//
	// 	command.command_buffer().drawIndexed(mesh_->geometry()[0].index_count(), 1, 0, 0, 0); // FIXME only for primitive 0
	// }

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

void Renderer::draw(const ResourceHandle<Mesh>& mesh, const Transform& transform)
{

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
