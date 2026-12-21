#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <fstream>

#include "engine/resource.hpp"
#include "gfx/device.hpp"

namespace fluffy_fox::gfx
{
	class Shader : public Resource
	{
	private:
		const Device& device_;
		vk::raii::ShaderModule shader_module_;
		vk::ShaderStageFlagBits stage_;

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
