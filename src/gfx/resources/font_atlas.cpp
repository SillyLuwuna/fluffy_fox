#include "gfx/resources/font_atlas.hpp"
#include "gfx/gpu/gpu.hpp"
#include "core/log.hpp"
#include <ranges>

using namespace fluffy_fox::gfx;

FontAtlas::FontAtlas(
	const Device& device,
	std::array<u32, 2> page_size
) :
	device_(device),
	page_size_(page_size),
	sampler_(create_sampler(device)),
	curr_page_(0),
	write_x_(0),
	write_y_(0),
	curr_height_(0)
{
	atlas_.emplace_back(create_atlas_page());
}

vk::raii::Sampler FontAtlas::create_sampler(const Device& device) const
{
	vk::SamplerCreateInfo sampler_info {
		.magFilter = vk::Filter::eLinear,
		.minFilter = vk::Filter::eLinear,
		.mipmapMode = vk::SamplerMipmapMode::eNearest,
		.addressModeU = vk::SamplerAddressMode::eClampToEdge,
		.addressModeV = vk::SamplerAddressMode::eClampToEdge,
		.addressModeW = vk::SamplerAddressMode::eClampToEdge,
		.anisotropyEnable = false,
		.compareEnable = false,
		.minLod = 0.0f,
		.maxLod = 0.0f,
	};

	return vk::raii::Sampler(device.logical(), sampler_info);
}

GpuImage FontAtlas::create_atlas_page() const
{
	GpuImage page = Gpu::create_image(
		device_,
		page_size_[0],
		page_size_[1],
		1,
		vk::SampleCountFlagBits::e1,
		vk::Format::eR8Unorm,
		vk::ImageTiling::eOptimal,
		vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
		vk::ImageAspectFlagBits::eColor,
		vk::MemoryPropertyFlagBits::eDeviceLocal
	);

	SingleTimeCommand command(device_);
	command.transition_image_layout(
		*page.image,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eShaderReadOnlyOptimal,
		{},
		vk::AccessFlagBits2::eShaderSampledRead,
		vk::PipelineStageFlagBits2::eTopOfPipe,
		vk::PipelineStageFlagBits2::eFragmentShader,
		vk::ImageAspectFlagBits::eColor,
		page.mip_levels
	);
	command.submit();

	return page;
}

void FontAtlas::add_glyph(const Image& glyph, u32 id)
{
	assert(glyph.channels == 1);
	assert((u32)glyph.width <= page_size_[0]);

	if (!glyph_fits_row(glyph)) move_next_row();
	if (!glyph_fits_page(glyph)) move_next_page();

	GlyphLocation& location = register_glyph(glyph, id);
	write_glyph(glyph, location);

	move_next_glyph(glyph);
}

bool FontAtlas::glyph_fits_row(const Image& glyph) const
{
	return (write_x_ + glyph.width) <= atlas_[curr_page_].width;
}

bool FontAtlas::glyph_fits_page(const Image& glyph) const
{
	return (write_y_ + glyph.height) <= atlas_[curr_page_].height;
}

void FontAtlas::move_next_row()
{
	write_x_ = 0;
	write_y_ += curr_height_;
	curr_height_ = 0;
}

void FontAtlas::move_next_page()
{
	if (atlas_.size() >= max_pages)
	{
		log::fatal("FontAtlas: reached max font atlas size");
	}
	atlas_.emplace_back(create_atlas_page());
	curr_page_++;
	write_x_ = 0;
	write_y_ = 0;
	curr_height_ = 0;
}

void FontAtlas::move_next_glyph(const Image& glyph)
{
	write_x_ += glyph.width;
	curr_height_ = std::max<u32>(curr_height_, glyph.height);
}

