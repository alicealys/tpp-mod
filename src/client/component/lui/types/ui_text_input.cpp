#include <std_include.hpp>

#include "ui_text_input.hpp"

#include "../renderer.hpp"
#include "../utils.hpp"

#include "component/renderer/fonts.hpp"

#include <utils/string.hpp>

namespace lui
{
	std::int64_t ui_text_input::current_focused_id = -1;
	std::int64_t ui_text_input::next_focused_id = -1;
	std::vector<std::int64_t> ui_text_input::active_inputs;

	ui_text_input::ui_text_input()
	{
		this->id_ = "UITextInput";
		this->type_ = UI_TEXT_INPUT;
	}

	ui_text_input::~ui_text_input()
	{
		if (this->input_id_ == -1)
		{
			return;
		}

		for (auto i = ui_text_input::active_inputs.begin(); i != ui_text_input::active_inputs.end(); )
		{
			if (*i == this->input_id_)
			{
				i = ui_text_input::active_inputs.erase(i);
				continue;
			}

			++i;
		}
	}

	game::fox::EntityInfo* ui_text_input::get_entity_info()
	{
		return ui_text_input::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_text_input::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_text_input>("LUI", "UITextInput", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_text::get_class_entity_info();
		});
	}

	void ui_text_input::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_text_input::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_text_input::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetInput", &ui_text_input::l_set_input);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetHintText", &ui_text_input::l_set_hint_text);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetCursor", &ui_text_input::l_set_cursor);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetFocused", &ui_text_input::l_set_focused);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetFormatted", &ui_text_input::l_set_formatted);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Clear", &ui_text_input::l_clear);
	}

	void ui_text_input::draw_internal(const draw_info_t& draw_info) const
	{
		const auto& state = this->animation_state_.current_state;

		float color[4]{};
		color[0] = state.color.r;
		color[1] = state.color.g;
		color[2] = state.color.b;
		color[3] = draw_info.alpha;

		float hint_color[4]{};
		hint_color[0] = this->hint_text_color_[0];
		hint_color[1] = this->hint_text_color_[1];
		hint_color[2] = this->hint_text_color_[2];
		hint_color[3] = this->hint_text_color_[3] * draw_info.alpha;

		float outline_color[4]{};
		outline_color[0] = this->outline_color_.r;
		outline_color[1] = this->outline_color_.g;
		outline_color[2] = this->outline_color_.b;
		outline_color[3] = this->outline_color_.a;

		const auto width = (draw_info.rect.right - draw_info.rect.left);
		const auto height = (draw_info.rect.bottom - draw_info.rect.top);

		const auto cursor_width = ::renderer::calc_text_width("_", state.height);
		const auto text_width = ::renderer::calc_text_width(this->buffer_.data(), state.height, this->flags_, 0.f, nullptr, this->cursor_);
		const auto hint_text_width = ::renderer::calc_text_width(this->hint_text_.data(), state.height, this->flags_, 0.f, nullptr, this->cursor_);

		auto x = draw_info.rect.left;
		auto hint_x = x;

		if (text_width < width)
		{
			switch (state.position.alignment)
			{
			case ALIGN_CENTER:
				x = draw_info.rect.left + width / 2.f - text_width / 2.f;
				hint_x = draw_info.rect.left + width / 2.f - hint_text_width / 2.f;
				break;
			case ALIGN_RIGHT:
				x = draw_info.rect.right - text_width - cursor_width;
				hint_x = draw_info.rect.right - hint_text_width - cursor_width * 2.f;
				break;
			}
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

		::renderer::params_t renderer_params{};
		renderer_params.rotation[0] = draw_info.rotation[0];
		renderer_params.rotation[1] = draw_info.rotation[1];
		renderer_params.rotation[2] = draw_info.rotation[2];
		renderer_params.origin[0] = draw_info.origin[0];
		renderer_params.origin[1] = draw_info.origin[1];
		renderer_params.origin[2] = draw_info.origin[2] + 1.f;
		renderer_params.world_draw = draw_info.use_world_coords;
		std::memcpy(&renderer_params.perspective, &draw_info.perspective, sizeof(renderer_params.perspective));

		if (this->buffer_.empty() || this->buffer_[0] == 0)
		{
			draw_info.renderer->add_draw_text(this->hint_text_.data(), this->hint_text_.size(), 
				state.height, hint_x, y, hint_color, outline_color, this->flags_, width, height, false, &renderer_params);
		}

		if (this->has_focus())
		{
			draw_info.renderer->add_draw_text_with_cursor(this->buffer_.data(), this->buffer_.size(), state.height, 
				x, y, color, outline_color, this->flags_, width, this->cursor_, &renderer_params);
		}
		else
		{
			draw_info.renderer->add_draw_text(this->buffer_.data(), this->buffer_.size(), state.height, 
				x, y, color, outline_color, this->flags_, width, height, false, &renderer_params);
		}
	}

	void ui_text_input::handle_mouse_button_internal(const mouse_button_params_t& params)
	{
		if (!params.is_down)
		{
			this->set_focused(this->input_state_.was_mouse_in);
		}
	}

	bool ui_text_input::add_char(wchar_t c)
	{
		if (!::renderer::is_char_printable(c))
		{
			return false;
		}

		const auto buffer = this->buffer_.data();
		if (std::wcslen(buffer) >= this->buffer_.size())
		{
			return false;
		}

		std::memmove(buffer + this->cursor_ + 1, buffer + this->cursor_, (this->buffer_.size() - this->cursor_) * sizeof(wchar_t));
		buffer[this->cursor_] = c;
		this->cursor_++;

		if (this->cursor_ == this->buffer_.size())
		{
			buffer[this->cursor_] = 0;
		}

		return true;
	}
	
	bool ui_text_input::handle_paste()
	{
		auto result = false;
		const auto clipboard = utils::string::get_clipboard_data();

		for (auto c : clipboard)
		{
			if (this->cursor_ >= this->buffer_.size())
			{
				return result;
			}

			if (::renderer::is_char_printable(c))
			{
				result |= this->add_char(c);
			}
		}

		return result;
	}

	bool ui_text_input::handle_delete()
	{
		auto result = false;
		auto is_first = true;
		auto buffer = this->buffer_.data();
		while (this->cursor_ > 0)
		{
			const auto is_letter = isalnum(buffer[this->cursor_ - 1]);

			if (is_letter || is_first)
			{
				result |= this->handle_backspace();
			}

			if (!is_letter)
			{
				return result;
			}

			is_first = false;
		}

		return result;
	}

	bool ui_text_input::handle_char(const int key)
	{
		switch (key)
		{
		case 0x1:
			this->clear();
			return true;
		case 0x16:
			return this->handle_paste();
		case 0x7F:
			return this->handle_delete();
		default:
			return this->add_char(static_cast<wchar_t>(key));
		}
	}

	void ui_text_input::move_cursor(const bool right)
	{
		auto buffer = this->buffer_.data();
		if (right && buffer[this->cursor_] != 0)
		{
			this->cursor_++;
		}
		else if (!right && this->cursor_ > 0)
		{
			this->cursor_--;
		}
	}

	bool ui_text_input::handle_backspace()
	{
		if (this->cursor_ <= 0)
		{
			return false;
		}

		auto buffer = this->buffer_.data();

		std::memmove(buffer + this->cursor_ - 1, buffer + this->cursor_,
			(std::wcslen(buffer) + 1 - this->cursor_) * sizeof(wchar_t));
		this->cursor_--;
		return true;
	}

	bool ui_text_input::handle_key(const int key)
	{
		switch (key)
		{
		case VK_LEFT:
			this->move_cursor(false);
			return false;
		case VK_RIGHT:
			this->move_cursor(true);
			return false;
		case VK_ESCAPE:
			this->set_focused(false);
			return false;
		case VK_BACK:
			return this->handle_backspace();
		case VK_TAB:
		{
			const auto next = this->get_next_active_input();
			if (next != -1)
			{
				ui_text_input::next_focused_id = next;
				this->set_focused(false);
			}
			return false;
		}
		case VK_RETURN:
		{
			this->send_input_event("confirm");
			return false;
		}
		}

		return false;
	}

	void ui_text_input::update()
	{
		ui_element::update();
		if (ui_text_input::next_focused_id == this->input_id_)
		{
			ui_text_input::next_focused_id = -1;
			this->set_focused(true);
		}

		if (this->has_focus() && !this->had_focus_)
		{
			event_t event("gain_focus");
			event.target = this;
			event.immediate = true;
			this->dispatch_event(event);
		}
		else if (!this->has_focus() && this->had_focus_)
		{
			event_t event("lose_focus");
			event.target = this;
			event.immediate = true;
			this->dispatch_event(event);
		}

		this->had_focus_ = this->has_focus();
	}

	void ui_text_input::send_input_event(const std::string& name)
	{
		static event_t event;
		event.name = name;
		event.immediate = true;
		event.dispatch_children = false;
		event.target = this;
		event.params.set("data", utils::string::utf16_to_utf8(this->buffer_));
		event.params.set("cursor", this->cursor_);

		this->dispatch_event(event);
	}

	ui_text_input_ptr ui_text_input::create()
	{
		auto input = ui_text_input_ptr::create();
		input->track();
		input->set_needs_key_catcher(true);
		input->set_handle_mouse(true);

		static std::uint64_t current_id{};
		input->input_id_ = current_id++;

		ui_text_input::active_inputs.emplace_back(input->input_id_);

		input->buffer_.resize(max_input_len);
		input->cursor_ = 0;

		input->hint_text_color_[0] = 1.f;
		input->hint_text_color_[1] = 1.f;
		input->hint_text_color_[2] = 1.f;
		input->hint_text_color_[3] = 0.5f;

		return input;
	}

	void ui_text_input::handle_key_event_internal(const key_event_t& params)
	{
		if (!this->has_focus())
		{
			return;
		}

		if (params.is_char)
		{
			if (this->handle_char(params.key))
			{
				this->send_input_event("input");
			}
		}
		else if (!params.is_mousewheel && params.is_down)
		{
			if (this->handle_key(params.key))
			{
				this->send_input_event("input");
			}
		}
	}

	void ui_text_input::set_input(const std::string& data)
	{
		this->cursor_ = 0;
		const auto data_w = utils::string::utf8_to_utf16(data);
		wcsncpy_s(this->buffer_.data(), this->buffer_.size(), data_w.data(), _TRUNCATE);
	}

	std::string ui_text_input::get_input()
	{
		return utils::string::utf16_to_utf8(this->buffer_);
	}

	void ui_text_input::set_cursor(const std::int32_t cursor)
	{
		if (cursor < this->buffer_.size() && cursor > 0)
		{
			this->cursor_ = cursor;
		}
	}

	std::int32_t ui_text_input::get_cursor()
	{
		return this->cursor_;
	}

	void ui_text_input::set_hint_text(const std::string& text)
	{
		this->hint_text_ = utils::string::utf8_to_utf16(text);
	}

	void ui_text_input::clear()
	{
		this->cursor_ = 0;
		std::memset(this->buffer_.data(), 0, this->buffer_.size());
	}

	void ui_text_input::set_focused(const bool focused)
	{
		if (!focused && this->has_focus())
		{
			ui_text_input::current_focused_id = -1;
			this->dispatch_event("unfocused");
		}
		else if (focused)
		{
			ui_text_input::current_focused_id = this->input_id_;
			this->dispatch_event("focused");
		}
	}

	bool ui_text_input::has_focus() const
	{
		return ui_text_input::current_focused_id == this->input_id_;
	}

	std::int64_t ui_text_input::get_next_active_input()
	{
		for (auto i = 0ull; i < ui_text_input::active_inputs.size(); i++)
		{
			if (ui_text_input::active_inputs[i] == this->input_id_)
			{
				const auto idx = (i + 1) % ui_text_input::active_inputs.size();
				return ui_text_input::active_inputs[idx];
			}
		}

		return -1;
	}

	int ui_text_input::l_create(game::fox::Lua* lua)
	{
		const auto element = ui_text_input::create();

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
			if (lua_getfield_string(lua->state, text, "hintText"))
			{
				element->set_hint_text(text);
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

	int ui_text_input::l_set_input(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state, "SetInput: Invalid Arguments - Usage: SetInput(element: UITextInput, text: string)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		const auto text = game::lua::lua_tolstring(lua->state, 2, nullptr);
		element->set_input(text);
		return 0;
	}

	int ui_text_input::l_set_hint_text(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state, "SetHintText: Invalid Arguments - Usage: SetHintText(element: UITextInput, text: string)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		const auto text = game::lua::lua_tolstring(lua->state, 2, nullptr);
		element->set_hint_text(text);
		return 0;
	}

	int ui_text_input::l_set_cursor(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			game::lua::luaL_error(lua->state, "SetCursor: Invalid Arguments - Usage: SetCursor(element: UITextInput, cursor: integer)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		const auto cursor = game::lua::lua_tointeger(lua->state, 2);
		element->set_cursor(cursor);
		return 0;
	}

	int ui_text_input::l_set_focused(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetFocused: Invalid Arguments - Usage: SetCursor(element: UITextInput, focused: boolean)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		const auto focused = game::lua::lua_toboolean(lua->state, 2);
		element->set_focused(focused);
		return 0;
	}

	int ui_text_input::l_set_formatted(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetFormatted: Invalid Arguments - Usage: SetFormatted(element: UITextInput, formatted: boolean)");
		}

		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		const auto focused = game::lua::lua_toboolean(lua->state, 2);
		element->set_formatted(focused);
		return 0;
	}

	int ui_text_input::l_clear(game::fox::Lua* lua)
	{
		const auto element = utils::fox::lua_check_entity<ui_text_input>(lua->state, 1);
		element->clear();
		return 0;
	}
}
