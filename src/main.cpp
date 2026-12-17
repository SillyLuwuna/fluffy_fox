#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <glm/glm.hpp>
#include "gfx/gpu_assets.hpp"
#include "gfx/renderer.hpp"
#include "gfx/window.hpp"
#include "core/log.hpp"

using namespace fluffy_fox;

void setup_logger()
{
	spdlog::enable_backtrace(32);

	auto stdout_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
	stdout_sink->set_level(spdlog::level::debug);
	stdout_sink->set_pattern("[%^%l%$]  %v");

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

	GpuAssets gpu_assets(renderer);

	std::vector<ResourceHandle<Mesh>> wolf_meshes = gpu_assets.load_all_meshes("models/source/kiu_1015162433_texture.glb");
	std::vector<ResourceHandle<Mesh>> shiba_meshes = gpu_assets.load_all_meshes("models/shiba.glb");

	float angle = 0.0f;
	std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();

	gfx::Transform wolf_transform {
		.position = {1, 0, 0},
		.rotation = {0, 0, 0},
		.scale = {0.5, 0.5, 0.5}
	};

	gfx::Transform shiba_transform {
		.position = {-1, 0, 0},
		.rotation = {glm::radians(-90.0f), 0, 0},
		.scale = {1.0, 1.0, 1.0}
	};

	renderer.set_clear_color({0.00, 0.75, 1.00});
	// renderer.set_clear_color({0.00, 0.00, 0.00});

	double elapsed = 0;
	u64 count = 0;
	while (!window.should_close())
	{
		window.poll_events();

		std::chrono::steady_clock::time_point curr = std::chrono::steady_clock::now();
		double delta_time = std::chrono::duration_cast<std::chrono::microseconds>(curr - last).count() / 1000000.0;
		angle += glm::radians(90.0f) * delta_time;

		wolf_transform.rotation[0] = angle;
		wolf_transform.rotation[1] = angle;
		wolf_transform.rotation[2] = angle;
		shiba_transform.rotation[2] = -angle;

		renderer.set_camera(gfx::Camera::perspective({2, 2, 2}, {0, 0, 0}, 45));

		for (ResourceHandle<Mesh>& wolf_mesh : wolf_meshes)
		{
			renderer.draw(wolf_mesh, wolf_transform, { .tint = {1, 0, 0} });
		}
		for (ResourceHandle<Mesh>& shiba_mesh : shiba_meshes)
		{
			renderer.draw(shiba_mesh, shiba_transform, { .tint = {0, 1, 0} });
		}

		renderer.draw_frame();

		last = curr;

		elapsed += delta_time;
		count++;

		if (elapsed >= 1.0)
		{
			std::cout << count << " fps\n";
			elapsed = 0;
			count = 0;
		}
	}

	return 0;
}
