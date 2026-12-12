#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "game/game.hpp"

#include "lightuserdata.hpp"
#include "console.hpp"

#include <utils/hook.hpp>
#include <utils/string.hpp>

namespace lightuserdata
{
	template <>
	void class_info::register_property<std::int8_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_signed_char, permission, offset);
	}

	template <>
	void class_info::register_property<std::int16_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_signed_short, permission, offset);
	}

	template <>
	void class_info::register_property<std::int32_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_signed_int, permission, offset);
	}

	template <>
	void class_info::register_property<std::uint8_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_unsigned_char, permission, offset);
	}

	template <>
	void class_info::register_property<std::uint16_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_unsigned_short, permission, offset);
	}

	template <>
	void class_info::register_property<std::uint32_t>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_unsigned_int, permission, offset);
	}

	template <>
	void class_info::register_property<float>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_float, permission, offset);
	}

	template <>
	void class_info::register_property<bool>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_bool, permission, offset);
	}

	template <>
	void class_info::register_property<const char*>(const std::string& name, const std::uint8_t permission, const std::uint64_t offset)
	{
		this->register_property(name, property_type_string, permission, offset);
	}

	namespace
	{
		utils::hook::detour lua_entity_index_func_hook;
		utils::hook::detour lua_entity_new_index_func_hook;
		utils::hook::detour lua_entity_to_string_hook;
		utils::hook::detour lua_is_entity_hook;
		utils::hook::detour lua_check_entity_hook;

		std::array<class_info*, 0xFF> class_infos;

		std::size_t get_vtable_index(const std::size_t vtable)
		{
			return ((vtable - 0x140000000) >> 4) & 0xFF;
		}

		bool is_custom_class(game::lua::lua_State* state, int index)
		{
			return game::lua::lua_type(state, index) == LUA_TLIGHTUSERDATA &&
				class_info::find_by_pointer(game::lua::lua_touserdata(state, index)) != nullptr;
		}

		bool lua_is_entity_stub(game::lua::lua_State* state, int index)
		{
			if (is_custom_class(state, index))
			{
				return false;
			}

			return lua_is_entity_hook.invoke<bool>(state, index);
		}

		game::fox::Entity* lua_check_entity_stub(game::lua::lua_State* state, int index)
		{
			if (is_custom_class(state, index))
			{
				utils::lua::get_vtable()->L_typerror(nullptr, state, index, "Entity");
				return nullptr;
			}

			return lua_check_entity_hook.invoke<game::fox::Entity*>(state, index);
		}

		int lua_entity_index_func_stub(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TLIGHTUSERDATA)
			{
				return lua_entity_index_func_hook.invoke<int>(state);
			}

			void* pointer{};
			const auto class_info = class_info::lua_get(state, 1, pointer);
			if (class_info == nullptr)
			{
				return lua_entity_index_func_hook.invoke<int>(state);
			}

			if (class_info->is_virtual())
			{
				game::lua::lua_pushnil(state);
				return 1;
			}

			std::size_t len{};
			const auto property_name = game::lua::lua_tolstring(state, 2, &len);
			const auto hash = game::fox::FoxStrHash32(property_name, len);
			const auto property = class_info->find_property(hash.f.l);

			if (property == nullptr || (property->permission & class_info::permission_read) == 0)
			{
				game::lua::lua_pushnil(state);
				return 1;
			}

			const auto base = reinterpret_cast<std::size_t>(pointer);

			switch (property->type)
			{
			case class_info::property_type_method:
				game::lua::lua_pushcclosure(state, reinterpret_cast<void*>(property->offset), 0);
				break;
			case class_info::property_type_bool:
				game::lua::lua_pushboolean(state, *reinterpret_cast<bool*>(base + property->offset));
				break;
			case class_info::property_type_signed_char:
				game::lua::lua_pushinteger(state, *reinterpret_cast<char*>(base + property->offset));
				break;
			case class_info::property_type_signed_short:
				game::lua::lua_pushinteger(state, *reinterpret_cast<short*>(base + property->offset));
				break;
			case class_info::property_type_signed_int:
				game::lua::lua_pushinteger(state, *reinterpret_cast<int*>(base + property->offset));
				break;
			case class_info::property_type_unsigned_char:
				game::lua::lua_pushinteger(state, *reinterpret_cast<unsigned char*>(base + property->offset));
				break;
			case class_info::property_type_unsigned_short:
				game::lua::lua_pushinteger(state, *reinterpret_cast<unsigned short*>(base + property->offset));
				break;
			case class_info::property_type_unsigned_int:
				game::lua::lua_pushinteger(state, *reinterpret_cast<unsigned int*>(base + property->offset));
				break;
			case class_info::property_type_float:
				game::lua::lua_pushnumber(state, *reinterpret_cast<float*>(base + property->offset));
				break;
			case class_info::property_type_string:
				game::lua::lua_pushstring(state, *reinterpret_cast<const char**>(base + property->offset));
				break;
			case class_info::property_type_dynamic:
				return reinterpret_cast<game::lua::lua_CFunction>(property->offset)(state);
			default:
				game::lua::lua_pushnil(state);
				break;
			}

			return 1;
		}

		int lua_entity_new_index_func_stub(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TLIGHTUSERDATA)
			{
				return lua_entity_new_index_func_hook.invoke<int>(state);
			}

			void* pointer{};
			const auto class_info = class_info::lua_get(state, 1, pointer);
			if (class_info == nullptr)
			{
				return lua_entity_new_index_func_hook.invoke<int>(state);
			}

			if (class_info->is_virtual())
			{
				game::lua::lua_pushnil(state);
				return 1;
			}

			std::size_t len{};
			const auto property_name = game::lua::lua_tolstring(state, 2, &len);
			const auto hash = game::fox::FoxStrHash32(property_name, len);
			const auto property = class_info->find_property(hash.f.l);

			if (property == nullptr || (property->permission & class_info::permission_write) == 0)
			{
				return 0;
			}

			const auto base = reinterpret_cast<std::size_t>(pointer);

			switch (property->type)
			{
			case class_info::property_type_bool:
				*reinterpret_cast<bool*>(base + property->offset) = game::lua::lua_toboolean(state, 3);
				break;
			case class_info::property_type_signed_char:
				*reinterpret_cast<char*>(base + property->offset) = static_cast<char>(game::lua::lua_tointeger(state, 3));
				break;
			case class_info::property_type_signed_short:
				*reinterpret_cast<short*>(base + property->offset) = static_cast<short>(game::lua::lua_tointeger(state, 3));
				break;
			case class_info::property_type_signed_int:
				*reinterpret_cast<int*>(base + property->offset) = game::lua::lua_tointeger(state, 3);
				break;
			case class_info::property_type_unsigned_char:
				*reinterpret_cast<unsigned char*>(base + property->offset) = static_cast<unsigned char>(game::lua::lua_tointeger(state, 3));
				break;
			case class_info::property_type_unsigned_short:
				*reinterpret_cast<unsigned short*>(base + property->offset) = static_cast<unsigned short>(game::lua::lua_tointeger(state, 3));
				break;
			case class_info::property_type_unsigned_int:
				*reinterpret_cast<unsigned int*>(base + property->offset) = static_cast<unsigned int>(game::lua::lua_tointeger(state, 3));
				break;
			case class_info::property_type_float:
				*reinterpret_cast<float*>(base + property->offset) = static_cast<float>(game::lua::lua_tonumber(state, 3));
				break;
			case class_info::property_type_dynamic:
				return reinterpret_cast<game::lua::lua_CFunction>(property->offset)(state);
			}

			return 0;
		}

		int lua_entity_to_string_stub(game::lua::lua_State* state)
		{
			if (game::lua::lua_type(state, 1) != LUA_TLIGHTUSERDATA)
			{
				return lua_entity_to_string_hook.invoke<int>(state);
			}

			void* pointer{};
			const auto class_info = class_info::lua_get(state, 1, pointer);
			if (class_info == nullptr)
			{
				return lua_entity_to_string_hook.invoke<int>(state);
			}

			game::lua::lua_pushstring(state, utils::string::va("%s: 0x%p", class_info->get_name(), pointer));
			return 1;
		}
	}

	class_info* class_info::find_by_vtable(const std::size_t vtable)
	{
		const auto index = get_vtable_index(vtable);
		if (index >= class_infos.size())
		{
			return nullptr;
		}

		const auto info = class_infos[index];
		if (info == nullptr || info->vtable_ != vtable)
		{
			return nullptr;
		}

		return info;
	}

	class_info* class_info::find_by_pointer(void* pointer)
	{
		if (pointer == nullptr)
		{
			return nullptr;
		}

		const auto vtable = *reinterpret_cast<std::uint64_t*>(pointer);
		return find_by_vtable(vtable);
	}

	class_info* class_info::lua_get(game::lua::lua_State* state, int index, void*& pointer)
	{
		pointer = game::lua::lua_touserdata(state, index);
		if (pointer == nullptr)
		{
			return nullptr;
		}

		const auto vtable = *reinterpret_cast<std::uint64_t*>(pointer);
		return class_info::find_by_vtable(vtable);
	}

	class_info::class_info(const std::string& name, const std::uint64_t vtable)
		: name_(name), vtable_(vtable)
	{
	}

	void class_info::register_property(const std::string& name, const std::uint8_t type, const std::uint8_t permission, const std::uint64_t offset)
	{
		const auto hash = game::fox::FoxStrHash32(name.data(), name.size());
		class_info::property_t property{};
		property.type = type;
		property.permission = permission;
		property.offset = offset;
		this->properties_.insert(std::make_pair(hash.f.l, property));
	}

	void class_info::register_method(const std::string& name, const game::lua::lua_CFunction function, const std::uint8_t permission)
	{
		this->register_property(name, property_type_method, permission, reinterpret_cast<std::uint64_t>(function));
	}

	void class_info::register_dynamic_property(const std::string& name, const game::lua::lua_CFunction function, const std::uint8_t permission)
	{
		this->register_property(name, property_type_dynamic, permission, reinterpret_cast<std::uint64_t>(function));
	}

	void class_info::set_super(class_info* super)
	{
		this->super_ = super;
	}

	void class_info::set_virtual(bool is_virtual)
	{
		this->is_virtual_ = is_virtual;
	}

	class_info::property_t* class_info::find_property_internal(const std::uint32_t hash)
	{
		const auto iter = this->properties_.find(hash);
		if (iter == this->properties_.end())
		{
			return nullptr;
		}

		return &iter->second;
	}

	class_info::property_t* class_info::find_property(const std::uint32_t hash)
	{
		class_info::property_t* property = nullptr;
		auto iter = this;

		while (iter != nullptr && property == nullptr)
		{
			property = iter->find_property_internal(hash);
			iter = iter->super_;
		}

		return property;
	}

	const char* class_info::get_name() const
	{
		return this->name_.data();
	}

	bool class_info::is_virtual() const
	{
		return this->is_virtual_;
	}

	bool class_info::is_inherited(class_info* target, class_info* source)
	{
		while (target != source)
		{
			target = target->super_;

			if (target == nullptr)
			{
				return false;
			}
		}

		return true;
	}

	class_info* class_info::register_internal(const std::string& name, const std::uint64_t vtable)
	{
		const auto index = get_vtable_index(vtable);
		if (class_infos[index] != nullptr)
		{
			throw std::runtime_error("[lightuserdata::class_info] vtable index collision!");
		}

		auto info = new class_info(name, vtable);
		class_infos[index] = info;
		return info;
	}

	const char* to_string(void* pointer)
	{
		if (pointer == nullptr)
		{
			return "NULL CLASS/ENTITY";
		}

		const auto vtable = *reinterpret_cast<std::uint64_t*>(pointer);
		const auto iter = class_info::find_by_vtable(vtable);

		if (iter != nullptr)
		{
			return utils::string::va("%s: 0x%p", iter->get_name(), pointer);
		}
		else
		{
			const auto entity = reinterpret_cast<game::fox::Entity*>(pointer);
			const auto class_info = entity->__vftable->GetEntityInfo(entity);
			return utils::string::va("%s: 0x%p", class_info->entityName.data->buffer, pointer);
		}
	}

	class component final : public component_interface
	{
	public:
		void pre_load() override
		{
			lua_entity_index_func_hook.create(SELECT_VALUE(0x1400F6AF0, 0x1400F8600, 0x0, 0x0), lua_entity_index_func_stub);
			lua_entity_new_index_func_hook.create(SELECT_VALUE(0x1400F6CD0, 0x1400F87E0, 0x0, 0x0), lua_entity_new_index_func_stub);
			lua_entity_to_string_hook.create(SELECT_VALUE(0x1400F7550, 0x1400F9060, 0x0, 0x0), lua_entity_to_string_stub);
			lua_is_entity_hook.create(game::fox::LuaIsEntity.get(), lua_is_entity_stub);
			lua_check_entity_hook.create(game::fox::LuaCheckEntity.get(), lua_check_entity_stub);
		}

		void end() override
		{
			for (auto& info : class_infos)
			{
				if (info != nullptr)
				{
					delete info;
					info = nullptr;
				}
			}
		}
	};
}

REGISTER_COMPONENT(lightuserdata::component)
