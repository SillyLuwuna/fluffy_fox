#include "gfx/resources/material.hpp"
#include "core/log.hpp"
#include "gfx/descriptor_writer.hpp"

using namespace fluffy_fox::gfx;

Material::Material(const std::string& id, const ParamsNoLoad& params) :
	Resource(id, params),
	device_(params.device),
	allocator_(params.allocator),
	gltf_file_(nullptr),
	material_idx_(-1),
	frames_in_flight_(params.frames_in_flight),
	texture_(std::move(params.texture)),
	shader_material_(
		std::in_place,
		params.device,
		std::vector<ShaderMaterial>{{
			.roughness = params.roughness,
			.metallic = params.metallic
		}},
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
		vk::PipelineStageFlagBits2::eFragmentShader
	),
	frames_(create_frames(params.frames_in_flight, params.tint)),
	is_loaded_version_(true)
{ }

Material::Material(const std::string& gltf_file_path, const Params& params) :
	Resource(gltf_file_path, params),
	device_(params.device),
	allocator_(params.allocator),
	material_idx_(params.material_idx),
	frames_in_flight_(params.frames_in_flight),
	pre_load_tint_(params.tint),
	is_loaded_version_(false)
{
}

std::vector<MaterialFrame> Material::create_frames(u8 frames_in_flight, glm::vec3 tint) const
{
	std::vector<MaterialFrame> frames;

	for (u8 i = 0; i < frames_in_flight; i++)
	{
		frames.emplace_back(MaterialFrame {
			.descriptor = allocator_.allocate(),
			.tint = UniformBuffer<glm::vec3>(device_)
		});

		frames[i].tint.set(tint);

		DescriptorWriter()
			.write(0, *texture_)
			.write(1, frames[i].tint)
			.write(2, *shader_material_)
			.update(device_, frames[i].descriptor);
	}

	return frames;
}

bool Material::do_load()
{
	if (is_loaded_version_) return true; // version of constructor that loads it immediatelly

	if (material_idx_ < 0) return false;

	gltf_file_ = ResourceManager::instance().load<GltfFile>(path());
	if (!gltf_file_) return false;

	if ((u32)material_idx_ >= gltf_file_->get_model().materials_count) return false;

	const tg3_material& material = gltf_file_->get_model().materials[material_idx_];

	texture_ = ResourceManager::load<Texture>(path(), Texture::GltfParams {
		.device = device_,
		.texture_idx = material.pbr_metallic_roughness.base_color_texture.index,
	});

	if (!texture_)
	{
		std::unique_ptr pixels = std::make_unique<u8[]>(4);
		pixels[0] = 255;
		pixels[1] = 255;
		pixels[2] = 255;
		pixels[3] = 255;
		log::info("Material: no texture detected");
		texture_ = ResourceManager::load<Texture>("missing_texture", {
			.device = device_,
			.image = {
				.pixels = std::move(pixels),
				.width = 1,
				.height = 1,
				.channels = 4,
				.bytes = sizeof(u8) * 4
			}
		});
	}

	const float roughness = material.pbr_metallic_roughness.roughness_factor;
	const float metallic = material.pbr_metallic_roughness.metallic_factor;
	shader_material_.emplace(
		device_,
		std::vector<ShaderMaterial>{{
			.roughness = roughness,
			.metallic = metallic
		}},
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
		vk::PipelineStageFlagBits2::eFragmentShader
	);

	frames_ = create_frames(frames_in_flight_, pre_load_tint_);

	return true;
}

void Material::do_unload()
{

}
