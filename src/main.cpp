#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <glm/glm.hpp>
#include "gfx/renderer.hpp"
#include "gfx/window.hpp"

using namespace fluffy_fox;

void setup_logger()
{
	spdlog::enable_backtrace(32);

	auto stdout_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
	stdout_sink->set_level(spdlog::level::debug);
	stdout_sink->set_pattern("[%^%=9l%$] %v");

	auto file_rotating_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>("logs/log.txt", 1048576 * 10, 5);
	file_rotating_sink->set_level(spdlog::level::trace);
	file_rotating_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%t] [%^%l%$] %v");

	std::vector<spdlog::sink_ptr> sinks { stdout_sink, file_rotating_sink };
	auto logger = std::make_shared<spdlog::logger>("default", sinks.begin(), sinks.end());
	logger->set_level(spdlog::level::debug);
	spdlog::set_default_logger(logger);
}

// TODO push constants
// TODO instancing
// TODO batch draw calls
// TODO indirect drawing

// TODO imports for vulkan and other libraries

int main()
{
	setup_logger();

	const std::string MODEL_PATH = "models/source/kiu_1015162433_texture.glb";
	const u8 max_frames_in_flight = 2;
#ifdef DEBUG
	constexpr const bool validation_layers = true;
#else
	constexpr const bool validation_layers = false;
#endif

	gfx::Window window("owo", 800, 600);

	gfx::Renderer renderer(
		window,
		"demo",
		Renderer::make_version(0, 1, 0),
		max_frames_in_flight,
		validation_layers
	);

	ResourceHandle<GltfFile> gltf_file = ResourceManager::instance().load<GltfFile>(MODEL_PATH);
	ResourceHandle<Mesh> mesh = ResourceManager::instance().load<Mesh>(MODEL_PATH, renderer.device(), std::move(gltf_file), 0); // FIXME only mesh 0
	if (!mesh) { throw std::runtime_error("failed to load mesh!"); }

	float angle = 0.0f;
	std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();

	gfx::Transform transform_0 {
		.position = {0, 0, 0},
		.rotation = {0, 0, 0},
		.scale = {1.0, 1.0, 1.0}
	};

	gfx::Transform transform_1 {
		.position = {1, 1, 0},
		.rotation = {0, 0, 0},
		.scale = {1.0, 1.0, 1.0}
	};

	glm::mat4 view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	// glm::mat4 proj = glm::perspective(glm::radians(45.0f), static_cast<float>(swapchain->extent().width) / static_cast<float>(swapchain->extent().height), 0.1f, 10.0f);
	// glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)(2560.0 / 1440.0), 0.1f, 10.0f);
	glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)(16.0 / 9.0), 0.1f, 10.0f);

	while (!window.should_close())
	{
		window.poll_events();

		std::chrono::steady_clock::time_point curr = std::chrono::steady_clock::now();
		float delta_time = std::chrono::duration_cast<std::chrono::microseconds>(curr - last).count() / 1000000.0;
		angle += glm::radians(90.0f) * delta_time;
		transform_0.rotation[2] = angle;
		transform_1.rotation[2] = angle + 1;

		// renderer.set_camera(gfx::Camera::perspective(90, {0, 0, 5}, {0, 0, 0}));

		renderer.set_camera(view, proj);

		renderer.draw(mesh, transform_0);
		renderer.draw(mesh, transform_1);

		renderer.draw_frame();

		last = curr;
	}

	return 0;
}
