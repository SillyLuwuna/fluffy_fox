#include "gfx/resources/shader.hpp"
#include <expected>
#include <filesystem>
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
	shader_module_(nullptr),
	stage_(params.shader_stage)
{

}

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

	vk::ShaderModuleCreateInfo create_info {
		.codeSize = shader_code.size() * sizeof(u32),
		.pCode = shader_code.data()
	};

	shader_module_ = vk::raii::ShaderModule(device_.logical(), create_info);

	return true;
}

void Shader::do_unload()
{
	if (!is_loaded()) return;

	shader_module_ = nullptr;
}

const vk::raii::ShaderModule& Shader::get_shader_module() const
{
	return shader_module_;
}

vk::ShaderStageFlagBits Shader::get_stage() const
{
	return stage_;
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
	// desc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_ROW_MAJOR;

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
	if (!check(function(&module, entry, &n, nullptr))) return std::nullopt;

	std::vector<T*> result(n);
	if (!check(function(&module, entry, &n, nullptr))) return std::nullopt;

	return result;

}

std::optional<std::string> Shader::find_entry(
	const SpvReflectShaderModule& module,
	const ShaderStage& stage
)
{
	std::string found;
	i32 matches = 0;
	for (u32 i = 0; i < module.entry_point_count; i++)
	{
		const SpvReflectEntryPoint& entry_point = module.entry_points[i];

		if (static_cast<vk::ShaderStageFlagBits>(entry_point.shader_stage) != stage.stage) continue;
		if (!stage.entry_point.empty() && stage.entry_point != entry_point.name) continue;

		found = entry_point.name;
		matches++;
	}

	if (matches != 1)
	{
		log::error("Shader: entry point missing or ambiguous: " + stage.entry_point);
		return std::nullopt;
	}

	return found;
}

bool Shader::reflect_vertex_inputs(
	const SpvReflectShaderModule& module,
	const char* entry,
	ShaderReflection& out
)
{
	std::optional<std::vector<SpvReflectInterfaceVariable *>> inputs = enumerate<SpvReflectInterfaceVariable>(
		spvReflectEnumerateEntryPointInputVariables,
		module,
		entry
	);

	if (!inputs) return false;

	std::erase_if(*inputs, [](auto* v) {
		return v->decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN;
	});
	std::ranges::sort(*inputs, {}, [](auto* v) { return v->location; });

	return true;
}

ShaderReflection Shader::reflect(std::span<const ShaderStage> stages)
{

}
