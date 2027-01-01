#include "gfx/resources/shader.hpp"
#include <expected>
#include <filesystem>
#include <map>
#include <ranges>
#include <slang.h>

#include "core/log.hpp"
#include "fluff/types.hpp"
#include "slang-com-ptr.h"
using namespace fluff::types;

using namespace fluffy_fox::gfx;

Shader::Shader(const std::string& id, const Params& params) :
	Resource(id, params),
	device_(params.device),
	entry_points_(std::move(params.entry_points)),
	runtime_array_sizes_(params.runtime_array_sizes),
	optionals_(params.optionals),
	shader_module_(nullptr)
{ }

bool Shader::do_load()
{
	// TODO load compiled shaders depending on file extension
	// std::vector<char> shader_code = read_file(path());
	// if (shader_code.empty()) return false;

	// vk::ShaderModuleCreateInfo create_info {
	// 	.codeSize = shader_code.size() * sizeof(char),
	// 	.pCode = reinterpret_cast<const u32*>(shader_code.data())
	// };

	log::info("compiling shaders...");
	std::vector<u32> shader_code = compile_slang({ path() });
	log::info("shaders compiled.");

	const std::vector<ShaderSource> shader_sources = entry_points_
		| std::views::transform([&](const auto& entry_point) {
			return ShaderSource {
				.code = shader_code,
				.entry_point = entry_point
			};
		}) | std::ranges::to<std::vector>();

	std::optional<ShaderDescription> shader_reflection = reflect(shader_sources);
	if (!shader_reflection) return false;
	shader_description_ = std::move(*shader_reflection);

	vk::ShaderModuleCreateInfo create_info {
		.codeSize = shader_code.size() * sizeof(u32),
		.pCode = shader_code.data()
	};

	shader_module_ = vk::raii::ShaderModule(device_.logical(), create_info);

	log::info("Shader loaded.");

	return true;
}

void Shader::do_unload()
{
	if (!is_loaded()) return;

	shader_module_ = nullptr;
}

// TODO cleanup!
std::vector<u32> Shader::compile_slang(const std::vector<std::string>& files)
{
	using Slang::ComPtr;
	ComPtr<slang::IBlob> diagnostics;

	auto check = [&](bool ok, const std::string& what) {
		if (ok) return;
		std::string msg = "Slang: " + what;
		if (diagnostics)
		{
			msg += "\n" + std::string(
				static_cast<const char*>(diagnostics->getBufferPointer()),
				diagnostics->getBufferSize()
			);
		}
		log::fatal(msg);
	};

	// expensive to create, so only do it once
	static ComPtr<slang::IGlobalSession> global_session = [] {
		ComPtr<slang::IGlobalSession> session;
		if (SLANG_FAILED(slang::createGlobalSession(session.writeRef())))
		{
			log::fatal("Slang: failted to create global session");
		}
		return session;
	}();

	slang::TargetDesc target{};
	target.format = SLANG_SPIRV;
	target.profile = global_session->findProfile("spirv_1_4");

	slang::CompilerOptionEntry options[] = {
		{
			slang::CompilerOptionName::EmitSpirvDirectly,
			{slang::CompilerOptionValueKind::Int, 1}
		},
		{
			slang::CompilerOptionName::VulkanUseEntryPointName,
			{slang::CompilerOptionValueKind::Int, 1}
		}
	};

	slang::SessionDesc desc{};
	desc.targets = &target;
	desc.targetCount = 1;
	desc.compilerOptionEntries = options;
	desc.compilerOptionEntryCount = 2;
	desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;

	ComPtr<slang::ISession> session;
	check(SLANG_SUCCEEDED(global_session->createSession(desc, session.writeRef())),
		"failed to create session"
	);

	std::vector<slang::IComponentType*> components;
	std::vector<ComPtr<slang::IEntryPoint>> entry_points;

	for (const std::string& file : files)
	{
		const std::string path = std::filesystem::absolute(file).string();

		slang::IModule* module = session->loadModule(path.c_str(), diagnostics.writeRef());
		check(module != nullptr, "failed to load " + path);
		components.push_back(module);

		// picks up every function marked [shader("...")]
		for (SlangInt32 i = 0; i < module->getDefinedEntryPointCount(); i++)
		{
			ComPtr<slang::IEntryPoint> entry_point;
			check(SLANG_SUCCEEDED(module->getDefinedEntryPoint(i, entry_point.writeRef())),
				"failed to get entry point in " + path
			);
			components.push_back(entry_point.get());
			entry_points.push_back(entry_point);
		}
	}

	check(!entry_points.empty(), "no entry points found");

	ComPtr<slang::IComponentType> composed;
	check(SLANG_SUCCEEDED(session->createCompositeComponentType(
			components.data(),
			static_cast<SlangInt>(components.size()),
			composed.writeRef(),
			diagnostics.writeRef()
	)), "failed to compose program");

	ComPtr<slang::IComponentType> linked;
	check(SLANG_SUCCEEDED(composed->link(linked.writeRef(), diagnostics.writeRef())),
		"failed to link"
	);

	ComPtr<slang::IBlob> code;
	check(SLANG_SUCCEEDED(linked->getTargetCode(0, code.writeRef(), diagnostics.writeRef())),
		"failed to generate SPIR-V"
	);

	const u32* words = static_cast<const u32*>(code->getBufferPointer());
	return { words, words + (code->getBufferSize() / sizeof(u32)) };
}

