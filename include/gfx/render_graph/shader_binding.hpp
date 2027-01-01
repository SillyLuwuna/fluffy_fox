#pragma once

#include "vulkan/vulkan.hpp"
#include "gfx/gpu/gpu_buffer2.hpp"
#include "gfx/resources/shader.hpp"
#include "gfx/gpu/gpu_image2.hpp"
#include "gfx/render_graph/type_info.hpp"

#include <fluff/types.hpp>
#include <variant>
using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct ShaderSetKey
	{
		mutable std::size_t hash_cache = ~0ull;
		std::string shader_id;
		u64 set_number;

		constexpr u64 hash() const
		{
			if (hash_cache == ~0ull)
			{
				hash_cache = 0;
				fluff::hashing::hash_combine(hash_cache, shader_id);
				fluff::hashing::hash_combine(hash_cache, set_number);
			}
			return hash_cache;
		}

		bool operator==(const ShaderSetKey& other) const = default;
	};

	struct ShaderSetFrameKey
	{
		mutable std::size_t hash_cache = ~0ull;
		ShaderSetKey set_key;
		bool persistent;
		u64 id;

		constexpr u64 hash() const
		{
			if (hash_cache == ~0ull)
			{
				hash_cache = 0;
				fluff::hashing::hash_combine(hash_cache, set_key.hash());
				fluff::hashing::hash_combine(hash_cache, persistent);
				fluff::hashing::hash_combine(hash_cache, id);
			}
			return hash_cache;
		}

		// TODO make constructor and make hash_cache private?
		// FIXME very easy to set .hash_cache and make it malfunction

		bool operator==(const ShaderSetFrameKey& other) const = default;
	};

	struct ShaderResourceBuffer
	{
		GpuBuffer2 buffer;
	};

	struct ShaderResourceImage
	{
		GpuImage2 image;
	};

	struct ShaderResourceSampler
	{
		vk::raii::Sampler sampler;
	};

	struct ShaderResourceCombined
	{
		GpuImage2 image;
		vk::raii::Sampler sampler;
	};

	using ShaderResource = std::variant<
		ShaderResourceBuffer,
		ShaderResourceImage,
		ShaderResourceSampler,
		ShaderResourceCombined
	>;

	struct ShaderBinding
	{
		std::vector<ShaderResource> units; // size 1 unless it's an array
		std::optional<ShaderBufferInfo> buffer_info;
	};
}

namespace std
{
	template <>
	struct hash<fluffy_fox::gfx::ShaderSetKey>
	{
		std::size_t operator()(const fluffy_fox::gfx::ShaderSetKey& key)
		{
			return key.hash();
		}
	};

	template <>
	struct hash<fluffy_fox::gfx::ShaderSetFrameKey>
	{
		std::size_t operator()(const fluffy_fox::gfx::ShaderSetFrameKey& key)
		{
			return key.hash();
		}
	};
}
