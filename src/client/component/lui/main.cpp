#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "main.hpp"
#include "input.hpp"
#include "renderer.hpp"
#include "modules.hpp"

#include "utils/entity.hpp"
#include "utils/script.hpp"

#include "types/ui_element.hpp"
#include "types/ui_image.hpp"
#include "types/ui_text.hpp"
#include "types/ui_button.hpp"
#include "types/ui_timer.hpp"
#include "types/ui_text_input.hpp"
#include "types/ui_list.hpp"

#include "component/renderer/utils.hpp"
#include "component/mission.hpp"

#include "../command.hpp"
#include "../scheduler.hpp"

namespace lui
{
	namespace
	{
		std::atomic_bool restart_requested = false;
		std::atomic_bool reload_requested = true;

		vars::var_ptr lui_enabled;

		void update_ui()
		{
			const auto lock = utils::lua::acquire_lock();

			if (restart_requested)
			{
				modules::reload_scripts();
				restart_requested = false;
			}

			if (reload_requested)
			{
				console::info("[LUI] initializing\n");
				modules::reload_ui(lock->get_lua());
				reload_requested = false;
			}

			input::update();
			modules::run_frame(lock->get_lua());
			input::post_update();
		}

		int l_register_module(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TSTRING)
			{
				game::lua::luaL_error(state, "RegisterModule: Invalid arguments - Usage: RegisterModule(script: string, priority: int)");
			}

			const auto path = game::lua::lua_tolstring(state, 1, nullptr);

			if (game::lua::lua_gettop(state) >= 2 && game::lua::lua_type(state, 2) == LUA_TNUMBER)
			{
				const auto priority = game::lua::lua_tointeger(state, 2);
				modules::register_module(path, priority);
			}
			else
			{
				modules::register_module(path);
			}

			return 0;
		}

		int l_play_sound(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TNUMBER)
			{
				game::lua::luaL_error(state, "PlaySound: Invalid arguments - Usage: PlaySound(soundId: int)");
			}

