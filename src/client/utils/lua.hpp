#pragma once

#include "game/game.hpp"
#include "entity.hpp"

namespace utils::lua
{
	game::fox::impl::LuaSystemImpl::vtable* get_vtable();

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

		lua_scoped_global_policy(const lua_scoped_global_policy&) = delete;
		lua_scoped_global_policy(lua_scoped_global_policy&&) = delete;

		lua_scoped_global_policy& operator=(const lua_scoped_global_policy&) = delete;
		lua_scoped_global_policy& operator=(lua_scoped_global_policy&&) = delete;

	private:
		game::fox::LuaScopedGlobalPolicy instance_{};

	};

	class lua_stateless_value
	{
	public:
		using variant_t = std::variant<bool, double, std::string, void*>;
		lua_stateless_value(game::lua::lua_State* state, int index);

		std::int32_t get_type() const;

		std::string get_string() const;
		double get_number() const;
		bool get_bool() const;
		void* get_lightuserdata() const;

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

	class reference
	{
		friend class value;
		friend class table;
	public:
		reference() = default;
		reference(game::lua::lua_State* state, int index);
		reference(game::lua::lua_State* state);
		~reference();

		reference(const reference& other) noexcept;
		reference(reference&& other) noexcept;

		reference& operator=(const reference& other) noexcept;
		reference& operator=(reference&& other) noexcept;

		int get_reference() const;
		void push() const;
		game::lua::lua_State* get_lua_state() const;

	private:
		void assign(int reference);
		void release();

		game::lua::lua_State* state_{};
		int reference_ = -2;

	};

	class usertype
	{
	public:
		usertype(game::lua::lua_State* state, const std::string& usertype_name);

		template <typename T>
		T* new_(game::lua::lua_State* state, const T& value)
		{
			const auto vtable = get_vtable();
			const auto pointer = reinterpret_cast<T*>(vtable->newuserdata(nullptr, state, sizeof(T)));
			new (pointer) T(value);
			this->metatable_.push();
			vtable->setmetatable(nullptr, state, -2);
			return pointer;
		}

		template <typename T>
		T* check(game::lua::lua_State* state, int index)
		{
			return reinterpret_cast<T*>(get_vtable()->L_checkudata(nullptr, state, index, this->name_.data()));
		}

		void set_func(const char* func_name, game::lua::lua_CFunction func);

		static int lua_tostring(game::lua::lua_State* state);

	protected:
		std::string name_{};
		reference metatable_{};

	};

	class value;

	void push_value(game::lua::lua_State* state, const std::int8_t value);
	void push_value(game::lua::lua_State* state, const std::int16_t value);
	void push_value(game::lua::lua_State* state, const std::int32_t value);
	void push_value(game::lua::lua_State* state, const std::uint8_t value);
	void push_value(game::lua::lua_State* state, const std::uint16_t value);
	void push_value(game::lua::lua_State* state, const std::uint32_t value);
	void push_value(game::lua::lua_State* state, const float value);
	void push_value(game::lua::lua_State* state, const double value);
	void push_value(game::lua::lua_State* state, const bool value);
	void push_value(game::lua::lua_State* state, const char* value);
	void push_value(game::lua::lua_State* state, const std::string& value);
	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Vector3* value);
	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Vector4* value);
	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Quat* value);
	void push_value(game::lua::lua_State* state, game::Vectormath::Aos::Matrix4* value);
	void push_value(game::lua::lua_State* state, game::fox::Color* value);
	void push_value(game::lua::lua_State* state, game::fox::PathId value);
	void push_value(game::lua::lua_State* state, game::fox::StringId value);
	void push_value(game::lua::lua_State* state, const value& value);
	void push_value(game::lua::lua_State* state, const fox::entity& value);

	template <typename T>
	void push_value(game::lua::lua_State* state, const fox::entity_ptr<T>& value)
	{
		push_value(state, value.get<fox::entity>());
	}

	template <typename T>
	requires (
		std::is_pointer_v<T> &&
		std::is_class_v<std::remove_pointer_t<T>> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector3*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector4*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Quat*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Matrix4*> &&
		!std::is_same_v<T, game::fox::Color*>
	)
	void push_value(game::lua::lua_State* state, const T value)
	{
		game::lua::lua_pushlightuserdata(state, value);
	}

	template <typename T>
	bool is_value(game::lua::lua_State* state, int index);

	template <typename T>
	requires (
		std::is_pointer_v<T> &&
		std::is_class_v<std::remove_pointer_t<T>> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector3*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector4*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Quat*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Matrix4*> &&
		!std::is_same_v<T, game::fox::Color*>)
	bool is_value(game::lua::lua_State* state, int index);

	template <typename T>
	T check_value(game::lua::lua_State* state, int index);

	template <typename T>
	requires (
		std::is_pointer_v<T> &&
		std::is_class_v<std::remove_pointer_t<T>> &&
		!std::is_same_v<T, game::lua::lua_State*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector3*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector4*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Quat*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Matrix4*> &&
		!std::is_same_v<T, game::fox::Color*>)
	T check_value(game::lua::lua_State* state, int index);

