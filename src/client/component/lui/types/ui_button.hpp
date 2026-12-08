#pragma once

#include "ui_element.hpp"
#include "../utils.hpp"

namespace lui
{
	enum button_style_t
	{
		BUTTON_STYLE_DEFAULT = 0,
	};

	struct button_properties_t
	{
		std::uint32_t style = BUTTON_STYLE_DEFAULT;
		std::uint32_t sound = SOUND_SELECT;
		std::string text;
		std::function<void()> callback = []() {};
	};

	class ui_button;
	using ui_button_ptr = utils::fox::entity_ptr<ui_button>;

	class ui_button : public ui_element
	{
	public:
		ui_button();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		static ui_button_ptr create(const button_properties_t& properties);

		static int l_create(game::fox::Lua* lua);
		static int l_set_text(game::fox::Lua* lua);
		static int l_set_sound(game::fox::Lua* lua);
		static int l_set_callback(game::fox::Lua* lua);

	private:
		void button_style_default(const button_properties_t& properties);

		std::uint32_t sound_{};
		std::function<void()> callback_{};

	};
}
