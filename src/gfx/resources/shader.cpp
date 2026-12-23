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

	log::info("Shader loaded");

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

		// const bool is_array = var->array.dims_count > 0;
		// if (is_matrix || is_array)
		// {
		// 	if (width != 32)
		// 	{
		// 		// TODO make for doubles and half precision.
		// 		// TODO doubles would two locations for double3x3 and double 4x4
		// 		log::error("Shader: only 32-bit matrix/array vertex inputs are supported for now.");
		// 		return false;
		// 	}
		//
		// 	static constexpr vk::Format formats[4][3] = {
		// 		{vk::Format::eR32Uint, vk::Format::eR32Sint, vk::Format::eR32Sfloat},
		// 		{vk::Format::eR32G32Uint, vk::Format::eR32G32Sint, vk::Format::eR32G32Sfloat},
		// 		{vk::Format::eR32G32B32Uint, vk::Format::eR32G32B32Sint, vk::Format::eR32G32B32Sfloat},
		// 		{vk::Format::eR32G32B32A32Uint, vk::Format::eR32G32B32A32Sint, vk::Format::eR32G32B32A32Sfloat},
		// 	};
		// 	
		// 	const bool is_float = var->type_description->type_flags & SPV_REFLECT_TYPE_FLAG_FLOAT;
		// 	const i32 kind = is_float ? 2 : (var->numeric.scalar.signedness ? 1 : 0);
		// 	format = formats[components - 1][kind];
		// }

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

		// if (var->numeric.matrix.column_count > 1 ||
		// 	var->array.dims_count > 0)
		// {
		// 	log::error("Shader: matrix/array vertex inputs need a manual layout");
		// 	return false;
		// }
		// u32 components = std::max(1u, var->numeric.vector.component_count);
		// out.vertex_attributes.push_back({
		// 	.location = var->location,
		// 	.binding = 0,
		// 	.format = static_cast<vk::Format>(var->format),
		// 	.offset = offset
		// });
		// offset += components * var->numeric.scalar.width / 8;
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
	const std::vector<vk::DescriptorSetLayoutBinding>& bindings
) const
{
	vk::DescriptorSetLayoutCreateInfo layout_info {
		.bindingCount = static_cast<u32>(bindings.size()),
		.pBindings = bindings.data()
	};

	return vk::raii::DescriptorSetLayout(device_.logical(), layout_info);
}

// TODO cleanup
std::optional<ShaderDescription> Shader::reflect(
	std::span<const ShaderSource> stages
) const
{
	ShaderDescription result;
	std::map<u32, std::map<u32, vk::DescriptorSetLayoutBinding>> sets;
	u32 push_begin = std::numeric_limits<u32>::max();
	u32 push_end = 0;
	vk::ShaderStageFlags push_stages = static_cast<vk::ShaderStageFlags>(0);

	for (const ShaderSource& src : stages)
	{
		log::info("owo");
		SpvModule module(src.code);
		const std::optional<std::string> entry = find_entry(module.module, src);
		if (!entry) return std::nullopt;
		result.entry_points.push_back({
			.stage = src.entry_point.stage,
			.name = *entry
		});

		log::info("ewe");
		auto bindings = enumerate<SpvReflectDescriptorBinding>(
			spvReflectEnumerateEntryPointDescriptorBindings,
			module.module,
			entry->c_str()
		);
		if (!bindings) return std::nullopt;

		log::info("uwu");
		log::info(std::to_string(bindings->size()));
		for (SpvReflectDescriptorBinding* binding : *bindings)
		{
			// TODO what does a binding count of 0 mean?
			log::info(std::to_string(binding->count));
			log::info("uwu0");
			if (binding->count == 0)
			{
				log::error("Shader: runtime-sized descriptor arrays need a manual count");
				return std::nullopt;
			}
			log::info("uwu1");
			vk::DescriptorType type = static_cast<vk::DescriptorType>(binding->descriptor_type);
			auto [it, added] = sets[binding->set].try_emplace(
				binding->binding,
				vk::DescriptorSetLayoutBinding {
					.binding = binding->binding,
					.descriptorType = type,
					.descriptorCount = binding->count,
					.stageFlags = static_cast<vk::ShaderStageFlags>(0)
				}
			);

			log::info("uwu2");
			vk::DescriptorSetLayoutBinding& merged = it->second;
			if (!added && (merged.descriptorType != type || merged.descriptorCount != binding->count))
			{
				log::error("Shader: conflicting resources at set " +
					std::to_string(binding->set) +
					", binding " +
					std::to_string(binding->binding)
				);
				return std::nullopt;
			}
			log::info("uwu3");

			merged.stageFlags |= src.entry_point.stage;
		}

		log::info("qwq");
		auto push_constant_blocks = enumerate<SpvReflectBlockVariable>(
			spvReflectEnumerateEntryPointPushConstantBlocks,
			module.module,
			entry->c_str()
		);
		if (!push_constant_blocks) return std::nullopt;

		log::info("awa");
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

		log::info("lwl");
		if (src.entry_point.stage == vk::ShaderStageFlagBits::eVertex)
		{
			if (!reflect_vertex_inputs(module.module, entry->c_str(), result))
			{
				return std::nullopt;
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
			for (auto& [index, binding] : bindings)
			{
				result.descriptor_set_bindings[set].push_back(binding);
			}
			result.descriptor_sets.emplace_back(
				create_descriptor_set_layout(result.descriptor_set_bindings[set])
			);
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
