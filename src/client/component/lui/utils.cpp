#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "utils.hpp"
#include "main.hpp"

#include "component/binds.hpp"
#include "component/scheduler.hpp"

namespace lui
{
	namespace
	{
		game::tpp::ui::hud::impl::TppUIWeaponNumImpl* get_fake_weapon_ui()
		{
			// very hacky but works :P

			const auto ui_system = game::tpp::ui::GetUiSystem();
			if (ui_system == nullptr)
			{
				return nullptr;
			}

			static auto instance = []
			{
				static game::tpp::ui::hud::impl::TppUIWeaponNumImpl impl{};
				static game::fox::ui::Model model{};
				static game::fox::ui::Model::vtable model_vtbl{};

				game::tpp::ui::hud::impl::TppUIWeaponNumImpl_::Init(
					reinterpret_cast<void*>(reinterpret_cast<std::size_t>(&impl) + 32));

				model_vtbl.GetVisible = [](game::fox::ui::Model*)
				{
					return true;
				};

				model_vtbl.SetTranslate = [](game::fox::ui::Model*, game::Vectormath::Aos::Vector3*)
				{
				};

				model.__vftable = &model_vtbl;

				impl.model1 = &model;
				impl.model2 = &model;
				impl.a1 = 1;

				return &impl;
			}();

			return instance;
		}

		void update_camera_inertia()
		{
			const auto inst = get_fake_weapon_ui();
			if (inst == nullptr)
			{
				return;
			}

			game::tpp::ui::hud::impl::TppUIWeaponNumImpl_::ActInertia(inst);
		}
	}

	game::fox::gr::ResourceId get_material_resource(const std::uint64_t hash)
	{
		if (hash == 0)
		{
			return {};
		}

		game::fox::StringId id{};
		id.id = hash;

		game::fox::gr::Material material{};
		game::fox::gr::Material_::Material_(&material, &id);
		return material.resource;
	}

	game::fox::gr::ResourceId get_material_resource(const std::string& path)
	{
		const auto hash = game::fox::fs::PathCodeImpl_::FromString(path.data());
		return get_material_resource(hash);
	}

	game::fox::gr::ResourceId get_texture_resource(const std::uint64_t hash)
	{
		if (hash == 0)
		{
			return {};
		}

		game::fox::Path path{};
		path.id = hash;
		return game::fox::gr::dg::TextureManager_::CreateResourceFromFile(&path);
	}

	game::fox::gr::ResourceId get_texture_resource(const std::string& path)
	{
		const auto hash = game::fox::fs::PathCodeImpl_::FromString(path.data());
		return get_texture_resource(hash);
	}

	void play_sound(const std::uint32_t id)
	{
		const auto ui_inst = game::tpp::ui::menu::UiCommonDataManager_::GetInstance();
		if (ui_inst == nullptr)
		{
			return;
		}

		const auto sound_control = game::tpp::ui::menu::UiCommonDataManager_::GetSoundControl(ui_inst);
		if (sound_control == nullptr)
		{
			return;
		}

		game::tpp::ui::utility::StartSound(sound_control, id);
	}

	bool check_hide_flags(const std::uint32_t hide_flags)
	{
		if (hide_flags == 0u)
		{
			return false;
		}

		const auto inst = game::tpp::ui::hud::CommonDataManager_::GetInstance();
		const auto ui_inst = game::tpp::ui::menu::UiCommonDataManager_::GetInstance();

		if (inst == nullptr || ui_inst == nullptr)
		{
			return true;
		}

		const auto lmenu_inst = game::tpp::ui::hud::CommonDataManager_::GetLmenuCommonData(inst);
		if (lmenu_inst == nullptr)
		{
			return true;
		}

		if ((hide_flags & hide_flag_paused) != 0 && 
			(game::tpp::ui::menu::UiCommonDataManager_::GetPauseMenuType(ui_inst) != 0 ||
			!game::tpp::ui::hud::CommonDataManager_::IsEndLoadingTips(inst)))
		{
			return true;
		}

		if ((hide_flags & hide_flag_dead) != 0 && game::tpp::gm::player::impl::Player2UtilityImpl_::IsLoading())
		{
			return true;
		}

		if ((hide_flags & hide_flag_mb_device) != 0 && game::tpp::ui::menu::impl::MotherBaseDeviceSystemImpl_::IsDeviceOpend())
		{
			return true;
		}

		if ((hide_flags & hide_flag_pad_mask) != 0 && binds::get_button_mask() != 0)
		{
			return true;
		}

		const auto weapon_ui = get_fake_weapon_ui();
		if ((hide_flags & hide_flag_weapon_ui) != 0 && (weapon_ui == nullptr || game::tpp::ui::hud::impl::TppUIWeaponNumImpl_::IsHideCheck(weapon_ui)))
		{
			return true;
		}

		return false;
	}

