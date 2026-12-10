#pragma once

#include "game/game.hpp"
#include "types/ui_element.hpp"

namespace lui
{
	enum sound_id_t : std::uint32_t
	{
		sound_id_menu_enter = 3,
		sound_id_menu_leave = 4,
		sound_id_scroll = 8,
		sound_id_select = 9,
		sound_id_cancel = 10,
	};

	enum hide_flags_t : std::uint32_t
	{
		hide_flag_paused = (1 << 0),
		hide_flag_dead = (1 << 1),
		hide_flag_pad_mask = (1 << 2),
		hide_flag_mb_device = (1 << 3),
		hide_flag_weapon_ui = (1 << 4),
	};

	game::fox::gr::ResourceId get_material_resource(const std::uint64_t hash);
	game::fox::gr::ResourceId get_material_resource(const std::string& path);

	game::fox::gr::ResourceId get_texture_resource(const std::uint64_t hash);
	game::fox::gr::ResourceId get_texture_resource(const std::string& path);

	void play_sound(const std::uint32_t id);

	bool check_hide_flags(const std::uint32_t flags);
	bool check_unhide_flags(const std::uint32_t flags);

	game::Vectormath::Aos::Vector4* get_camera_inertia();

	bool lua_getfield_float(game::lua::lua_State* state, float& dest, const char* field);
	bool lua_getfield_uint(game::lua::lua_State* state, unsigned int& dest, const char* field);
	bool lua_getfield_bool(game::lua::lua_State* state, bool& dest, const char* field);
	bool lua_getfield_string(game::lua::lua_State* state, std::string& dest, const char* field);
	bool lua_getfield_string(game::lua::lua_State* state, const char*& dest, const char* field);

	bool lua_gettable_origin(game::lua::lua_State* state, float(&origin)[3], const char* field);
	bool lua_gettable_perspective(game::lua::lua_State* state, perspective_t& perspective, const char* field);
	bool lua_gettable_color(game::lua::lua_State* state, color_t& color, const char* field);

	void parse_animation_state(game::lua::lua_State* state, element_state_t& new_state);
}
