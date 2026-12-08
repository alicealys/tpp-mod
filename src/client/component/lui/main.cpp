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
				modules::reload_ui(lock->get_lua());
				reload_requested = false;
			}

			input::update();
			modules::run_frame(lock->get_lua());
			input::post_update();
		}

		int l_register_module(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != 4)
			{
				game::lua::luaL_error(state, "RegisterModule: Invalid arguments - Usage: RegisterModule(script: string, priority: int)");
				return 0;
			}

			const auto path = game::lua::lua_tolstring(state, 1, nullptr);

			if (game::lua::lua_gettop(state) >= 2 && game::lua::lua_type(state, 2) == 3)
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
	}

	void bind_lua(game::fox::Lua* lua)
	{
		if (!lui_enabled->current.enabled())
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
			game::luaext::lua_bind_end(bind, 0, 0, 0);
		}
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
			lui_enabled = vars::register_bool("lui_enable", false, 
				vars::var_flag_saved | vars::var_flag_latched, "enable LUI framework");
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

		void game_initialized()
		{
			if (!lui_enabled->current.enabled())
			{
				return;
			}

			modules::initialize();
			scheduler::loop(update_ui, scheduler::main);
		}

		void end() override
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
