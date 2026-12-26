#include "gfx/resources/texture.hpp"
#include "gfx/gpu/gpu.hpp"
#include <cmath>

using namespace fluffy_fox::gfx;

Texture::Texture(const std::string& gltf_file_path, const GltfParams& params) :
	Resource(gltf_file_path, params),
	device_(params.device),
	gltf_file_(nullptr),
	texture_idx_(params.texture_idx),
	gpu_image_(GpuImage::empty()),
	sampler_(nullptr),
	should_load_(true),
	load_gltf_(true)
{ }

Texture::Texture(const std::string& id, const Params& params) :
	Resource(id, params),
	device_(params.device),
	gltf_file_(nullptr),
	texture_idx_(-1),
	gpu_image_(Gpu::upload_image(
		device_,
		params.image,
		get_mip_levels(params.image.width, params.image.height)
	)),
	sampler_(create_sampler(params.device, false)),
	image_(params.image.clone()),
	should_load_(false),
	load_gltf_(false)
{ }

Texture::Texture(const std::string& path, const ImageParams& params) :
	Resource(path, params),
	device_(params.device),
	gltf_file_(nullptr),
	texture_idx_(-1),
	gpu_image_(GpuImage::empty()),
	sampler_(nullptr),
	should_load_(true),
	load_gltf_(false)
{

}


bool Texture::do_load()
{
	if (!should_load_) return true;

	return load_gltf_ ? load_gltf() : load_image();
}

bool Texture::load_image()
{
	Image image;
	u8* pixels = stbi_load(
		path().c_str(),
		&image.width,
		&image.height,
		&image.channels,
		4 // desired channels
	);
	if (!pixels) return false;
	image.channels = 4;

	image.bytes = Image::get_bytes(image.width, image.height, image.channels);
	image.pixels = std::make_unique<u8[]>(image.bytes);
	memcpy(image.pixels.get(), pixels, image.bytes);
	stbi_image_free(pixels);

	// u32 mip_levels = get_mip_levels(image.width, image.height); // FIXME make mip levels a choice
	u32 mip_levels = 1; // FIXME make mip levels a choice
	gpu_image_ = Gpu::upload_image(device_, image, mip_levels);
	sampler_ = create_sampler(device_, false);

	image_ = std::move(image);
	image_.pixels = nullptr;

	return true;
}

bool Texture::load_gltf()
{
	if (texture_idx_ < 0) return false;

	gltf_file_ = ResourceManager::instance().load<GltfFile>(path());
	if (!gltf_file_) return false;

	if ((u32)texture_idx_ >= gltf_file_->get_model().textures_count) return false;

	Image image;
	const tg3_image* gltf_image = get_texture_image(gltf_file_->get_model(), texture_idx_);
	if (gltf_image == nullptr)
	{
		// TODO extract to "get_default_texture()"

		// FIXME
		log::error("Texture: could not load texture, but made it anyway (fixme!)");
		// sample image if none was found
		image.width = 1;
		image.height = 1;
		image.bytes = image.width * image.height * 4;
		image.pixels = std::make_unique<u8[]>(image.bytes);
		memset(image.pixels.get(), 255, image.bytes);
		// return false;
	}
	else
	{
		if (!decode_image(gltf_file_->get_model(), *gltf_image, image)) return false;
	}


	u32 mip_levels = get_mip_levels(image.width, image.height);
	gpu_image_ = Gpu::upload_image(device_, image, mip_levels);
	sampler_ = create_sampler(device_, true);

	image_ = std::move(image);
	image_.pixels = nullptr;

	return true;
}

u32 Texture::get_mip_levels(i32 width, i32 height) const
{
	return static_cast<u32>(std::floor(std::log2(std::max(width, height)))) + 1;
}

