#pragma once

#include "ui_element.hpp"

namespace lui
{
	class ui_text;
	using ui_text_ptr = utils::fox::entity_ptr<ui_text>;

	enum font_style_t : std::uint8_t
	{
		FONT_SYSTEM = 0,
		FONT_ARTIST = 1
	};

	class ui_text : public ui_element
	{
		friend class ui_text_input;
	public:
		ui_text();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		void set_text(const std::string& text);

		void set_outline_color(const float r, const float g, const float b, const float a);

		void set_formatted(const bool enabled);
		void set_use_stencil(const bool enabled);
		void set_use_word_wrapping(const bool enabled);
		void set_font(const std::uint8_t font);

		static ui_text_ptr create();

		static int l_create(game::fox::Lua* lua);
		static int l_set_text(game::fox::Lua* lua);
		static int l_set_flags(game::fox::Lua* lua);
		static int l_set_outline_color(game::fox::Lua* lua);
		static int l_set_use_stencil(game::fox::Lua* lua);
		static int l_set_use_word_wrapping(game::fox::Lua* lua);

	private:
		void draw_internal(const draw_info_t& inherit) const override;
		void draw_internal_system(const draw_info_t& inherit) const;
		void draw_internal_artist(const draw_info_t& inherit) const;

		std::wstring text_;

		color_t outline_color_{};
		bool use_stencil_{};
		std::uint8_t font_{};
		std::uint32_t flags_{};

		std::optional<std::function<const char*()>> get_display_text_callback_{};

	};
}
