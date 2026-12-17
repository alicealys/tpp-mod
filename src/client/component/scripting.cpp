#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "game/game.hpp"

#include "console.hpp"
#include "filesystem.hpp"
#include "vars.hpp"
#include "command.hpp"
#include "scripting.hpp"
#include "map_rotation.hpp"

#include "lui/main.hpp"
#include "uix/main.hpp"

#include <utils/io.hpp>
#include <utils/hook.hpp>
#include <utils/flags.hpp>
#include <utils/string.hpp>

namespace scripting
{
	namespace
	{
		utils::hook::detour tpp_game_core_init_hook;
		utils::hook::detour lua_new_state_hook;
		utils::hook::detour lual_load_buffer_hook;
		utils::hook::detour lua_file_stream_callback_create_hook;
		utils::hook::detour stream_callback_wait_command_hook;

		bool loading_custom_script = false;

		vars::var_ptr var_lua_logging;
		vars::var_ptr var_lua_dump;

		void print_loading_script(const std::string& name)
		{
			console::info("[lua] Loading custom lua script '%s'\n", name.data());
		}

		void load_script(const std::string& path)
		{
			std::string data;
			if (!filesystem::read_file(path, &data))
			{
				return;
			}

			print_loading_script(path);

			const auto lock = utils::lua::acquire_lock();

			utils::lua::lua_scoped_global_policy policy{lock->get_lua_state(), 0};

			if (lual_load_buffer_hook.invoke<int>(lock->get_lua_state(), data.data(), data.size(), path.data()) != 0 ||
				game::lua::lua_pcall(lock->get_lua_state(), 0, 0, 0) != 0)
			{
				size_t size{};
				const auto error = game::lua::lua_tolstring(lock->get_lua_state(), -1, &size);
				console::error("Error loading script \"%s\": %s\n", path.data(), error);
				game_lua_pop(lock->get_lua_state(), 1);
			}
		}

		void load_scripts(const std::string& script_dir)
		{
			if (!utils::io::directory_exists(script_dir))
			{
				return;
			}

			const auto scripts = utils::io::list_files(script_dir);
			for (const auto& script : scripts)
			{
				if (!script.ends_with(".lua"))
				{
					continue;
				}

				load_script(script);
			}
		}

		void tpp_game_core_init_stub()
		{
			tpp_game_core_init_hook.invoke<void>();
			load_scripts("tpp-mod/scripts");

			if (game::environment::is_tpp())
			{
				load_scripts("tpp-mod/scripts/tpp");
			}
			else
			{
				load_scripts("tpp-mod/scripts/mgo");
			}
		}

		std::string get_script_path(const std::string& path)
		{
			std::string real_path = path;

			if (real_path.starts_with("@"))
			{
				real_path = real_path.substr(1);
			}

			if (real_path.starts_with("/"))
			{
				real_path = real_path.substr(1);
			}

			return real_path;
		}

		int lual_load_buffer_stub(game::lua::lua_State* state, const char* buffer, size_t size, const char* name)
		{
			if (loading_custom_script)
			{
				return lual_load_buffer_hook.invoke<int>(state, buffer, size, name);
			}

			const auto path = get_script_path(name);

			if (var_lua_dump->current.enabled())
			{
				utils::io::write_file("tpp-mod/dump/lua/"s + path, std::string(buffer, size));
			}

			std::string data;
			if (filesystem::read_file(path, &data))
			{
				console::info("[lua] Overriding script \"%s\"", name);
				return lual_load_buffer_hook.invoke<int>(state, data.data(), data.size(), name);
			}
			else
			{
				if (var_lua_logging->current.get_int() >= 1)
				{
					console::info("[lua] Loading script \"%s\"", name);
				}

				return lual_load_buffer_hook.invoke<int>(state, buffer, size, name);
			}
		}

