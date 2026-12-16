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
#include "types/ui_stencil.hpp"

#include "component/renderer/utils.hpp"
#include "component/mission.hpp"

#include "../command.hpp"
#include "../scheduler.hpp"

namespace lui
{
	utils::lua::usertype* entity_reference_type = nullptr;

	namespace
	{
		std::atomic_bool restart_requested = false;
		std::atomic_bool reload_requested = true;

		vars::var_ptr lui_enabled;

		void entity_unref(utils::fox::entity* entity)
		{
			game::fox::impl::EntityPtrBase<utils::fox::entity> ptr{};
			ptr.ptr = entity;
			game::fox::impl::EntityPtrBase_::Set<utils::fox::entity>(&ptr, nullptr);
		}

		void entity_addref(utils::fox::entity* entity)
		{
			game::fox::impl::EntityPtrBase<utils::fox::entity> ptr{};
			game::fox::impl::EntityPtrBase_::Set<utils::fox::entity>(&ptr, entity);
		}

		int entity_reference_gc(game::lua::lua_State* state)
		{
			const auto reference = entity_reference_type->check<ui_element_ref>(state, 1);
			if (reference != nullptr)
			{
				reference->~weak_reference();
			}

			return 0;
		}

		int entity_reference_tostring(game::lua::lua_State* state)
		{
			const auto reference = entity_reference_type->check<ui_element_ref>(state, 1);
			if (reference == nullptr)
			{
				game::lua::lua_pushlightuserdata(state, nullptr);
			}
			else
			{
				game::lua::lua_pushlightuserdata(state, reference->get());
			}

			utils::lua::get_vtable()->replace(nullptr, state, 1);
			return game::fox::LuaEntityToStringFunc(state);
		}

		int entity_reference_index(game::lua::lua_State* state)
		{
			const auto reference = entity_reference_type->check<ui_element_ref>(state, 1);
			if (reference == nullptr || reference->get() == nullptr)
			{
				game::lua::lua_pushnil(state);
				return 1;
			}

			const auto element = reference->get();

			game::lua::lua_pushvalue(state, 2);
			game::lua::lua_pushlightuserdata(state, element);
			utils::lua::get_vtable()->replace(nullptr, state, 1);

			const auto result = game::fox::LuaEntityIndexFunc(state);
			if ((result > 0 && game::lua::lua_type(state, -1) != LUA_TNIL) || !element->lua_table.has_value())
			{
				return result;
			}

			element->lua_table->push();
			game::lua::lua_pushvalue(state, 3);
			utils::lua::get_vtable()->gettable(nullptr, state, -2);
			utils::lua::get_vtable()->replace(nullptr, state, -2);

			return 1;
		}

		int entity_reference_new_index(game::lua::lua_State* state)
		{
			const auto reference = entity_reference_type->check<ui_element_ref>(state, 1);
			if (reference == nullptr || reference->get() == nullptr)
			{
				return 0;
			}

			const auto element = reference->get();
			if (!element->lua_table.has_value())
			{
				element->create_lua_table(state);
			}

			element->lua_table->push();
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(state, 1);
			});

			game::lua::lua_pushvalue(state, 2);
			game::lua::lua_pushvalue(state, 3);
			utils::lua::get_vtable()->settable(nullptr, state, -3);

