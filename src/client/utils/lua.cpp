#include <std_include.hpp>

#include "lua.hpp"

#include <utils/string.hpp>

namespace utils::lua
{
	lua_lock::lua_lock()
	{
		game::fox::LuaAutoPtr_::LuaAutoPtr_(&this->instance_, 1, 1, nullptr);
	}

	lua_lock::~lua_lock()
	{
		game::fox::LuaAutoPtr_::LuaAutoPtr__destructor(&this->instance_);
	}

	game::fox::LuaAutoPtr* lua_lock::get_instance()
	{
		return &this->instance_;
	}

	game::fox::Lua* lua_lock::get_lua()
	{
		return this->instance_.lua;
	}

	game::lua::lua_State* lua_lock::get_lua_state()
	{
		return this->instance_.lua->state;
	}

	lua_scoped_global_policy::lua_scoped_global_policy(game::lua::lua_State* state, int a2)
	{
		game::fox::LuaScopedGlobalPolicy_::LuaScopedGlobalPolicy_(&this->instance_, state, a2);
	}

	lua_scoped_global_policy::~lua_scoped_global_policy()
	{
		game::fox::LuaScopedGlobalPolicy_::LuaScopedGlobalPolicy__destructor(&this->instance_);
	}

	lua_stateless_value::lua_stateless_value(game::lua::lua_State* state, int index)
	{
		this->type_ = game::lua::lua_type(state, index);
		size_t len{};
		switch (this->type_)
		{
		case LUA_TBOOLEAN:
			this->value_ = game::lua::lua_toboolean(state, index);
			break;
		case LUA_TNUMBER:
			this->value_ = game::lua::lua_tonumber(state, index);
			break;
		case LUA_TSTRING:
			this->value_ = game::lua::lua_tolstring(state, index, &len);
			break;
		case LUA_TLIGHTUSERDATA:
			this->value_ = reinterpret_cast<fox::entity*>(game::fox::LuaCheckEntity(state, index));
			break;
		}
	}

	std::int32_t lua_stateless_value::get_type() const
	{
		return this->type_;
	}

	bool lua_stateless_value::is_bool() const
	{
		return this->type_ == LUA_TBOOLEAN;
	}

	bool lua_stateless_value::get_bool() const
	{
		return std::get<bool>(this->value_);
	}

	double lua_stateless_value::get_number() const
	{
		return std::get<double>(this->value_);
	}

	bool lua_stateless_value::is_number() const
	{
		return this->type_ == LUA_TNUMBER;
	}

	bool lua_stateless_value::is_true() const
	{
		return this->is_bool() && this->get_bool();
	}

	bool lua_stateless_value::is_string() const
	{
		return this->type_ == LUA_TSTRING;
	}

	bool lua_stateless_value::is_entity() const
	{
		return this->type_ == LUA_TLIGHTUSERDATA;
	}

	std::string lua_stateless_value::get_string() const
	{
		return std::get<std::string>(this->value_);
	}

	fox::entity_ptr<fox::entity> lua_stateless_value::get_entity() const
	{
		return std::get<fox::entity_ptr<fox::entity>>(this->value_);
	}

	std::string lua_stateless_value::to_string() const
	{
		switch (this->type_)
		{
		case LUA_TNIL:
			return "nil";
		case LUA_TBOOLEAN:
			return this->get_bool() ? "true" : "false";
		case LUA_TNUMBER:
			return utils::string::va("%g", this->get_number());
		case LUA_TSTRING:
			return this->get_string();
		case LUA_TTABLE:
			return "[table]";
		case LUA_TUSERDATA:
			return "[userdata]";
		case LUA_TFUNCTION:
			return "[function]";
		case LUA_TLIGHTUSERDATA:
		{
			const auto entity = this->get_entity();
			if (entity == nullptr)
			{
				return "NULL ENTITY";
			}
			else
			{
				return utils::string::va("%s: 0x%p", entity->get_entity_info()->entityName.data->buffer, entity.get());
			}
		}
		case LUA_TTHREAD:
			return "[thread]";
		}

		return "[unknown]";
	}


	lua_reference::lua_reference(game::lua::lua_State* state)
		: state_(state)
	{
		this->reference_ = game::lua::luaL_ref(state, LUA_REGISTRYINDEX);
	}

	lua_reference::~lua_reference()
	{
		this->release();
	}

	lua_reference::lua_reference(const lua_reference& other) noexcept
	{
		this->operator=(other);
	}

	lua_reference::lua_reference(lua_reference&& other) noexcept
	{
		this->operator=(std::move(other));
	}

	lua_reference& lua_reference::operator=(const lua_reference& other) noexcept
	{
		if (this != &other)
		{
			this->release();
			this->state_ = other.state_;
			this->assign(other.reference_);
		}

		return *this;
	}

	lua_reference& lua_reference::operator=(lua_reference&& other) noexcept
	{
		if (this != &other)
		{
			this->release();
			this->state_ = std::exchange(other.state_, nullptr);
			this->reference_ = std::exchange(other.reference_, LUA_NOREF);
		}

		return *this;
	}

	void lua_reference::assign(int reference)
	{
		if (reference != LUA_NOREF && reference != LUA_REFNIL)
		{
			game::lua::lua_pushinteger(this->state_, reference);
			game::lua::lua_rawget(this->state_, LUA_REGISTRYINDEX);
			this->reference_ = game::lua::luaL_ref(this->state_, LUA_REGISTRYINDEX);
		}
		else
		{
			this->reference_ = reference;
		}
	}

	void lua_reference::release()
	{
		if (this->reference_ != LUA_NOREF)
		{
			const auto ref = std::exchange(this->reference_, LUA_NOREF);
			if (game::environment::is_tpp())
			{
				game::lua::luaL_unref_tpp(nullptr, this->state_, LUA_REGISTRYINDEX, ref);
			}
			else
			{
				game::lua::luaL_unref(this->state_, LUA_REGISTRYINDEX, ref);
			}
		}
	}

	int lua_reference::get_reference() const
	{
		return this->reference_;
	}

	std::unique_ptr<utils::lua::lua_lock> acquire_lock()
	{
		return std::make_unique<utils::lua::lua_lock>();
	}
}