		template <console::console_type Type>
		int lua_print(game::lua::lua_State* s)
		{
			if (var_lua_logging->current.get_int() < 2)
			{
				return 0;
			}

			size_t len{};
			const auto cstr = game::lua::lua_tolstring(s, -1, &len);
			if (cstr == nullptr)
			{
				return 0;
			}

			std::string str(cstr, len);

			const char* type_name = "Log";
			if constexpr (Type == console::con_type_warning)
			{
				type_name = "Warning";
			}

			if constexpr (Type == console::con_type_error)
			{
				type_name = "Error";
			}

			console::print(Type, "[Fox.%s] %s\n", type_name, str.data());
			return 0;
		}

		std::string get_table_value(game::lua::lua_State* state)
		{
			const auto type = game::lua::lua_type(state, -1);

			switch (type)
			{
			case LUA_TBOOLEAN:
				return utils::string::va("%i", game::lua::lua_toboolean(state, -1));
			case LUA_TNUMBER:
				return utils::string::va("%i", game::lua::lua_tointeger(state, -1));
			case LUA_TSTRING:
			{
				size_t len{};
				return game::lua::lua_tolstring(state, -1, &len);
			}
			default:
				return utils::string::va("(%s)", game::lua::lua_typename(state, type));
			}
		}

		void script_table_command_list_internal(game::lua::lua_State* state, const std::string& name)
		{
			if (game::lua::lua_type(state, -1) == LUA_TTABLE)
			{
				game::lua::lua_pushnil(state);
				while (game::lua::lua_next(state, -2) != 0)
				{
					size_t len{};
					const char* key = game::lua::lua_tolstring(state, -2, &len);
					const auto value_str = get_table_value(state);
					console::info("%s.%s\n", name.data(), key, value_str.data());
					game_lua_pop(state, 1);
				}
			}
		}

		void script_get_recurse(game::lua::lua_State* state, const std::string& str, bool stop_at_table = false, std::string* end_key = nullptr)
		{
			const auto keys = utils::string::split(str, '.');
			auto is_first = true;
			for (const auto& key : keys)
			{
				if (end_key != nullptr)
				{
					*end_key = key;
				}

				if (is_first)
				{
					game::lua::lua_getfield(state, LUA_GLOBALSINDEX, key.data());
					is_first = false;
				}
				else
				{
					game::lua::lua_getfield(state, -1, key.data());
					game::lua::lua_remove(state, -2);
				}

				if (game::lua::lua_type(state, -1) != LUA_TTABLE)
				{
					break;
				}
			}
		}

		void script_set_recurse(game::lua::lua_State* state, const std::string& str, std::string* end_key)
		{
			const auto keys = utils::string::split(str, '.');
			auto is_first = true;
			for (const auto& key : keys)
			{
				const auto _0 = gsl::finally([&]
				{
					is_first = false;
				});

				if (is_first)
				{
					game::lua::lua_getfield(state, LUA_GLOBALSINDEX, key.data());
				}
				else
				{
					game::lua::lua_getfield(state, -1, key.data());
				}

				*end_key = key;

				if (game::lua::lua_type(state, -1) == LUA_TTABLE)
				{
					if (!is_first)
					{
						game::lua::lua_remove(state, -2);
					}
					continue;
				}
				else
				{
					game_lua_pop(state, 1);
					break;
				}
			}
		}

		void script_get_command(game::lua::lua_State* state, const std::string& str)
		{
			script_get_recurse(state, str);

			if (game::lua::lua_type(state, -1) == LUA_TTABLE)
			{
				script_table_command_list_internal(state, str);
			}
			else
			{
				const auto type_name = game::lua::lua_typename(state, game::lua::lua_type(state, -1));
				const auto value_str = get_table_value(state);
				console::info("\"%s\" is \"%s\" type: %s\n", str.data(), value_str.data(), type_name);
			}

			game_lua_pop(state, 1);
		}

		void script_set_command(game::lua::lua_State* state, const std::string& str, const std::string& value)
		{
			std::string key;
			script_set_recurse(state, str, &key);

			if (game::lua::lua_type(state, -1) == LUA_TTABLE)
			{
				game::lua::lua_getfield(state, -1, key.data());
				switch (game::lua::lua_type(state, -1))
				{
				case LUA_TBOOLEAN:
					game::lua::lua_pushboolean(state, std::atoi(value.data()) == 1);
					game::lua::lua_setfield(state, -3, key.data());
					break;
				case LUA_TNUMBER:
					game::lua::lua_pushnumber(state, std::atof(value.data()));
					game::lua::lua_setfield(state, -3, key.data());
					break;
				case LUA_TSTRING:
					game::lua::lua_pushstring(state, value.data());
					game::lua::lua_setfield(state, -3, key.data());
					break;
				}
			}

			game_lua_pop(state, 1);
		}