bool Shader::spv_check(SpvReflectResult result)
{
	if (result != SPV_REFLECT_RESULT_SUCCESS)
	{
		log::error("Shader: SPIRV-Reflect error: " + std::to_string(result));
	}
	return result == SPV_REFLECT_RESULT_SUCCESS;
}

template <class T, class F>
std::optional<std::vector<T*>> Shader::enumerate(
	F function,
	const SpvReflectShaderModule& module,
	const char* entry
)
{
	u32 n = 0;
	if (!spv_check(function(&module, entry, &n, nullptr))) return std::nullopt;

	std::vector<T*> result(n);
	if (!spv_check(function(&module, entry, &n, result.data()))) return std::nullopt;

	return result;

}

std::optional<std::string> Shader::find_entry(
	const SpvReflectShaderModule& module,
	const ShaderSource& src
)
{
	std::string found;
	i32 matches = 0;
	for (u32 i = 0; i < module.entry_point_count; i++)
	{
		const SpvReflectEntryPoint& entry_point = module.entry_points[i];

		if (static_cast<vk::ShaderStageFlagBits>(entry_point.shader_stage) != src.entry_point.stage) continue;
		if (!src.entry_point.name.empty() && src.entry_point.name != entry_point.name) continue;

		found = entry_point.name;
		matches++;
	}

	if (matches != 1)
	{
		log::error("Shader: entry point missing or ambiguous: " + src.entry_point.name);
		return std::nullopt;
	}

	return found;
}

// TODO check each field's alignment
bool Shader::reflect_vertex_inputs(
	const SpvReflectShaderModule& module,
	const char* entry,
	ShaderDescription& out
)
{
	std::optional<std::vector<SpvReflectInterfaceVariable *>> inputs = enumerate<SpvReflectInterfaceVariable>(
		spvReflectEnumerateEntryPointInputVariables,
		module,
		entry
	);

	if (!inputs) return false;

	std::erase_if(*inputs, [](SpvReflectInterfaceVariable* v) {
		return v->decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN;
	});
	std::ranges::sort(*inputs, {},
		[](SpvReflectInterfaceVariable* v) { return v->location; }
	);

	u32 offset = 0;

	for (SpvReflectInterfaceVariable* var : *inputs)
	{
		u32 slots = std::max(1u, var->numeric.matrix.column_count);
		for (u32 dim = 0; dim < var->array.dims_count; dim++)
		{
			slots *= var->array.dims[dim];
		}

		const bool is_matrix = var->numeric.matrix.column_count > 1;

		const u32 components = std::max(1u, is_matrix
			? var->numeric.matrix.row_count
			: var->numeric.vector.component_count
		);
		const u32 width = var->numeric.scalar.width;
		vk::Format format = static_cast<vk::Format>(var->format);
		if (format == vk::Format::eUndefined)
		{
			log::error("Shader: unsupported vertex input type");
			return false;
		}

		// double3x3 and double4x4 take two locations
		const u32 step_size = (width == 64 && components > 2) ? 2 : 1;

		for (u32 i = 0; i < slots; i++)
		{
			out.vertex_attributes.push_back({
				.location = var->location + (i * step_size),
				.binding = 0,
				.format = format,
				.offset = offset
			});
			offset += (components * width) / 8;
		}
	}

	if (!inputs->empty())
	{
		out.vertex_binding = {
			.binding = 0,
			.stride = offset,
			.inputRate = vk::VertexInputRate::eVertex
		};
	}

	return true;
}

