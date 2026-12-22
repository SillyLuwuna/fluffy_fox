#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fstream>
#include <spirv_reflect.h>

#include "engine/resource.hpp"
#include "gfx/device.hpp"

namespace fluffy_fox::gfx
{
	struct ShaderStage
	{
		const std::vector<u32>& code;
		vk::ShaderStageFlagBits stage;
		std::string entry_point;
	};

	struct ShaderReflection
	{
		std::vector<std::vector<vk::DescriptorSetLayoutBinding>> descriptor_sets;
		std::optional<vk::PushConstantRange> push_constants;
		std::vector<std::string> entry_points;
		std::optional<vk::VertexInputBindingDescription> vertex_binding;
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
			const ShaderStage& stage
		);

		static bool reflect_vertex_inputs(
			const SpvReflectShaderModule& module,
			const char* entry,
			ShaderReflection& out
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
		vk::raii::ShaderModule shader_module_;
		vk::ShaderStageFlagBits stage_;

		ShaderReflection shader_reflection_;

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

		std::vector<u32> compile_slang(const std::vector<std::string>& files);

		static ShaderReflection reflect(std::span<const ShaderStage> stages);


	protected:
		bool do_load() override;
		void do_unload() override;

	public:
		struct Params
		{
			const Device& device;
			vk::ShaderStageFlagBits shader_stage;

			std::string key() const { return {}; }
		};

		explicit Shader(const std::string& id, const Params& params);
		~Shader() override { unload(); }

		const vk::raii::ShaderModule& get_shader_module() const;
		vk::ShaderStageFlagBits get_stage() const;
	};
}