		void script_var_command(const command::params& params)
		{
			const auto lock = utils::lua::acquire_lock();
			const auto state = lock->get_lua_state();

			if (state == nullptr)
			{
				return;
			}

			if (params.size() == 2)
			{
				script_get_command(state, params.get(1));
			}
			else if (params.size() >= 3)
			{
				script_set_command(state, params.get(1), params.get(2));
			}
		}

		utils::hook::detour lua_func_register_functions_hook;

		int l_execute_command(game::lua::lua_State* state)
		{
			const auto str = game::lua::lua_tolstring(state, -1, nullptr);
			if (str == nullptr)
			{
				return 0;
			}
			
			command::execute(str);
			return 0;
		}

		int l_set_var_from_string(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			const auto value = game::lua::lua_tolstring(state, 2, nullptr);
			if (name == nullptr || value == nullptr)
			{
				return 0;
			}

			vars::set_var_from_string(name, value);
			return 0;
		}

		int l_set_var_string(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			const auto value = game::lua::lua_tolstring(state, 2, nullptr);
			if (name == nullptr || value == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			vars::set_var(var, value, vars::var_source_external);
			return 0;
		}

		int l_set_var_int(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 2) != LUA_TNUMBER)
			{
				return 0;
			}

			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			const auto value = game::lua::lua_tointeger(state, 2);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			vars::set_var(var, value, vars::var_source_external);
			return 0;
		}