void FontAtlas::write_to_command(
	Command& command,
	const Image& glyph,
	const GlyphLocation& location
)
{
	GpuBuffer& staging = buffer_keep_alive_.emplace_back(Gpu::upload(
		device_,
		glyph.pixel_span(),
		vk::BufferUsageFlagBits::eTransferSrc,
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
		vk::PipelineStageFlagBits2::eTransfer
	));

	command.transition_image_layout(
		*atlas_[curr_page_].image,
		vk::ImageLayout::eShaderReadOnlyOptimal,
		vk::ImageLayout::eTransferDstOptimal,
		vk::AccessFlagBits2::eShaderSampledRead,
		vk::AccessFlagBits2::eTransferWrite,
		vk::PipelineStageFlagBits2::eFragmentShader,
		vk::PipelineStageFlagBits2::eCopy,
		vk::ImageAspectFlagBits::eColor,
		1
	);

	command.copy_buffer_to_image(
		staging,
		atlas_[curr_page_],
		vk::Offset3D { (i32)location.x, (i32)location.y, 0 },
		vk::Extent3D { location.width, location.height, 1 }
	);

	command.transition_image_layout(
		*atlas_[curr_page_].image,
		vk::ImageLayout::eTransferDstOptimal,
		vk::ImageLayout::eShaderReadOnlyOptimal,
		vk::AccessFlagBits2::eTransferWrite,
		vk::AccessFlagBits2::eShaderSampledRead,
		vk::PipelineStageFlagBits2::eCopy,
		vk::PipelineStageFlagBits2::eFragmentShader,
		vk::ImageAspectFlagBits::eColor,
		1
	);
}

void FontAtlas::write_glyph(const Image& glyph, const GlyphLocation& location)
{
	SingleTimeCommand command(device_);
	write_to_command(command, glyph, location);
	command.submit();
	buffer_keep_alive_.clear();
}

void FontAtlas::write_glyphs_bulk(
	const std::vector<Image>& glyphs,
	const std::vector<GlyphLocation*>& locations
)
{
	SingleTimeCommand command(device_);

	for (u32 i = 0; i < glyphs.size(); i++)
	{
		write_to_command(command, glyphs[i], *locations[i]);
	}

	command.submit();
	buffer_keep_alive_.clear();
}

GlyphLocation& FontAtlas::register_glyph(const Image& glyph, u32 id)
{
	auto [it, inserted] = glyph_locations_.try_emplace(id, GlyphLocation {
		.page = curr_page_,
		.x = write_x_,
		.y = write_y_,
		.width = (u32)glyph.width,
		.height = (u32)glyph.height
	});
	return it->second;
}

bool FontAtlas::has_glyph(u32 id) const
{
	return glyph_locations_.contains(id);
}

void FontAtlas::add_glyphs_bulk(
	const std::vector<Image>& glyphs,
	const std::vector<u32>& ids
)
{
	std::vector<GlyphLocation*> locations;
	locations.reserve(glyphs.size());

	for (u32 i = 0; i < glyphs.size(); i++)
	{
		u32 id = ids[i];

		const Image& glyph = glyphs[i];

		assert(glyph.channels == 1);
		assert((u32)glyph.width <= page_size_[0]);

		if (!glyph_fits_row(glyph)) move_next_row();
		if (!glyph_fits_page(glyph)) move_next_page();

		GlyphLocation& location = register_glyph(glyph, id);
		locations.emplace_back(&location);

		move_next_glyph(glyph);
	}

	write_glyphs_bulk(glyphs, locations);
}

std::vector<vk::DescriptorImageInfo> FontAtlas::descriptor_infos() const
{
	return atlas_ | std::views::transform([&](auto& page) {
		return vk::DescriptorImageInfo {
			.sampler = sampler_,
			.imageView = page.view,
			.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
		};
	}) | std::ranges::to<std::vector>();
}

std::optional<const GlyphLocation*> FontAtlas::location(u32 id) const
{
	auto it = glyph_locations_.find(id);
	if (it == glyph_locations_.end()) return std::nullopt;
	return &it->second;
}
