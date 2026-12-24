#pragma once

#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::gfx
{
	struct Image
	{
		std::unique_ptr<u8[]> pixels;
		i32 width;
		i32 height;
		i32 channels;
		u64 bytes;

		inline Image& operator=(std::nullptr_t)
		{
			pixels = nullptr;
			return *this;
		}

		static inline u64 get_bytes(i32 width, i32 height, i32 channels)
		{
			return width * height * channels * sizeof(u8);
		}

		static Image create(i32 width, i32 height, i32 channels)
		{
			Image img;
			img.width = width;
			img.height = height;
			img.channels = channels;
			img.bytes = get_bytes(width, height, channels);
			img.pixels = std::make_unique<u8[]>(img.bytes);
			return img;
		}

		std::span<const u8> pixel_span() const
		{
			return {pixels.get(), bytes};
		}
	};
}
