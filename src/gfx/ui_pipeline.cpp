#include "gfx/ui_pipeline.hpp"
#include "core/log.hpp"

#include "gfx/vertex.hpp"

using namespace fluffy_fox;
using namespace fluffy_fox::gfx;

Pipeline::Pipeline(
	const Device& device,
	const Swapchain& swapchain,
	ResourceHandle<Shader> shader,
	const PipelineOpts& opts
) :
	pipeline_layout_(create_pipeline_layout(device, *shader)),
	pipeline_(create_pipeline(device, *shader, swapchain, opts))
{ }

vk::raii::PipelineLayout Pipeline::create_pipeline_layout(
	const Device& device,
	const Shader& shader
)
{
	const ShaderDescription shader_desc = shader.description();

	const std::vector<vk::raii::DescriptorSetLayout> set_layouts = shader_desc.descriptor_sets
		| std::views::transform([&](const auto& bindings) {
			return create_descriptor_set_layout(device, bindings);
		}) | std::ranges::to<std::vector>();

	const std::vector<vk::DescriptorSetLayout> set_layout_handles = set_layouts
		| std::views::transform([](const auto& layout) { return *layout; })
		| std::ranges::to<std::vector>();

	bool has_push_constants = shader_desc.push_constants.has_value();
	vk::PipelineLayoutCreateInfo pipeline_layout_info {
		.setLayoutCount = static_cast<u32>(set_layouts.size()),
		.pSetLayouts = set_layout_handles.data(),
		.pushConstantRangeCount = has_push_constants ? 1u : 0u,
		.pPushConstantRanges = has_push_constants ? &*shader_desc.push_constants : nullptr
	};

	return vk::raii::PipelineLayout(device.logical(), pipeline_layout_info);
}