			return 0;
		}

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

		void register_module(const std::string& path, const utils::lua::value& priority)
		{
			if (priority.is<std::int32_t>())
			{
				modules::register_module(path, priority.as<std::int32_t>());
			}
			else
			{
				modules::register_module(path);
			}
		}

		std::string wrap_text(const char* text, const float height, const float width, const utils::lua::value& formatted_val)
		{
			auto formatted = true;
			if (formatted_val.is<bool>())
			{
				formatted = formatted_val.as<bool>();
			}

			const auto text_w = utils::string::utf8_to_utf16(text);
			const auto wrapped_text_w = ::renderer::wrap_text(text_w.data(), height, width, formatted);
			return utils::string::utf16_to_utf8(wrapped_text_w);
		}
	}

	void push_entity(game::lua::lua_State* state, ui_element* element, bool add_auto_release)
	{
		if (element == nullptr)
		{
			game::lua::lua_pushlightuserdata(state, nullptr);
			return;
		}

		if (add_auto_release)
		{
			game::fox::EntityAutoReleasePool_::Add(reinterpret_cast<game::fox::Entity*>(element));
		}

		entity_reference_type->new_<ui_element_ref>(state, element->get_reference());
	}

	void bind_lua(game::fox::Lua* lua)
	{
		if (game::environment::is_dedi() || !lui_enabled->current.enabled())
		{
			return;
		}

		entity_reference_type = new utils::lua::usertype(lua->state, "UIElementReference");
		entity_reference_type->set_func("__gc", entity_reference_gc);
		entity_reference_type->set_func("__tostring", entity_reference_tostring);
		entity_reference_type->set_func("__index", entity_reference_index);
		entity_reference_type->set_func("__newindex", entity_reference_new_index);

		ui_element::export_scripts(lua);
		ui_image::export_scripts(lua);
		ui_text::export_scripts(lua);
		ui_button::export_scripts(lua);
		ui_timer::export_scripts(lua);
		ui_text_input::export_scripts(lua);
		ui_list::export_scripts(lua);
		ui_stencil::export_scripts(lua);

		const auto bind = utils::lua::bind(lua->state, "LUI");

		bind.bind_function("RegisterModule", register_module);
		bind.bind_function("PlaySound", play_sound);
		bind.bind_function("GetLangText", game::tpp::ui::utility::GetLangText.get());
		bind.bind_function("GetGameCameraMatrix", game::tpp::ui::utility::GetGameCameraMatrix.get());
		bind.bind_function("GetGameCameraViewMatrix", game::tpp::ui::utility::GetGameCameraViewMatrix.get());
		bind.bind_function("WrapText", wrap_text);

		bind.bind_constant("HIDE_FLAG_PAUSED", hide_flag_paused);
		bind.bind_constant("HIDE_FLAG_DEAD", hide_flag_dead);
		bind.bind_constant("HIDE_FLAG_PAD_MASK", hide_flag_pad_mask);
		bind.bind_constant("HIDE_FLAG_MB_DEVICE", hide_flag_mb_device);
		bind.bind_constant("HIDE_FLAG_WEAPON_UI", hide_flag_weapon_ui);
		bind.bind_constant("TEXTURE_TYPE_BASE", texture_type_base);
		bind.bind_constant("TEXTURE_TYPE_MASK", texture_type_mask);
		bind.bind_constant("TEXTURE_TYPE_LAYER", texture_type_layer);
		bind.bind_constant("TEXTURE_TYPE_SCREEN", texture_type_screen);
		bind.bind_constant("BUTTON_STYLE_DEFAULT", button_style_default);
		bind.bind_constant("ANIMATE_ONCE", animate_mode_once);
		bind.bind_constant("ANIMATE_REPEAT", animate_mode_repeat);
		bind.bind_constant("ANIMATE_LOOP", animate_mode_loop);
		bind.bind_constant("ANCHOR_TOP", ANCHOR_TOP);
		bind.bind_constant("ANCHOR_LEFT", ANCHOR_LEFT);
		bind.bind_constant("ANCHOR_RIGHT", ANCHOR_RIGHT);
		bind.bind_constant("ANCHOR_BOTTOM", ANCHOR_BOTTOM);
		bind.bind_constant("ANCHOR_TOPLEFT", ANCHOR_TOPLEFT);
		bind.bind_constant("ANCHOR_TOPRIGHT", ANCHOR_TOPRIGHT);
		bind.bind_constant("ANCHOR_BOTTOMLEFT", ANCHOR_BOTTOMLEFT);
		bind.bind_constant("ANCHOR_BOTTOMRIGHT", ANCHOR_BOTTOMRIGHT);
		bind.bind_constant("ANCHOR_ALL", ANCHOR_ALL);
		bind.bind_constant("ALIGN_LEFT", ALIGN_LEFT);
		bind.bind_constant("ALIGN_RIGHT", ALIGN_RIGHT);
		bind.bind_constant("ALIGN_CENTER", ALIGN_CENTER);
		bind.bind_constant("ALIGN_TOP", ALIGN_TOP);
		bind.bind_constant("ALIGN_MIDDLE", ALIGN_MIDDLE);
		bind.bind_constant("ALIGN_BOTTOM", ALIGN_BOTTOM);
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
			if (!is_lui_enabled())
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
				restart_requested = true;
				reload_requested = true;
			});
		}

		void game_initialized() override
		{
			if (!is_lui_enabled())
			{
				return;
			}

			modules::initialize();
			scheduler::loop(update_ui, scheduler::main);

			mission::on_initialize([]
			{
				restart_requested = true;
				reload_requested = true;
			});
		}

		void game_shutdown() override
		{
			delete entity_reference_type;

			if (!is_lui_enabled())
			{
				return;
			}

			modules::stop();
		}

		void end() override
		{
			if (!is_lui_enabled())
			{
				return;
			}

			modules::clear();
		}
	};
}

REGISTER_COMPONENT(lui::component)
