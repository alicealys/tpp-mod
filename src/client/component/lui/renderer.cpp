#include <std_include.hpp>

#include "game/game.hpp"

#include "renderer.hpp"
#include "../command.hpp"

#include <utils/memory.hpp>

namespace lui
{
	namespace
	{
		constexpr const auto draw_cmd_buffer_size = 0x100000;

		template <typename T>
		T* allocate_draw_command(draw_list_t* draw_list)
		{
			if (draw_list->cmd_buffer_pos + sizeof(T) > draw_list->cmd_buffer_end)
			{
				return nullptr;
			}

			const auto cmd = reinterpret_cast<T*>(draw_list->cmd_buffer_pos);
			std::memset(cmd, 0, sizeof(T));
			cmd->size = sizeof(T);
			draw_list->count++;
			draw_list->cmd_buffer_pos += sizeof(T);
			return cmd;
		}

		void render_ui(draw_list_t* draw_list, game::fox::gr::dg::plugins::Draw2DRenderer* instance)
		{
			std::lock_guard _0(draw_list->mutex);
			auto base_cmd = reinterpret_cast<draw_command*>(draw_list->cmd_buffer);
			auto i = 0;
			while (base_cmd->type != CMD_NONE && i < draw_list->count && reinterpret_cast<char*>(base_cmd) < draw_list->cmd_buffer_end)
			{
				switch (base_cmd->type)
				{
				case CMD_DRAW_BOX:
				{
					const auto cmd = reinterpret_cast<draw_box_command*>(base_cmd);
					::renderer::draw_material(instance, cmd->material, cmd->x, cmd->y, cmd->width, cmd->height, cmd->color, &cmd->params);
					break;
				}
				case CMD_DRAW_TEXT:
				{
					const auto cmd = reinterpret_cast<draw_text_command*>(base_cmd);
					::renderer::draw_text(instance, cmd->text, cmd->height, cmd->x, cmd->y, cmd->color,
						cmd->outline_color, cmd->flags, cmd->display_width, cmd->display_height, 0.f, 0.f, -1, &cmd->params);
					break;
				}
				case CMD_DRAW_TEXT_CURSOR:
				{
					const auto cmd = reinterpret_cast<draw_text_cursor_command*>(base_cmd);
					::renderer::draw_text_with_cursor(instance, cmd->text, cmd->cursor, cmd->height, cmd->x, cmd->y, cmd->color, cmd->outline_color,
						cmd->flags, cmd->display_width, &cmd->params);
					break;
				}
				case CMD_DRAW_WTEXT:
				{
					const auto cmd = reinterpret_cast<draw_wtext_command*>(base_cmd);
					::renderer::draw_text(instance, cmd->text, cmd->height, cmd->x, cmd->y, cmd->color,
						cmd->outline_color, cmd->flags, cmd->display_width, cmd->display_height, 0.f, 0.f, -1, &cmd->params);
					break;
				}
				case CMD_DRAW_WTEXT_CURSOR:
				{
					const auto cmd = reinterpret_cast<draw_wtext_cursor_command*>(base_cmd);
					::renderer::draw_text_with_cursor(instance, cmd->text, cmd->cursor, cmd->height, cmd->x, cmd->y, cmd->color, cmd->outline_color,
						cmd->flags, cmd->display_width, &cmd->params);
					break;
				}
				case CMD_ADD_STENCIL:
				{
					::renderer::add_stencil(instance, base_cmd->x, base_cmd->y, base_cmd->width, base_cmd->height);
					break;
				}

				case CMD_REMOVE_STENCIL:
				{
					::renderer::remove_stencil(instance);
					break;
				}
				}

				++i;
				base_cmd->type = CMD_NONE;
				base_cmd = reinterpret_cast<draw_command*>(reinterpret_cast<size_t>(base_cmd) + base_cmd->size);
			}

			draw_list->count = 0;
			draw_list->cmd_buffer_pos = draw_list->cmd_buffer;
		}

		bool allocate_command_buffer(draw_list_t* draw_list)
		{
			if (!VirtualAlloc(NULL, draw_cmd_buffer_size, MEM_RESERVE, PAGE_READWRITE))
			{
				return false;
			}

			draw_list->cmd_buffer = reinterpret_cast<char*>(VirtualAlloc(NULL, draw_cmd_buffer_size, MEM_COMMIT, PAGE_READWRITE));
			draw_list->cmd_buffer_pos = draw_list->cmd_buffer;
			draw_list->cmd_buffer_end = draw_list->cmd_buffer + draw_cmd_buffer_size;
			return true;
		}

		void free_command_buffer(draw_list_t* draw_list)
		{
			if (draw_list->cmd_buffer != nullptr)
			{
				VirtualFree(draw_list->cmd_buffer, 0ull, MEM_RELEASE);
				draw_list->cmd_buffer = nullptr;
			}
		}
	}

