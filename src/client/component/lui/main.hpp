#pragma once

#include "component/console.hpp"

#include "utils/lua.hpp"

namespace lui
{
	bool is_lui_enabled();
	void bind_lua(game::fox::Lua* lua);
}
