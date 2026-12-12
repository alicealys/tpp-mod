#pragma once

#include "game/game.hpp"
#include "utils/lua.hpp"

namespace lightuserdata
{
	class class_info
	{
	public:
		enum property_type_t
		{
			property_type_method,
			property_type_signed_char,
			property_type_signed_short,
			property_type_signed_int,
			property_type_unsigned_char,
			property_type_unsigned_short,
			property_type_unsigned_int,
			property_type_float,
			property_type_bool,
			property_type_string,
			property_type_dynamic,
		};

		enum property_permission_t
		{
			permission_read = (1 << 0),
			permission_write = (1 << 1),
		};

		struct property_t
		{
			std::uint8_t type;
			std::uint8_t permission;
			std::uint64_t offset;
		};

		class_info(const std::string& name, const std::uint64_t vtable);

		class_info(const class_info&) = delete;
		class_info(class_info&&) = delete;

		class_info& operator=(const class_info&) = delete;
		class_info& operator=(class_info&&) = delete;

		void register_method(const std::string& name, const game::lua::lua_CFunction function, const std::uint8_t permission = permission_read);
		void register_property(const std::string& name, const std::uint8_t type, const std::uint8_t permission, const std::uint64_t offset);

		template <typename T>
		void register_property(const std::string& name, const std::uint8_t permission, const std::uint64_t offset);

		template <typename S, typename T>
		void register_field(const std::string& name, T S::* field, const std::uint8_t permission = permission_read)
		{
			S s{};
			const auto offset = reinterpret_cast<std::size_t>(&(s.*field)) - reinterpret_cast<std::size_t>(&s);
			register_property<T>(name, permission, offset);
		}

#define ARG_TYPE(__idx__) std::decay_t<std::tuple_element_t<(__idx__), ArgsTuple>>

#if __INTELLISENSE__
		template <std::int64_t OutParamIdx = -1, typename VTable, typename R, typename... Args>
#else
		template <std::int64_t OutParamIdx = -1, typename VTable, typename R, typename... Args, auto = []{}>
#endif
		void register_method(const std::string& name, R(*VTable::* method)(Args...), const std::uint8_t permission = permission_read)
		{
			using ArgsTuple = std::tuple<Args...>;

			static auto done = false;
			assert(!done);
			done = true;

			static auto this_ = this;
			static auto method_ = method;

			using OutValueType = std::conditional_t
			<
				OutParamIdx >= 0,
				std::remove_pointer_t<ARG_TYPE(OutParamIdx >= 0 ? OutParamIdx : 0)>,
				std::int32_t
			>;

			this->register_method(name, [](game::lua::lua_State* state)
			{
				const auto inst = this_->check<void**>(state, 1);
				const auto vtable = reinterpret_cast<VTable*>(*inst);

				OutValueType out_param{};

				const auto get_arg = [&]<std::size_t I>() -> decltype(auto)
				{
					if constexpr (static_cast<std::int64_t>(I) == OutParamIdx)
					{
						return &out_param;
					}
					else
					{
						constexpr std::size_t lua_idx = 
							(OutParamIdx >= 0 && static_cast<std::int64_t>(I) > OutParamIdx) ? I : I + 1;
						return utils::lua::check_value<ARG_TYPE(I)>(state, lua_idx);
					}
				};

				const auto invoke = [&]<std::size_t... I>(std::index_sequence<I...>) -> R 
				{
					return (vtable->*method_)(
						reinterpret_cast<ARG_TYPE(0)>(inst),
						get_arg.template operator()<I + 1>()...
					);
				};

				constexpr std::size_t lua_arg_count = sizeof...(Args) - 1;
				if constexpr (std::is_void_v<R>) 
				{
					invoke(std::make_index_sequence<lua_arg_count>{});
					return 0;
				}
				else 
				{
					auto result = invoke(std::make_index_sequence<lua_arg_count>{});
					utils::lua::push_value(state, result);
					return 1;
				}
			}, permission);
		}

#if __INTELLISENSE__
		template <typename R, typename... Args>
#else
		template <typename R, typename... Args, auto = []{}>
#endif
		void register_method(const std::string& name, R(*function)(Args...))
		{
			using ArgsTuple = std::tuple<Args...>;

			static auto done = false;
			assert(!done);
			done = true;

			static auto this_ = this;
			static auto function_ = function;

			this->register_method(name, [](game::lua::lua_State* state)
			{
				const auto inst = this_->check<void**>(state, 1);

				const auto invoke = [&]<std::size_t... I>(std::index_sequence<I...>) -> R
				{
					return function_(
						reinterpret_cast<ARG_TYPE(0)>(inst),
						utils::lua::check_value<ARG_TYPE(I + 1)>(state, I + 2)...
					);
				};

				if constexpr (std::is_void_v<R>)
				{
					invoke(std::make_index_sequence<sizeof...(Args) - 1>{});
					return 0;
				}
				else
				{
					auto result = invoke(std::make_index_sequence<sizeof...(Args) - 1>{});
					utils::lua::push_value(state, result);
					return 1;
				}
			});
		}
#undef ARG_TYPE

		void register_dynamic_property(const std::string& name, const game::lua::lua_CFunction function, const std::uint8_t permission = permission_read);

#if __INTELLISENSE__
		template <typename F>
#else
		template <typename F, auto = []{}>
#endif
		void register_dynamic_property(const std::string& name, F&& f)
		{
			this->register_dynamic_property(name, utils::lua::wrap_function(f));
		}