			const auto sound = game::lua::lua_tointeger(state, 1);
			play_sound(sound);
			return 0;
		}

		int l_get_lang_text(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TSTRING)
			{
				game::lua::luaL_error(state, "GetLangText: Invalid arguments - Usage: GetLangText(key: string)");
			}

			const auto key = game::lua::lua_tolstring(state, 1, nullptr);
			if (key == nullptr)
			{
				return 0;
			}

			game::fox::StringId string_id{};
			if (std::strstr(key, "0x") == key)
			{
				string_id.id = std::strtoull(key, nullptr, 16);
			}
			else
			{
				game::tpp::ui::utility::GetStringId(&string_id, key);
			}

			const auto str = game::tpp::ui::utility::GetLangText(string_id);
			game::lua::lua_pushstring(state, str);
			return 1;
		}

		int l_wrap_text(game::lua::lua_State* state)
		{
			if (game::lua::lua_gettop(state) < 3 ||
				game::lua::lua_type(state, 1) != LUA_TSTRING ||
				game::lua::lua_type(state, 2) != LUA_TNUMBER ||
				game::lua::lua_type(state, 3) != LUA_TNUMBER)
			{
				game::lua::luaL_error(state, "WrapText: Invalid arguments - Usage: "
					"WrapText(text: string, height: float, maxWidth: float, (optional) formatted: boolean)");
			}

			const auto text = game::lua::lua_tolstring(state, 1, nullptr);
			if (text == nullptr)
			{
				return 0;
			}

			const auto height = static_cast<float>(game::lua::lua_tonumber(state, 2));
			const auto width = static_cast<float>(game::lua::lua_tonumber(state, 3));

			auto formatted = true;
			if (game::lua::lua_gettop(state) >= 4 && game::lua::lua_type(state, 4) == LUA_TBOOLEAN)
			{
				formatted = game::lua::lua_toboolean(state, 4);
			}

			const auto text_w = utils::string::utf8_to_utf16(text);
			const auto wrapped_text_w = ::renderer::wrap_text(text_w.data(), height, width, formatted);
			const auto wrapped_text = utils::string::utf16_to_utf8(wrapped_text_w);

			game::lua::lua_pushlstring(state, wrapped_text.data(), static_cast<int>(wrapped_text.size()));
			return 1;
		}
	}

	void bind_lua(game::fox::Lua* lua)
	{
		if (game::environment::is_dedi() || !lui_enabled->current.enabled())
		{
			return;
		}

		ui_element::export_scripts(lua);
		ui_image::export_scripts(lua);
		ui_text::export_scripts(lua);
		ui_button::export_scripts(lua);
		ui_timer::export_scripts(lua);
		ui_text_input::export_scripts(lua);
		ui_list::export_scripts(lua);

		const auto bind = game::luaext::lua_bind_start(lua->state, "LUI", 0, 0, 1);
		if (bind)
		{
			game::luaext::lua_bind_closure(bind, "RegisterModule", l_register_module, 1, 0, 0);
			game::luaext::lua_bind_closure(bind, "PlaySound", l_play_sound, 1, 0, 0);
			game::luaext::lua_bind_closure(bind, "GetLangText", l_play_sound, 1, 0, 0);
			game::luaext::lua_bind_closure(bind, "WrapText", l_wrap_text, 1, 0, 0);
			game::luaext::lua_bind_constant(bind, "HIDE_FLAG_PAUSED", hide_flag_paused, 1);
			game::luaext::lua_bind_constant(bind, "HIDE_FLAG_DEAD", hide_flag_dead, 1);
			game::luaext::lua_bind_constant(bind, "HIDE_FLAG_PAD_MASK", hide_flag_pad_mask, 1);
			game::luaext::lua_bind_constant(bind, "HIDE_FLAG_MB_DEVICE", hide_flag_mb_device, 1);
			game::luaext::lua_bind_constant(bind, "HIDE_FLAG_WEAPON_UI", hide_flag_weapon_ui, 1);
			game::luaext::lua_bind_constant(bind, "TEXTURE_TYPE_BASE", texture_type_base, 1);
			game::luaext::lua_bind_constant(bind, "TEXTURE_TYPE_MASK", texture_type_mask, 1);
			game::luaext::lua_bind_constant(bind, "TEXTURE_TYPE_LAYER", texture_type_layer, 1);
			game::luaext::lua_bind_constant(bind, "TEXTURE_TYPE_SCREEN", texture_type_screen, 1);
			game::luaext::lua_bind_constant(bind, "BUTTON_STYLE_DEFAULT", button_style_default, 1);
			game::luaext::lua_bind_constant(bind, "ANIMATE_ONCE", animate_mode_once, 1);
			game::luaext::lua_bind_constant(bind, "ANIMATE_REPEAT", animate_mode_repeat, 1);
			game::luaext::lua_bind_constant(bind, "ANIMATE_LOOP", animate_mode_loop, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_TOP", ANCHOR_TOP, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_LEFT", ANCHOR_LEFT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_RIGHT", ANCHOR_RIGHT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_BOTTOM", ANCHOR_BOTTOM, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_TOPLEFT", ANCHOR_TOPLEFT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_TOPRIGHT", ANCHOR_TOPRIGHT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_BOTTOMLEFT", ANCHOR_BOTTOMLEFT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_BOTTOMRIGHT", ANCHOR_BOTTOMRIGHT, 1);
			game::luaext::lua_bind_constant(bind, "ANCHOR_ALL", ANCHOR_ALL, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_LEFT", ALIGN_LEFT, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_RIGHT", ALIGN_RIGHT, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_CENTER", ALIGN_CENTER, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_TOP", ALIGN_TOP, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_MIDDLE", ALIGN_MIDDLE, 1);
			game::luaext::lua_bind_constant(bind, "ALIGN_BOTTOM", ALIGN_BOTTOM, 1);

			game::luaext::lua_bind_end(bind, 0, 0, 0);
		}
	}

	bool is_lui_enabled()
	{
		return lui_enabled->current.enabled();
	}

	class component final : public component_interface
	{
	public:
		bool is_supported()
		{
			return !game::environment::is_dedi();
		}

		void pre_load() override
		{
			lui_enabled = vars::register_bool("lui_enable", true, vars::var_flag_latched, "enable LUI framework");
		}

		void start() override
		{
			if (!lui_enabled->current.enabled())
			{
				return;
			}

			command::add("lui_restart", []()
			{
				restart_requested = true;
				reload_requested = true;
			});

			command::add("lui_reload", []()
			{
				reload_requested = true;
			});
		}

		void game_initialized() override
		{
			if (!lui_enabled->current.enabled())
			{
				return;
			}

			modules::initialize();
			scheduler::loop(update_ui, scheduler::main);

			mission::on_initialize([]
			{
				reload_requested = true;
			});
		}

		void game_shutdown() override
		{
			if (!lui_enabled->current.enabled())
			{
				return;
			}

			modules::stop();
		}
	};
}

REGISTER_COMPONENT(lui::component)
