#pragma once

#include <string>

namespace fluffy_fox
{
	struct NoParams
	{
		std::string key() const { return {}; }
	};

	class Resource
	{
	private:
		// TODO wasteful to have two ids essentially (path and actual id)
		std::string path_;
		std::string key_;
		bool loaded_;

	public:
		using Params = NoParams;

		template <typename T>
		inline explicit Resource(const std::string& path, const T& params) :
			path_(path),
			key_(param_key(path, params)),
			loaded_(false)
		{ }

		virtual ~Resource() = default;

		template <typename T>
		static std::string param_key(const std::string& path, const T& params)
		{
			// optionally the params.key() function can take a path or not
			if constexpr (requires { params.key(path); }) return params.key(path);
			else return params.key();
		}

		inline const std::string& path() const { return path_; }
		inline const std::string& key() const { return key_; }
		inline std::string id() const { return id(path_, key_); }
		// TODO merge id(path, key) with param_key(path, params)
		static std::string id(const std::string& path, const std::string& key) { return path + key; }
		inline bool is_loaded() const { return loaded_; }

		inline bool load()
		{
			loaded_ = do_load();
			return loaded_;
		}

		inline void unload()
		{
			do_unload();
			loaded_ = false;
		}
	
	protected:
		virtual bool do_load() = 0;
		virtual void do_unload() = 0;
	};
}
