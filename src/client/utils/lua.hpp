#pragma once

#include "game/game.hpp"
#include "entity.hpp"

namespace utils::lua
{
	class lua_lock
	{
	public:
		lua_lock();
		~lua_lock();

		lua_lock(const lua_lock&) = delete;
		lua_lock(lua_lock&&) = delete;

		lua_lock& operator=(const lua_lock&) = delete;
		lua_lock& operator=(lua_lock&&) = delete;

		game::fox::LuaAutoPtr* get_instance();
		game::fox::Lua* get_lua();
		game::lua::lua_State* get_lua_state();

	private:
		game::fox::LuaAutoPtr instance_{};

	};

	class lua_scoped_global_policy
	{
	public:
		lua_scoped_global_policy(game::lua::lua_State* state, int a2);
		~lua_scoped_global_policy();

		lua_scoped_global_policy(const lua_lock&) = delete;
		lua_scoped_global_policy(lua_lock&&) = delete;

		lua_scoped_global_policy& operator=(const lua_lock&) = delete;
		lua_scoped_global_policy& operator=(lua_lock&&) = delete;

	private:
		game::fox::LuaScopedGlobalPolicy instance_{};

	};

	class lua_stateless_value
	{
	public:
		using variant_t = std::variant<bool, double, std::string, fox::entity_ptr<fox::entity>>;
		lua_stateless_value(game::lua::lua_State* state, int index);

		std::int32_t get_type() const;

		std::string get_string() const;
		double get_number() const;
		bool get_bool() const;
		fox::entity_ptr<fox::entity> get_entity() const;

		bool is_bool() const;
		bool is_number() const;
		bool is_string() const;
		bool is_entity() const;

		bool is_true() const;

		std::string to_string() const;

	private:
		std::int32_t type_;
		variant_t value_;

	};

	class lua_reference
	{
	public:
		lua_reference(game::lua::lua_State* state);
		~lua_reference();

		lua_reference(const lua_reference& other) noexcept;
		lua_reference(lua_reference&& other) noexcept;

		lua_reference& operator=(const lua_reference& other) noexcept;
		lua_reference& operator=(lua_reference&& other) noexcept;

		int get_reference() const;

	private:
		void assign(int reference);
		void release();

		game::lua::lua_State* state_{};
		int reference_ = -2;

	};

	std::unique_ptr<utils::lua::lua_lock> acquire_lock();
}
