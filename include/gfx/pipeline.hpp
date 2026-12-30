#pragma once

#include "engine/resource_manager.hpp"
#include "gfx/resources/shader.hpp"
#include "gfx/device.hpp"
#include "gfx/swapchain.hpp"
#include <vulkan/vulkan_raii.hpp>

#include <fluff/types.hpp>
using namespace fluff::types;


namespace fluffy_fox::gfx
{
	enum class FrontFace : u8
	{
		Clockwise = static_cast<u8>(vk::FrontFace::eClockwise),
		CounterClockwise = static_cast<u8>(vk::FrontFace::eCounterClockwise),
	};

	enum class ColorBlendingMode : u8
	{
		Opaque,
		Transparent
	};

	enum class CullMode : u8
	{
		None = static_cast<u8>(vk::CullModeFlagBits::eNone),
		Front = static_cast<u8>(vk::CullModeFlagBits::eFront),
		Back = static_cast<u8>(vk::CullModeFlagBits::eBack),
		All = static_cast<u8>(vk::CullModeFlagBits::eFrontAndBack),
	};

	enum class PolygonMode : u8
	{
		Fill = static_cast<u8>(vk::PolygonMode::eFill),
		Lines = static_cast<u8>(vk::PolygonMode::eLine),
		Points = static_cast<u8>(vk::PolygonMode::ePoint),
	};

	enum class MeshTopology : u8
	{
		Triangles = static_cast<u8>(vk::PrimitiveTopology::eTriangleList),
		TriangleFan = static_cast<u8>(vk::PrimitiveTopology::eTriangleFan),
		TriangleStrip = static_cast<u8>(vk::PrimitiveTopology::eTriangleStrip),
		Lines = static_cast<u8>(vk::PrimitiveTopology::eLineList),
		LineStrip = static_cast<u8>(vk::PrimitiveTopology::eLineStrip),
		Points = static_cast<u8>(vk::PrimitiveTopology::ePointList),
	};

	struct PipelineOpts
	{
		ResourceHandle<Shader> shader = nullptr;
		std::optional<vk::Format> color_format = vk::Format::eUndefined; // TODO undefined means get anything that's good, nullopt means don't use it
		std::optional<vk::Format> depth_format = vk::Format::eUndefined;
		vk::SampleCountFlagBits sample_count = vk::SampleCountFlagBits::e1;
		ColorBlendingMode color_blending_mode = ColorBlendingMode::Transparent;
		CullMode cull_mode = CullMode::Back;
		PolygonMode polygon_mode = PolygonMode::Fill;
		FrontFace front_face = FrontFace::CounterClockwise;
		MeshTopology mesh_topology = MeshTopology::Triangles;
		float line_width = 1.0;

		bool operator==(const PipelineOpts& other) const
		{
			if (shader != shader) return false;
			else if (color_format != other.color_format) return false;
			else if (depth_format != other.depth_format) return false;
			else if (sample_count != other.sample_count) return false;
			else if (color_blending_mode != other.color_blending_mode) return false;
			else if (cull_mode != other.cull_mode) return false;
			else if (polygon_mode != other.polygon_mode) return false;
			else if (front_face != other.front_face) return false;
			else if (mesh_topology != other.mesh_topology) return false;
			else if (line_width != other.line_width) return false;

			return true;
		}

		u64 hash() const
		{
			u64 seed = 0;

			fluff::hashing::hash_combine(seed, shader.hash());
			fluff::hashing::hash_combine(seed, color_format);
			fluff::hashing::hash_combine(seed, depth_format);
			fluff::hashing::hash_combine(seed, sample_count);
			fluff::hashing::hash_combine(seed, color_blending_mode);
			fluff::hashing::hash_combine(seed, cull_mode);
			fluff::hashing::hash_combine(seed, polygon_mode);
			fluff::hashing::hash_combine(seed, front_face);
			fluff::hashing::hash_combine(seed, mesh_topology);
			fluff::hashing::hash_combine(seed, line_width);

			return seed;
		}
	};

	class Pipeline
	{
	private:
		PipelineOpts opts_;

		vk::raii::PipelineLayout pipeline_layout_;
		vk::raii::Pipeline pipeline_;

		static vk::raii::PipelineLayout create_pipeline_layout(
			const Device& device,
			const Shader& shader
		);

		vk::raii::Pipeline create_pipeline(
			const Device& device,
			const Shader& shader,
			std::optional<vk::Format> format,
			std::optional<vk::Format> depth_format,
			const PipelineOpts& opts
		) const;

		static std::vector<vk::PipelineShaderStageCreateInfo> get_shader_stages(
			const Shader& shader
		);

		static std::vector<vk::DynamicState> get_dynamic_states();

		static vk::PipelineDynamicStateCreateInfo get_dynamic_state_info(
			const std::vector<vk::DynamicState>& dynamic_states
		);

		static vk::PipelineVertexInputStateCreateInfo get_vertex_input_info(
			const vk::VertexInputBindingDescription& binding_description,
			const std::vector<vk::VertexInputAttributeDescription>& attribute_descriptions
		);

		static vk::PipelineInputAssemblyStateCreateInfo get_input_assembly(
			MeshTopology mesh_topology
		);

		static vk::PipelineViewportStateCreateInfo get_viewport_state();

		static vk::PipelineRasterizationStateCreateInfo get_rasterizer(
			PolygonMode polygon_mode,
			CullMode cull_mode,
			FrontFace front_face,
			float line_width
		);

		static vk::PipelineMultisampleStateCreateInfo get_multisampler(
			vk::SampleCountFlagBits sample_count
		);

		static vk::PipelineDepthStencilStateCreateInfo get_depth_stencil();

		static vk::PipelineColorBlendAttachmentState get_color_blend_attachment(
			ColorBlendingMode color_blending_mode
		);

		static vk::PipelineColorBlendStateCreateInfo get_color_blend(
			vk::PipelineColorBlendAttachmentState& color_blend_attachment
		);

		static vk::PipelineRenderingCreateInfo get_pipeline_rendering_create_info(
			vk::Format* color_format,
			std::optional<vk::Format> depth_format
		);

	public:
		Pipeline(
			const Device& device,
			const PipelineOpts& opts = {}
		);

		bool operator==(const Pipeline& other) const;
		u64 hash() const;

		inline const vk::raii::PipelineLayout& layout() const { return pipeline_layout_; }
		inline const vk::raii::Pipeline& pipeline() const { return pipeline_; }
		inline const PipelineOpts& opts() const { return opts_; }
	};
}

namespace std
{
	template <>
	struct hash<fluffy_fox::gfx::PipelineOpts>
	{
		std::size_t operator()(const fluffy_fox::gfx::PipelineOpts& opt) const
		{
			return opt.hash();
		}
	};
}
