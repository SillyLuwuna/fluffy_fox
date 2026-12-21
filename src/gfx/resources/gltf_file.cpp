#include "gfx/resources/gltf_file.hpp"
#include "core/log.hpp"

using namespace fluffy_fox::gfx;

GltfFile::GltfFile(const std::string& id, const Params& params) :
	Resource(id, params)
{ }

bool GltfFile::do_load()
{
	tinygltf3::ErrorStack errors;
	tg3_error_code err = tinygltf3::parse_file(model_, errors, path().c_str());

	if (err != TG3_OK)
	{
		print_error(errors);
		return false;
	}

	return true;
}


void GltfFile::do_unload()
{
	if (!is_loaded()) return;

	model_ = {};
}

void GltfFile::print_error(tinygltf3::ErrorStack& errors)
{
	std::string error;
	for (uint32_t i = 0; i < errors.count(); i++)
	{
		error += "[" + std::to_string((int)errors.entry(i)->severity) + "] ";
		error += errors.entry(i)->message ? errors.entry(i)->message : "(null)";
	}
	log::error(error);
}

i32 GltfFile::find_attribute(const tg3_primitive& primitive, const char* name)
{
	for (u32 i = 0; i < primitive.attributes_count; i++)
	{
		if (tg3_str_equals_cstr(primitive.attributes[i].key, name))
		{
			return primitive.attributes[i].value;
		}
	}

	return -1;
}

u32 GltfFile::mesh_count()
{
	return get_model().meshes_count;
}

u32 GltfFile::primitive_count(u32 mesh_idx)
{
	return get_model().meshes[mesh_idx].primitives_count;
}

bool GltfFile::get_primitive(u32 mesh_idx, u32 primitive_idx, tg3_primitive& primitive_out)
{
	const tg3_model& model = get_model();

	if (mesh_idx >= model.meshes_count) return false;
	const tg3_mesh& mesh = model.meshes[mesh_idx];

	if (primitive_idx>= mesh.primitives_count) return false;
	primitive_out = mesh.primitives[primitive_idx];

	return true;
}

u32 GltfFile::texture_count()
{
	return get_model().textures_count;
}

u32 GltfFile::material_count()
{
	return get_model().materials_count;
}
