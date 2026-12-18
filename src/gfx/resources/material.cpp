#include "gfx/resources/material.hpp"
#include "core/log.hpp"
#include "gfx/descriptor_writer.hpp"

using namespace fluffy_fox::gfx;

Material::Material(
	const Device& device,
	DescriptorAllocator& allocator,
	u8 frames_in_flight,
	ResourceHandle<Texture> texture,
	glm::vec3 tint
) :
	device_(device),
	allocator_(allocator),
	texture_(std::move(texture)) // caller -> copy -> params -> move -> variable
{
	for (u8 i = 0; i < frames_in_flight; i++)
	{
		frames_.emplace_back(MaterialFrame {
			.descriptor = allocator_.allocate(),
			.tint = UniformBuffer<glm::vec3>(device_)
		});

		frames_[i].tint.set(tint);

		DescriptorWriter()
			.write(0, *texture_)
			.write(1, frames_[i].tint)
			.update(device_, frames_[i].descriptor);
	}
}

// Material::Material(const Material& other) :
// 	device_(other.device_),
// 	allocator_(other.allocator_),
// 	texture_(other.texture_),
// 	descriptor_(other.descriptor_),
// 	tint_(device_)
// {
// 	tint_.set(other.tint_.get());
// }
