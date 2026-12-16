#pragma once

#include "../renderer/utils.hpp"
#include "../renderer/draw.hpp"

namespace lui
{
	struct draw_command;

	enum draw_type_t
	{
		CMD_NONE = 0,
		CMD_DRAW_BOX = 1,
		CMD_DRAW_TEXT = 2,
		CMD_DRAW_TEXT_CURSOR = 3,
		CMD_DRAW_WTEXT = 4,
		CMD_DRAW_WTEXT_CURSOR = 5,
		CMD_ADD_STENCIL = 6,
		CMD_REMOVE_STENCIL = 7,
	};

	struct draw_command
	{
		draw_type_t type;
		size_t size;
		::renderer::params_t params;
		float x;
		float y;
		float width;
		float height;
		float color[4];
	};

	struct draw_box_command : draw_command
	{
		std::uint32_t material;
	};

	struct draw_text_command : draw_command
	{
		char text[1024];
		float outline_color[4];
		float display_width;
		float display_height;
		unsigned int flags;
		bool artist_font;
	};

	struct draw_wtext_command : draw_command
	{
		wchar_t text[1024];
		float outline_color[4];
		float display_width;
		float display_height;
		unsigned int flags;
		bool artist_font;
	};

	struct draw_text_cursor_command : draw_command
	{
		char text[1024];
		float outline_color[4];
		float display_width;
		int cursor;
		unsigned int flags;
	};

	struct draw_wtext_cursor_command : draw_command
	{
		wchar_t text[1024];
		float outline_color[4];
		float display_width;
		int cursor;
		unsigned int flags;
	};

	constexpr const auto draw_cmd_buffer_size = 0x100000;

	struct draw_list_t
	{
		std::mutex mutex;
		char* cmd_buffer;
		char* cmd_buffer_pos;
		char* cmd_buffer_end;
		std::size_t count;
	};

	class renderer
	{
	public:
		~renderer();
		renderer();

		renderer(const renderer&) = delete;
		renderer(renderer&&) = delete;

		renderer& operator=(const renderer&) = delete;
		renderer& operator=(renderer&&) = delete;

		void initialize(const std::int32_t priority);
		void end();

		void draw(game::fox::gr::dg::plugins::Draw2DRenderer*);

		static void draw_callback(::renderer::draw2d_t*, game::fox::gr::dg::plugins::Draw2DRenderer*);

		void add_draw_material(const std::uint32_t material, float x, float y, float width, float height, float* color, ::renderer::params_t* params);

		void add_draw_text(const char* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color,
			unsigned int flags, float display_width, float display_height, bool artist_font, ::renderer::params_t* params);

		void add_draw_text(const wchar_t* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color,
			unsigned int flags, float display_width, float display_height, bool artist_font, ::renderer::params_t* params);

		void add_draw_text_with_cursor(const char* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color,
			unsigned int flags, float display_width, int cursor, ::renderer::params_t* params);

		void add_draw_text_with_cursor(const wchar_t* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color,
			unsigned int flags, float display_width, int cursor, ::renderer::params_t* params);

		void add_stencil(float x, float y, float width, float height);
		void remove_stencil();

	private:
		std::unique_ptr<::renderer::draw2d_t> draw_instance_;
		draw_list_t draw_list_{};

	};
}
