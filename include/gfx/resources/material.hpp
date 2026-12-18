#pragma once

#include "gfx/descriptor_allocator.hpp"
#include "gfx/resources/texture.hpp"
#include "gfx/uniform_buffer.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>

#include <fluff/types.hpp>

using namespace fluff::types;

#include "engine/resource.hpp"

namespace fluffy_fox::gfx
{
	struct MaterialFrame
	{
		vk::DescriptorSet descriptor;
		UniformBuffer<glm::vec3> tint;
	};

	// TODO when this class eventually pulls materials from the gltf file
	// don't pull the same material twice just because it was from
	// a different mesh/primitive, since some primitives reuse materials
	class Material
	{
	private:
		const Device& device_;
		DescriptorAllocator& allocator_;
		ResourceHandle<Texture> texture_;

		std::vector<MaterialFrame> frames_;

	public:
		explicit Material(
			const Device& device,
			DescriptorAllocator& allocator,
			u8 frames_in_flight,
			ResourceHandle<Texture> texture,
			glm::vec3 tint = {0, 0, 0}
		);

		// Material(const Material& other);

		inline const Texture& texture() const { return *texture_; }

		inline glm::vec3 tint(u8 frame) const { return frames_[frame].tint.get(); }
		inline void set_tint(u8 frame, glm::vec3 tint) { frames_[frame].tint.set(tint); }
		inline const vk::DescriptorSet descriptor_set(u8 frame) const
		{
			return frames_[frame].descriptor;
		}
	};
}

