#pragma once

#include "game/game.hpp"

#include <utils/string.hpp>

namespace utils::fox
{
	volatile class entity
	{
	public:
		entity()
		{
			game::fox::Entity_::Entity_(reinterpret_cast<game::fox::Entity*>(this));
		}

		virtual game::fox::EntityInfo* get_entity_info()
		{
			return nullptr;
		}

		virtual ~entity()
		{

		}

		virtual void destroy()
		{

		}

		virtual void meth_04()
		{

		}

		virtual void meth_05()
		{

		}

		virtual int meth_06()
		{
			return 0;
		}

		template <typename T>
		bool is_kind_of()
		{
			return game::fox::EntityInfo_::IsInherited(this->get_entity_info(), T::get_class_entity_info());
		}

		template <typename T, typename F>
		static game::fox::EntityInfo* register_base(const char* category, const char* name, F&& callback)
		{
			static auto done = false;
			static game::fox::EntityInfo info{};

			if (done)
			{
				return &info;
			}

			done = true;

			game::fox::EntityInfo_::EntityInfo_(&info, 0x100, category, 0x60004);

			auto result = 0;
			game::fox::EntityInfo_::RegisterEntityInfo(&result, name, &info);

			info.version = 0;
			info.flags |= 1;

			callback(&info);

			return &info;
		}

	private:
		game::fox::impl::Handler* handler_;
		void* a1_;
		void* a2_;
		void* a3_;
		game::fox::pfimpl pf_{};

	};

	template <typename T>
	class entity_ptr
	{
	public:
		entity_ptr()
		{
			this->instance_ = {};
		}

		entity_ptr(T* entity)
		{
			this->set(entity);
		}

		~entity_ptr()
		{
			this->reset();
		}

		entity_ptr(const entity_ptr& other) : entity_ptr(other.get())
		{
		}

		entity_ptr(entity_ptr&& other) noexcept
		{
			this->instance_.ptr = std::exchange(other.instance_.ptr, nullptr);
		}

		entity_ptr& operator=(const entity_ptr& other) noexcept
		{
			if (&other != this)
			{
				this->reset();
				this->set(other.get());
			}

			return *this;
		}

		entity_ptr& operator=(entity_ptr&& other) noexcept
		{
			if (&other != this)
			{
				this->reset();
				this->instance_.ptr = std::exchange(other.instance_.ptr, nullptr);
			}

			return *this;
		}

		template <typename... Args>
		static entity_ptr<T> create(Args&&... args)
		{
			return entity_ptr(new T(std::forward<Args>(args)...));
		}

		void reset()
		{
			this->set(nullptr);
		}

		T* get() const
		{
			return reinterpret_cast<T*>(this->instance_.ptr);
		}

		operator T* () const
		{
			return this->get();
		}

		T* operator->() const
		{
			return this->get();
		}

	private:
		void set(T* entity)
		{
			game::fox::impl::EntityPtrBase_::Set<T>(&this->instance_, reinterpret_cast<void*>(entity));
		}

		game::fox::impl::EntityPtrBase<T> instance_{};

	};

	template <typename T>
	T* lua_check_entity(game::lua::lua_State* state, int index)
	{
		const auto instance = reinterpret_cast<T*>(game::fox::LuaCheckEntity(state, index));

		if (!instance->is_kind_of<T>())
		{
			const auto info = instance->get_entity_info();
			const auto target_info = T::get_class_entity_info();

			game::lua::luaL_error(state, "entity is not of correct type, expected: %s, got: %s", 
				target_info->entityName.data->buffer, info->entityName.data->buffer);
		}

		return instance;
	}
}
