#pragma once

#include "ui_element.hpp"
#include "../utils.hpp"

namespace lui
{
	enum button_style_t
	{
		button_style_default = 0,
	};

	struct button_properties_t
	{
		std::uint32_t style = button_style_default;
		std::uint32_t sound = sound_id_select;
		std::string text;
		std::function<void()> callback = []() {};
	};

	class ui_button;
	using ui_button_ptr = utils::fox::entity_ptr<ui_button>;

	class ui_button : public ui_element
	{
	public:
		ui_button();

		void set_properties(const button_properties_t& properties, element_state_t& state);

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		static int l_create(game::fox::Lua* lua);
		static int l_set_text(game::fox::Lua* lua);
		static int l_set_sound(game::fox::Lua* lua);
		static int l_set_callback(game::fox::Lua* lua);

	private:
		void set_button_style_default(const button_properties_t& properties, element_state_t& state);

		std::uint32_t sound_{};
		std::function<void()> callback_{};

	};
}