vk::raii::Sampler Texture::create_sampler(const Device& device, bool repeat) const
{
	vk::PhysicalDeviceProperties properties = device.physical().getProperties();

	vk::SamplerCreateInfo sampler_info {
		.magFilter = vk::Filter::eLinear, // when close to camera, magnify
		.minFilter = vk::Filter::eLinear, // when far away from camera, minify
		.mipmapMode = vk::SamplerMipmapMode::eLinear, // eNearest to select nearest mipmap, eLinear to interpolate between the two with the Filters
		.addressModeU = repeat ? vk::SamplerAddressMode::eRepeat : vk::SamplerAddressMode::eClampToEdge,
		.addressModeV = repeat ? vk::SamplerAddressMode::eRepeat : vk::SamplerAddressMode::eClampToEdge,
		.addressModeW = repeat ? vk::SamplerAddressMode::eRepeat : vk::SamplerAddressMode::eClampToEdge,
		.mipLodBias = 0.0f, // bias for mipmap selection
		.anisotropyEnable = true,
		.maxAnisotropy = properties.limits.maxSamplerAnisotropy, // PERF slow, could select a lower value
		.compareEnable = false,
		.compareOp = vk::CompareOp::eAlways,
		.minLod = 0.0f,
		.maxLod = vk::LodClampNone, // 0.0f to disable
		.borderColor = vk::BorderColor::eIntOpaqueBlack,
		.unnormalizedCoordinates = false,
	};

	return vk::raii::Sampler(device.logical(), sampler_info);
}

void Texture::do_unload()
{
	if (!is_loaded()) return;

	gltf_file_ = nullptr;
	sampler_ = nullptr;
}

const tg3_image* Texture::get_texture_image(const tg3_model& model, u32 texture_index)
{
	// if (primitive.material < 0) return nullptr;
	//
	// const tg3_material* material = &model.materials[primitive.material];
	// i32 texture_index = material->pbr_metallic_roughness.base_color_texture.index;
	// if (texture_index < 0) return nullptr;

	const tg3_texture* texture = &model.textures[texture_index];
	i32 image_index = texture->source;
	if (image_index < 0) return nullptr;

	return &model.images[image_index];
}

std::string Texture::get_base_dir()
{
	const std::string& file_path = path();

	size_t pos = file_path.find_last_of("/\\"); // "/" for linux and "\" for windows
	if (pos == std::string::npos) return "";
	return file_path.substr(0, pos);
}

bool Texture::decode_image(const tg3_model& model, const tg3_image& image, Image& out_image)
{
	const uint8_t* encoding = nullptr;
	u64 encoding_size = 0;
	std::vector<u8> file_bytes;

	if (image.buffer_view >= 0)
	{
		const tg3_buffer_view& buffer_view = model.buffer_views[image.buffer_view];
		const tg3_buffer& buffer = model.buffers[buffer_view.buffer];
		encoding = buffer.data.data + buffer_view.byte_offset;
		encoding_size = (u64)buffer_view.byte_length;
	}
	else if (image.image.count > 0)
	{
		encoding = image.image.data;
		encoding_size = (u64)image.image.count;
	}
	else if (image.uri.len > 0 && !tg3_is_data_uri(image.uri.data, image.uri.len))
	{
		std::string path = get_base_dir() + "/" + std::string(image.uri.data, image.uri.len);
		FILE* file = fopen(path.c_str(), "rb");
		if (!file) return false;
		fseek(file, 0, SEEK_END);
		long file_size = ftell(file);
		fseek(file, 0, SEEK_SET);
		file_bytes.resize((size_t)file_size);
		fread(file_bytes.data(), 1, (size_t)file_size, file);
		fclose(file);
		encoding = file_bytes.data();
		encoding_size = file_bytes.size();
	}

	if (!encoding) return false;

	// FIXME is num_components really the same as num_channels
	u8* pixels = stbi_load_from_memory(
		encoding,
		(i32)encoding_size,
		&out_image.width,
		&out_image.height,
		&out_image.channels,
		STBI_rgb_alpha
	);

	if (!pixels) return false;

	out_image.bytes = out_image.width * out_image.height * 4; // channels should be 4
	out_image.pixels = std::make_unique<u8[]>(out_image.bytes);
	memcpy(out_image.pixels.get(), pixels, out_image.bytes);

	stbi_image_free(pixels);

	return true;
}

vk::DescriptorImageInfo Texture::descriptor_info() const
{
	return {
		.sampler = sampler_,
		.imageView = gpu_image_.view,
		.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
	};
}
