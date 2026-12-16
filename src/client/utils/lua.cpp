#include <std_include.hpp>

#include "lua.hpp"
#include "component/lightuserdata.hpp"

#include <utils/string.hpp>

namespace utils::lua
{
	game::fox::impl::LuaSystemImpl::vtable* get_vtable()
	{
		static auto vtable = reinterpret_cast<game::fox::impl::LuaSystemImpl::vtable*>(SELECT_VALUE(0x142305720, 0x1418D6B90, 0x0, 0x0));
		return vtable;
	}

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
			this->value_ = game::fox::LuaCheckEntity(state, index);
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

	void* lua_stateless_value::get_lightuserdata() const
	{
		return std::get<void*>(this->value_);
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
		{
			const auto number = this->get_number();
			if (std::fpclassify(this->get_number()) == FP_NORMAL)
			{
				return utils::string::va("%g", this->get_number());
			}
			else
			{
				return utils::string::va("%i", *reinterpret_cast<const int*>(&number));
			}
		}
		case LUA_TSTRING:
			return this->get_string();
		case LUA_TTABLE:
			return "[table]";
		case LUA_TUSERDATA:
			return "[userdata]";
		case LUA_TFUNCTION:
			return "[function]";
		case LUA_TLIGHTUSERDATA:
			return lightuserdata::to_string(this->get_lightuserdata());
		case LUA_TTHREAD:
			return "[thread]";
		}

