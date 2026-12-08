#pragma once

#include "utils/lua.hpp"

namespace scripting
{
	std::optional<utils::lua::lua_stateless_value> script_exec(const std::string& code);
}
