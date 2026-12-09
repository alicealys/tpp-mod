#include <std_include.hpp>

#include "ui_list.hpp"

#include "../main.hpp"
#include "../utils.hpp"

namespace lui
{
	ui_list::ui_list()
	{
		this->id_ = "UIList";
		this->type_ = UI_LIST;
	}

	game::fox::EntityInfo* ui_list::get_entity_info()
	{
		return ui_list::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_list::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_list>("LUI", "UIList", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_list::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_list::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_list::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "AddElement", &ui_list::l_add_element);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RemoveElement", &ui_list::l_remove_element);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RemoveAllChildren", &ui_list::l_remove_all_children);
	}

	ui_list_ptr ui_list::create(const float spacing)
	{
		auto list = ui_list_ptr::create();
		list->track();
		list->spacing_ = spacing;
		return list;
	}

	void ui_list::add_child(const ui_element_ptr& child)
	{
		if (child == this)
		{
			return;
		}

		auto container = ui_element::create();
		container->add_child(child);
		ui_element::add_child(container);
		this->update_list();
	}

	void ui_list::remove_child(const ui_element_ptr& child)
	{
		if (child == this)
		{
			return;
		}

		if (child->parent_ == this)
		{
			ui_element::remove_child(child);
			this->update_list();
			return;
		}

		for (auto& container : this->children_)
		{
			if (container->get_first_child() == child)
			{
				ui_element::remove_child(container);
			}
		}

		this->update_list();
	}

	void ui_list::remove_all_children()
	{
		ui_element::remove_all_children();
		this->update_list();
	}

	void ui_list::update_list()
	{
		float offset = 0.f;

		for (auto& container : this->children_)
		{
			const auto element = container->get_first_child();

			rect_t rect{};
			element->calculate_rect(rect, rect);

			element_state_t container_state{};
			container_state.position.anchor = ANCHOR_TOPLEFT | ANCHOR_RIGHT;
			container_state.position.rect.top = offset;
			container_state.height = (rect.bottom - rect.top);

			container->register_animation_state("default", container_state);
			container->animate_to_state("default");

			offset += container_state.height + this->spacing_;
		}
	}

	int ui_list::l_create(game::fox::Lua* lua)
	{
		const auto element = ui_list_ptr::create();
		element->spacing_ = 1.f;

		if (game::lua::lua_gettop(lua->state) >= 1 && game::lua::lua_type(lua->state, 1) == LUA_TTABLE)
		{
			element_state_t default_state{};

			game::lua::lua_pushvalue(lua->state, 1);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			parse_animation_state(lua->state, default_state);
			element->register_animation_state("default", default_state);
			element->animate_to_state("default");

			lua_getfield_float(lua->state, element->spacing_, "spacing");
		}

		game::fox::LuaPushEntity(lua->state, element.get());
		return 1;
	}

	int ui_list::l_add_element(game::fox::Lua* lua)
	{
		const auto element = utils::fox::lua_check_entity<ui_list>(lua->state, 1);
		const auto child = utils::fox::lua_check_entity<ui_element>(lua->state, 2);

		if (element == child)
		{
			game::lua::luaL_error(lua->state, "AddElement: tried to add element to itself!");
		}

		element->add_child(child);
		return 0;
	}

	int ui_list::l_remove_element(game::fox::Lua* lua)
	{
		const auto element = utils::fox::lua_check_entity<ui_list>(lua->state, 1);
		const auto child = utils::fox::lua_check_entity<ui_element>(lua->state, 2);
		element->remove_child(child);
		return 0;
	}

	int ui_list::l_remove_all_children(game::fox::Lua* lua)
	{
		const auto element = utils::fox::lua_check_entity<ui_list>(lua->state, 1);
		element->remove_all_children();
		return 0;
	}
}
