#pragma once

#include "ui_text.hpp"

namespace lui
{
	class ui_text_input;
	using ui_text_input_ptr = utils::fox::entity_ptr<ui_text_input>;

	constexpr const auto max_input_len = 512;

	class ui_text_input : public ui_text
	{
	public:
		ui_text_input();
		~ui_text_input();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		static ui_text_input_ptr create();

		void set_input(const std::string& data);
		std::string get_input();

		void set_cursor(const std::int32_t cursor);
		std::int32_t get_cursor();

		void set_hint_text(const std::string& text);

		void set_focused(const bool focused);

		void clear();

		static int l_create(game::fox::Lua* lua);
		static int l_set_input(game::fox::Lua* lua);
		static int l_set_hint_text(game::fox::Lua* lua);
		static int l_set_cursor(game::fox::Lua* lua);
		static int l_set_focused(game::fox::Lua* lua);
		static int l_set_formatted(game::fox::Lua* lua);
		static int l_clear(game::fox::Lua* lua);

	private:
		void update() override;
		void draw_internal(const draw_info_t& draw_info) const override;

		void handle_mouse_button_internal(const mouse_button_params_t& params) override;
		void handle_key_event_internal(const key_event_t& event) override;

		bool handle_char(const int key);
		bool handle_key(const int key);
		bool handle_paste();
		bool handle_delete();
		bool handle_backspace();

		bool add_char(wchar_t c);
		void move_cursor(const bool right);

		void send_input_event(const std::string& name);

		std::int64_t get_next_active_input();
		bool has_focus() const;

		float hint_text_color_[4]{};
		std::wstring hint_text_{};
		std::wstring buffer_{};
		std::int32_t cursor_{};
		std::int64_t input_id_ = -1;
		bool had_focus_{};

		static std::int64_t current_focused_id;
		static std::int64_t next_focused_id;
		static std::vector<std::int64_t> active_inputs;

	};
}
