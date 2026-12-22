#include "gfx/graphics_pipeline.hpp"
#include "core/log.hpp"

#include "gfx/vertex.hpp"

using namespace fluffy_fox;
using namespace fluffy_fox::gfx;

GraphicsPipeline::GraphicsPipeline(
	const Device& device,
	ResourceHandle<Shader>& shader,
	const Swapchain& swapchain
) :
	global_set_layout_(create_descriptor_set_layout(device, global_bindings())),
	material_set_layout_(create_descriptor_set_layout(device, material_bindings())),
	pipeline_layout_(create_pipeline_layout(device)),
	pipeline_(create_graphics_pipeline(device, shader, swapchain))
{ }

std::vector<vk::DescriptorSetLayoutBinding> GraphicsPipeline::global_bindings()
{
	return {
		{
			.binding = 0,
			.descriptorType = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment
		},
		{
			.binding = 1,
			.descriptorType = vk::DescriptorType::eStorageBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eFragment
		},
		{
			.binding = 2,
			.descriptorType = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eFragment
		},
	};
}

std::vector<vk::DescriptorSetLayoutBinding> GraphicsPipeline::material_bindings()
{
	return {
		{
			.binding = 0,
			.descriptorType = vk::DescriptorType::eCombinedImageSampler,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eFragment
		},
		{
			.binding = 1,
			.descriptorType = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eFragment
		},
		{
			.binding = 2,
			.descriptorType = vk::DescriptorType::eStorageBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eFragment
		},
	};
}

vk::raii::DescriptorSetLayout GraphicsPipeline::create_descriptor_set_layout(
	const Device& device,
	const std::vector<vk::DescriptorSetLayoutBinding>& bindings
)
{
	vk::DescriptorSetLayoutCreateInfo layout_info {
		.bindingCount = static_cast<u32>(bindings.size()),
		.pBindings = bindings.data()
	};

	return vk::raii::DescriptorSetLayout(device.logical(), layout_info);
}

vk::raii::PipelineLayout GraphicsPipeline::create_pipeline_layout(const Device& device) const
{
	// array index is the set number (set_layouts[0] = set 0, set_layouts[1] = set 1)
	std::array<vk::DescriptorSetLayout, 2> set_layouts {
		*global_set_layout_,
		*material_set_layout_
	};

	vk::PushConstantRange push_constant_range {
		.stageFlags = vk::ShaderStageFlagBits::eVertex,
		.offset = 0,
		.size = sizeof(glm::mat4)
	};

	vk::PipelineLayoutCreateInfo pipeline_layout_info {
		.setLayoutCount = static_cast<u32>(set_layouts.size()),
		.pSetLayouts = set_layouts.data(),
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &push_constant_range
	};

	return vk::raii::PipelineLayout(device.logical(), pipeline_layout_info);
}

vk::raii::Pipeline GraphicsPipeline::create_graphics_pipeline(
	const Device& device,
	ResourceHandle<Shader>& shader,
	const Swapchain& swapchain
) const
{
	std::vector<vk::PipelineShaderStageCreateInfo> shader_stages = get_shader_stages(shader);

	std::vector<vk::DynamicState> dynamic_states = get_dynamic_states();
	vk::PipelineDynamicStateCreateInfo dynamic_state = get_dynamic_state(dynamic_states);

	vk::VertexInputBindingDescription binding_description = Vertex::get_binding_description();
	std::vector<vk::VertexInputAttributeDescription> attribute_descriptions = Vertex::get_attribute_descriptions();
	vk::PipelineVertexInputStateCreateInfo vertex_input_info = get_vertex_input_info(binding_description, attribute_descriptions);

	vk::PipelineInputAssemblyStateCreateInfo input_assembly = get_input_assembly();
	vk::PipelineViewportStateCreateInfo viewport_state = get_viewport_state();
	vk::PipelineRasterizationStateCreateInfo rasterizer = get_rasterizer();
	vk::PipelineMultisampleStateCreateInfo multisampler = get_multisampler(device);
	vk::PipelineDepthStencilStateCreateInfo depth_stencil = get_depth_stencil();

	vk::PipelineColorBlendAttachmentState color_blend_attachment = get_color_blend_attachment();
	vk::PipelineColorBlendStateCreateInfo color_blend = get_color_blend(color_blend_attachment);

	vk::PipelineRenderingCreateInfo pipeline_gfx_create_info = get_pipeline_rendering_create_info(device, swapchain);

	vk::GraphicsPipelineCreateInfo graphics_pipeline_create_info {
		.stageCount = static_cast<u32>(shader_stages.size()),
		.pStages = shader_stages.data(),
		.pVertexInputState = &vertex_input_info,
		.pInputAssemblyState = &input_assembly,
		.pViewportState = &viewport_state,
		.pRasterizationState = &rasterizer,
		.pMultisampleState = &multisampler,
		.pDepthStencilState = &depth_stencil,
		.pColorBlendState = &color_blend,
		.pDynamicState = &dynamic_state,
		.layout = pipeline_layout_,
		.renderPass = nullptr // dynamic gfx
	};

	vk::StructureChain<
		vk::GraphicsPipelineCreateInfo,
		vk::PipelineRenderingCreateInfo
	> pipeline_create_info_chain = {
		graphics_pipeline_create_info,
		pipeline_gfx_create_info
	};

	// TODO with VULKAN_HPP_NO_EXCEPTIONS
	// auto result = device.logical().createGraphicsPipeline(nullptr, pipeline_create_info_chain.get<vk::GraphicsPipelineCreateInfo>());
	// if(!result.has_value()) ...;

	return vk::raii::Pipeline(
		device.logical(),
		nullptr,
		pipeline_create_info_chain.get<vk::GraphicsPipelineCreateInfo>()
	);
}

