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

	const u8 frames_in_flight = 2;
#ifdef DEBUG
	constexpr const bool validation_layers = true;
#else
	constexpr const bool validation_layers = false;
#endif

	gfx::Window window("owo", 800, 600);

	gfx::Renderer renderer(
		window,
		"demo",
		gfx::Renderer::make_version(0, 2, 0),
		frames_in_flight,
		validation_layers
	);

	gfx::GpuAssets loader(renderer);

	gfx::Model togore = loader.load_model("models/togore/scene.gltf");
	gfx::Model shia = loader.load_model("models/shia/ShiaPlushie.glb");
	// gfx::Model togore = loader.load_model("models/asriel/scene.gltf");
	gfx::Model shiba = loader.load_model("models/shiba/shiba.glb");
	gfx::Model fox = loader.load_model("models/fox/fox.gltf");

	float angle = 0.0f;

	gfx::Transform fox_transform {
		.position = {-50, 0, 0},
		.rotation = {0, 0, 0},
		.scale = {0.2, 0.2, 0.2}
	};

	gfx::Transform center_transform {
		.position = {0, 0, -1},
		.rotation = {0, glm::radians(180.0f), 0},
		.scale = {1.0, 1.0, 1.0}
	};

	gfx::Transform togore_transform {
		.position = {50, 0, 0},
		.rotation = {0, 0, 0},
		.scale = {1.0, 1.0, 1.6}
	};

	gfx::Transform shiba_transform {
		.position = {-5, 0, 0},
		.rotation = {0, 0, 0},
		.scale = {1.0, 1.0, 1.0}
	};

	renderer.set_clear_color({0.00, 0.75, 1.00});
	// renderer.set_clear_color({0.00, 0.00, 0.00});

	const u64 stat_cooldown_us = 1000000;
	// const u64 target_fps = 15000;
	const u64 target_fps = 120;
	auto last_frame_time = std::chrono::high_resolution_clock::now();
	u64 stat_elapsed = 0;
	u64 stat_elapsed_curr = 0;
	u64 frame_count = 0;
	i64 delta_t_correction = 0;

	bool left = false;
	bool right = false;
	bool front = false;
	bool back = false;
	bool up = false;
	bool down = false;

	window.key_pressed_event().subscribe([&](input::KeyInput key){
		if (key.pressed)
		{
			if (key.key_code == input::KeyCode::a) { left = true; }
			else if (key.key_code == input::KeyCode::d) { right = true; }
			else if (key.key_code == input::KeyCode::w) { front = true; }
			else if (key.key_code == input::KeyCode::s) { back = true; }
			else if (key.key_code == input::KeyCode::space) { up = true; }
			else if (key.key_code == input::KeyCode::left_shift) { down = true; }
		}
		else
		{
			if (key.key_code == input::KeyCode::a) { left = false; }
			else if (key.key_code == input::KeyCode::d) { right = false; }
			else if (key.key_code == input::KeyCode::w) { front = false; }
			else if (key.key_code == input::KeyCode::s) { back = false; }
			else if (key.key_code == input::KeyCode::space) { up = false; }
			else if (key.key_code == input::KeyCode::left_shift) { down = false; }
		}
	});

	window.set_cursor_mode(input::CursorMode::endless);


	glm::vec2 mouse_pos = {0, 0};
	// glm::vec2 mouse_delta = {0, 0};

	window.cursor_move_event().subscribe([&](double x, double y){
		mouse_pos = { x, y };
		// glm::vec2 new_mouse_pos = { x, y };
		// mouse_delta = (new_mouse_pos - mouse_pos);
		// mouse_pos = new_mouse_pos;
		// log::info(std::to_string(mouse_scalar) + " (" + std::to_string(mouse_vec[0]) + "," + std::to_string(mouse_vec[1]) + ")");
	});

	glm::vec3 camera_pos = {2, 2, 2};
	// glm::vec3 camera_look = {0, 0, 0};
	// glm::vec3 camera_front = glm::normalize(camera_look - camera_pos);

	glm::vec2 last_mouse_pos = mouse_pos;

	float camera_yaw = 0;
	float camera_pitch = 0;

	float sensitivity = 0.10f;
	float speed = 2.00;

	while (!window.should_close())
	{
		window.poll_events();

		auto frame_start_time = std::chrono::high_resolution_clock::now();
		u64 delta_us = std::chrono::duration_cast<std::chrono::microseconds>(frame_start_time - last_frame_time).count();
		float delta_ms = (float)delta_us / 1000000.0;
		last_frame_time = frame_start_time;

		stat_elapsed += delta_us;
		stat_elapsed_curr += delta_us;
		if (stat_elapsed >= stat_cooldown_us)
		{
			// spdlog::info("fps: {:.2f}", (double)frame_count / ((double)stat_elapsed_curr / 1000000.0));
			stat_elapsed -= stat_cooldown_us;
			stat_elapsed_curr = 0;
			frame_count = 0;
		}

		glm::vec2 mouse_delta = (mouse_pos - last_mouse_pos) * sensitivity * delta_ms;
		last_mouse_pos = mouse_pos;

		camera_yaw -= mouse_delta.x;
		camera_pitch -= mouse_delta.y;

		// camera_pitch = glm::clamp<float>(camera_pitch, -(glm::half_pi<float>() - 0.01), (glm::half_pi<float>() - 0.01));
		// camera_yaw = glm::mod<float>(camera_yaw, glm::pi<float>());

		glm::vec3 camera_front = glm::normalize(glm::vec3{
			glm::cos(camera_yaw) * glm::cos(camera_pitch),
			glm::sin(camera_yaw) * glm::cos(camera_pitch),
			glm::sin(camera_pitch)
		});

		glm::vec3 camera_left = -glm::normalize(glm::cross(camera_front, {0, 0, 1}));
		glm::vec3 camera_up = glm::normalize(glm::cross(camera_front, camera_left));

		if (front) { camera_pos += camera_front * speed * delta_ms; }
		if (back) { camera_pos -= camera_front * speed * delta_ms; }
		if (left) { camera_pos += camera_left * speed * delta_ms; }
		if (right) { camera_pos -= camera_left * speed * delta_ms; }
		if (up) { camera_pos += camera_up * speed * delta_ms; }
		if (down) { camera_pos -= camera_up * speed * delta_ms; }

		double delta_time = delta_us / 1000000.0;
		angle += glm::radians(90.0f) * delta_time;

		togore_transform.rotation[2] = angle;
		shiba_transform.rotation[2] = -angle;
		fox_transform.rotation[2] = angle;
		center_transform.rotation[2] = angle;

		glm::vec3 camera_look = camera_pos + camera_front;
		renderer.set_camera(gfx::Camera::perspective(camera_pos, camera_look, 45));

		// togore.set_tint({0, 1, 0});
		renderer.draw(togore, togore_transform);
		renderer.draw(shia, center_transform);
		renderer.draw(shiba, shiba_transform);
		renderer.draw(fox, fox_transform);

		renderer.draw_frame();

		frame_count++;

		u64 target_delta_us = 1000000 / target_fps;
		delta_t_correction += target_delta_us - delta_us;
		delta_t_correction = std::clamp(delta_t_correction, -(i64)target_delta_us, (i64)target_delta_us);
		u64 wait_us = (i64)(target_delta_us + delta_t_correction) < (i64)delta_us ? 0 : (target_delta_us - delta_us + delta_t_correction);
		std::this_thread::sleep_for(std::chrono::microseconds(wait_us));
	}

	renderer.device().logical().waitIdle();
	log::info("closing window.");

	return 0;
}
