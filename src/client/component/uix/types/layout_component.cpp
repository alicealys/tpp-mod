#include <std_include.hpp>

#include "../main.hpp"

#include "layout.hpp"

namespace uix::layout_component
{
	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::LayoutComponent>("fox::ui::LayoutComponent*", 
			SELECT_VALUE(0x142553410, 0x1419BB7C0, 0x0, 0x0));
	}

	void initialize()
	{
		const auto info = get_class_info();
		info->set_virtual(true);

		info->register_field("id", &game::fox::ui::LayoutComponent::id);

		info->register_method("EnableScaleInheritance", &game::fox::ui::LayoutComponent::vtable::EnableScaleInheritance);
		info->register_method("EnableRotationInheritance", &game::fox::ui::LayoutComponent::vtable::EnableRotationInheritance);
		info->register_method("EnableTranslationInheritance", &game::fox::ui::LayoutComponent::vtable::EnableTranslationInheritance);
		info->register_method("EnableColorRGBInheritance", &game::fox::ui::LayoutComponent::vtable::EnableColorRGBInheritance);
		info->register_method("EnableColorAlphaInheritance", &game::fox::ui::LayoutComponent::vtable::EnableColorAlphaInheritance);
		info->register_method("DisableScaleInheritance", &game::fox::ui::LayoutComponent::vtable::DisableScaleInheritance);
		info->register_method("DisableRotationInheritance", &game::fox::ui::LayoutComponent::vtable::DisableRotationInheritance);
		info->register_method("DisableTranslationInheritance", &game::fox::ui::LayoutComponent::vtable::DisableTranslationInheritance);
		info->register_method("DisableColorRGBInheritance", &game::fox::ui::LayoutComponent::vtable::DisableColorRGBInheritance);
		info->register_method("DisableColorAlphaInheritance", &game::fox::ui::LayoutComponent::vtable::DisableColorAlphaInheritance);
		info->register_method("SetTranslate", &game::fox::ui::LayoutComponent::vtable::SetTranslate);
		info->register_method("SetScale", &game::fox::ui::LayoutComponent::vtable::SetScale);
		info->register_method("SetQuaternion", &game::fox::ui::LayoutComponent::vtable::SetQuaternion);
		info->register_method("SetColor", &game::fox::ui::LayoutComponent::vtable::SetColor);
		info->register_method("SetVisible", &game::fox::ui::LayoutComponent::vtable::SetVisible);
		info->register_method<1>("GetTranslate", &game::fox::ui::LayoutComponent::vtable::GetTranslate);
		info->register_method<1>("GetScale", &game::fox::ui::LayoutComponent::vtable::GetScale);
		info->register_method<1>("GetQuaternion", &game::fox::ui::LayoutComponent::vtable::GetQuaternion);
		info->register_method<1>("GetColor", &game::fox::ui::LayoutComponent::vtable::GetColor);
		info->register_method("GetVisible", &game::fox::ui::LayoutComponent::vtable::GetVisible);
		info->register_method("IsInitialized", &game::fox::ui::LayoutComponent::vtable::IsInitialized);
		info->register_method("GetDrawPriorityForChild", &game::fox::ui::LayoutComponent::vtable::GetDrawPriorityForChild);
		info->register_method("IsValid", &game::fox::ui::LayoutComponent::vtable::IsValid);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