vk::raii::DescriptorSetLayout Shader::create_descriptor_set_layout(
	const std::vector<vk::DescriptorSetLayoutBinding>& bindings,
	const std::vector<vk::DescriptorBindingFlags>& flags
) const
{
	assert(flags.empty() || flags.size() == bindings.size());

	vk::DescriptorSetLayoutBindingFlagsCreateInfo flags_info {
		.bindingCount = static_cast<u32>(flags.size()),
		.pBindingFlags = flags.data()
	};

	vk::DescriptorSetLayoutCreateInfo layout_info {
		.pNext = &flags_info,
		.bindingCount = static_cast<u32>(bindings.size()),
		.pBindings = bindings.data()
	};

	return vk::raii::DescriptorSetLayout(device_.logical(), layout_info);
}

ShaderBindingType Shader::classify(SpvReflectDescriptorType type)
{
	switch (type)
	{
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
			return ShaderBindingType::Buffer;

		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
		case SPV_REFLECT_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
			return ShaderBindingType::Image;

		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
			return ShaderBindingType::Sampler;

		case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
			return ShaderBindingType::CombinedImageSampler;

		default:
			return ShaderBindingType::Other;
	}
}

// TODO cleanup
std::optional<ShaderDescription> Shader::reflect(
	std::span<const ShaderSource> stages
) const
{
	ShaderDescription result;
	std::map<u32, std::map<u32, vk::DescriptorSetLayoutBinding>> sets;
	std::map<u32, std::map<u32, ShaderTypeInfo>> shader_type_info;
	u32 push_begin = std::numeric_limits<u32>::max();
	u32 push_end = 0;
	vk::ShaderStageFlags push_stages = static_cast<vk::ShaderStageFlags>(0);

	for (const ShaderSource& src : stages)
	{
		SpvModule module(src.code);
		const std::optional<std::string> entry = find_entry(module.module, src);
		if (!entry) return std::nullopt;
		result.entry_points.push_back({
			.stage = src.entry_point.stage,
			.name = *entry
		});

		auto bindings = enumerate<SpvReflectDescriptorBinding>(
			spvReflectEnumerateEntryPointDescriptorBindings,
			module.module,
			entry->c_str()
		);
		if (!bindings) return std::nullopt;

		for (SpvReflectDescriptorBinding* binding : *bindings)
		{
			u32 binding_count = binding->count;

			if (binding_count == 0 && runtime_array_sizes_.has_value())
			{
				std::pair<u32, u32> id { binding->set, binding->binding };

				if (runtime_array_sizes_.value()->contains(id))
				{
					binding_count = (*runtime_array_sizes_.value())[id];
				}
			}

			if (binding_count == 0)
			{
				log::error("Shader: runtime-sized descriptor arrays need a manual count");
				return std::nullopt;
			}

			ShaderTypeInfo shader_info {
				.type = classify(binding->descriptor_type),
				.element_count = binding_count,
				.buffer_info = std::nullopt
			};

			// TODO doesn't account for texel and dynamic types, which are also marked buffers.
			if (binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
				binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER)
			{
				SpvReflectBlockVariable& block = binding->block;
				SpvReflectBlockVariable& last = block.members[block.member_count - 1];
				u32 size = last.offset + last.size;
				u32 upper_size = ((size + 15) / 16) * 16; // allow up to 16-byte tail padding
				const SpvReflectTypeDescription& type = *block.members[0].type_description;
				bool is_array = type.type_flags & SPV_REFLECT_TYPE_FLAG_ARRAY;

				shader_info.buffer_info = ShaderBufferInfo {
					.element_size = is_array ? type.traits.array.stride : size,
					.size_lower_bound = size,
					.size_upper_bound = upper_size
				};

			}

			shader_type_info[binding->set][binding->binding] = shader_info;

			vk::DescriptorType type = static_cast<vk::DescriptorType>(binding->descriptor_type);
			auto [it, added] = sets[binding->set].try_emplace(
				binding->binding,
				vk::DescriptorSetLayoutBinding {
					.binding = binding->binding,
					.descriptorType = type,
					.descriptorCount = binding_count,
					.stageFlags = static_cast<vk::ShaderStageFlags>(0)
				}
			);

			vk::DescriptorSetLayoutBinding& merged = it->second;
			if (!added && (merged.descriptorType != type || merged.descriptorCount != binding_count))
			{
				log::error("Shader: conflicting resources at set " +
					std::to_string(binding->set) +
					", binding " +
					std::to_string(binding->binding)
				);
				return std::nullopt;
			}

			merged.stageFlags |= src.entry_point.stage;
		}

		auto push_constant_blocks = enumerate<SpvReflectBlockVariable>(
			spvReflectEnumerateEntryPointPushConstantBlocks,
			module.module,
			entry->c_str()
		);
		if (!push_constant_blocks) return std::nullopt;

		for (SpvReflectBlockVariable* block : *push_constant_blocks)
		{
			for (u32 i = 0; i < block->member_count; i++)
			{
				const SpvReflectBlockVariable& member = block->members[i];
				push_begin = std::min(push_begin, member.offset);
				push_end = std::max(push_end, member.offset + member.size);
				push_stages |= src.entry_point.stage;
			}
		}

		if (src.entry_point.stage == vk::ShaderStageFlagBits::eVertex)
		{
			if (!reflect_vertex_inputs(module.module, entry->c_str(), result))
			{
				return std::nullopt;
			}
		}
	}

	if (!shader_type_info.empty())
	{
		u32 set_count = shader_type_info.rbegin()->first + 1;
		result.binding_info = std::vector<std::vector<ShaderTypeInfo>>(set_count);
		for (u32 i = 0; i < set_count; i++)
		{
			if (!shader_type_info.contains(i)) continue;
			std::map<u32, ShaderTypeInfo> binding_infos = shader_type_info[i];
			u32 binding_count = binding_infos.rbegin()->first + 1;

			result.binding_info[i] = std::vector<ShaderTypeInfo>(binding_count);
			for (u32 j = 0; j < set_count; j++)
			{
				if (!binding_infos.contains(j)) continue;
				result.binding_info[i][j] = binding_infos[j];
			}
		}
	}

	if (!sets.empty())
	{
		u32 set_count = sets.rbegin()->first + 1;
		result.descriptor_set_bindings.resize(set_count);
		result.descriptor_sets.reserve(set_count);

		for (auto& [set, bindings] : sets)
		{
			std::vector<vk::DescriptorBindingFlags> set_flags;
			set_flags.reserve(bindings.size());

			for (auto& [index, binding] : bindings)
			{
				vk::DescriptorBindingFlags flag =
					static_cast<vk::DescriptorBindingFlags>(0);

				if (optionals_.has_value())
				{
					std::pair<u32, u32> id { set, index };
					if (optionals_.value()->contains(id) && (*optionals_.value())[id])
					{
						flag = vk::DescriptorBindingFlagBits::ePartiallyBound;
					}
				}
				set_flags.emplace_back(flag);

				result.descriptor_set_bindings[set].push_back(binding);
			}
			result.descriptor_sets.emplace_back(create_descriptor_set_layout(
				result.descriptor_set_bindings[set],
				set_flags
			));
		}
	}

	if (push_stages)
	{
		// offset and size must be a multiple of 4
		// important for 1 byte or 2 byte members
		push_begin &= ~3u; // round down
		push_end = (push_end + 3u) & ~3u; // round up
		result.push_constants = {
			.stageFlags = push_stages,
			.offset = push_begin,
			.size = push_end - push_begin
		};
	}

	return result;
}
