#include <std_include.hpp>

#include "ui_button.hpp"
#include "ui_text.hpp"
#include "ui_image.hpp"

#include "../main.hpp"
#include "component/scripting.hpp"

namespace lui
{
	ui_button::ui_button()
	{
		this->id_ = "UIButton";
	}

	game::fox::EntityInfo* ui_button::get_entity_info()
	{
		return ui_button::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_button::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_button>("LUI", "UIButton", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_button::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_button::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_button::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetText", &ui_button::l_set_text);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetSound", &ui_button::l_set_sound);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetCallback", &ui_button::l_set_callback);
	}

	void ui_button::set_properties(const button_properties_t& properties, element_state_t& state)
	{
		this->sound_ = properties.sound;
		this->callback_ = properties.callback;
		this->set_handle_mouse(true);

		this->register_event_handler("mousedown", [properties](ui_element& element, const event_t& event)
		{
			auto button = element.cast<ui_button>();
			play_sound(button->sound_);

			try
			{
				button->callback_();
			}
			catch (const std::exception& e)
			{
				console::error("[LUI] error executing button callback: %s\n", e.what());
			}
		});

		switch (properties.style)
		{
		case button_style_default:
		default:
			this->set_button_style_default(properties, state);
			break;
		}

	}

	void ui_button::set_button_style_default(const button_properties_t& properties, element_state_t& state)
	{
		{
			element_state_t focused = state;
			focused.position.rect.left -= 3.f;
			focused.position.rect.top -= 2.f;
			focused.width += 4.f;

			this->register_animation_state("default", state);
			this->register_animation_state("focus", focused);
			this->register_animation_state("unfocus", state);

			this->animate_to_state("default");
		}

		auto text_element = ui_text::create();
		{
			element_state_t text_state{};
			text_state.position.anchor = ANCHOR_ALL;
			text_state.position.vertical_alignment = ALIGN_MIDDLE;
			text_state.color.r = 0.8f;
			text_state.color.g = 0.8f;
			text_state.color.b = 0.8f;
			text_state.color.a = 0.8f;
			text_state.position.rect.left = 10.f;
			text_state.height = 20.f;

			element_state_t focused = text_state;
			focused.color.r = 0.f;
			focused.color.g = 0.f;
			focused.color.b = 0.f;
			focused.color.a = 1.f;

			text_element->register_animation_state("default", text_state);
			text_element->register_animation_state("focus", focused);
			text_element->register_animation_state("unfocus", text_state);

			text_element->animate_to_state("default");
			text_element->set_text(properties.text);
		}

		auto bg = ui_image::create();
		{
			element_state_t bg_state{};
			bg_state.position.anchor = ANCHOR_ALL;
			bg_state.color.r = 0.f;
			bg_state.color.g = 0.f;
			bg_state.color.b = 0.f;
			bg_state.color.a = 0.7f;

			element_state_t focused = bg_state;
			focused.color.r = 1.f;
			focused.color.g = 1.f;
			focused.color.b = 1.f;

			bg->register_animation_state("default", bg_state);
			bg->register_animation_state("focus", focused);
			bg->register_animation_state("unfocus", bg_state);

			bg->animate_to_state("default");
		}

		this->add_child(bg.get());
		this->add_child(text_element.get());

		this->register_event_handler("mouseenter", [bg, text_element](ui_element& element, const event_t& event)
		{
			element.dispatch_event("gain_focus");
			element.animate_to_state("focus", 50);
			text_element->animate_to_state("focus");
			bg->animate_to_state("focus");
			play_sound(sound_id_scroll);
		});

		this->register_event_handler("mouseleave", [bg, text_element](ui_element& element, const event_t& event)
		{
			element.dispatch_event("lose_focus");
			element.animate_to_state("unfocus", 50);
			text_element->animate_to_state("unfocus");
			bg->animate_to_state("unfocus");
		});
	}

	int ui_button::l_create(game::fox::Lua* lua)
	{
		button_properties_t properties{};

		const auto element = ui_button_ptr::create();
		element->set_needs_key_catcher(true);
		element->set_handle_mouse(true);

		if (game::lua::lua_gettop(lua->state) >= 1 && game::lua::lua_type(lua->state, 1) == LUA_TTABLE)
		{
			element_state_t default_state{};
			default_state.position.anchor = ANCHOR_TOPLEFT | ANCHOR_RIGHT;
			default_state.height = 27.f;

			game::lua::lua_pushvalue(lua->state, 1);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			parse_animation_state(lua->state, default_state);

			lua_getfield_uint(lua->state, properties.style, "style");
			lua_getfield_uint(lua->state, properties.style, "sound");
			lua_getfield_string(lua->state, properties.text, "text");

			{
				game::lua::lua_getfield(lua->state, -1, "callback");

				if (game::lua::lua_type(lua->state, -1) == LUA_TFUNCTION)
				{
					game::lua::lua_pushvalue(lua->state, -1);
					utils::lua::lua_reference callback(lua->state);

					properties.callback = [state = lua->state, callback = std::move(callback)]()
					{
						game::lua::lua_pushinteger(state, callback.get_reference());
						game::lua::lua_rawget(state, LUA_REGISTRYINDEX);

						if (game::lua::lua_pcall(state, 0, 0, 0) != 0)
						{
							const auto error = game::lua::lua_tolstring(state, -1, nullptr);
							console::error("[LUI] error handling button event \"%s\": %s\n", error);
							game_lua_pop(state, 1);
						}
					};
				}
			}

			element->set_properties(properties, default_state);
		}

		game::fox::LuaPushEntity(lua->state, element.get());

		return 1;
	}

	int ui_button::l_set_text(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state, "SetText: Invalid Arguments - Usage: SetText(element: SetSound, text: string)");
		}

		const auto element = ::utils::fox::lua_check_entity<ui_button>(lua->state, 1);
		const auto text = game::lua::lua_tolstring(lua->state, 2, nullptr);
		const auto text_element = element->get_first_descendant_by_id("UIText");

		if (text_element != nullptr && text_element->is_kind_of<ui_text>())
		{
			text_element->cast<ui_text>()->set_text(text);
		}

		return 0;
	}

	int ui_button::l_set_sound(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			game::lua::luaL_error(lua->state, "SetSound: Invalid Arguments - Usage: SetSound(element: UIButton, sound: integer)");
		}

		const auto element = ::utils::fox::lua_check_entity<ui_button>(lua->state, 1);
		element->sound_ = game::lua::lua_tointeger(lua->state, 2);
		return 0;
	}

	int ui_button::l_set_callback(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TFUNCTION)
		{
			game::lua::luaL_error(lua->state, "SetCallback: Invalid Arguments - Usage: SetCallback(element: UIButton, callback: function)");
		}

		const auto element = ::utils::fox::lua_check_entity<ui_button>(lua->state, 1);

		game::lua::lua_pushvalue(lua->state, 2);
		utils::lua::lua_reference callback(lua->state);

		element->callback_ = [state = lua->state, callback = std::move(callback)]()
		{
			game::lua::lua_pushinteger(state, callback.get_reference());
			game::lua::lua_rawget(state, LUA_REGISTRYINDEX);

			if (game::lua::lua_pcall(state, 0, 0, 0) != 0)
			{
				const auto error = game::lua::lua_tolstring(state, -1, nullptr);
				console::error("[LUI] error handling button event \"%s\": %s\n", error);
				game_lua_pop(state, 1);
			}
		};

		return 0;
	}
}
