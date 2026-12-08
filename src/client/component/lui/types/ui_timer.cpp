#include <std_include.hpp>

#include "ui_timer.hpp"

#include "../main.hpp"

namespace lui
{
	ui_timer::ui_timer()
	{
		this->id_ = "UITimer";
		this->type_ = UI_TIMER;
	}

	game::fox::EntityInfo* ui_timer::get_entity_info()
	{
		return ui_timer::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_timer::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_timer>("LUI", "UITimer", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_timer::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_timer::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_timer::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetDelay", &ui_timer::l_set_delay);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetLooping", &ui_timer::l_set_looping);
	}

	void ui_timer::update()
	{
		auto parent = this->get_parent();
		if (parent == nullptr)
		{
			return;
		}

		const auto now = get_current_msec();
		if (now - this->last_fired_ > this->delay_)
		{
			this->event_.target = parent;
			parent->dispatch_event(this->event_);
			this->last_fired_ = now;

			if (!this->looping_)
			{
				this->close();
			}
		}
	}

	void ui_timer::set_event(const event_t& event)
	{
		this->event_ = event;
	}

	void ui_timer::set_delay(const std::int32_t delay)
	{
		this->delay_ = delay;
	}

	void ui_timer::set_looping(const bool looping)
	{
		this->looping_ = looping;
	}

	ui_timer_ptr ui_timer::create(const event_t& event, const std::int32_t delay, const bool looping)
	{
		auto timer = ui_timer_ptr::create();
		timer->track();
		timer->event_ = event;
		timer->delay_ = delay;
		timer->looping_ = looping;
		timer->last_fired_ = get_current_msec();
		return timer;
	}

	ui_timer_ptr ui_timer::create(const std::string& name, const std::int32_t delay, const bool looping)
	{
		event_t event{};
		event.name = name;
		return create(event, delay, looping);
	}

	int ui_timer::l_create(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TSTRING ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			game::lua::luaL_error(lua->state, 
				"UITimer.Create: Invalid Arguments - Usage: UITimer.Create(event: name, delay: integer, [optional] looping: boolean)");
		}

		const auto name = game::lua::lua_tolstring(lua->state, 1, nullptr);
		const auto delay = game::lua::lua_tointeger(lua->state, 2);

		auto looping = false;
		if (game::lua::lua_gettop(lua->state) >= 3 && game::lua::lua_type(lua->state, 3) == LUA_TBOOLEAN)
		{
			looping = game::lua::lua_toboolean(lua->state, 3);
		}

		const auto element = ui_timer::create(name, delay, looping);
		game::fox::LuaPushEntity(lua->state, element.get());
		return 1;
	}

	int ui_timer::l_set_delay(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			game::lua::luaL_error(lua->state, "SetDelay: Invalid Arguments - Usage: SetDelay(element: UITimer, delay: integer)");
		}

		const auto element = ::utils::fox::lua_check_entity<ui_timer>(lua->state, 1);
		element->delay_ = game::lua::lua_tointeger(lua->state, 2);
		return 0;
	}

	int ui_timer::l_set_looping(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetLooping: Invalid Arguments - Usage: SetLooping(element: UITimer, looping: boolean)");
		}

		const auto element = ::utils::fox::lua_check_entity<ui_timer>(lua->state, 1);
		element->looping_ = game::lua::lua_toboolean(lua->state, 2);
		return 0;
	}
}