	void renderer::add_draw_material(const std::uint32_t material, float x, float y, float width, float height, float* color, ::renderer::params_t* params)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_box_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_DRAW_BOX;
		cmd->x = x;
		cmd->y = y;
		cmd->width = width;
		cmd->height = height;
		cmd->material = material;
		std::memcpy(&cmd->params, params, sizeof(::renderer::params_t));
		std::memcpy(cmd->color, color, sizeof(float[4]));
	}

	void renderer::add_draw_text(const char* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color, unsigned int flags,
		float display_width, float display_height, bool artist_font, ::renderer::params_t* params)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_text_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_DRAW_TEXT;
		std::memcpy(cmd->text, text, std::min(sizeof(cmd->text) - 1, len));
		cmd->height = height;
		cmd->x = x;
		cmd->y = y;
		cmd->flags = flags;
		cmd->display_width = display_width;
		cmd->display_height = display_height;
		cmd->artist_font = artist_font;
		std::memcpy(&cmd->params, params, sizeof(::renderer::params_t));

		if (color != nullptr)
		{
			std::memcpy(cmd->color, color, sizeof(float[4]));
		}

		if (outline_color != nullptr)
		{
			std::memcpy(cmd->outline_color, outline_color, sizeof(float[4]));
		}
	}

	void renderer::add_draw_text(const wchar_t* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color, unsigned int flags,
		float display_width, float display_height, bool artist_font, ::renderer::params_t* params)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_wtext_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_DRAW_WTEXT;
		std::memcpy(cmd->text, text, std::min(sizeof(cmd->text) - 1, len * sizeof(wchar_t)));
		cmd->height = height;
		cmd->x = x;
		cmd->y = y;
		cmd->flags = flags;
		cmd->display_width = display_width;
		cmd->display_height = display_height;
		cmd->artist_font = artist_font;
		std::memcpy(&cmd->params, params, sizeof(::renderer::params_t));

		if (color != nullptr)
		{
			std::memcpy(cmd->color, color, sizeof(float[4]));
		}

		if (outline_color != nullptr)
		{
			std::memcpy(cmd->outline_color, outline_color, sizeof(float[4]));
		}
	}

	void renderer::add_draw_text_with_cursor(const char* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color, unsigned int flags,
		float display_width, int cursor, ::renderer::params_t* params)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_text_cursor_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_DRAW_TEXT_CURSOR;
		std::memcpy(cmd->text, text, std::min(sizeof(cmd->text) - 1, len));
		cmd->height = height;
		cmd->x = x;
		cmd->y = y;
		cmd->flags = flags;
		cmd->display_width = display_width;
		cmd->cursor = cursor;
		std::memcpy(&cmd->params, params, sizeof(::renderer::params_t));

		if (color != nullptr)
		{
			std::memcpy(cmd->color, color, sizeof(float[4]));
		}

		if (outline_color != nullptr)
		{
			std::memcpy(cmd->outline_color, outline_color, sizeof(float[4]));
		}
	}

	void renderer::add_draw_text_with_cursor(const wchar_t* text, const std::size_t len, float height, float x, float y, float* color, float* outline_color, unsigned int flags,
		float display_width, int cursor, ::renderer::params_t* params)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_wtext_cursor_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_DRAW_WTEXT_CURSOR;
		std::memcpy(cmd->text, text, std::min(sizeof(cmd->text) - 1, len));
		cmd->height = height;
		cmd->x = x;
		cmd->y = y;
		cmd->flags = flags;
		cmd->display_width = display_width;
		cmd->cursor = cursor;
		std::memcpy(&cmd->params, params, sizeof(::renderer::params_t));

		if (color != nullptr)
		{
			std::memcpy(cmd->color, color, sizeof(float[4]));
		}

		if (outline_color != nullptr)
		{
			std::memcpy(cmd->outline_color, outline_color, sizeof(float[4]));
		}
	}

	void renderer::add_stencil(float x, float y, float width, float height)
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_ADD_STENCIL;
		cmd->x = x;
		cmd->y = y;
		cmd->width = width;
		cmd->height = height;
	}

	void renderer::remove_stencil()
	{
		std::lock_guard _0(this->draw_list_.mutex);

		auto cmd = allocate_draw_command<draw_command>(&this->draw_list_);
		if (cmd == nullptr)
		{
			return;
		}

		cmd->type = CMD_REMOVE_STENCIL;
	}

	renderer::renderer()
	{
		allocate_command_buffer(&this->draw_list_);
	}

	void renderer::end()
	{
		if (this->draw_instance_ != nullptr)
		{
			::renderer::unregister_draw(this->draw_instance_.get());
		}
	}

	renderer::~renderer()
	{
		this->draw_instance_.reset();
		free_command_buffer(&this->draw_list_);
	}

	void renderer::initialize(const std::int32_t priority)
	{
		this->draw_instance_ = ::renderer::register_draw(draw_callback, priority);
		this->draw_instance_->arg = this;
	}

	void renderer::draw(game::fox::gr::dg::plugins::Draw2DRenderer* instance)
	{
		render_ui(&this->draw_list_, instance);
	}

	void renderer::draw_callback(::renderer::draw2d_t* draw, game::fox::gr::dg::plugins::Draw2DRenderer* instance)
	{
		reinterpret_cast<renderer*>(draw->arg)->draw(instance);
	}
}
