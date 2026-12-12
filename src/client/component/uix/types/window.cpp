#include <std_include.hpp>

#include "../main.hpp"

#include "window_interface.hpp"
#include "window.hpp"

namespace uix::window
{
	namespace
	{
		game::fox::ui::Layout* get_layout(game::fox::ui::Window* window, const utils::lua::value& id)
		{
			const auto main_layout = window->__vftable->GetLayout(window);
			if (id.is<game::fox::StringId>())
			{
				const auto id_value = id.as<game::fox::StringId>();
				for (auto i = 0u; i < main_layout->layouts.size; i++)
				{
					if (main_layout->layouts.array[i]->id == id_value.f.l)
					{
						return main_layout->layouts.array[i];
					}
				}

				return nullptr;
			}
			else
			{
				return main_layout;
			}
		}
	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::Window>("fox::ui::Window*", 
			SELECT_VALUE(0x1425473D0, 0x1419AF6F0, 0x0, 0x0));
	}

	void initialize()
	{
		const auto class_info = get_class_info();
		class_info->set_super(window_interface::get_class_info());

		class_info->register_field("id", &game::fox::ui::Window::id);
		class_info->register_field("flags", &game::fox::ui::Window::flags);

		class_info->register_method("GetLayout", get_layout);
		class_info->register_method("Show", &game::fox::ui::Window::vtable::Show);
		class_info->register_method("Hide", &game::fox::ui::Window::vtable::Hide);
		class_info->register_method("IsVisible", &game::fox::ui::Window::vtable::IsVisible);
		class_info->register_method("WakeLayout", &game::fox::ui::Window::vtable::WakeLayout);
		class_info->register_method("SetTranslate", &game::fox::ui::Window::vtable::SetTranslate);
		class_info->register_method("SetScale", &game::fox::ui::Window::vtable::SetScale);
		class_info->register_method("SetQuaternion", &game::fox::ui::Window::vtable::SetQuaternion);
		class_info->register_method("SetColor", &game::fox::ui::Window::vtable::SetColor);
		class_info->register_method("SetUseParentCamera", &game::fox::ui::Window::vtable::SetUseParentCamera);
		class_info->register_method<1>("GetTranslate", &game::fox::ui::Window::vtable::GetTranslate);
		class_info->register_method<1>("GetScale", &game::fox::ui::Window::vtable::GetTranslate);
		class_info->register_method<1>("GetQuaternion", &game::fox::ui::Window::vtable::GetQuaternion);
		class_info->register_method<1>("GetColor", &game::fox::ui::Window::vtable::GetColor);
		class_info->register_method("StartGraph", &game::fox::ui::Window::vtable::StartGraph);
		class_info->register_method("StopGraph", &game::fox::ui::Window::vtable::StopGraph);
		class_info->register_method("FindChildWindowInterfaceByIndex", &game::fox::ui::Window::vtable::FindChildWindowInterfaceByIndex);
		class_info->register_method("FindChildWindowInterfaceById", &game::fox::ui::Window::vtable::FindChildWindowInterfaceById);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