#if __INTELLISENSE__
	template <typename R, typename... Args>
#else
	template <typename R, typename... Args, auto = []{}>
#endif
	game::lua::lua_CFunction wrap_function(const std::function<R(Args...)>& function)
	{
#define ARG_TYPE(__idx__) std::decay_t<std::tuple_element_t<(__idx__), ArgsTuple>>

		using ArgsTuple = std::tuple<Args...>;

		static auto done = false;
		assert(!done);
		done = true;

		static auto function_ = function;

		return [](game::lua::lua_State* state)
		{
			const auto invoke = [&]<std::size_t... I>(std::index_sequence<I...>) -> R
			{
				return function_(utils::lua::check_value<ARG_TYPE(I)>(state, I + 1)...);
			};

			if constexpr (std::is_void_v<R>)
			{
				invoke(std::make_index_sequence<sizeof...(Args)>{});
				return 0;
			}
			else
			{
				const auto result = invoke(std::make_index_sequence<sizeof...(Args)>{});
				utils::lua::push_value(state, result);
				return 1;
			}
		};
#undef ARG_TYPE
	}

	template <class F, auto = []{}>
	auto wrap_function(F f)
	{
		return wrap_function(std::function(f));
	}

	class value : public reference
	{
		friend class table;
	public:
		value() = default;
		value(game::lua::lua_State* state, int index);

		template <typename T>
		T as() const
		{
			this->push();
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(this->state_, 1);
			});
			return check_value<T>(this->state_, -1);
		}

		template <typename T>
		bool is() const
		{
			this->push();
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(this->state_, 1);
			});
			return is_value<T>(this->state_, -1);
		}

	};

	class table : public value
	{
	public:
		table() = default;
		table(game::lua::lua_State* state, int index);
		static table create(game::lua::lua_State* state);

		template <typename T>
		void set(const std::int32_t index, const T& value) const
		{
			this->push();
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(this->get_lua_state(), 1);
			});

			game::lua::lua_pushinteger(this->get_lua_state(), index);
			push_value(this->get_lua_state(), value);
			game::lua::lua_rawset(this->get_lua_state(), -3);
		}
	};

	class bind
	{
	public:
		bind(game::lua::lua_State* state, const char* name);
		~bind();

		bind(const bind&) = delete;
		bind(bind&&) = delete;

		bind& operator=(const bind&) = delete;
		bind& operator=(bind&&) = delete;

		void bind_closure(const char* name, const game::lua::lua_CFunction function) const;
		void bind_constant(const char* name, const std::int64_t value) const;

#if __INTELLISENSE__
		template <typename F>
#else
		template <typename F, auto = []{}>
#endif
		void bind_function(const char* name, F&& func) const
		{
			this->bind_closure(name, wrap_function(func));
		}

	private:
		void* instance_{};

	};

	std::unique_ptr<utils::lua::lua_lock> acquire_lock();
}