vk::raii::DescriptorSetLayout Pipeline::create_descriptor_set_layout(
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

vk::raii::Pipeline Pipeline::create_pipeline(
	const Device& device,
	const Shader& shader,
	const Swapchain& swapchain,
	const PipelineOpts& opts
) const
{
	const ShaderDescription& shader_desc = shader.description();

	std::vector<vk::PipelineShaderStageCreateInfo> shader_stages = get_shader_stages(shader);

	std::vector<vk::DynamicState> dynamic_states = get_dynamic_states();
	vk::PipelineDynamicStateCreateInfo dynamic_state = get_dynamic_state_info(dynamic_states);

	vk::PipelineVertexInputStateCreateInfo vertex_input_info =
		get_vertex_input_info(shader_desc.vertex_binding, shader_desc.vertex_attributes);

	vk::PipelineInputAssemblyStateCreateInfo input_assembly =
		get_input_assembly(opts.mesh_topology);

	vk::PipelineViewportStateCreateInfo viewport_state = get_viewport_state();

	vk::PipelineRasterizationStateCreateInfo rasterizer = get_rasterizer(
		opts.polygon_mode,
		opts.cull_mode,
		opts.front_face,
		opts.line_width
	);

	vk::PipelineMultisampleStateCreateInfo multisampler = get_multisampler(
		device,
		opts.multisampling
	);

	vk::PipelineDepthStencilStateCreateInfo depth_stencil = get_depth_stencil();

	vk::PipelineColorBlendAttachmentState color_blend_attachment =
		get_color_blend_attachment(opts.color_blending_mode);

	vk::PipelineColorBlendStateCreateInfo color_blend =
		get_color_blend(color_blend_attachment);

	vk::PipelineRenderingCreateInfo pipeline_gfx_create_info =
		get_pipeline_rendering_create_info(
			device,
			swapchain,
			opts.depth_testing
		);

	vk::GraphicsPipelineCreateInfo graphics_pipeline_create_info {
		.stageCount = static_cast<u32>(shader_stages.size()),
		.pStages = shader_stages.data(),
		.pVertexInputState = &vertex_input_info,
		.pInputAssemblyState = &input_assembly,
		.pViewportState = &viewport_state,
		.pRasterizationState = &rasterizer,
		.pMultisampleState = &multisampler,
		.pDepthStencilState = opts.depth_testing ? &depth_stencil : nullptr,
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

std::vector<vk::PipelineShaderStageCreateInfo> Pipeline::get_shader_stages(
	const Shader& shader
)
{
	std::vector<vk::PipelineShaderStageCreateInfo> result;
	result.reserve(shader.description().entry_points.size());

	for (const ShaderEntryPoint& entry_point : shader.description().entry_points)
	{
		result.push_back({
			.stage = entry_point.stage,
			.module = shader.module(),
			.pName = entry_point.name.c_str(),
			.pSpecializationInfo = nullptr
		});
	}

	return result;
}

std::vector<vk::DynamicState> Pipeline::get_dynamic_states()
{
	return {
		vk::DynamicState::eViewport,
		vk::DynamicState::eScissor
	};
}

vk::PipelineDynamicStateCreateInfo Pipeline::get_dynamic_state_info(
	const std::vector<vk::DynamicState>& dynamic_states
)
{
	return {
		.dynamicStateCount = static_cast<u32>(dynamic_states.size()),
		.pDynamicStates = dynamic_states.data()
	};
}

vk::PipelineVertexInputStateCreateInfo Pipeline::get_vertex_input_info(
	const vk::VertexInputBindingDescription& binding_description,
	const std::vector<vk::VertexInputAttributeDescription>& attribute_descriptions
)
{
	return {
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &binding_description,
		.vertexAttributeDescriptionCount = static_cast<u32>(attribute_descriptions.size()),
		.pVertexAttributeDescriptions = attribute_descriptions.data()
	};
}

vk::PipelineInputAssemblyStateCreateInfo Pipeline::get_input_assembly(
	MeshTopology mesh_topology
)
{
	return {
		.topology = static_cast<vk::PrimitiveTopology>(mesh_topology)
	};
}

vk::PipelineViewportStateCreateInfo Pipeline::get_viewport_state()
{
	return {
		.viewportCount = 1,
		.scissorCount = 1
	};
}

vk::PipelineRasterizationStateCreateInfo Pipeline::get_rasterizer(
	PolygonMode polygon_mode,
	CullMode cull_mode,
	FrontFace front_face,
	float line_width
)
{
	return {
		.depthClampEnable = false,
		.rasterizerDiscardEnable = false,
		.polygonMode = static_cast<vk::PolygonMode>(polygon_mode),
		.cullMode = static_cast<vk::CullModeFlagBits>(cull_mode),
		.frontFace = static_cast<vk::FrontFace>(front_face),
		.depthBiasEnable = false,
		.lineWidth = line_width
	};
}

vk::PipelineMultisampleStateCreateInfo Pipeline::get_multisampler(
	const Device& device,
	bool enabled
)
{
	return {
		.rasterizationSamples = enabled ? device.msaa_sample_count() : vk::SampleCountFlagBits::e1,
		.sampleShadingEnable = enabled, // PERF slow but better quality multi sampling
		.minSampleShading = 0.2f
	};
}

vk::PipelineDepthStencilStateCreateInfo Pipeline::get_depth_stencil()
{
	return {
		.depthTestEnable = true,
		.depthWriteEnable = true,
		.depthCompareOp = vk::CompareOp::eLess,
		.depthBoundsTestEnable = false,
		.stencilTestEnable = false
	};
}

vk::PipelineColorBlendAttachmentState Pipeline::get_color_blend_attachment(
	ColorBlendingMode color_blending_mode
)
{
	return {
		.blendEnable = color_blending_mode == ColorBlendingMode::Transparent,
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

vk::PipelineColorBlendStateCreateInfo Pipeline::get_color_blend(
	vk::PipelineColorBlendAttachmentState& color_blend_attachment
)
{
	return {
		.logicOpEnable = false,
		.logicOp = vk::LogicOp::eCopy,
		.attachmentCount = 1,
		.pAttachments = &color_blend_attachment
	};
}

vk::PipelineRenderingCreateInfo Pipeline::get_pipeline_rendering_create_info(
	const Device& device,
	const Swapchain& swapchain,
	bool depth_testing_enabled
)
{
	return {
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &swapchain.surface_format().format,
		.depthAttachmentFormat = depth_testing_enabled ? device.depth_format() : vk::Format::eUndefined;
	};
}
