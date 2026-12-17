#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <glm/glm.hpp>
#include "gfx/gpu_assets.hpp"
#include "gfx/renderer.hpp"
#include "gfx/window.hpp"
#include "core/log.hpp"
#include <algorithm>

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

	const u64 stat_cooldown_us = 1000000;
	const u64 target_fps = 360;
	auto last_frame_time = std::chrono::high_resolution_clock::now();
	u64 stat_elapsed = 0;
	u64 stat_elapsed_curr = 0;
	u64 frame_count = 0;
	i64 delta_t_correction = 0;

	while (!window.should_close())
	{
		window.poll_events();

		auto frame_start_time = std::chrono::high_resolution_clock::now();
		u64 delta_us = std::chrono::duration_cast<std::chrono::microseconds>(frame_start_time - last_frame_time).count();
		last_frame_time = frame_start_time;

		stat_elapsed += delta_us;
		stat_elapsed_curr += delta_us;
		if (stat_elapsed >= stat_cooldown_us)
		{
			spdlog::info("fps: {:.2f}", (double)frame_count / ((double)stat_elapsed_curr / 1000000.0));
			stat_elapsed -= stat_cooldown_us;
			stat_elapsed_curr = 0;
			frame_count = 0;
		}

		double delta_time = delta_us / 1000000.0;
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

		frame_count++;

		u64 target_delta_us = 1000000 / target_fps;
		delta_t_correction += target_delta_us - delta_us;
		delta_t_correction = std::clamp(delta_t_correction, -(i64)target_delta_us, (i64)target_delta_us);
		u64 wait_us = (i64)(target_delta_us + delta_t_correction) < (i64)delta_us ? 0 : (target_delta_us - delta_us + delta_t_correction);
		std::this_thread::sleep_for(std::chrono::microseconds(wait_us));
	}

	log::info("closing window.");

	return 0;
}
