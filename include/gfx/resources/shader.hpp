#pragma once

#include <fluff/hashing/hasher.hpp>
#include <unordered_map>
#include <vulkan/vulkan_raii.hpp>

#include <fstream>
#include <spirv_reflect.h>

#include "core/log.hpp"
#include "engine/resource.hpp"
#include "gfx/device.hpp"

namespace fluffy_fox::gfx
{
	struct BindingSetHash
	{
		std::size_t operator()(const std::pair<u32, u32>& val) const
		{
			std::size_t seed = 0;
			fluff::hashing::hash_combine(seed, val.first);
			fluff::hashing::hash_combine(seed, val.second);
			return seed;
		}
	};

	using ShaderSetSizeMap = std::unordered_map<std::pair<u32, u32>, u32, BindingSetHash>;
	using ShaderSetOptionalMap = std::unordered_map<std::pair<u32, u32>, bool, BindingSetHash>;

	struct ShaderEntryPoint
	{
		vk::ShaderStageFlagBits stage;
		std::string name;
	};

	struct ShaderSource
	{
		const std::vector<u32>& code;
		ShaderEntryPoint entry_point;
	};

	enum class ShaderBindingType
	{
		Buffer,
		Image,
		Sampler,
		CombinedImageSampler,
		Other
	};

	struct ShaderBufferInfo
	{
		u32 element_size;
		u32 size_lower_bound;
		u32 size_upper_bound;
	};

	struct ShaderTypeInfo
	{
		ShaderBindingType type;
		u32 element_count;
		std::optional<ShaderBufferInfo> buffer_info;
	};

	struct ShaderDescription
	{
		std::vector<std::vector<ShaderTypeInfo>> binding_info;
		std::vector<std::vector<vk::DescriptorSetLayoutBinding>> descriptor_set_bindings;
		std::vector<vk::raii::DescriptorSetLayout> descriptor_sets;
		std::optional<vk::PushConstantRange> push_constants;
		std::vector<ShaderEntryPoint> entry_points;
		vk::VertexInputBindingDescription vertex_binding;
		std::vector<vk::VertexInputAttributeDescription> vertex_attributes;
	};

	class Shader : public Resource
	{
	private:
		static bool spv_check(SpvReflectResult result);

		template <class T, class F>
		static std::optional<std::vector<T*>> enumerate(
			F function,
			const SpvReflectShaderModule& module,
			const char* entry
		);

		static std::optional<std::string> find_entry(
			const SpvReflectShaderModule& module,
			const ShaderSource& src
		);

		static bool reflect_vertex_inputs(
			const SpvReflectShaderModule& module,
			const char* entry,
			ShaderDescription& out
		);

		struct SpvModule
		{
			SpvReflectShaderModule module{};
			bool is_valid;

			explicit SpvModule(const std::vector<u32>& code)
			{
				is_valid = spv_check(spvReflectCreateShaderModule(
					code.size() * sizeof(u32),
					code.data(),
					&module
				));
			}

			~SpvModule()
			{
				spvReflectDestroyShaderModule(&module);
			}

			SpvModule(const SpvModule&) = delete;
			SpvModule& operator=(const SpvModule&) = delete;
		};

	private:
		const Device& device_;
		std::vector<ShaderEntryPoint> entry_points_;
		std::optional<ShaderSetSizeMap*> runtime_array_sizes_;
		std::optional<ShaderSetOptionalMap*> optionals_;

		vk::raii::ShaderModule shader_module_;
		ShaderDescription shader_description_;

		// returns empty vector when an error ocurred
		static std::vector<char> read_file(const std::string& filename)
		{
			std::ifstream file(filename, std::ios::ate | std::ios::binary);

			if (!file.is_open())
			{
				return std::vector<char>();
			}

			std::vector<char> buffer(file.tellg());
			file.seekg(0, std::ios::beg);
			file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
			file.close();

			return buffer;
		}

		vk::raii::DescriptorSetLayout create_descriptor_set_layout(
			const std::vector<vk::DescriptorSetLayoutBinding>& bindings,
			const std::vector<vk::DescriptorBindingFlags>& flags = {}
		) const;

		std::vector<u32> compile_slang(const std::vector<std::string>& files);

		static ShaderBindingType classify(SpvReflectDescriptorType type);

		std::optional<ShaderDescription> reflect(std::span<const ShaderSource> src) const;


	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			vk::ShaderStageFlagBits shader_stage;
			std::vector<ShaderEntryPoint> entry_points;
			std::optional<ShaderSetSizeMap*> runtime_array_sizes = std::nullopt;
			std::optional<ShaderSetOptionalMap*> optionals = std::nullopt;

			std::string key() const { return {}; }
		};

		explicit Shader(const std::string& id, const Params& params);
		~Shader() override { unload(); }

		inline const vk::raii::ShaderModule& module() const { return shader_module_; }
		inline const ShaderDescription& description() const { return shader_description_; }
	};
}