		int l_set_var_float(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 2) != LUA_TNUMBER)
			{
				return 0;
			}

			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			const auto value = game::lua::lua_tonumber(state, 2);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			vars::set_var(var, static_cast<float>(value), vars::var_source_external);
			return 0;
		}

		int l_set_var_bool(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 2) != LUA_TBOOLEAN)
			{
				return 0;
			}

			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			const auto value = game::lua::lua_toboolean(state, 2);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			vars::set_var(var, value, vars::var_source_external);
			return 0;
		}

		int l_get_var_string(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			if (var->type != vars::var_type_string)
			{
				game::lua::lua_pushstring(state, "");
				return 1;
			}

			const auto& value = var->current.get_string();
			game::lua::lua_pushstring(state, value.data());
			return 1;
		}

		int l_get_var_int(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			switch (var->type)
			{
			case vars::var_type_boolean:
				game::lua::lua_pushinteger(state, var->current.enabled());
				return 1;
			case vars::var_type_integer:
				game::lua::lua_pushinteger(state, var->current.get_int());
				return 1;
			case vars::var_type_float:
				game::lua::lua_pushinteger(state, static_cast<int>(var->current.get_float()));
				return 1;
			default:
				game::lua::lua_pushinteger(state, 0);
				return 1;
			}
		}

		int l_get_var_float(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			switch (var->type)
			{
			case vars::var_type_integer:
				game::lua::lua_pushnumber(state, static_cast<double>(var->current.get_int()));
				return 1;
			case vars::var_type_float:
				game::lua::lua_pushnumber(state, static_cast<double>(var->current.get_float()));
				return 1;
			default:
				game::lua::lua_pushnumber(state, 0.0);
				return 1;
			}
		}

		int l_get_var_bool(game::lua::lua_State* state)
		{
			const auto name = game::lua::lua_tolstring(state, 1, nullptr);
			if (name == nullptr)
			{
				return 0;
			}

			const auto var = vars::find(name);
			if (var == nullptr)
			{
				return 0;
			}

			switch (var->type)
			{
			case vars::var_type_boolean:
				game::lua::lua_pushboolean(state, var->current.enabled());
				return 1;
			case vars::var_type_integer:
				game::lua::lua_pushboolean(state, var->current.get_int() != 0);
				return 1;
			default:
				game::lua::lua_pushnumber(state, 0.0);
				return 1;
			}
		}

		const char* luaL_tolstring(game::lua::lua_State* L, int idx, size_t* len) 
		{
			if (utils::lua::get_vtable()->L_callmeta(nullptr, L, idx, "__tostring"))
			{
				if (!utils::lua::get_vtable()->isstring(nullptr, L, -1))
				{
					game::lua::luaL_error(L, "'__tostring' must return a string");
				}
			}
			else 
			{
				const auto type = game::lua::lua_type(L, idx);
				switch (type)
				{
				case LUA_TNUMBER:
				case LUA_TSTRING:
					game::lua::lua_pushvalue(L, idx);
					break;
				case LUA_TBOOLEAN:
					game::lua::lua_pushstring(L, (game::lua::lua_toboolean(L, idx) ? "true" : "false"));
					break;
				case LUA_TNIL:
					game::lua::lua_pushstring(L, "nil");
					break;
				default: 
				{
					const auto tt = utils::lua::get_vtable()->L_getmetafield(nullptr, L, idx, "__name");
					const auto kind = (tt == LUA_TSTRING) 
						? game::lua::lua_tolstring(L, -1, nullptr)
						: game::lua::lua_typename(L, type);

					utils::lua::get_vtable()->pushfstring(nullptr, L, "%s: %p", kind, 
						utils::lua::get_vtable()->topointer(nullptr, L, idx));

					if (tt != LUA_TNIL)
					{
						utils::lua::get_vtable()->remove(nullptr, L, -2);
					}

					break;
				}
				}
			}

			return game::lua::lua_tolstring(L, -1, len);
		}

		int l_print(game::lua::lua_State* state) 
		{
			std::string buffer;

			const auto argc = game::lua::lua_gettop(state);
			for (auto i = 1; i <= argc; i++) 
			{
				std::size_t l{};
				const auto s = luaL_tolstring(state, i, &l);
				if (i > 1)
				{
					buffer.append("    ");
				}

				buffer.append(s);
				game_lua_pop(state, 1);
			}

			console::info("[lua] %s\n", buffer.data());
			return 0;
		}

		void lua_func_register_functions_stub()
		{
			lua_func_register_functions_hook.invoke<void>();

			const auto lock = utils::lua::acquire_lock();
			const auto bind = utils::lua::bind(lock->get_lua_state(), "TppMod");

			bind.bind_closure("ExecuteCommand", l_execute_command);
			bind.bind_closure("SetVarFromString", l_set_var_from_string);
			bind.bind_closure("SetVarString", l_set_var_string);
			bind.bind_closure("SetVarInt", l_set_var_int);
			bind.bind_closure("SetVarFloat", l_set_var_float);
			bind.bind_closure("SetVarBool", l_set_var_bool);
			bind.bind_closure("GetVarString", l_get_var_string);
			bind.bind_closure("GetVarInt", l_get_var_int);
			bind.bind_closure("GetVarFloat", l_get_var_float);
			bind.bind_closure("GetVarBool", l_get_var_bool);
			bind.bind_closure("Print", l_print);

			if (game::environment::is_mgo())
			{
				bind.bind_closure("SetNextMatchSlot", map_rotation::l_set_next_slot);
			}

			lui::bind_lua(lock->get_lua());
			uix::bind_lua(lock->get_lua());
		}

		void lua_file_stream_callback_create_stub(void** stream, const char* path, game::fox::Buffer* buffer)
		{
			std::string data;
			const auto script_path = get_script_path(path);
			if (filesystem::read_file(script_path, &data))
			{
				*stream = nullptr;
				buffer->data = reinterpret_cast<char*>(game::fox::KernelAllocAligned(data.size(), 0x10));
				buffer->size = data.size();
				buffer->capacity = data.size();
				std::memcpy(buffer->data, data.data(), data.size());
			}
			else
			{
				return lua_file_stream_callback_create_hook.invoke<void>(stream, path, buffer);
			}
		}

		void stream_callback_wait_command_stub(void* stream, int* result)
		{
			if (stream == nullptr)
			{
				*result = 0;
			}
			else
			{
				stream_callback_wait_command_hook.invoke<void>(stream, result);
			}
		}
	}

	std::optional<utils::lua::lua_stateless_value> script_exec(const std::string& code)
	{
		const auto lock = utils::lua::acquire_lock();
		const auto state = lock->get_lua_state();

		if (state == nullptr)
		{
			return {};
		}

		utils::lua::lua_scoped_global_policy policy{lock->get_lua_state(), 0};

		loading_custom_script = true;
		const auto _0 = gsl::finally([&]
		{
			loading_custom_script = false;
			game_lua_pop(state, 1);
		});

		if (game::lua::luaL_loadstring(state, code.data()) != 0 ||
			game::lua::lua_pcall(state, 0, 1, 0) != 0)
		{
			size_t size{};
			const auto result = game::lua::lua_tolstring(state, -1, &size);
			console::error("Execution error: %s\n", result);
			return {};
		}

		return {utils::lua::lua_stateless_value(state, -1)};
	}

	class component final : public component_interface
	{
	public:
		void pre_load() override
		{
			var_lua_logging = vars::register_int("lua_logging", 0, 0, 2, vars::var_flag_saved, "enable lua logging (1: print scripts, 2: enable log prints)");
			var_lua_dump = vars::register_bool("lua_dump", false, vars::var_flag_saved, "dump lua scripts");
		}

		void start() override
		{
			utils::hook::inject(SELECT_VALUE(0x14017A357, 0x14017CD87, 0x0, 0x0) + 3, lua_print<console::con_type_info>);
			utils::hook::inject(SELECT_VALUE(0x14017A37A, 0x14017CDAA, 0x0, 0x0) + 3, lua_print<console::con_type_warning>);
			utils::hook::inject(SELECT_VALUE(0x14017A39D, 0x14017CDCD, 0x0, 0x0) + 3, lua_print<console::con_type_warning>);
			utils::hook::inject(SELECT_VALUE(0x14017A3C0, 0x14017CDF0, 0x0, 0x0) + 3, lua_print<console::con_type_error>);

			tpp_game_core_init_hook.create(SELECT_VALUE(0x140991BF0, 0x140701050, 0x0, 0x0), tpp_game_core_init_stub);
			lual_load_buffer_hook.create(game::lua::luaL_loadbuffer, lual_load_buffer_stub);

			lua_func_register_functions_hook.create(SELECT_VALUE(0x14017A0A0, 0x14017CAD0, 0x0, 0x0), lua_func_register_functions_stub);

			lua_file_stream_callback_create_hook.create(SELECT_VALUE(0x14006B0F0, 0x14006B9A0, 0x0, 0x0), lua_file_stream_callback_create_stub);
			stream_callback_wait_command_hook.create(SELECT_VALUE(0x141A63260, 0x1414BD3A0, 0x0, 0x0), stream_callback_wait_command_stub);

			utils::hook::set(SELECT_VALUE(0x1424B6B38, 0x141A638D8, 0x0, 0x0), l_print);

			command::add("script_var", [](const command::params& params)
			{
				script_var_command(params);
			});

			command::add("script_exec", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					return;
				}

				const auto res = script_exec(params.join(1));
				if (res.has_value())
				{
					const auto str = res->to_string();
					console::info("< %s", str.data());
				}
			});

			command::add("script_exec_n", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					return;
				}

				script_exec(params.join(1));
			});

			command::add("script_load", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					return;
				}

				load_script(params.get(1));
			});

			if (game::environment::is_tpp())
			{
				command::add("disconnect", []
				{
					script_exec("TppMission.GameOverAbortMission()");
				});

				command::add("mission_restart", []
				{
					script_exec("TppMission.ExecuteRestartMission(false)");
				});

				command::add("mission_loadcheckpoint", []
				{
					script_exec("TppMission.ExecuteContinueFromCheckPoint(nil, nil, false)");
				});
			}
		}
	};
}

REGISTER_COMPONENT(scripting::component)
