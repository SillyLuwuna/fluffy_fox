#pragma once

#include "gfx/descriptor_allocator.hpp"
#include "gfx/buffers/local_storage_buffer.hpp"
#include "gfx/resources/texture.hpp"
#include "gfx/buffers/uniform_buffer.hpp"
#include "engine/resource.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <tiny_gltf_v3.h>

#include <fluff/types.hpp>

using namespace fluff::types;

namespace fluffy_fox::gfx
{
	struct MaterialFrame
	{
		vk::DescriptorSet descriptor;
		UniformBuffer<glm::vec3> tint;
	};

	struct ShaderMaterial
	{
		float roughness;
		float metallic;
	};

	// TODO save pre-load variables in a struct, maybe heap allocated
	// and then delete them once loaded to save memory
	class Material : public Resource
	{
	private:
		const Device& device_;
		DescriptorAllocator& allocator_;
		ResourceHandle<GltfFile> gltf_file_;
		i32 material_idx_;
		u32 frames_in_flight_;
		glm::vec3 pre_load_tint_;

		ResourceHandle<Texture> texture_;
		std::optional<LocalStorageBuffer<ShaderMaterial>> shader_material_;

		std::vector<MaterialFrame> frames_;

		bool is_loaded_version_;

		std::vector<MaterialFrame> create_frames(u32 frames_in_flight, glm::vec3 tint) const;

	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			DescriptorAllocator& allocator;
			i32 material_idx;
			u32 frames_in_flight;
			glm::vec3 tint = {1, 1, 1};

			std::string key() const {
				return "#material" + std::to_string(material_idx);
			};
		};

		struct ParamsNoLoad
		{
			const Device& device;
			DescriptorAllocator& allocator;
			u32 frames_in_flight;
			ResourceHandle<Texture> texture;
			float roughness = 0.7;
			float metallic = 0.1;
			glm::vec3 tint = {1, 1, 1};

			std::string key(const std::string& path) const {
				return path;
			};
		};

		explicit Material(const std::string& id, const ParamsNoLoad& params);
		explicit Material(const std::string& gltf_file_path, const Params& params);
		~Material() override { unload(); }

		// Material(const Material& other);

		inline const Texture& texture() const { return *texture_; }

		inline glm::vec3 tint(u32 frame) const { return frames_[frame].tint.get(); }
		// FIXME doesn't permanently set tint
		// if someone has blue tint, then sets red for a single frame, only that frame
		// will be red.
		inline void set_tint(u32 frame, glm::vec3 tint) { frames_[frame].tint.set(tint); }
		inline const vk::DescriptorSet descriptor_set(u32 frame) const { return frames_[frame].descriptor; }
	};
}

