#pragma once

#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_transform_2d.hpp>


namespace fluffy_fox::gfx::ui
{
	struct Transform
	{
		glm::vec2 position;
		glm::vec2 scale;
		glm::float32 angle;

		glm::mat3x2 matrix() const
		{
			glm::mat3 model{1.0f};
			model = glm::translate(model, position);
			model = glm::rotate(model, angle);
			model = glm::scale(model, scale);
			return model; // drops the bottom row for 3x2
		}
	};
}
