#pragma once

#include "core/log.hpp"
#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <fluff/types.hpp>
using namespace fluff::types;

#include "engine/resource.hpp"

namespace fluffy_fox
{
	template <typename T>
	class ResourceHandle;

	class ResourceManager
	{
	public:
		static ResourceManager& instance()
		{
			static ResourceManager instance;
			return instance;
		}

	private:
		ResourceManager() = default;

		struct ResourceData
		{
			std::shared_ptr<Resource> resource;
			i32 ref_count;
		};

		// PERF replace double map with just typeid(T).name() + ":" + ... as key
		std::unordered_map<
			std::type_index,
			std::unordered_map<std::string, ResourceData>
		> resources_;

		template <typename T>
		static T* get_resource(const std::string& resource_id)
		{
			auto& type_resources = ResourceManager::instance().resources_[std::type_index(typeid(T))];
			auto it = type_resources.find(resource_id);

			if (it != type_resources.end())
			{
				return static_cast<T*>(it->second.resource.get());
			}

			return nullptr;
		}

		template <typename T>
		static void release(const std::string& resource_id);

		template <typename T>
		static void increment_ref_count(const std::string& resource_id)
		{
			ResourceManager::instance().resources_[std::type_index(typeid(T))][resource_id].ref_count++;
		}

		static void unload_all()
		{
			for (auto& [type, type_resources] : ResourceManager::instance().resources_)
			{
				for (auto& [id, resource_data] : type_resources)
				{
					resource_data.resource->unload();
				}
				type_resources.clear();
			}
		}

		template <typename T>
		friend class ResourceHandle;

	public:
		ResourceManager(const ResourceManager&) = delete;
		ResourceManager& operator=(const ResourceManager&) = delete;

		~ResourceManager()
		{
			unload_all();
		}

		template <typename T, typename P = T::Params>
		static ResourceHandle<T> load(const std::string& resource_id, const P& params = {});
		// static ResourceHandle<T> load(const std::string& resource_id, const typename T::Params& params = {});

		template <typename T>
		static bool has_resource(const std::string& resource_id)
		{
			return ResourceManager::instance().resources_[std::type_index(typeid(T))].contains(resource_id);
		}
	};
}

#include "engine/resource_handle.hpp"

namespace fluffy_fox
{
	template <typename T, typename P>
	ResourceHandle<T> ResourceManager::load(const std::string& path, const P& params)
	// ResourceHandle<T> ResourceManager::load(const std::string& path, const typename T::Params& params)
	{
		ResourceManager& instance = ResourceManager::instance();
		const std::string resource_id = Resource::id(path, Resource::param_key(path, params));

		static_assert(std::is_base_of<Resource, T>::value, "T must derive from Resource");

		auto& type_resources = instance.resources_[std::type_index(typeid(T))];
		auto it = type_resources.find(resource_id);

		if (it != type_resources.end())
		{
			type_resources[resource_id].ref_count++;
			return ResourceHandle<T>(resource_id, &instance);
		}

		std::shared_ptr<T> resource = std::make_shared<T>(path, params);
		if (!resource->load())
		{
			return ResourceHandle<T>();
		}

		type_resources[resource_id].resource = resource;
		type_resources[resource_id].ref_count = 1;

		log::info("loading new model: " + resource_id + ".");
		return ResourceHandle<T>(resource_id, &instance);
	}

	template <typename T>
	void ResourceManager::release(const std::string& resource_id)
	{
		auto& type_resources = ResourceManager::instance().resources_[std::type_index(typeid(T))];
		auto it = type_resources.find(resource_id);

		if (it == type_resources.end()) return;

		ResourceData& resource_data = it->second;

		resource_data.ref_count--;

		if (resource_data.ref_count > 0) return;

		resource_data.resource->unload();
		type_resources.erase(it);
	}

	// template <typename T>
	// ResourceHandle<T> ResourceManager::get(const std::string& resource_id)
	// {
	// 	static_assert(std::is_base_of<Resource, T>::value, "T must derive from Resource");
	//
	// 	auto& type_resources = resources_[std::type_index(typeid(T))];
	// 	auto it = type_resources.find(resource_id);
	//
	// 	if (it == type_resources.end())
	// 	{
	// 		return ResourceHandle<T>();
	// 	}
	//
	// 	type_resources[resource_id].ref_count++;
	// 	return ResourceHandle<T>(resource_id, this);
	//
	// 	return nullptr;
	// }
}
