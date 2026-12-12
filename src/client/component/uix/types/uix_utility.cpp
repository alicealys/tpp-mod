#include <std_include.hpp>

#include "../main.hpp"

#include "uix_utility.hpp"

namespace uix::uix_utility
{
	namespace
	{
		game::fox::uix::impl::UixUtilityImpl* get_instance()
		{
			return game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
		}

		utils::lua::value get_windows(game::fox::uix::impl::UixUtilityImpl*, game::lua::lua_State* state)
		{
			const auto manager = game::fox::ui::WindowDaemon_::GetWindowManager();
			const auto table = utils::lua::table::create(state);

			if (manager == nullptr)
			{
				return table;
			}

			for (auto i = 0u; i < manager->windowCount; i++)
			{
				table.set(i + 1, manager->windowList[i]);
			}

			return table;
		}

		int get_window_count(game::fox::uix::impl::UixUtilityImpl*)
		{
			const auto manager = game::fox::ui::WindowDaemon_::GetWindowManager();
			if (manager == nullptr)
			{
				return 0;
			}

			return manager->windowCount;
		}

		game::fox::ui::Window* get_window_by_index(game::fox::uix::impl::UixUtilityImpl*, const std::uint32_t index)
		{
			const auto manager = game::fox::ui::WindowDaemon_::GetWindowManager();
			if (manager == nullptr || index >= manager->windowCount)
			{
				return 0;
			}

			return manager->windowList[index];
		}

		template <typename VTable>
		int l_get_analog_stick_axis(game::lua::lua_State* state)
		{
			const auto uix_utility = utils::lua::check_value<game::fox::uix::impl::UixUtilityImpl*>(state, 1);
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);

			const auto v1 = utils::lua::check_value<unsigned int>(state, 2);

			float x{}, y{};
			vtable->GetAnalogStickAxis(uix_utility, v1, &x, &y);
			utils::lua::push_value(state, x);
			utils::lua::push_value(state, y);

			return 2;
		}

		template <typename VTable>
		int l_get_mouse_move_xy(game::lua::lua_State* state)
		{
			const auto uix_utility = utils::lua::check_value<game::fox::uix::impl::UixUtilityImpl*>(state, 1);
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);

			float x{}, y{};
			vtable->GetMouseMoveXY(uix_utility, &x, &y);
			utils::lua::push_value(state, x);
			utils::lua::push_value(state, y);

