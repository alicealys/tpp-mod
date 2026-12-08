#include <std_include.hpp>

#include "game/game.hpp"

#include "loader/component_loader.hpp"

#include "script.hpp"
#include "path.hpp"

namespace utils::fox
{
	namespace
	{
		std::string get_base_name(const std::string& path)
		{
			const auto slash_pos = path.find_last_of("\\/");
			const auto dot_pos = path.find_first_of('.');

			auto start = 0ull;
			auto end = path.size() - 1;

			if (slash_pos != std::string::npos)
			{
				start = slash_pos + 1;
			}

			if (dot_pos != std::string::npos)
			{
				end = dot_pos;
			}

			return path.substr(start, end - start);
		}
	}

	script::script(const std::string& path_str)
	{
		const auto base_name = get_base_name(path_str);
		game::fox::Script_::Script_(reinterpret_cast<game::fox::Script*>(this), fox::shared_string(base_name), fox::path(path_str));
	}

	script::~script()
	{
	}

	unsigned int script::call_func(const std::string& func_name, game::fox::Lua* lua, int arg_count, int ret_count)
	{
		auto result = 0u;
		game::fox::Script_::CallScriptFunc(reinterpret_cast<game::fox::Script*>(this), 
			&result, fox::shared_string(func_name), lua, arg_count, ret_count);
		return result;
	}
}
