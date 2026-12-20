#pragma once

#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace fluffy_fox::gfx
{
	struct Camera
	{
		glm::mat4 view;
		glm::mat4 proj;
		glm::vec3 pos;

		constexpr static Camera perspective(glm::vec3 pos, glm::vec3 look_at, float fov)
		{
			static const glm::vec3 up = {0.0f, 0.0f, 1.0f};
			static const float aspect_ratio = 16.0 / 9.0;
			static const float near_plane = 0.1f;
			static const float far_plane = 1000.0f;

			Camera camera;

			camera.view = glm::lookAt(pos, look_at, up);
			camera.proj = glm::perspective(glm::radians(fov), aspect_ratio, near_plane, far_plane);
			camera.pos = pos;

			return camera;
		}
	};
}