std::vector<vk::PipelineShaderStageCreateInfo> GraphicsPipeline::get_shader_stages(
	ResourceHandle<Shader>& shader
) const
{
	vk::PipelineShaderStageCreateInfo vertex_shader_stage_info {
		.stage = vk::ShaderStageFlagBits::eVertex,
		.module = shader->get_shader_module(),
		.pName = "vert_main",
		.pSpecializationInfo = nullptr
	};

	vk::PipelineShaderStageCreateInfo fragment_shader_stage_info {
		.stage = vk::ShaderStageFlagBits::eFragment,
		.module = shader->get_shader_module(),
		.pName = "frag_main",
		.pSpecializationInfo = nullptr
	};

	return {
		vertex_shader_stage_info,
		fragment_shader_stage_info
	};
}

std::vector<vk::DynamicState> GraphicsPipeline::get_dynamic_states() const
{
	return {
		vk::DynamicState::eViewport,
		vk::DynamicState::eScissor
	};
}

vk::PipelineDynamicStateCreateInfo GraphicsPipeline::get_dynamic_state(
	std::vector<vk::DynamicState>& dynamic_states
) const
{
	return {
		.dynamicStateCount = static_cast<u32>(dynamic_states.size()),
		.pDynamicStates = dynamic_states.data()
	};
}

vk::PipelineVertexInputStateCreateInfo GraphicsPipeline::get_vertex_input_info(
	vk::VertexInputBindingDescription& binding_description,
	std::vector<vk::VertexInputAttributeDescription>& attribute_descriptions
) const
{
	return {
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &binding_description,
		.vertexAttributeDescriptionCount = static_cast<u32>(attribute_descriptions.size()),
		.pVertexAttributeDescriptions = attribute_descriptions.data()
	};
}

vk::PipelineInputAssemblyStateCreateInfo GraphicsPipeline::get_input_assembly() const
{
	return {
		.topology = vk::PrimitiveTopology::eTriangleList
	};
}

vk::PipelineViewportStateCreateInfo GraphicsPipeline::get_viewport_state() const
{
	return {
		.viewportCount = 1,
		.scissorCount = 1
	};
}

vk::PipelineRasterizationStateCreateInfo GraphicsPipeline::get_rasterizer() const
{
	return {
		.depthClampEnable = false,
		.rasterizerDiscardEnable = false,
		.polygonMode = vk::PolygonMode::eFill,
		.cullMode = vk::CullModeFlagBits::eBack,
		.frontFace = vk::FrontFace::eCounterClockwise,
		.depthBiasEnable = false,
		.lineWidth = 1.0f
	};
}

vk::PipelineMultisampleStateCreateInfo GraphicsPipeline::get_multisampler(const Device& device) const
{
	return {
		.rasterizationSamples = device.msaa_sample_count(),
		.sampleShadingEnable = true, // PERF slow but better quality
		.minSampleShading = 0.2f
	};
}

vk::PipelineDepthStencilStateCreateInfo GraphicsPipeline::get_depth_stencil() const
{
	return {
		.depthTestEnable = true,
		.depthWriteEnable = true,
		.depthCompareOp = vk::CompareOp::eLess,
		.depthBoundsTestEnable = false,
		.stencilTestEnable = false
	};
}

vk::PipelineColorBlendAttachmentState GraphicsPipeline::get_color_blend_attachment() const
{
	return {
		.blendEnable = true,
		.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
		.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
		.colorBlendOp = vk::BlendOp::eAdd,
		.srcAlphaBlendFactor = vk::BlendFactor::eOne,
		.dstAlphaBlendFactor = vk::BlendFactor::eZero,
		.alphaBlendOp = vk::BlendOp::eAdd,
		.colorWriteMask =
			vk::ColorComponentFlagBits::eR |
			vk::ColorComponentFlagBits::eG |
			vk::ColorComponentFlagBits::eB |
			vk::ColorComponentFlagBits::eA
	};
}

vk::PipelineColorBlendStateCreateInfo GraphicsPipeline::get_color_blend(
	vk::PipelineColorBlendAttachmentState& color_blend_attachment
) const
{
	return {
		.logicOpEnable = false,
		.logicOp = vk::LogicOp::eCopy,
		.attachmentCount = 1,
		.pAttachments = &color_blend_attachment
	};
}

vk::PipelineRenderingCreateInfo GraphicsPipeline::get_pipeline_rendering_create_info(
	const Device& device,
	const Swapchain& swapchain
) const
{
	return {
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &swapchain.surface_format().format,
		.depthAttachmentFormat = device.depth_format()
	};
}
