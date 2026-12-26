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

		// this way no copying is done by accident with an assignment operator
		inline Image clone() const
		{
			Image copy;
			copy.pixels = std::make_unique<u8[]>(bytes);
			memcpy(copy.pixels.get(), pixels.get(), bytes);
			copy.width = width;
			copy.height = height;
			copy.channels = channels;
			copy.bytes = bytes;

			return copy;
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