	bool check_unhide_flags(const std::uint32_t hide_flags)
	{
		if (hide_flags == 0u)
		{
			return true;
		}

		const auto inst = game::tpp::ui::hud::CommonDataManager_::GetInstance();
		const auto ui_inst = game::tpp::ui::menu::UiCommonDataManager_::GetInstance();

		if (inst == nullptr || ui_inst == nullptr)
		{
			return false;
		}

		const auto lmenu_inst = game::tpp::ui::hud::CommonDataManager_::GetLmenuCommonData(inst);
		if (lmenu_inst == nullptr)
		{
			return false;
		}

		if ((hide_flags & hide_flag_paused) != 0 && game::tpp::ui::menu::UiCommonDataManager_::GetPauseMenuType(ui_inst) == 0)
		{
			return false;
		}

		if ((hide_flags & hide_flag_dead) != 0 && !game::tpp::gm::player::impl::Player2UtilityImpl_::IsLoading())
		{
			return false;
		}

		if ((hide_flags & hide_flag_mb_device) != 0 && !game::tpp::ui::menu::impl::MotherBaseDeviceSystemImpl_::IsDeviceOpend())
		{
			return false;
		}

		if ((hide_flags & hide_flag_pad_mask) != 0 && binds::get_button_mask() == 0)
		{
			return false;
		}

		const auto weapon_ui = get_fake_weapon_ui();
		if ((hide_flags & hide_flag_weapon_ui) != 0 && (weapon_ui != nullptr && !game::tpp::ui::hud::impl::TppUIWeaponNumImpl_::IsHideCheck(weapon_ui)))
		{
			return false;
		}

		return true;
	}

	game::Vectormath::Aos::Vector4* get_camera_inertia()
	{
		const auto inst = get_fake_weapon_ui();
		return &inst->offset;
	}

	bool lua_getfield_float(game::lua::lua_State* state, float& dest, const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TNUMBER)
		{
			dest = static_cast<float>(game::lua::lua_tonumber(state, -1));
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_getfield_uint(game::lua::lua_State* state, unsigned int& dest, const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TNUMBER)
		{
			dest = static_cast<unsigned int>(game::lua::lua_tointeger(state, -1));
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_getfield_bool(game::lua::lua_State* state, bool& dest, const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TBOOLEAN)
		{
			dest = static_cast<bool>(game::lua::lua_toboolean(state, -1));
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_getfield_string(game::lua::lua_State* state, std::string& dest, const char* field)
	{
		dest.clear();

		game::lua::lua_getfield(state, -1, field);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TSTRING)
		{
			dest = game::lua::lua_tolstring(state, -1, nullptr);
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_getfield_string(game::lua::lua_State* state, const char*& dest, const char* field)
	{
		dest = nullptr;

		game::lua::lua_getfield(state, -1, field);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TSTRING)
		{
			dest = game::lua::lua_tolstring(state, -1, nullptr);
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_gettable_color(game::lua::lua_State* state, color_t& color, const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _1 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TTABLE)
		{
			lua_getfield_float(state, color.r, "r");
			lua_getfield_float(state, color.g, "g");
			lua_getfield_float(state, color.b, "b");
			lua_getfield_float(state, color.a, "a");
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_gettable_perspective(game::lua::lua_State* state, perspective_t& perspective, const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _1 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TTABLE)
		{
			lua_getfield_float(state, perspective.params[0], "focalLength");
			lua_getfield_float(state, perspective.params[1], "x");
			lua_getfield_float(state, perspective.params[2], "y");
			lua_getfield_float(state, perspective.params[3], "z");
			lua_getfield_float(state, perspective.params[4], "w");
			return true;
		}
		else
		{
			return false;
		}
	}

	bool lua_gettable_origin(game::lua::lua_State* state, float (&origin)[3], const char* field)
	{
		game::lua::lua_getfield(state, -1, field);
		const auto _1 = gsl::finally([&]
		{
			game_lua_pop(state, 1);
		});

		if (game::lua::lua_type(state, -1) == LUA_TTABLE)
		{
			lua_getfield_float(state, origin[0], "x");
			lua_getfield_float(state, origin[1], "y");
			lua_getfield_float(state, origin[2], "z");
			return true;
		}
		else
		{
			return false;
		}
	}

	void parse_animation_state(game::lua::lua_State* state, element_state_t& new_state)
	{
		const auto set_flag = [&](const char* field, const std::uint32_t flag)
		{
			game::lua::lua_getfield(state, -1, field);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(state, 1);
			});

			if (game::lua::lua_type(state, -1) == LUA_TBOOLEAN)
			{
				const auto value = game::lua::lua_toboolean(state, -1);
				if (value)
				{
					new_state.position.anchor |= flag;
				}
				else
				{
					new_state.position.anchor &= ~flag;
				}
			}
		};

		set_flag("leftAnchor", ANCHOR_LEFT);
		set_flag("topAnchor", ANCHOR_TOP);
		set_flag("rightAnchor", ANCHOR_RIGHT);
		set_flag("bottomAnchor", ANCHOR_BOTTOM);

		lua_getfield_float(state, new_state.position.rect.top, "top");
		lua_getfield_float(state, new_state.position.rect.left, "left");
		lua_getfield_float(state, new_state.position.rect.bottom, "bottom");
		lua_getfield_float(state, new_state.position.rect.right, "right");
		lua_getfield_float(state, new_state.width, "width");
		lua_getfield_float(state, new_state.height, "height");

		if (!lua_getfield_float(state, new_state.position.rotation[0], "rotation"))
		{
			lua_gettable_origin(state, new_state.position.rotation, "rotation");
		}

		lua_getfield_uint(state, new_state.position.alignment, "alignment");
		lua_getfield_uint(state, new_state.position.vertical_alignment, "verticalAlignment");

		lua_gettable_color(state, new_state.color, "color");
		lua_gettable_perspective(state, new_state.position.perspective, "perspective");
		lua_gettable_origin(state, new_state.position.origin, "origin");
	}

	namespace utils
	{
		class component final : public component_interface
		{
		public:
			bool is_supported()
			{
				return !game::environment::is_dedi();
			}

			void game_initialized() override
			{
				if (!is_lui_enabled())
				{
					return;
				}

				scheduler::loop(update_camera_inertia, scheduler::main);
			}
		};
	}
}

REGISTER_COMPONENT(lui::utils::component)
