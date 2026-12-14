#include <std_include.hpp>

#include "ui_text.hpp"

#include "../main.hpp"
#include "../utils.hpp"

namespace lui
{
	ui_text::ui_text()
	{
		this->id_ = "UIText";
		this->type_ = UI_TEXT;
	}

	game::fox::EntityInfo* ui_text::get_entity_info()
	{
		return ui_text::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_text::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_text>("LUI", "UIText", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_text::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_text::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_text::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetText", &ui_text::l_set_text);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetFlags", &ui_text::l_set_flags);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetOutlineColor", &ui_text::l_set_outline_color);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetUseStencil", &ui_text::l_set_use_stencil);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetUseWordWrapping", &ui_text::l_set_use_word_wrapping);
	}

	void ui_text::draw_internal(const draw_info_t& draw_info) const
	{
		if (draw_info.renderer == nullptr)
		{
			return;
		}

		switch (this->font_)
		{
		default:
		case FONT_SYSTEM:
			return this->draw_internal_system(draw_info);
		case FONT_ARTIST:
			return this->draw_internal_artist(draw_info);
		}
	}

	void ui_text::draw_internal_artist(const draw_info_t& draw_info) const
	{
		const auto& state = this->animation_state_.current_state;

		float color[4]{};
		color[0] = state.color.r;
		color[1] = state.color.g;
		color[2] = state.color.b;
		color[3] = draw_info.alpha;

		const auto width = (draw_info.rect.right - draw_info.rect.left);
		const auto height = (draw_info.rect.bottom - draw_info.rect.top);

		auto text_width = 0.f;
		auto x = 0.f;

		switch (state.position.alignment)
		{
		case ALIGN_LEFT:
			x = draw_info.rect.left;
			break;
		case ALIGN_CENTER:
			text_width = ::renderer::calc_text_width(this->text_.data(), state.height, this->flags_);
			x = draw_info.rect.left + width / 2.f - text_width / 2.f;
			break;
		case ALIGN_RIGHT:
			text_width = ::renderer::calc_text_width(this->text_.data(), state.height, this->flags_);
			x = draw_info.rect.right - text_width;
			break;
		}

		auto y = 0.f;

		switch (state.position.vertical_alignment)
		{
		case ALIGN_TOP:
			y = draw_info.rect.top;
			break;
		case ALIGN_MIDDLE:
			y = draw_info.rect.top + height / 2.f - state.height / 2.f;
			break;
		case ALIGN_BOTTOM:
			y = draw_info.rect.bottom - state.height;
			break;
		}

		auto display_width = this->use_stencil_ || (this->flags_ & ::renderer::text_flag_word_wrapping) != 0
			? width
			: 0.f;

		auto display_height = this->use_stencil_ || (this->flags_ & ::renderer::text_flag_word_wrapping) != 0
			? height
			: 0.f;

		::renderer::params_t renderer_params{};
		renderer_params.rotation[0] = draw_info.rotation[0];
		renderer_params.rotation[1] = draw_info.rotation[1];
		renderer_params.rotation[2] = draw_info.rotation[2];
		renderer_params.origin[0] = draw_info.origin[0];
		renderer_params.origin[1] = draw_info.origin[1];
		renderer_params.origin[2] = draw_info.origin[2] + 1.f;
		renderer_params.world_draw = draw_info.use_world_coords;
		std::memcpy(&renderer_params.perspective, &draw_info.perspective, sizeof(renderer_params.perspective));

		draw_info.renderer->add_draw_text(this->text_.data(), this->text_.size(), state.height, x, y, color, nullptr, this->flags_,
			display_width, display_height, true, &renderer_params);
	}

	void ui_text::draw_internal_system(const draw_info_t& draw_info) const
	{
		const auto& state = this->animation_state_.current_state;

		float color[4]{};
		color[0] = state.color.r;
		color[1] = state.color.g;
		color[2] = state.color.b;
		color[3] = draw_info.alpha;

		float outline_color[4]{};
		outline_color[0] = this->outline_color_.r;
		outline_color[1] = this->outline_color_.g;
		outline_color[2] = this->outline_color_.b;
		outline_color[3] = this->outline_color_.a;

		const auto width = (draw_info.rect.right - draw_info.rect.left);
		const auto height = (draw_info.rect.bottom - draw_info.rect.top);

		auto text_width = 0.f;
		auto x = 0.f;

		switch (state.position.alignment)
		{
		case ALIGN_LEFT:
			x = draw_info.rect.left;
			break;
		case ALIGN_CENTER:
			text_width = ::renderer::calc_text_width(this->text_.data(), state.height, this->flags_);
			x = draw_info.rect.left + width / 2.f - text_width / 2.f;
			break;
		case ALIGN_RIGHT:
			text_width = ::renderer::calc_text_width(this->text_.data(), state.height, this->flags_);
			x = draw_info.rect.right - text_width;
			break;
		}

		auto y = 0.f;

		switch (state.position.vertical_alignment)
		{
		case ALIGN_TOP:
			y = draw_info.rect.top;
			break;
		case ALIGN_MIDDLE:
			y = draw_info.rect.top + height / 2.f - state.height / 2.f;
			break;
		case ALIGN_BOTTOM:
			y = draw_info.rect.bottom - state.height;
			break;
		}

		auto display_width = this->use_stencil_ || (this->flags_ & ::renderer::text_flag_word_wrapping) != 0
			? width
			: 0.f;

		auto display_height = this->use_stencil_ || (this->flags_ & ::renderer::text_flag_word_wrapping) != 0
			? height
			: 0.f;

		::renderer::params_t renderer_params{};
		renderer_params.rotation[0] = draw_info.rotation[0];
		renderer_params.rotation[1] = draw_info.rotation[1];
		renderer_params.rotation[2] = draw_info.rotation[2];
		renderer_params.origin[0] = draw_info.origin[0];
		renderer_params.origin[1] = draw_info.origin[1];
		renderer_params.origin[2] = draw_info.origin[2] + 1.f;
		renderer_params.world_draw = draw_info.use_world_coords;
		std::memcpy(&renderer_params.perspective, &draw_info.perspective, sizeof(renderer_params.perspective));

		draw_info.renderer->add_draw_text(this->text_.data(), this->text_.size(), state.height, x, y, color, outline_color, this->flags_,
			display_width, display_height, false, &renderer_params);
	}

	void ui_text::set_text(const std::string& text)
	{
		this->get_display_text_callback_.reset();
		this->text_ = utils::string::utf8_to_utf16(text);
	}

	void ui_text::set_outline_color(const float r, const float g, const float b, const float a)
	{
		this->outline_color_.r = r;
		this->outline_color_.g = g;
		this->outline_color_.b = b;
		this->outline_color_.a = a;
	}

	void ui_text::set_formatted(const bool formatted)
	{
		if (formatted)
		{
			this->flags_ &= ~::renderer::text_flag_unformatted;
		}
		else
		{
			this->flags_ |= ::renderer::text_flag_unformatted;
		}
	}

	void ui_text::set_use_stencil(const bool enabled)
	{
		this->use_stencil_ = enabled;
	}

	void ui_text::set_use_word_wrapping(const bool enabled)
	{
		if (enabled)
		{
			this->flags_ |= ::renderer::text_flag_word_wrapping;
		}
		else
		{
			this->flags_ &= ~::renderer::text_flag_word_wrapping;
		}
	}

	void ui_text::set_font(const std::uint8_t font)
	{
		this->font_ = font;
	}

	ui_text_ptr ui_text::create()
	{
		const auto text = ui_text_ptr::create();
		text->track();
		return text;
	}

	int ui_text::l_create(game::fox::Lua* lua)
	{
		auto element = ui_text::create();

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

			std::string text;
			if (lua_getfield_string(lua->state, text, "text"))
			{
				element->set_text(text);
			}

			color_t outline{};
			if (lua_gettable_color(lua->state, outline, "outlineColor"))
			{
				element->set_outline_color(outline.r, outline.g, outline.b, outline.a);
			}
		}

		game::fox::LuaPushEntity(lua->state, element.get());
		return 1;
	}

	int ui_text::l_set_text(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state, "SetText: Invalid Arguments - Usage: SetText(element: UIText, text: string)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text>(lua->state, 1);
		const auto text = game::lua::lua_tolstring(lua->state, 2, nullptr);
		element->set_text(text);
		return 0;
	}

	int ui_text::l_set_flags(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			game::lua::luaL_error(lua->state, "SetFlags: Invalid Arguments - Usage: SetFlags(element: UIText, flags: number)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text>(lua->state, 1);
		element->flags_ = static_cast<std::uint32_t>(game::lua::lua_tonumber(lua->state, 2));
		return 0;
	}

	int ui_text::l_set_outline_color(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TTABLE)
		{
			game::lua::luaL_error(lua->state, "SetOutlineColor: Invalid Arguments - Usage: SetOutlineColor(element: UIText, color: table{r, g, b, a})");
		}

		const auto element = utils::fox::lua_check_entity<ui_text>(lua->state, 1);

		const auto get_float = [&](float& dest, const char* field)
		{
			game::lua::lua_getfield(lua->state, -1, field);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			if (game::lua::lua_type(lua->state, -1) == LUA_TNUMBER)
			{
				dest = static_cast<float>(game::lua::lua_tonumber(lua->state, -1));
			}
		};

		color_t color{};
		{
			game::lua::lua_pushvalue(lua->state, 2);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			get_float(color.r, "r");
			get_float(color.g, "g");
			get_float(color.b, "b");
			get_float(color.a, "a");
		}

		element->set_outline_color(color.r, color.g, color.b, color.a);
		return 0;
	}

	int ui_text::l_set_use_stencil(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetUseStencil: Invalid Arguments - Usage: SetUseStencil(element: UIText, use: boolean)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text>(lua->state, 1);
		element->use_stencil_ = game::lua::lua_toboolean(lua->state, 2);
		return 0;
	}

	int ui_text::l_set_use_word_wrapping(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetUseWordWrapping: Invalid Arguments - Usage: SetUseWordWrapping(element: UIText, use: boolean)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text>(lua->state, 1);
		element->set_use_word_wrapping(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}
}
