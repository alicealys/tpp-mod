#pragma once

#include "component/console.hpp"

#include "utils/lua.hpp"

namespace lui
{
	void push_entity(game::lua::lua_State* state, utils::fox::entity* entity);

	template <typename T>
	T* check_entity(game::lua::lua_State* state, int index)
	{
		return utils::fox::lua_check_entity<T>(state, index);
	}

	bool is_lui_enabled();
	void bind_lua(game::fox::Lua* lua);
}