		property_t* find_property_internal(const std::uint32_t hash);
		property_t* find_property(const std::uint32_t hash);

		static bool is_inherited(class_info* derived, class_info* base);

		const char* get_name() const;
		bool is_virtual() const;

		void set_super(class_info* super);
		void set_virtual(bool is_virtual);

		static class_info* lua_get(game::lua::lua_State* state, int index, void*& pointer);
		static class_info* find_by_vtable(const std::size_t vtable);
		static class_info* find_by_pointer(void* pointer);

		template <typename T>
		T* check(game::lua::lua_State* state, int index)
		{
			void* pointer{};
			const auto info = lua_get(state, index, pointer);

			if (pointer == nullptr || info == nullptr)
			{
				game::lua::luaL_error(state, "bad argument #%i (%s expected, got no value)", index, this->name_.data());
				return nullptr;
			}

			if (!class_info::is_inherited(info, this))
			{
				game::lua::luaL_error(state, "bad argument #%i (%s expected, got %s)", index, this->name_.data(), info->name_.data());
				return nullptr;
			}

			return reinterpret_cast<T*>(pointer);
		}

		template <typename T>
		bool validate(const T* pointer)
		{
			if (pointer == nullptr)
			{
				return false;
			}

			const auto info = class_info::find_by_pointer(pointer);
			return !class_info::is_inherited(info, this);
		}

		template <typename T>
		static class_info* register_info(const std::string& name, const std::uint64_t vtable)
		{
			auto& storage = class_info::get_type_storage<T>();
			if (storage.class_info != nullptr)
			{
				return storage.class_info;
			}

			storage.vtable = vtable;
			storage.class_info = class_info::register_internal(name, vtable);
			return storage.class_info;
		}

		template <typename T>
		static bool is_kind_of(void* pointer)
		{
			if (pointer == nullptr)
			{
				return false;
			}

			const auto source_info = class_info::get_type_storage<T>().class_info;
			const auto info = class_info::find_by_pointer(pointer);

			if (info == nullptr || source_info == nullptr)
			{
				return false;
			}

			return class_info::is_inherited(info, source_info);
		}

		template <typename T>
		static class_info* get_class_info()
		{
			return class_info::get_type_storage<T>().class_info;
		}

		template <typename T>
		static bool is_registered()
		{
			return class_info::get_type_storage<T>().vtable != 0;
		}

	private:
		template <typename T>
		static auto& get_type_storage()
		{
			static struct
			{
				std::uint64_t vtable;
				class_info* class_info;
			} storage{};
			return storage;
		}

		static class_info* register_internal(const std::string& name, const std::uint64_t vtable);

		std::uint64_t vtable_{};
		std::string name_;
		std::unordered_map<std::uint32_t, property_t> properties_;
		class_info* super_{};
		bool is_virtual_{};

	};

	const char* to_string(void* pointer);
}

namespace utils::lua
{
	template <typename T>
	requires (
		std::is_pointer_v<T> &&
		std::is_class_v<std::remove_pointer_t<T>> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector3*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector4*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Quat*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Matrix4*> &&
		!std::is_same_v<T, game::fox::Color*>)
	bool is_value(game::lua::lua_State* state, int index)
	{
		using base_type = std::remove_pointer_t<T>;

		auto vtable = get_vtable();
		if (vtable->type(nullptr, state, index) != LUA_TLIGHTUSERDATA)
		{
			return false;
		}

		const auto pointer = vtable->touserdata(nullptr, state, index);
		if (lightuserdata::class_info::is_registered<base_type>() &&
			!lightuserdata::class_info::is_kind_of<base_type>(pointer))
		{
			return false;
		}

		return true;
	}

	template <typename T>
	requires (
		std::is_pointer_v<T> &&
		std::is_class_v<std::remove_pointer_t<T>> &&
		!std::is_same_v<T, game::lua::lua_State*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector3*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Vector4*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Quat*> &&
		!std::is_same_v<T, game::Vectormath::Aos::Matrix4*> &&
		!std::is_same_v<T, game::fox::Color*>
	)
	T check_value(game::lua::lua_State* state, int index)
	{
		using base_type = std::remove_pointer_t<T>;

		auto vtable = get_vtable();

		if (vtable->type(nullptr, state, index) != LUA_TLIGHTUSERDATA)
		{
			vtable->L_typerror(nullptr, state, index, vtable->typename_(nullptr, state, LUA_TLIGHTUSERDATA));
		}

		const auto pointer = vtable->touserdata(nullptr, state, index);
		const auto class_info = lightuserdata::class_info::find_by_pointer(pointer);

		if (!lightuserdata::class_info::is_registered<base_type>() && class_info != nullptr)
		{
			vtable->L_argerror(nullptr, state, index, utils::string::va("userdata expected, got %s", class_info->get_name()));
		}
		else if (lightuserdata::class_info::is_registered<base_type>() && !lightuserdata::class_info::is_kind_of<base_type>(pointer))
		{
			const auto target_info = lightuserdata::class_info::get_class_info<base_type>();

			if (class_info != nullptr)
			{
				vtable->L_argerror(nullptr, state, index, utils::string::va("%s expected, got %s", target_info->get_name(), class_info->get_name()));
			}
			else if (target_info != nullptr)
			{
				vtable->L_argerror(nullptr, state, index, utils::string::va("%s expected, got userdata", target_info->get_name()));
			}
			else
			{
				vtable->L_argerror(nullptr, state, index, "userdata expected, got userdata");
			}
		}

		return static_cast<T>(pointer);
	}
}
