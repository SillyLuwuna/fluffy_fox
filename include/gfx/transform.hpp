#pragma once

#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>


namespace fluffy_fox::gfx
{
	struct Transform
	{
		glm::vec3 position;
		glm::vec3 rotation;
		glm::vec3 scale;

		glm::mat4 matrix() const
		{
			return glm::translate(glm::mat4(1.0f), position) *
				glm::mat4_cast(glm::quat(rotation)) *
				glm::scale(glm::mat4(1.0f), scale);
		}
	};
}
