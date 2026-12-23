#pragma once

#include "engine/resource_manager.hpp"
#include "gfx/resources/shader.hpp"
#include "gfx/device.hpp"
#include "gfx/swapchain.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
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
		bool depth_testing = true;
		bool multisampling = true;
		ColorBlendingMode color_blending_mode = ColorBlendingMode::Transparent;
		CullMode cull_mode = CullMode::Back;
		PolygonMode polygon_mode = PolygonMode::Fill;
		FrontFace front_face = FrontFace::CounterClockwise;
		MeshTopology mesh_topology = MeshTopology::Triangles;
		float line_width = 1.0;
	};

	class Pipeline
	{
	private:
		vk::raii::PipelineLayout pipeline_layout_;
		vk::raii::Pipeline pipeline_;

		std::vector<vk::DescriptorSetLayoutBinding> get_descriptor_set_layout_bindings() const;

		static vk::raii::PipelineLayout create_pipeline_layout(
			const Device& device,
			const Shader& shader
		);

		static vk::raii::DescriptorSetLayout create_descriptor_set_layout(
			const Device& device,
			const std::vector<vk::DescriptorSetLayoutBinding>& bindings
		);

		vk::raii::Pipeline create_pipeline(
			const Device& device,
			const Shader& shader,
			const Swapchain& swapchain,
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
			const Device& device,
			bool enabled
		);

		static vk::PipelineDepthStencilStateCreateInfo get_depth_stencil();

		static vk::PipelineColorBlendAttachmentState get_color_blend_attachment(
			ColorBlendingMode color_blending_mode
		);

		static vk::PipelineColorBlendStateCreateInfo get_color_blend(
			vk::PipelineColorBlendAttachmentState& color_blend_attachment
		);

		static vk::PipelineRenderingCreateInfo get_pipeline_rendering_create_info(
			const Device& device,
			const Swapchain& swapchain,
			bool depth_testing_enabled
		);

	public:
		Pipeline(
			const Device& device,
			const Swapchain& swapchain,
			ResourceHandle<Shader> shader,
			const PipelineOpts& opts = {}
		);

		static std::vector<vk::DescriptorSetLayoutBinding> global_bindings(); // PERF creates a vector each time
		static std::vector<vk::DescriptorSetLayoutBinding> material_bindings();
		inline const vk::raii::DescriptorSetLayout& global_set_layout() const { return global_set_layout_; }

		inline const vk::raii::PipelineLayout& layout() const { return pipeline_layout_; }
		inline const vk::raii::Pipeline& pipeline() const { return pipeline_; }
	};
}
