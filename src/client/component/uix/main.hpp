#pragma once

#include "component/console.hpp"
#include "component/lightuserdata.hpp"

#include "utils/lua.hpp"

#define SELECT_VTABLE(__func__) game::environment::is_tpp() \
	? __func__<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp> : __func__<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo> \

namespace uix
{
	void bind_lua(game::fox::Lua* lua);
}
