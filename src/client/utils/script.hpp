#pragma once

#include "entity.hpp"
#include "shared_string.hpp"

namespace utils::fox
{
	class script : public entity
	{
	public:
		script(const std::string& path);
		~script();

		unsigned int call_func(const std::string& name, game::fox::Lua* lua, int arg_count = 0, int ret_count = 0);

	private:
		game::fox::SharedString name{};
		game::fox::Path path{};
		game::fox::impl::ScriptImpl* impl = nullptr;

	};
}