			return 2;
		}

		template <typename VTable>
		int l_get_mouse_accel_xy(game::lua::lua_State* state)
		{
			const auto uix_utility = utils::lua::check_value<game::fox::uix::impl::UixUtilityImpl*>(state, 1);
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);

			float x{}, y{};
			vtable->GetMouseAccelXY(uix_utility, &x, &y);
			utils::lua::push_value(state, x);
			utils::lua::push_value(state, y);

			return 2;
		}

		template <typename VTable>
		std::string get_input_string(game::fox::uix::impl::UixUtilityImpl* instance)
		{
			std::string buffer;
			buffer.resize(512);

			const auto vtable = reinterpret_cast<VTable*>(instance->__vftable);
			vtable->GetInputString(instance, buffer.data(), static_cast<int>(buffer.size()));

			return buffer;
		}

		template <typename VTable>
		unsigned int button_name_to_key_code(game::fox::uix::impl::UixUtilityImpl* instance, game::fox::StringId name)
		{
			const auto vtable = reinterpret_cast<VTable*>(instance->__vftable);

			auto key_code = 0u;
			vtable->ButtonNameToKeyCode(instance, name, &key_code);
			return key_code;
		}
	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::uix::impl::UixUtilityImpl>("fox::uix::impl::UixUtilityImpl*", 
			SELECT_VALUE(0x142184F90, 0x1417868F0, 0x0, 0x0));
	}

	void initialize()
	{
		const auto info = get_class_info();

		info->register_method("GetWindows", get_windows);
		info->register_method("GetWindowCount", get_window_count);
		info->register_method("GetWindowByIndex", get_window_by_index);

		if (game::environment::is_tpp())
		{
			info->register_method("GetButtonNumber", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetButtonNumber);
			info->register_method("GetActivePadNo", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetActivePadNo);
			info->register_method("IsButtonPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonPress);
			info->register_method("IsButtonPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonPressByName);
			info->register_method("IsButtonPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonPressing);
			info->register_method("IsButtonPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonPressingByName);
			info->register_method("IsButtonRelease", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonRelease);
			info->register_method("IsButtonReleaseByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonReleaseByName);
			info->register_method("IsButtonStandby", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonStandby);
			info->register_method("IsButtonStandbyByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonStandbyByName);
			info->register_method("IsButtonRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonRepeat);
			info->register_method("IsButtonRepeatByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonRepeatByName);
			info->register_method("IsButtonLongPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonLongPress);
			info->register_method("IsButtonLongPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsButtonLongPressByName);
			info->register_method("GetButtonLongPressResultByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetButtonLongPressResultByName);
			info->register_method("GetAnalogStickAxis", l_get_analog_stick_axis<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp>);
			info->register_method("SetDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetDisablePad);
			info->register_method("ResetDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ResetDisablePad);
			info->register_method("IsDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsDisablePad);
			info->register_method("IsUseKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsUseKeyboard);
			info->register_method("SetUseKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetUseKeyboard);
			info->register_method("IsEnableKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsEnableKeyboard);
			info->register_method("GetKeyButtonPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetKeyButtonPress);
			info->register_method("GetInputString", get_input_string<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp>);
			info->register_method("ClearInputString", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ClearInputString);
			info->register_method("ButtonNameToKeyCode", button_name_to_key_code<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp>);
			info->register_method("IsKeyboardPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardPress);
			info->register_method("IsKeyboardPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardPressByName);
			info->register_method("IsKeyboardPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardPressing);
			info->register_method("IsKeyboardPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardPressingByName);
			info->register_method("IsKeyboardRelease", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardRelease);
			info->register_method("IsKeyboardReleaseByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardReleaseByName);
			info->register_method("IsKeyboardStandby", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardStandby);
			info->register_method("IsKeyboardStandbyByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardStandbyByName);
			info->register_method("IsKeyboardRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardRepeat);
			info->register_method("IsKeyboardRepeatByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardRepeatByName);
			info->register_method("IsKeyboardLongPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardLongPress);
			info->register_method("IsKeyboardLongPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsKeyboardLongPressByName);
			info->register_method("GetKeyboardLongPressResultByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetKeyboardLongPressResultByName1);
			info->register_method("GetMouseButtonsByKeyCode", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMouseButtonsByKeyCode);
			info->register_method("GetMouseMoveXY", l_get_mouse_move_xy<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp>);
			info->register_method("GetMouseAccelXY", l_get_mouse_accel_xy<game::fox::uix::impl::UixUtilityImpl_vtbl_tpp>);
			info->register_method("GetMouseWheel", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMouseWheel);
			info->register_method("GetMouseMove", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMouseMove);
			info->register_method("IsMouseButtonDown", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonDown);
			info->register_method("IsMouseButtonDownByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonDownByName);
			info->register_method("IsMouseButtonPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonPressing);
			info->register_method("IsMouseButtonPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonPressingByName);
			info->register_method("IsMouseButtonUp", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonUp);
			info->register_method("IsMouseButtonUpByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMouseButtonUpByName);
			info->register_method<1>("GetMotionSensorOrientation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMotionSensorOrientation);
			info->register_method<1>("GetMotionSensorAcceleration", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMotionSensorAcceleration);
			info->register_method("GetMotionSensorAngularVelocity", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetMotionSensorAngularVelocity);
			info->register_method("IsMotionSensorAvailable", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsMotionSensorAvailable);
			info->register_method("ResetMotionSensorOrientation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ResetMotionSensorOrientation);
			info->register_method("SendTrigger", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SendTrigger);
			info->register_method("SendTriggerToParent", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SendTriggerToParent);
			//info->register_method("IsTriggerReceived1", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsTriggerReceived1);
			info->register_method("IsTriggerReceived", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsTriggerReceived2);
			info->register_method("GetTriggerPool", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTriggerPool);
			info->register_method("SendVisibleWindowMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SendVisibleWindowMessage);
			info->register_method("SendConnectWindowMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SendConnectWindowMessage);
			info->register_method("GetChildWindowInterface", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetChildWindowInterface);
			info->register_method("GetLayoutLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetLayout1);
			info->register_method("GetWindowLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetLayout3);
			info->register_method("IsHaveLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsHaveLayout);
			info->register_method("GetModel", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetModel);
			info->register_method("GetModelAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetAnimation1);
			info->register_method("GetLayoutAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetAnimation2);
			info->register_method("IsHaveModelNodeCommon", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsHaveModelNodeCommon);
			info->register_method("GetModelNodeCommon", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetModelNodeCommon);
			info->register_method("GetModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetModelNodeText);
			info->register_method("GetModelNodeMesh", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetModelNodeMesh);
			info->register_method("GetModelNodeLine", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetModelNodeLine);
			info->register_method("GetOrthogonalProjectionScaleFromModelComponentCamera", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetOrthogonalProjectionScaleFromModelComponentCamera);
			info->register_method("SetNodeVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetVisible1);
			info->register_method("SetLayoutVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetVisible2);
			info->register_method("IsNodeVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsVisible1);
			info->register_method("IsLayoutVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsVisible2);
			info->register_method("SetNodeAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetAlpha1);
			info->register_method("SetLayoutAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetAlpha2);
			info->register_method("GetNodeAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetAlpha1);
			info->register_method("GetLayoutAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetAlpha2);
			info->register_method("SetNodeColorRGB8", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB1);
			info->register_method("SetLayoutColorRGB8", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB2);
			info->register_method("SetNodeColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB3);
			info->register_method("SetLayoutColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB4);
			info->register_method("SetNodeColorRGB", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB5);
			info->register_method("SetLayoutColorRGB", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorRGB6);
			info->register_method("SetNodeColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorGroup1);
			info->register_method("SetLayoutColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetColorGroup2);
			info->register_method<1>("GetColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetColorGroup3);
			info->register_method("GetNodeTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTranslation1);
			info->register_method("GetLayoutTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTranslation2);
			info->register_method("SetNodeTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslation1);
			info->register_method("SetLayoutTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslation2);
			info->register_method("SetNodeTranslationX", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationX1);
			info->register_method("SetLayoutTranslationX", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationX2);
			info->register_method("SetNodeTranslationY", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationY1);
			info->register_method("SetLayoutTranslationY", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationY2);
			info->register_method("SetNodeTranslationZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationZ1);
			info->register_method("SetLayoutTranslationZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTranslationZ2);
			info->register_method("GetNodeRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetRotation1);
			info->register_method("GetLayoutRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetRotation2);
			info->register_method("GetNodeRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetRotationDegree1);
			info->register_method("GetLayoutRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetRotationDegree2);
			info->register_method("SetNodeRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotation1);
			info->register_method("SetLayoutRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotation2);
			info->register_method("SetNodeRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegree1);
			info->register_method("SetLayoutRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegree2);
			info->register_method("SetNodeRotationDegreeX", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeX1);
			info->register_method("SetLayoutRotationDegreeX", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeX2);
			info->register_method("SetNodeRotationDegreeY", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeY1);
			info->register_method("SetLayoutRotationDegreeY", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeY2);
			info->register_method("SetNodeRotationDegreeZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeZ1);
			info->register_method("SetLayoutRotationDegreeZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetRotationDegreeZ2);
			info->register_method("SetNodeQuaternion", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetQuaternion1);
			info->register_method("SetLayoutQuaternion", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetQuaternion2);
			info->register_method("SetNodeScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScale1);
			info->register_method("SetLayoutScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScale2);
			info->register_method("SetNodeScaleVec", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScale3);
			info->register_method("SetLayoutScaleVec", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScale4);
			info->register_method("GetNodeScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetScale1);
			info->register_method("GetLayoutScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetScale2);
			info->register_method("SetNodeStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetStatus1);
			info->register_method("SetModelStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetStatus4);
			info->register_method("ResetNodeStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ResetStatus1);
			info->register_method("ResetModelStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ResetStatus4);
			info->register_method("SetVerticalAlign", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetVerticalAlign);
			info->register_method("SetTextAlign", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextAlign);
			info->register_method("SetFontSize", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetFontSize);
			info->register_method("GetLineWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetLineWidth);
			info->register_method("GetLineHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetLineHeight);
			info->register_method("SetLineWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetLineWidth);
			info->register_method("SetLineHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetLineHeight);
			info->register_method("ConnectComponent", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ConnectComponent1);
			info->register_method("ConnectComponentNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ConnectComponent3);
			info->register_method<1>("GetTraversalTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTraversalTranslation);
			info->register_method<1>("GetTraversalScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTraversalScale);
			info->register_method("SetTextureName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextureName2);
			info->register_method("CheckAndSetTextureName", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::CheckAndSetTextureName1);
			//info->register_method("SetGrTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetGrTexture);
			info->register_method("CreatePrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::CreatePrefetchTexture);
			info->register_method("RemovePrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RemovePrefetchTexture);
			info->register_method("IsReadyPrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsReadyPrefetchTexture);
			info->register_method("RegisterLoadingMeshTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RegisterLoadingMeshTexture);
			info->register_method("UnregisterLoadingMeshTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::UnregisterLoadingMeshTexture);
			info->register_method("SetLoadingTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetLoadingTexture);
			info->register_method("IsDispLoadingTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsDispLoadingTexture);
			info->register_method("IsTextureLoaded", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsTextureLoaded);
			info->register_method("SetTextureLevel", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextureLevel);
			info->register_method("SetShaderParameter", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderParameter);
			info->register_method("SetShaderTechnique", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderTechnique);
			info->register_method("SetShaderBaseTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderBaseTexUvShift);
			info->register_method("SetShaderMaskTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderMaskTexUvShift);
			info->register_method("SetShaderScreenTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderScreenTexUvShift);
			info->register_method("SetShaderBaseTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderBaseTexUvRepeat);
			info->register_method("SetShaderMaskTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderMaskTexUvRepeat);
			info->register_method("SetShaderScreenTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetShaderScreenTexUvRepeat);
			info->register_method("SetVertexTranslate", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetVertexTranslate);
			info->register_method("FindWindow", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::FindWindow_);
			info->register_method("EnableAllInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableAllInheritance);
			info->register_method("EnableScaleInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableScaleInheritance);
			info->register_method("EnableRotationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableRotationInheritance);
			info->register_method("EnableTranslationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableTranslationInheritance);
			info->register_method("EnableColorRGBInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableColorRGBInheritance);
			info->register_method("EnableColorAlphaInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EnableColorAlphaInheritance);
			info->register_method("DisableAllInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableAllInheritance);
			info->register_method("DisableScaleInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableScaleInheritance);
			info->register_method("DisableRotationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableRotationInheritance);
			info->register_method("DisableTranslationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableTranslationInheritance);
			info->register_method("DisableColorRGBInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableColorRGBInheritance);
			info->register_method("DisableColorAlphaInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableColorAlphaInheritance);
			info->register_method("PostShowAndStartMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PostShowAndStartMessage2);
			info->register_method("PostHideAndStopMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PostHideAndStopMessage2);
			info->register_method("PostWakeLayoutMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PostWakeLayoutMessage);
			info->register_method("PostSleepLayoutMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PostSleepLayoutMessage);
			info->register_method("StartAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartAnimation);
			info->register_method("StartInstantAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartInstantAnimation);
			info->register_method("StartLoopAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartLoopAnimation);
			info->register_method("StartAnimationWithRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartAnimationWithRatio);
			info->register_method("StartAnimationWithStartRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartAnimationWithStartRatio);
			info->register_method("RecoverForAnimationWithRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RecoverForAnimationWithRatio);
			info->register_method("PauseAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PauseAnimation);
			info->register_method("PauseInitAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PauseInitAnimation);
			info->register_method("PauseEndAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::PauseEndAnimation);
			info->register_method("IsAnimationRunning", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsAnimationRunning);
			info->register_method("SetAnimationStopTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetAnimationStopTime);
			info->register_method("SetAnimationSpeed", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetAnimationSpeed);
			info->register_method("IsAnimationPastTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::IsAnimationPastTime);
			//info->register_method("CreateTextUnit", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::CreateTextUnit);
			//info->register_method("DeleteTextUnit", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DeleteTextUnit);
			//info->register_method("SetTextForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextForModelNodeText);
			//info->register_method("SetScrollTextForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScrollTextForModelNodeText);
			//info->register_method("SetScrollTextForPrefabListRecord", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetScrollTextForPrefabListRecord);
			info->register_method("UpdateScrollTextForPrefabListRecord", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::UpdateScrollTextForPrefabListRecord);
			//info->register_method("SetupTextUnits", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetupTextUnits);
			//info->register_method("SetTextUnitsForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextUnitsForModelNodeText);
			//info->register_method("CreateBoxText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::CreateBoxText);
			//info->register_method("CreateScrollBoxText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::CreateScrollBoxText);
			info->register_method("GetLangText", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetLangText1);
			info->register_method("StartTextScroll", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StartTextScroll);
			info->register_method("StopTextScroll", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::StopTextScroll);
			info->register_method("GetTextTotalHeightInTextNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTextTotalHeightInTextNode);
			info->register_method("GetTextMaxWidthInTextNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTextMaxWidthInTextNode);
			info->register_method("GetTextNodeWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTextNodeWidth);
			info->register_method("GetTextNodeHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetTextNodeHeight);
			info->register_method("SetTextNodeWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextNodeWidth);
			info->register_method("SetTextNodeHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetTextNodeHeight);
			info->register_method("SetOneSideVertexControl", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetOneSideVertexControl);
			info->register_method("SetBodyGauge", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetBodyGauge);
			info->register_method("SetBodyGaugeWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetBodyGaugeWithAxis);
			info->register_method("SetBaseGauge", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetBaseGauge);
			info->register_method("SetBaseGaugeWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetBaseGaugeWithAxis);
			info->register_method("SetGaugeLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetGaugeLayout);
			info->register_method("SetGaugeLayoutWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetGaugeLayoutWithAxis);
			//info->register_method("SetLineDraw", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetLineDraw);
			info->register_method("ResetLineDraw", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::ResetLineDraw);
			//info->register_method("GetReceivePropertyValue", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetReceivePropertyValue);
			//info->register_method("EndUpdateGraphState", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::EndUpdateGraphState);
			//info->register_method("SetModelNodePriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetModelNodePriority);
			info->register_method("UpdateModelDrawOrder", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::UpdateModelDrawOrder);
			info->register_method("SetModelStencil", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetModelStencil);
			info->register_method("SetModelNodeBillboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetModelNodeBillboard);
			info->register_method("GetDrawPriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetDrawPriority);
			info->register_method("SetDrawPriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::SetDrawPriority);
			info->register_method("GetDrawPriorityFromTable", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetDrawPriorityFromTable);
			info->register_method("DisableShaderResetMeshNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableShaderReset1);
			info->register_method("DisableShaderResetModel", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableShaderReset2);
			info->register_method("DisableShaderResetLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::DisableShaderReset3);
			info->register_method("GetGameFrameRawDeltaTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetGameFrameRawDeltaTime);
			info->register_method("GetGameFrameElapsedTimeSinceStartup", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetGameFrameElapsedTimeSinceStartup);
			info->register_method("RotQuatToEuler", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RotQuatToEuler);
			info->register_method("RotEulerToQuat", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RotEulerToQuat);
			info->register_method("RotEularRadianToDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RotEularRadianToDegree);
			info->register_method("RotEularDegreeToRadian", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::RotEularDegreeToRadian);
			info->register_method("GetPathIdFromChar", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetPathIdFromChar);
			info->register_method<1>("GetPaletteColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_tpp::GetPaletteColor);
		}
		else
		{
			info->register_method("GetButtonNumber", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetButtonNumber);
			info->register_method("GetActivePadNo", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetActivePadNo);
			info->register_method("IsButtonPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonPress);
			info->register_method("IsButtonPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonPressByName);
			info->register_method("IsButtonPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonPressing);
			info->register_method("IsButtonPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonPressingByName);
			info->register_method("IsButtonRelease", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonRelease);
			info->register_method("IsButtonReleaseByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonReleaseByName);
			info->register_method("IsButtonStandby", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonStandby);
			info->register_method("IsButtonStandbyByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonStandbyByName);
			info->register_method("IsButtonRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonRepeat);
			info->register_method("IsButtonRepeatByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonRepeatByName);
			info->register_method("IsButtonLongPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonLongPress);
			info->register_method("IsButtonLongPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsButtonLongPressByName);
			info->register_method("GetButtonLongPressResultByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetButtonLongPressResultByName);
			info->register_method("GetAnalogStickAxis", l_get_analog_stick_axis<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo>);
			info->register_method("SetDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetDisablePad);
			info->register_method("ResetDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ResetDisablePad);
			info->register_method("IsDisablePad", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsDisablePad);
			info->register_method("IsUseKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsUseKeyboard);
			info->register_method("SetUseKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetUseKeyboard);
			info->register_method("IsEnableKeyboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsEnableKeyboard);
			info->register_method("GetKeyButtonPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetKeyButtonPress);
			info->register_method("GetInputString", get_input_string<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo>);
			info->register_method("ClearInputString", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ClearInputString);
			info->register_method("ButtonNameToKeyCode", button_name_to_key_code<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo>);
			info->register_method("IsKeyboardPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardPress);
			info->register_method("IsKeyboardPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardPressByName);
			info->register_method("IsKeyboardPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardPressing);
			info->register_method("IsKeyboardPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardPressingByName);
			info->register_method("IsKeyboardRelease", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardRelease);
			info->register_method("IsKeyboardReleaseByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardReleaseByName);
			info->register_method("IsKeyboardStandby", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardStandby);
			info->register_method("IsKeyboardStandbyByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardStandbyByName);
			info->register_method("IsKeyboardRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardRepeat);
			info->register_method("IsKeyboardRepeatByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardRepeatByName);
			info->register_method("IsKeyboardLongPress", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardLongPress);
			info->register_method("IsKeyboardLongPressByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsKeyboardLongPressByName);
			info->register_method("GetKeyboardLongPressResultByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetKeyboardLongPressResultByName1);
			info->register_method("GetMouseButtonsByKeyCode", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMouseButtonsByKeyCode);
			info->register_method("GetMouseMoveXY", l_get_mouse_move_xy<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo>);
			info->register_method("GetMouseAccelXY", l_get_mouse_accel_xy<game::fox::uix::impl::UixUtilityImpl_vtbl_mgo>);
			info->register_method("GetMouseWheel", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMouseWheel);
			info->register_method("GetMouseMove", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMouseMove);
			info->register_method("IsMouseButtonDown", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonDown);
			info->register_method("IsMouseButtonDownByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonDownByName);
			info->register_method("IsMouseButtonPressing", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonPressing);
			info->register_method("IsMouseButtonPressingByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonPressingByName);
			info->register_method("IsMouseButtonUp", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonUp);
			info->register_method("IsMouseButtonUpByName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMouseButtonUpByName);
			info->register_method<1>("GetMotionSensorOrientation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMotionSensorOrientation);
			info->register_method<1>("GetMotionSensorAcceleration", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMotionSensorAcceleration);
			info->register_method("GetMotionSensorAngularVelocity", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetMotionSensorAngularVelocity);
			info->register_method("IsMotionSensorAvailable", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsMotionSensorAvailable);
			info->register_method("ResetMotionSensorOrientation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ResetMotionSensorOrientation);
			info->register_method("SendTrigger", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SendTrigger);
			info->register_method("SendTriggerToParent", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SendTriggerToParent);
			//info->register_method("IsTriggerReceived1", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsTriggerReceived1);
			info->register_method("IsTriggerReceived", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsTriggerReceived2);
			info->register_method("GetTriggerPool", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTriggerPool);
			info->register_method("SendVisibleWindowMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SendVisibleWindowMessage);
			info->register_method("SendConnectWindowMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SendConnectWindowMessage);
			info->register_method("GetChildWindowInterface", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetChildWindowInterface);
			info->register_method("GetLayoutLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetLayout1);
			info->register_method("GetWindowLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetLayout3);
			info->register_method("IsHaveLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsHaveLayout);
			info->register_method("GetModel", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetModel);
			info->register_method("GetModelAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetAnimation1);
			info->register_method("GetLayoutAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetAnimation2);
			info->register_method("IsHaveModelNodeCommon", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsHaveModelNodeCommon);
			info->register_method("GetModelNodeCommon", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetModelNodeCommon);
			info->register_method("GetModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetModelNodeText);
			info->register_method("GetModelNodeMesh", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetModelNodeMesh);
			info->register_method("GetModelNodeLine", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetModelNodeLine);
			info->register_method("GetOrthogonalProjectionScaleFromModelComponentCamera", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetOrthogonalProjectionScaleFromModelComponentCamera);
			info->register_method("SetNodeVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetVisible1);
			info->register_method("SetLayoutVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetVisible2);
			info->register_method("IsNodeVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsVisible1);
			info->register_method("IsLayoutVisible", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsVisible2);
			info->register_method("SetNodeAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetAlpha1);
			info->register_method("SetLayoutAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetAlpha2);
			info->register_method("GetNodeAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetAlpha1);
			info->register_method("GetLayoutAlpha", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetAlpha2);
			info->register_method("SetNodeColorRGB8", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB1);
			info->register_method("SetLayoutColorRGB8", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB2);
			info->register_method("SetNodeColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB3);
			info->register_method("SetLayoutColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB4);
			info->register_method("SetNodeColorRGB", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB5);
			info->register_method("SetLayoutColorRGB", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorRGB6);
			info->register_method("SetNodeColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorGroup1);
			info->register_method("SetLayoutColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetColorGroup2);
			info->register_method<1>("GetColorGroup", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetColorGroup3);
			info->register_method("GetNodeTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTranslation1);
			info->register_method("GetLayoutTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTranslation2);
			info->register_method("SetNodeTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslation1);
			info->register_method("SetLayoutTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslation2);
			info->register_method("SetNodeTranslationX", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationX1);
			info->register_method("SetLayoutTranslationX", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationX2);
			info->register_method("SetNodeTranslationY", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationY1);
			info->register_method("SetLayoutTranslationY", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationY2);
			info->register_method("SetNodeTranslationZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationZ1);
			info->register_method("SetLayoutTranslationZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTranslationZ2);
			info->register_method("GetNodeRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetRotation1);
			info->register_method("GetLayoutRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetRotation2);
			info->register_method("GetNodeRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetRotationDegree1);
			info->register_method("GetLayoutRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetRotationDegree2);
			info->register_method("SetNodeRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotation1);
			info->register_method("SetLayoutRotation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotation2);
			info->register_method("SetNodeRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegree1);
			info->register_method("SetLayoutRotationDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegree2);
			info->register_method("SetNodeRotationDegreeX", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeX1);
			info->register_method("SetLayoutRotationDegreeX", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeX2);
			info->register_method("SetNodeRotationDegreeY", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeY1);
			info->register_method("SetLayoutRotationDegreeY", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeY2);
			info->register_method("SetNodeRotationDegreeZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeZ1);
			info->register_method("SetLayoutRotationDegreeZ", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetRotationDegreeZ2);
			info->register_method("SetNodeQuaternion", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetQuaternion1);
			info->register_method("SetLayoutQuaternion", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetQuaternion2);
			info->register_method("SetNodeScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScale1);
			info->register_method("SetLayoutScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScale2);
			info->register_method("SetNodeScaleVec", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScale3);
			info->register_method("SetLayoutScaleVec", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScale4);
			info->register_method("GetNodeScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetScale1);
			info->register_method("GetLayoutScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetScale2);
			info->register_method("SetNodeStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetStatus1);
			info->register_method("SetModelStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetStatus4);
			info->register_method("ResetNodeStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ResetStatus1);
			info->register_method("ResetModelStatus", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ResetStatus4);
			info->register_method("SetVerticalAlign", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetVerticalAlign);
			info->register_method("SetTextAlign", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextAlign);
			info->register_method("SetFontSize", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetFontSize);
			info->register_method("GetLineWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetLineWidth);
			info->register_method("GetLineHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetLineHeight);
			info->register_method("SetLineWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetLineWidth);
			info->register_method("SetLineHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetLineHeight);
			info->register_method("ConnectComponent", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ConnectComponent1);
			info->register_method("ConnectComponentNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ConnectComponent3);
			info->register_method<1>("GetTraversalTranslation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTraversalTranslation);
			info->register_method<1>("GetTraversalScale", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTraversalScale);
			info->register_method("SetTextureName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextureName2);
			info->register_method("CheckAndSetTextureName", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::CheckAndSetTextureName1);
			//info->register_method("SetGrTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetGrTexture);
			info->register_method("CreatePrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::CreatePrefetchTexture);
			info->register_method("RemovePrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RemovePrefetchTexture);
			info->register_method("IsReadyPrefetchTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsReadyPrefetchTexture);
			info->register_method("RegisterLoadingMeshTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RegisterLoadingMeshTexture);
			info->register_method("UnregisterLoadingMeshTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::UnregisterLoadingMeshTexture);
			info->register_method("SetLoadingTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetLoadingTexture);
			info->register_method("IsDispLoadingTexture", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsDispLoadingTexture);
			info->register_method("IsTextureLoaded", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsTextureLoaded);
			info->register_method("SetTextureLevel", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextureLevel);
			info->register_method("SetShaderParameter", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderParameter);
			info->register_method("SetShaderTechnique", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderTechnique);
			info->register_method("SetShaderBaseTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderBaseTexUvShift);
			info->register_method("SetShaderMaskTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderMaskTexUvShift);
			info->register_method("SetShaderScreenTexUvShift", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderScreenTexUvShift);
			info->register_method("SetShaderBaseTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderBaseTexUvRepeat);
			info->register_method("SetShaderMaskTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderMaskTexUvRepeat);
			info->register_method("SetShaderScreenTexUvRepeat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetShaderScreenTexUvRepeat);
			info->register_method("SetVertexTranslate", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetVertexTranslate);
			info->register_method("FindWindow", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::FindWindow_);
			info->register_method("EnableAllInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableAllInheritance);
			info->register_method("EnableScaleInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableScaleInheritance);
			info->register_method("EnableRotationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableRotationInheritance);
			info->register_method("EnableTranslationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableTranslationInheritance);
			info->register_method("EnableColorRGBInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableColorRGBInheritance);
			info->register_method("EnableColorAlphaInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EnableColorAlphaInheritance);
			info->register_method("DisableAllInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableAllInheritance);
			info->register_method("DisableScaleInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableScaleInheritance);
			info->register_method("DisableRotationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableRotationInheritance);
			info->register_method("DisableTranslationInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableTranslationInheritance);
			info->register_method("DisableColorRGBInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableColorRGBInheritance);
			info->register_method("DisableColorAlphaInheritance", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableColorAlphaInheritance);
			info->register_method("PostShowAndStartMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PostShowAndStartMessage2);
			info->register_method("PostHideAndStopMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PostHideAndStopMessage2);
			info->register_method("PostWakeLayoutMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PostWakeLayoutMessage);
			info->register_method("PostSleepLayoutMessage", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PostSleepLayoutMessage);
			info->register_method("StartAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartAnimation);
			info->register_method("StartInstantAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartInstantAnimation);
			info->register_method("StartLoopAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartLoopAnimation);
			info->register_method("StartAnimationWithRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartAnimationWithRatio);
			info->register_method("StartAnimationWithStartRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartAnimationWithStartRatio);
			info->register_method("RecoverForAnimationWithRatio", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RecoverForAnimationWithRatio);
			info->register_method("PauseAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PauseAnimation);
			info->register_method("PauseInitAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PauseInitAnimation);
			info->register_method("PauseEndAnimation", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::PauseEndAnimation);
			info->register_method("IsAnimationRunning", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsAnimationRunning);
			info->register_method("SetAnimationStopTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetAnimationStopTime);
			info->register_method("SetAnimationSpeed", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetAnimationSpeed);
			info->register_method("IsAnimationPastTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::IsAnimationPastTime);
			//info->register_method("CreateTextUnit", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::CreateTextUnit);
			//info->register_method("DeleteTextUnit", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DeleteTextUnit);
			//info->register_method("SetTextForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextForModelNodeText);
			//info->register_method("SetScrollTextForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScrollTextForModelNodeText);
			//info->register_method("SetScrollTextForPrefabListRecord", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetScrollTextForPrefabListRecord);
			info->register_method("UpdateScrollTextForPrefabListRecord", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::UpdateScrollTextForPrefabListRecord);
			//info->register_method("SetupTextUnits", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetupTextUnits);
			//info->register_method("SetTextUnitsForModelNodeText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextUnitsForModelNodeText);
			//info->register_method("CreateBoxText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::CreateBoxText);
			//info->register_method("CreateScrollBoxText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::CreateScrollBoxText);
			info->register_method("GetLangText", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetLangText1);
			info->register_method("StartTextScroll", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StartTextScroll);
			info->register_method("StopTextScroll", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::StopTextScroll);
			info->register_method("GetTextTotalHeightInTextNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTextTotalHeightInTextNode);
			info->register_method("GetTextMaxWidthInTextNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTextMaxWidthInTextNode);
			info->register_method("GetTextNodeWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTextNodeWidth);
			info->register_method("GetTextNodeHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetTextNodeHeight);
			info->register_method("SetTextNodeWidth", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextNodeWidth);
			info->register_method("SetTextNodeHeight", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetTextNodeHeight);
			info->register_method("SetOneSideVertexControl", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetOneSideVertexControl);
			info->register_method("SetBodyGauge", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetBodyGauge);
			info->register_method("SetBodyGaugeWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetBodyGaugeWithAxis);
			info->register_method("SetBaseGauge", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetBaseGauge);
			info->register_method("SetBaseGaugeWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetBaseGaugeWithAxis);
			info->register_method("SetGaugeLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetGaugeLayout);
			info->register_method("SetGaugeLayoutWithAxis", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetGaugeLayoutWithAxis);
			//info->register_method("SetLineDraw", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetLineDraw);
			info->register_method("ResetLineDraw", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::ResetLineDraw);
			//info->register_method("GetReceivePropertyValue", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetReceivePropertyValue);
			//info->register_method("EndUpdateGraphState", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::EndUpdateGraphState);
			//info->register_method("SetModelNodePriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetModelNodePriority);
			info->register_method("UpdateModelDrawOrder", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::UpdateModelDrawOrder);
			info->register_method("SetModelStencil", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetModelStencil);
			info->register_method("SetModelNodeBillboard", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetModelNodeBillboard);
			info->register_method("GetDrawPriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetDrawPriority);
			info->register_method("SetDrawPriority", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::SetDrawPriority);
			info->register_method("GetDrawPriorityFromTable", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetDrawPriorityFromTable);
			info->register_method("DisableShaderResetMeshNode", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableShaderReset1);
			info->register_method("DisableShaderResetModel", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableShaderReset2);
			info->register_method("DisableShaderResetLayout", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::DisableShaderReset3);
			info->register_method("GetGameFrameRawDeltaTime", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetGameFrameRawDeltaTime);
			info->register_method("GetGameFrameElapsedTimeSinceStartup", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetGameFrameElapsedTimeSinceStartup);
			info->register_method("RotQuatToEuler", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RotQuatToEuler);
			info->register_method("RotEulerToQuat", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RotEulerToQuat);
			info->register_method("RotEularRadianToDegree", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RotEularRadianToDegree);
			info->register_method("RotEularDegreeToRadian", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::RotEularDegreeToRadian);
			info->register_method("GetPathIdFromChar", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetPathIdFromChar);
			info->register_method<1>("GetPaletteColor", &game::fox::uix::impl::UixUtilityImpl_vtbl_mgo::GetPaletteColor);
		}
	}

	void export_scripts(game::fox::Lua* lua)
	{
		const auto bind = utils::lua::bind(lua->state, "UixUtility");
		bind.bind_function("GetInstance", get_instance);
	}
}
