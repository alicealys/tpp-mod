#pragma once

#include "component/console.hpp"

#include "utils/lua.hpp"
#include "types/ui_element.hpp"

namespace lui
{
	extern utils::lua::usertype* entity_reference_type;

	void push_element(game::lua::lua_State* state, ui_element* entity, bool add_ref = true);

	template <typename T>
	T* check_element(game::lua::lua_State* state, int index)
	{
		const auto reference = entity_reference_type->check<ui_element_ref>(state, index);
		if (reference == nullptr || reference->get() == nullptr)
		{
			utils::lua::get_vtable()->L_typerror(nullptr, state, index, T::get_class_entity_info()->entityName.data->buffer);
			return nullptr;
		}

		const auto instance = reference->get();
		if (!instance->is_kind_of<T>())
		{
			const auto info = instance->get_entity_info();
			const auto target_info = T::get_class_entity_info();

			game::lua::luaL_error(state, "entity is not of correct type, expected: %s, got: %s",
				target_info->entityName.data->buffer, info->entityName.data->buffer);
		}

		return reinterpret_cast<T*>(instance);
	}

	bool is_lui_enabled();
	void bind_lua(game::fox::Lua* lua);
}
