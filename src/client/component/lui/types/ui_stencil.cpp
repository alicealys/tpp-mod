#include <std_include.hpp>

#include "ui_stencil.hpp"

#include "../main.hpp"
#include "../utils.hpp"

namespace lui
{
	ui_stencil::ui_stencil()
	{
		this->id_ = "UIStencil";
		this->type_ = UI_TIMER;
	}

	game::fox::EntityInfo* ui_stencil::get_entity_info()
	{
		return ui_stencil::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_stencil::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_stencil>("LUI", "UIStencil", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_stencil::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_stencil::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_stencil::l_create);
	}

	void ui_stencil::draw_internal(const draw_info_t& draw_info) const
	{
		if (draw_info.renderer == nullptr)
		{
			return;
		}

		const auto width = (draw_info.rect.right - draw_info.rect.left);
		const auto height = (draw_info.rect.bottom - draw_info.rect.top);

		draw_info.renderer->add_stencil(draw_info.rect.left, draw_info.rect.top, width, height);
	}

	void ui_stencil::post_draw_internal(const draw_info_t& draw_info) const
	{
		if (draw_info.renderer == nullptr)
		{
			return;
		}

		draw_info.renderer->remove_stencil();
	}

	int ui_stencil::l_create(game::fox::Lua* lua)
	{
		auto element = ui_stencil_ptr::create();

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
		}

		push_element(lua->state, element.get());
		return 1;
	}

}