		return "[unknown]";
	}


	reference::reference(game::lua::lua_State* state)
		: state_(state)
	{
		this->reference_ = game::lua::luaL_ref(state, LUA_REGISTRYINDEX);
	}

	reference::reference(game::lua::lua_State* state, int index)
		: state_(state)
	{
		game::lua::lua_pushvalue(state, index);
		this->reference_ = game::lua::luaL_ref(state, LUA_REGISTRYINDEX);
	}

	reference::~reference()
	{
		this->release();
	}

	reference::reference(const reference& other) noexcept
	{
		this->operator=(other);
	}

	reference::reference(reference&& other) noexcept
	{
		this->operator=(std::move(other));
	}

	reference& reference::operator=(const reference& other) noexcept
	{
		if (this != &other)
		{
			this->release();
			this->state_ = other.state_;
			this->assign(other.reference_);
		}

		return *this;
	}

	reference& reference::operator=(reference&& other) noexcept
	{
		if (this != &other)
		{
			this->release();
			this->state_ = std::exchange(other.state_, nullptr);
			this->reference_ = std::exchange(other.reference_, LUA_NOREF);
		}

		return *this;
	}

	void reference::assign(int reference)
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

	void reference::release()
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

	int reference::get_reference() const
	{
		return this->reference_;
	}

	void reference::push() const
	{
		game::lua::lua_pushinteger(this->state_, this->reference_);
		game::lua::lua_rawget(this->state_, LUA_REGISTRYINDEX);
	}

	game::lua::lua_State* reference::get_lua_state() const
	{
		return this->state_;
	}

	value::value(game::lua::lua_State* state, int index)
		: reference(state, index)
	{
	}

	table::table(game::lua::lua_State* state, int index)
		: value::value(state, index)
	{
	}

	table table::create(game::lua::lua_State* state)
	{
		game::lua::lua_createtable(state, 0, 0);
		return table(state, -1);
	}

	std::unique_ptr<utils::lua::lua_lock> acquire_lock()
	{
		return std::make_unique<utils::lua::lua_lock>();
	}

	usertype::usertype(game::lua::lua_State* state, const std::string& usertype_name)
	{
		const auto vtable = get_vtable();

		this->name_ = usertype_name;

		vtable->L_newmetatable(nullptr, state, usertype_name.data());
		this->metatable_ = reference(state);

		this->metatable_.push();
		vtable->pushvalue(nullptr, state, -1);
		vtable->setfield(nullptr, state, -2, "__index");

		this->set_func("__tostring", lua_tostring);
	}

	void usertype::set_func(const char* func_name, game::lua::lua_CFunction func)
	{
		const auto state = this->metatable_.get_lua_state();
		const auto vtable = get_vtable();
		this->metatable_.push();
		vtable->pushlightuserdata(nullptr, state, this);
		vtable->pushcclosure(nullptr, state, func, 1);
		vtable->setfield(nullptr, state, -2, func_name);
		vtable->pop(nullptr, state, 1);
	}

	int usertype::lua_tostring(game::lua::lua_State* state)
	{
		const auto vtable = get_vtable();
		const auto this_ = reinterpret_cast<usertype*>(vtable->touserdata(nullptr, state, lua_upvalueindex(1)));
		const auto value = this_->check<void*>(state, 1);
		vtable->pushstring(nullptr, state, utils::string::va("%s: 0x%p", this_->name_.data(), value));
		return 1;
	}

	void push_value(game::lua::lua_State* state, const char value)
	{
		get_vtable()->pushinteger(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const std::int8_t value)
	{
		get_vtable()->pushinteger(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const std::int16_t value)
	{
		get_vtable()->pushinteger(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const std::int32_t value)
	{
		get_vtable()->pushinteger(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const std::uint8_t value)
	{
		get_vtable()->pushinteger(nullptr, state, static_cast<std::uint32_t>(value));
	}

	void push_value(game::lua::lua_State* state, const std::uint16_t value)
	{
		get_vtable()->pushinteger(nullptr, state, static_cast<std::uint32_t>(value));
	}

	void push_value(game::lua::lua_State* state, const std::uint32_t value)
	{
		get_vtable()->pushinteger(nullptr, state, static_cast<std::uint32_t>(value));
	}

	void push_value(game::lua::lua_State* state, const float value)
	{
		get_vtable()->pushnumber(nullptr, state, static_cast<double>(value));
	}

	void push_value(game::lua::lua_State* state, const double value)
	{
		get_vtable()->pushnumber(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const bool value)
	{
		get_vtable()->pushboolean(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const char* value)
	{
		get_vtable()->pushstring(nullptr, state, value);
	}

	void push_value(game::lua::lua_State* state, const std::string& value)
	{
		get_vtable()->pushlstring(nullptr, state, value.data(), value.size());
	}

	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Vector3* value)
	{
		game::fox::LuaPushVector3(state, value);
	}

	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Vector4* value)
	{
		game::fox::LuaPushVector4(state, value);
	}

	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Quat* value)
	{
		game::fox::LuaPushQuat(state, value);
	}

	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Matrix4* value)
	{
		game::fox::LuaPushMatrix4(state, value);
	}

	void push_value(game::lua::lua_State* state, game::fox::Color* value)
	{
		game::fox::LuaPushColor(state, value);
	}

	void push_value(game::lua::lua_State* state, game::fox::PathId value)
	{
		game::lua::lua_pushinteger(state, static_cast<std::uint32_t>(value.id));
	}

	void push_value(game::lua::lua_State* state, game::fox::StringId value)
	{
		game::lua::lua_pushinteger(state, value.f.l);
	}

	void push_value(game::lua::lua_State* state, const value& value)
	{
		value.push();
	}

	void push_value(game::lua::lua_State* state, const fox::entity& value)
	{
		game::fox::LuaPushEntity(state, &value);
	}

	template <>
	bool is_value<char>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::int8_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::int16_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::int32_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::uint8_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::uint16_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<std::uint32_t>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<float>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TNUMBER;
	}

	template <>
	bool is_value<bool>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TBOOLEAN;
	}

	template <>
	bool is_value<const char*>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TSTRING;
	}

	template <>
	bool is_value<std::string>(game::lua::lua_State* state, int index)
	{
		return game::lua::lua_type(state, index) == LUA_TSTRING;
	}

	template <>
	bool is_value<game::fox::Entity>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsEntity(state, index);
	}

	template <>
	bool is_value<fox::entity>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsEntity(state, index);
	}

	template <>
	bool is_value<game::Vectormath::Aos::Vector3>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsVector3(state, index);
	}

	template <>
	bool is_value<game::Vectormath::Aos::Vector4>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsVector4(state, index);
	}

	template <>
	bool is_value<game::Vectormath::Aos::Quat>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsQuat(state, index);
	}

	template <>
	bool is_value<game::Vectormath::Aos::Matrix4>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsMatrix4(state, index);
	}

	template <>
	bool is_value<game::fox::Color>(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaIsColor(state, index);
	}

	template <>
	bool is_value<game::fox::StringId>(game::lua::lua_State* state, int index)
	{
		const auto type = game::lua::lua_type(state, index);
		return type == LUA_TNUMBER || type == LUA_TSTRING;
	}

	template <>
	bool is_value<game::fox::PathId>(game::lua::lua_State* state, int index)
	{
		const auto type = game::lua::lua_type(state, index);
		return type == LUA_TNUMBER || type == LUA_TSTRING;
	}

	template <>
	bool is_value<value>(game::lua::lua_State* state, int index)
	{
		return true;
	}

	template <>
	char check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<char>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::int8_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::int8_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::int16_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::int16_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::int32_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::int32_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::uint8_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::uint8_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::uint16_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::uint16_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	std::uint32_t check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<std::uint32_t>(vtable->tointeger(nullptr, state, index));
	}

	template <>
	float check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return static_cast<float>(vtable->tonumber(nullptr, state, index));
	}

	template <>
	double check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TNUMBER)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TNUMBER));
		}

		return vtable->tonumber(nullptr, state, index);
	}

	template <>
	bool check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TBOOLEAN)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TBOOLEAN));
		}

		return vtable->toboolean(nullptr, state, index);
	}

	template <>
	const char* check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TSTRING)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TSTRING));
		}

		return vtable->tostring(nullptr, state, index);
	}

	template <>
	std::string check_value(game::lua::lua_State* state, int index)
	{
		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TSTRING)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TSTRING));
		}

		return vtable->tostring(nullptr, state, index);
	}

	template <>
	game::fox::Entity* check_value(game::lua::lua_State* state, int index)
	{
		return game::fox::LuaCheckEntity(state, index);
	}

	template <>
	fox::entity* check_value(game::lua::lua_State* state, int index)
	{
		return reinterpret_cast<fox::entity*>(game::fox::LuaCheckEntity(state, index));
	}

	template <>
	game::Vectormath::Aos::Vector3* check_value(game::lua::lua_State* state, int index)
	{
		thread_local game::Vectormath::Aos::Vector3 value{};
		game::fox::LuaCheckVector3(&value, state, index);
		return &value;
	}

	template <>
	game::Vectormath::Aos::Vector4* check_value(game::lua::lua_State* state, int index)
	{
		thread_local game::Vectormath::Aos::Vector4 value{};
		game::fox::LuaCheckVector4(&value, state, index);
		return &value;
	}

	template <>
	game::Vectormath::Aos::Quat* check_value(game::lua::lua_State* state, int index)
	{
		thread_local game::Vectormath::Aos::Quat value{};
		game::fox::LuaCheckQuat(&value, state, index);
		return &value;
	}

	template <>
	game::Vectormath::Aos::Matrix4* check_value(game::lua::lua_State* state, int index)
	{
		thread_local game::Vectormath::Aos::Matrix4 value{};
		game::fox::LuaCheckMatrix4(&value, state, index);
		return &value;
	}

	template <>
	game::fox::Color* check_value(game::lua::lua_State* state, int index)
	{
		thread_local game::fox::Color value{};
		game::fox::LuaCheckColor(&value, state, index);
		return &value;
	}

	template <>
	game::fox::StringId check_value(game::lua::lua_State* state, int index)
	{
		game::fox::StringId id{};

		if (game::lua::lua_type(state, index) == LUA_TSTRING)
		{
			std::size_t len{};
			const auto str = game::lua::lua_tolstring(state, index, &len);
			if (str == nullptr)
			{
				return id;
			}

			if (std::strstr(str, "0x") == str)
			{
				id.id = std::strtoull(str, nullptr, 16);
			}
			else
			{
				id.id = game::fox::FoxStrHash32(str, len).f.l;
			}
		}
		else if (game::lua::lua_type(state, index) == LUA_TNUMBER)
		{
			id.f.l = static_cast<unsigned int>(game::lua::lua_tointeger(state, index));
		}
		else
		{
			game::lua::luaL_error(state, "expected fox::StringId, got %s", game::lua::lua_typename(state, index));
		}

		return id;
	}

	template <>
	game::fox::PathId check_value(game::lua::lua_State* state, int index)
	{
		game::fox::PathId id{};

		if (game::lua::lua_type(state, index) == LUA_TSTRING)
		{
			std::size_t len{};
			const auto str = game::lua::lua_tolstring(state, index, &len);
			if (str == nullptr)
			{
				return id;
			}

			if (std::strstr(str, "0x") == str)
			{
				id.id = std::strtoull(str, nullptr, 16);
			}
			else
			{
				id.id = game::fox::fs::PathCodeImpl_::FromString(str);
			}
		}
		else if (game::lua::lua_type(state, index) == LUA_TNUMBER)
		{
			id.id = static_cast<unsigned int>(game::lua::lua_tointeger(state, index));
		}
		else
		{
			game::lua::luaL_error(state, "expected fox::PathId, got %s", game::lua::lua_typename(state, index));
		}

		return id;
	}

	template <>
	value check_value(game::lua::lua_State* state, int index)
	{
		return {state, index};
	}

	template <>
	game::lua::lua_State* check_value(game::lua::lua_State* state, int index)
	{
		return state;
	}

	bind::bind(game::lua::lua_State* state, const char* name)
	{
		this->instance_ = game::luaext::lua_bind_start(state, name, 0, 0, 1);
	}

	bind::~bind()
	{
		game::luaext::lua_bind_end(this->instance_, 0, 0, 0);
		this->instance_ = nullptr;
	}

	void bind::bind_closure(const char* name, const game::lua::lua_CFunction function) const
	{
		game::luaext::lua_bind_closure(this->instance_, name, function, 1, 0, 0);
	}

	void bind::bind_constant(const char* name, const std::int64_t value) const
	{
		game::luaext::lua_bind_constant(this->instance_, name, value, 1);
	}
}
