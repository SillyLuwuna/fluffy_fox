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
	class GraphicsPipeline
	{
	private:
		vk::raii::DescriptorSetLayout global_set_layout_;
		vk::raii::DescriptorSetLayout material_set_layout_;
		vk::raii::PipelineLayout pipeline_layout_;
		vk::raii::Pipeline pipeline_;

		static vk::raii::DescriptorSetLayout create_descriptor_set_layout(
			const Device& device,
			const std::vector<vk::DescriptorSetLayoutBinding>& bindings
		);
		std::vector<vk::DescriptorSetLayoutBinding> get_descriptor_set_layout_bindings() const;

		vk::raii::PipelineLayout create_pipeline_layout(const Device& device) const;

		vk::raii::Pipeline create_graphics_pipeline(
			const Device& device,
			ResourceHandle<Shader>& shader,
			const Swapchain& swapchain
		) const;

		std::vector<vk::PipelineShaderStageCreateInfo> get_shader_stages(
			ResourceHandle<Shader>& shader
		) const;

		std::vector<vk::DynamicState> get_dynamic_states() const;

		vk::PipelineDynamicStateCreateInfo get_dynamic_state(
			std::vector<vk::DynamicState>& dynamic_states
		) const;

		vk::PipelineVertexInputStateCreateInfo get_vertex_input_info(
			vk::VertexInputBindingDescription& binding_description,
			std::vector<vk::VertexInputAttributeDescription>& attribute_descriptions
		) const;

		vk::PipelineInputAssemblyStateCreateInfo get_input_assembly() const;
		vk::PipelineViewportStateCreateInfo get_viewport_state() const;
		vk::PipelineRasterizationStateCreateInfo get_rasterizer() const;
		vk::PipelineMultisampleStateCreateInfo get_multisampler(const Device& device) const;
		vk::PipelineDepthStencilStateCreateInfo get_depth_stencil() const;
		vk::PipelineColorBlendAttachmentState get_color_blend_attachment() const;

		vk::PipelineColorBlendStateCreateInfo get_color_blend(
			vk::PipelineColorBlendAttachmentState& color_blend_attachment
		) const;

		vk::PipelineRenderingCreateInfo get_pipeline_rendering_create_info(
			const Device& device,
			const Swapchain& swapchain
		) const;

	public:
		GraphicsPipeline(
			const Device& device,
			ResourceHandle<Shader>& shader,
			const Swapchain& swapchain
		);


		static std::vector<vk::DescriptorSetLayoutBinding> global_bindings(); // PERF creates a vector each time
		static std::vector<vk::DescriptorSetLayoutBinding> material_bindings();
		inline const vk::raii::DescriptorSetLayout& global_set_layout() const { return global_set_layout_; }
		inline const vk::raii::DescriptorSetLayout& material_set_layout() const { return material_set_layout_; }

		inline const vk::raii::PipelineLayout& layout() const { return pipeline_layout_; }
		inline const vk::raii::Pipeline& pipeline() const { return pipeline_; }
	};
}
