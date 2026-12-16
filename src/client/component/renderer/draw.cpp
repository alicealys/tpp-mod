#include <std_include.hpp>

#include "loader/component_loader.hpp"

#include "game/game.hpp"

#include "draw.hpp"
#include "fonts.hpp"
#include "emoticons.hpp"
#include "../console.hpp"

#include <utils/hook.hpp>

namespace renderer
{
	vars::var_ptr r_custom_text_rendering;

	namespace
	{
		vars::var_ptr r_draw_priority_test;

		constexpr const auto custom_draw2d_flag = (1 << 8);

		void set_other_params(game::fox::gr::dg::plugins::Draw2DRenderer* instance, params_t* params)
		{
			if (params != nullptr)
			{
				set_position(instance, params->origin[0], params->origin[1], params->origin[2]);

				if (params->world_draw)
				{
					set_world_coords(instance);
					set_rotation(instance, params->rotation[0], params->rotation[1], params->rotation[2]);
					set_depth_mode(instance, 1);
				}
				else
				{
					set_rotation(instance, params->rotation[0]);
					set_depth_mode(instance, 0);
				}
			}
			else
			{
				set_depth_mode(instance, 0);
			}

			set_perspective(instance, params);
		}

		float add_string_custom(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const char* text, int length, float base_height,
			float& offset_x, float& offset_y, float start_x, float start_y, float line_width = 0.f, int caret_index = -1, 
			unsigned int flags = 0u)
		{
			if (length < 0)
			{
				length = 0xFFFF;
			}

			game::Vectormath::Aos::Vector4 color_vec{};
			color_vec.values[0] = 1.f;
			color_vec.values[1] = 1.f;
			color_vec.values[2] = 1.f;
			color_vec.values[3] = 0.f;

			const auto current_color = instance->commandBuffer->shadowConstantRegister->buffers[3].vectors[1].vec;

			float color[4]{};
			color[0] = current_color[0];
			color[1] = current_color[1];
			color[2] = current_color[2];
			color[3] = current_color[3];

			auto result_width = 0.f;

			const auto height = base_height * 1.f;
			const auto width = 1.f * height;

			for (auto i = 0; i < length; i++)
			{
				if (text[i] == 0)
				{
					break;
				}

				const auto idx = ascii_to_wchar(text[i]);
				const auto glyph_info = &font_data.wide_char_glyphs[idx];

				if ((flags & text_flag_unformatted) == 0 && text[i] == '^' && get_color_code(text[i + 1], color))
				{
					++i;
					if ((flags & text_flag_outline) == 0)
					{
						set_color(instance, color);
					}
					continue;
				}

				auto emoticon_length = 0u;
				emoticon_t* emoticon = nullptr;
				if ((flags & text_flag_unformatted) == 0 && text[i] == emoticon_sep_char && get_emoticon(&text[i + 1], emoticon_length, &emoticon))
				{
					i += emoticon_length;

					const auto emoticon_width = emoticon->ratio * height;
					if ((flags & text_flag_word_wrapping) != 0 && offset_x + emoticon_width >= line_width)
					{
						result_width = 0.f;
						offset_x = 0.f;
						offset_y += height;
					}

					if ((flags & text_flag_outline) == 0)
					{
						const auto force_color = (emoticon->flags & emoticon_flag_force_color) != 0;
						draw_emoticon(instance, emoticon, start_x + offset_x, start_y + offset_y, height, color[3], force_color, color);
					}

					offset_x += emoticon->ratio * height;
					result_width += emoticon_width;
					continue;
				}

				if ((flags & text_flag_word_wrapping) != 0 && text[i] != '\n' && offset_x + glyph_info->metrics.f9 * width >= line_width)
				{
					result_width = 0.f;
					offset_x = 0.f;
					offset_y += height;
				}

				const auto x1 = glyph_info->metrics.f7 * width + offset_x + start_x;
				const auto x2 = glyph_info->metrics.f5 * width + x1;
				const auto y1 = -1.f * (glyph_info->metrics.f8 * height) + offset_y + start_y;
				const auto y2 = glyph_info->metrics.f6 * height + y1;

				if (i != caret_index)
				{
					switch (text[i])
					{
					case '\n':
						result_width = 0.f;
						offset_x = 0.f;
						offset_y += height;
						continue;
					case ' ':
					case '\t':
						offset_x += (glyph_info->metrics.f9 * width);
						result_width += (glyph_info->metrics.f9 * width);
						continue;
					default:
						offset_x += (glyph_info->metrics.f9 * width);
						result_width += (glyph_info->metrics.f9 * width);
						break;
					}
				}

				const auto vertices = reinterpret_cast<vertex_buffer*>(game::fox::gr::dg::DynamicVertexBuffer_::GetBuffer(
					instance->parameters->vertexBuffer, &instance->buffer, &instance->size, 144));

				vertices->v[0].x = x1;
				vertices->v[0].y = y1;
				vertices->v[0].z = 0.f;
				vertices->v[0].color = 0xFFFFFFFF;
				vertices->v[0].u = glyph_info->metrics.f1;
				vertices->v[0].v = glyph_info->metrics.f2;

				vertices->v[1].x = x2;
				vertices->v[1].y = y1;
				vertices->v[1].z = 0.f;
				vertices->v[1].color = 0xFFFFFFFF;
				vertices->v[1].u = glyph_info->metrics.f3;
				vertices->v[1].v = glyph_info->metrics.f2;

				vertices->v[2].x = x1;
				vertices->v[2].y = y2;
				vertices->v[2].z = 0.f;
				vertices->v[2].color = 0xFFFFFFFF;
				vertices->v[2].u = glyph_info->metrics.f1;
				vertices->v[2].v = glyph_info->metrics.f4;

				vertices->v[3].x = x2;
				vertices->v[3].y = y2;
				vertices->v[3].z = 0.f;
				vertices->v[3].color = 0xFFFFFFFF;
				vertices->v[3].u = glyph_info->metrics.f3;
				vertices->v[3].v = glyph_info->metrics.f4;

				vertices->v[4].x = vertices->v[2].x;
				vertices->v[4].y = vertices->v[2].y;
				vertices->v[4].z = 0.f;
				vertices->v[4].color = vertices->v[2].color;
				vertices->v[4].u = vertices->v[2].u;
				vertices->v[4].v = vertices->v[2].v;

				vertices->v[5].x = vertices->v[1].x;
				vertices->v[5].y = vertices->v[1].y;
				vertices->v[5].z = 0.f;
				vertices->v[5].color = vertices->v[1].color;
				vertices->v[5].u = vertices->v[1].u;
				vertices->v[5].v = vertices->v[1].v;

				game::fox::gr::dg::CommandBuffer_::SetTexture(instance->commandBuffer, 8, glyph_info->texture_handle);
				game::fox::gr::dg::CommandBuffer_::SetVector(instance->commandBuffer, 35, &color_vec, 0);
				game::fox::gr::dg::plugins::Draw2DRenderer_::DrawVertices(instance, 2, 24, 6);
			}

			return result_width;
		}

		float add_wstring_custom(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const wchar_t* text, int length, float base_height,
			float& offset_x, float& offset_y, float start_x, float start_y, float line_width = 0.f, int caret_index = -1, 
			unsigned int flags = 0u)
		{
			if (length < 0)
			{
				length = 0xFFFF;
			}

			game::Vectormath::Aos::Vector4 color_vec{};
			color_vec.values[0] = 1.f;
			color_vec.values[1] = 1.f;
			color_vec.values[2] = 1.f;
			color_vec.values[3] = 0.f;

			const auto current_color = instance->commandBuffer->shadowConstantRegister->buffers[3].vectors[1].vec;

			float color[4]{};
			color[0] = current_color[0];
			color[1] = current_color[1];
			color[2] = current_color[2];
			color[3] = current_color[3];

			auto result_width = 0.f;

			const auto height = base_height * 1.f;
			const auto width = 1.f * height;

			for (auto i = 0; i < length; i++)
			{
				if (text[i] == 0)
				{
					break;
				}

				const auto idx = static_cast<std::uint16_t>(text[i]);
				const auto glyph_info = &font_data.wide_char_glyphs[idx];

				if ((flags & text_flag_unformatted) == 0 && text[i] == '^' && get_color_code(text[i + 1], color))
				{
					++i;
					if ((flags & text_flag_outline) == 0)
					{
						set_color(instance, color);
					}
					continue;
				}

				auto emoticon_length = 0u;
				emoticon_t* emoticon = nullptr;
				if ((flags & text_flag_unformatted) == 0 && text[i] == emoticon_sep_char && get_emoticon(&text[i + 1], emoticon_length, &emoticon))
				{
					i += emoticon_length;

					const auto emoticon_width = emoticon->ratio * height;
					if ((flags & text_flag_word_wrapping) != 0 && offset_x + emoticon_width >= line_width)
					{
						result_width = 0.f;
						offset_x = 0.f;
						offset_y += height;
					}

					if ((flags & text_flag_outline) == 0)
					{
						const auto force_color = (emoticon->flags & emoticon_flag_force_color) != 0;
						draw_emoticon(instance, emoticon, start_x + offset_x, start_y + offset_y, height, color[3], force_color, color);
					}

					offset_x += emoticon_width;
					result_width += emoticon_width;
					continue;
				}

				if ((flags & text_flag_word_wrapping) != 0 && text[i] != '\n' && offset_x + glyph_info->metrics.f9 * width >= line_width)
				{
					result_width = 0.f;
					offset_x = 0.f;
					offset_y += height;
				}

				const auto x1 = glyph_info->metrics.f7 * width + offset_x + start_x;
				const auto x2 = glyph_info->metrics.f5 * width + x1;
				const auto y1 = -1.f * (glyph_info->metrics.f8 * height) + offset_y + start_y;
				const auto y2 = glyph_info->metrics.f6 * height + y1;

				if (i != caret_index)
				{
					switch (text[i])
					{
					case '\n':
						result_width = 0.f;
						offset_x = 0.f;
						offset_y += height;
						continue;
					case '\t':
					case ' ':
						offset_x += (glyph_info->metrics.f9 * width);
						result_width += (glyph_info->metrics.f9 * width);
						continue;
					default:
						offset_x += (glyph_info->metrics.f9 * width);
						result_width += (glyph_info->metrics.f9 * width);
						break;
					}
				}

				const auto vertices = reinterpret_cast<vertex_buffer*>(game::fox::gr::dg::DynamicVertexBuffer_::GetBuffer(
					instance->parameters->vertexBuffer, &instance->buffer, &instance->size, 144));

				vertices->v[0].x = x1;
				vertices->v[0].y = y1;
				vertices->v[0].z = 0.f;
				vertices->v[0].color = 0xFFFFFFFF;
				vertices->v[0].u = glyph_info->metrics.f1;
				vertices->v[0].v = glyph_info->metrics.f2;

				vertices->v[1].x = x2;
				vertices->v[1].y = y1;
				vertices->v[1].z = 0.f;
				vertices->v[1].color = 0xFFFFFFFF;
				vertices->v[1].u = glyph_info->metrics.f3;
				vertices->v[1].v = glyph_info->metrics.f2;

				vertices->v[2].x = x1;
				vertices->v[2].y = y2;
				vertices->v[2].z = 0.f;
				vertices->v[2].color = 0xFFFFFFFF;
				vertices->v[2].u = glyph_info->metrics.f1;
				vertices->v[2].v = glyph_info->metrics.f4;

				vertices->v[3].x = x2;
				vertices->v[3].y = y2;
				vertices->v[3].z = 0.f;
				vertices->v[3].color = 0xFFFFFFFF;
				vertices->v[3].u = glyph_info->metrics.f3;
				vertices->v[3].v = glyph_info->metrics.f4;

				vertices->v[4].x = vertices->v[2].x;
				vertices->v[4].y = vertices->v[2].y;
				vertices->v[4].z = 0.f;
				vertices->v[4].color = vertices->v[2].color;
				vertices->v[4].u = vertices->v[2].u;
				vertices->v[4].v = vertices->v[2].v;

				vertices->v[5].x = vertices->v[1].x;
				vertices->v[5].y = vertices->v[1].y;
				vertices->v[5].z = 0.f;
				vertices->v[5].color = vertices->v[1].color;
				vertices->v[5].u = vertices->v[1].u;
				vertices->v[5].v = vertices->v[1].v;

				game::fox::gr::dg::CommandBuffer_::SetTexture(instance->commandBuffer, 8, glyph_info->texture_handle);
				game::fox::gr::dg::CommandBuffer_::SetVector(instance->commandBuffer, 35, &color_vec, 0);
				game::fox::gr::dg::plugins::Draw2DRenderer_::DrawVertices(instance, 2, 24, 6);
			}

			return result_width;
		}

		float draw_text_internal(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const char* text, float height, float x, float y, float* color, 
			float display_width, float display_height, float scroll_x, float scroll_y, int caret_index, 
			const unsigned int flags, params_t* params)
		{
			set_position(instance, 0.f, 0.f, 1.f);
			set_other_params(instance, params);

			auto start_x = x;
			auto start_y = y + height;

			const auto has_stencil = display_width != 0.f && display_height != 0.f;
			if (has_stencil)
			{
				add_stencil(instance, x, y, display_width, display_height);
				start_x -= scroll_x;
				start_y -= scroll_y;
			}

			set_material(instance, nullptr);
			set_cull_mode_alpha(instance, 2, 1);

			float color_default[4]{};
			color_default[0] = 1.f;
			color_default[1] = 1.f;
			color_default[2] = 1.f;
			color_default[3] = 1.f;

			if (color == nullptr)
			{
				set_color(instance, color_default);
			}
			else
			{
				set_color(instance, color);
			}

			auto offset_x = 0.f;
			auto offset_y = 0.f;

			const auto width = add_string_custom(instance, text, -1, height, offset_x, offset_y,
				start_x, start_y, display_width, caret_index, flags);
			if (has_stencil)
			{
				remove_stencil(instance);
			}

			return width;
		}

		float draw_wtext_internal(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const wchar_t* text, float height, float x, float y, float* color,
			float display_width, float display_height, float scroll_x, float scroll_y, int caret_index, unsigned int flags, params_t* params)
		{
			set_position(instance, 0.f, 0.f, 1.f);
			set_other_params(instance, params);

			auto start_x = x;
			auto start_y = y + height;

			const auto has_stencil = display_width != 0.f && display_height != 0.f;
			if (has_stencil)
			{
				add_stencil(instance, x, y, display_width, display_height);
				start_x -= scroll_x;
				start_y -= scroll_y;
			}

			set_material(instance, nullptr);
			set_cull_mode_alpha(instance, 2, 1);

			float color_default[4]{};
			color_default[0] = 1.f;
			color_default[1] = 1.f;
			color_default[2] = 1.f;
			color_default[3] = 1.f;

			if (color == nullptr)
			{
				color = color_default;
			}

			set_color(instance, color);

			auto offset_x = 0.f;
			auto offset_y = 0.f;

			const auto width = add_wstring_custom(instance, text, -1, height, offset_x, offset_y,
				start_x, start_y, display_width, caret_index, flags);
			if (has_stencil)
			{
				remove_stencil(instance);
			}

			return width;
		}

		void draw_box_internal(game::fox::gr::dg::plugins::Draw2DRenderer* instance, unsigned int material,
			float x, float y, float width, float height, float* color, params_t* params)
		{
			set_position(instance, 0.f, 0.f, 1.f);
			set_material(instance, nullptr);
			set_cull_mode_alpha(instance, 2, 1);
			set_color(instance, color);
			set_other_params(instance, params);

			if (material != 0)
			{
				set_material(instance, material);
			}

			add_box2(instance, x, y, width, height);
		}

		void prepare_view(game::fox::gr::dg::plugins::Draw2DRenderer* instance)
		{
			game::fox::gr::dg::plugins::Draw2DRenderer_::InitRenderingState(instance);
			game::fox::gr::dg::plugins::Draw2DRenderer_::InitPerObject(instance);

			instance->viewVec2.values[0] = 1280.f;
			instance->viewVec2.values[1] = 720.f;
			instance->viewVec2.values[2] = 1.f;
			instance->viewVec2.values[3] = 0.f;

			game::fox::gr::dg::plugins::Draw2DRenderer_::UpdateViewMapping(instance);
			game::fox::gr::dg::plugins::Draw2DRenderer_::SetDepthMode(instance, 2);
		}

		utils::hook::detour draw_object_hook;
		void draw_object_stub(game::fox::gr::dg::plugins::Draw2DRenderer* instance, game::fox::gr::Draw2D* draw)
		{
			if ((draw->flags & custom_draw2d_flag) != 0)
			{
				const auto custom = reinterpret_cast<draw2d_t*>(draw);
				prepare_view(instance);
				custom->callback(custom, instance);
				return;
			}

			draw_object_hook.invoke<void>(instance, draw);
		}

		utils::hook::detour execute_packet2d_string_hook;
		void execute_packet2d_string_stub(game::fox::gr::dg::plugins::Draw2DRenderer* instance, game::fox::gr::Packet2DString* string)
		{
			if (!r_custom_text_rendering->current.enabled() || !is_system_font(string->fontType))
			{
				return execute_packet2d_string_hook.invoke<void>(instance, string);
			}

			const auto custom_metrics = reinterpret_cast<custom_font_metrics_t*>(string->fontMetricsCache);
			if (custom_metrics->string == nullptr)
			{
				return execute_packet2d_string_hook.invoke<void>(instance, string);
			}

			game::Vectormath::Aos::Vector4 color_vec{};
			color_vec.values[0] = 1.f;
			color_vec.values[1] = 1.f;
			color_vec.values[2] = 1.f;
			color_vec.values[3] = 0.f;

			auto spacing = half_to_float(string->glyphSpacing);
			auto scaling_x = 1.f;
			auto scaling_y = 1.f;
			auto offset_x = 0.f;
			auto offset_y = 0.f;

			switch (get_language_code())
			{
			case 'npj':
				spacing += 1.f;
				break;
			case 'sur':
				scaling_x = 1.1f;
				offset_y = 1.f;
				break;
			default:
				spacing += 1.f;
				break;
			}

			auto height = half_to_float(string->glyphHeight);
			auto unk = half_to_float(string->glyphUnk);
			auto width = half_to_float(string->glyphWidth) * height;

			width *= scaling_x;
			height *= scaling_y;

			if (unk > 0.f)
			{
				auto v1 = unk / height;
				auto v2 = static_cast<float>(string->fontMetricsCache->stringWidth);
				if (v1 < v2)
				{
					width *= v1 / v2;
				}
			}

			const auto current_color = instance->commandBuffer->shadowConstantRegister->buffers[3].vectors[1].vec;
			const auto is_black = (current_color[0] * current_color[1] * current_color[2]) <= 0.f;

			float color[4]{};
			color[0] = current_color[0];
			color[1] = current_color[1];
			color[2] = current_color[2];
			color[3] = current_color[3];

			for (auto i = 0; i < custom_metrics->str_len; i++)
			{
				const auto c = custom_metrics->string[i];
				const auto c_next = custom_metrics->string[i + 1];
				const auto glyph_info = &font_data.wide_char_glyphs[c];

				// only set color if current color isn't black (hack for text outline)
				// reset base color (set_color) to white when we get a new color so they dont multiply (also hacky)

				float new_color[4]{};
				if (c == '^' && get_color_code(static_cast<wchar_t>(c_next), new_color))
				{
					if (!is_black)
					{
						color[0] = new_color[0];
						color[1] = new_color[1];
						color[2] = new_color[2];
						set_color(instance, color);
					}

					++i;
					continue;
				}

				auto emoticon_length = 0u;
				emoticon_t* emoticon = nullptr;
				if (c == emoticon_sep_char && get_emoticon(&custom_metrics->string[i + 1], emoticon_length, &emoticon))
				{
					i += emoticon_length;
					const auto force_color = (emoticon->flags & emoticon_flag_force_color) != 0;
					draw_emoticon(instance, emoticon, offset_x, offset_y, height, color[3], force_color, color);
					offset_x += emoticon->ratio * height;
					continue;
				}

				const auto x1 = glyph_info->metrics.f7 * width + offset_x;
				const auto x2 = glyph_info->metrics.f5 * width + x1;
				const auto y1 = -1.f * (glyph_info->metrics.f8 * height) + offset_y;
				const auto y2 = glyph_info->metrics.f6 * height + y1;

				const auto vertices = reinterpret_cast<vertex_buffer*>(game::fox::gr::dg::DynamicVertexBuffer_::GetBuffer(
					instance->parameters->vertexBuffer, &instance->buffer, &instance->size, 144));

				vertices->v[0].x = x1;
				vertices->v[0].y = y1;
				vertices->v[0].z = 0.f;
				vertices->v[0].color = 0xFFFFFFFF;
				vertices->v[0].u = glyph_info->metrics.f1;
				vertices->v[0].v = glyph_info->metrics.f2;

				vertices->v[1].x = x2;
				vertices->v[1].y = y1;
				vertices->v[1].z = 0.f;
				vertices->v[1].color = 0xFFFFFFFF;
				vertices->v[1].u = glyph_info->metrics.f3;
				vertices->v[1].v = glyph_info->metrics.f2;

				vertices->v[2].x = x1;
				vertices->v[2].y = y2;
				vertices->v[2].z = 0.f;
				vertices->v[2].color = 0xFFFFFFFF;
				vertices->v[2].u = glyph_info->metrics.f1;
				vertices->v[2].v = glyph_info->metrics.f4;

				vertices->v[3].x = x2;
				vertices->v[3].y = y2;
				vertices->v[3].z = 0.f;
				vertices->v[3].color = 0xFFFFFFFF;
				vertices->v[3].u = glyph_info->metrics.f3;
				vertices->v[3].v = glyph_info->metrics.f4;

				vertices->v[4].x = vertices->v[2].x;
				vertices->v[4].y = vertices->v[2].y;
				vertices->v[4].z = 0.f;
				vertices->v[4].color = vertices->v[2].color;
				vertices->v[4].u = vertices->v[2].u;
				vertices->v[4].v = vertices->v[2].v;

				vertices->v[5].x = vertices->v[1].x;
				vertices->v[5].y = vertices->v[1].y;
				vertices->v[5].z = 0.f;
				vertices->v[5].color = vertices->v[1].color;
				vertices->v[5].u = vertices->v[1].u;
				vertices->v[5].v = vertices->v[1].v;

				offset_x += (glyph_info->metrics.f9 * width) + spacing;

				game::fox::gr::dg::CommandBuffer_::SetTexture(instance->commandBuffer, 8, glyph_info->texture_handle);
				game::fox::gr::dg::CommandBuffer_::SetVector(instance->commandBuffer, 35, &color_vec, 0);
				game::fox::gr::dg::plugins::Draw2DRenderer_::DrawVertices(instance, 2, 24, 6);
			}
		}

		template <int Priority, int Index>
		void add_priority_test()
		{
			static wchar_t text[0x200]{};
			_snwprintf_s(text, 0x200, _TRUNCATE, L"PRIORITY %i", Priority);
			register_draw([](renderer::draw2d_t*, game::fox::gr::dg::plugins::Draw2DRenderer* instance)
			{
				float color[4]{};
				color[0] = 1.f;
				color[1] = 1.f;
				color[2] = 1.f;
				color[3] = 1.f;

				draw_text(instance, text, 15.f, 100.f, static_cast<float>(Index) * 20.f + 100.f, color);
			}, Priority);
		}
	}

	float calc_text_width(const char* text, float height, unsigned int flags, float line_width,
		int* line_count, int caret_index, int max_len)
	{
		if (text == nullptr)
		{
			return 0.f;
		}

		if (max_len < 0)
		{
			max_len = 0xFFFF;
		}

		auto offset_x = 0.f;
		auto prev_offset = 0.f;

		for (auto i = 0; i < max_len; i++)
		{
			if (text[i] == 0)
			{
				break;
			}

			const auto width = 1.f * height;
			const auto char_idx = static_cast<std::uint16_t>(ascii_to_wchar(text[i]));
			const auto glyph = &font_data.wide_char_glyphs[char_idx];

			if ((flags & text_flag_unformatted) == 0 && text[i] == '^' && get_color_code(text[i + 1], nullptr))
			{
				++i;
				continue;
			}

			auto emoticon_length = 0u;
			emoticon_t* emoticon = nullptr;
			if ((flags & text_flag_unformatted) == 0 && text[i] == emoticon_sep_char && get_emoticon(&text[i + 1], emoticon_length, &emoticon))
			{
				i += emoticon_length;

				const auto emoticon_width = emoticon->ratio * height;
				if ((flags & text_flag_word_wrapping) != 0 && offset_x > 0.f && offset_x + emoticon_width >= line_width)
				{
					offset_x = 0.f;
				}

				offset_x += height * emoticon->ratio;
				continue;
			}

			if (i == caret_index)
			{
				continue;
			}

			if ((flags & text_flag_word_wrapping) != 0 && offset_x > 0.f && offset_x + glyph->metrics.f9 * width >= line_width)
			{
				prev_offset = std::max(prev_offset, offset_x);
				offset_x = 0.f;

				if (line_count != nullptr)
				{
					(*line_count)++;
				}
			}

			switch (text[i])
			{
			case '\n':
				prev_offset = std::max(prev_offset, offset_x);
				offset_x = 0.f;

				if (line_count != nullptr)
				{
					(*line_count)++;
				}

				break;
			default:
				offset_x += (glyph->metrics.f9 * width);
				break;
			}
		}

		return std::max(prev_offset, offset_x);
	}

	float calc_text_width(const wchar_t* text, float height, unsigned int flags, float line_width,
		int* line_count, int caret_index, int max_len)
	{
		if (text == nullptr)
		{
			return 0.f;
		}

		if (max_len < 0)
		{
			max_len = 0xFFFF;
		}

		auto offset_x = 0.f;
		auto prev_offset = 0.f;

		for (auto i = 0; i < max_len; i++)
		{
			if (text[i] == 0)
			{
				break;
			}

			const auto width = 1.f * height;
			const auto char_idx = static_cast<std::uint16_t>(text[i]);
			const auto glyph = &font_data.wide_char_glyphs[char_idx];

			if ((flags & text_flag_unformatted) == 0 && text[i] == '^' && get_color_code(text[i + 1], nullptr))
			{
				++i;
				continue;
			}

			auto emoticon_length = 0u;
			emoticon_t* emoticon = nullptr;
			if ((flags & text_flag_unformatted) == 0 && text[i] == emoticon_sep_char && get_emoticon(&text[i + 1], emoticon_length, &emoticon))
			{
				i += emoticon_length;

				const auto emoticon_width = emoticon->ratio * height;
				if ((flags & text_flag_word_wrapping) != 0 && offset_x > 0.f && offset_x + emoticon_width >= line_width)
				{
					offset_x = 0.f;
				}

				offset_x += height * emoticon->ratio;
				continue;
			}

			if (i == caret_index)
			{
				continue;
			}

			if ((flags & text_flag_word_wrapping) != 0 && offset_x > 0.f && offset_x + glyph->metrics.f9 * width >= line_width)
			{
				prev_offset = std::max(prev_offset, offset_x);
				offset_x = 0.f;

				if (line_count != nullptr)
				{
					(*line_count)++;
				}
			}

			switch (text[i])
			{
			case '\n':
				prev_offset = std::max(prev_offset, offset_x);
				offset_x = 0.f;

				if (line_count != nullptr)
				{
					(*line_count)++;
				}

				break;
			default:
				offset_x += (glyph->metrics.f9 * width);
				break;
			}
		}

		return std::max(prev_offset, offset_x);
	}

	float draw_text(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const char* text, float height, 
		float x, float y, float* color, float* outline_color, unsigned int flags, float display_width, float display_height,
		float scroll_x, float scroll_y, int caret_index, params_t* params)
	{
		if (outline_color != nullptr)
		{
			draw_text_internal(instance, text, height, x + 0.5f, y + 0.5f, outline_color, display_width,
				display_height, scroll_x, scroll_y, caret_index, flags | text_flag_outline, params);
		}

		return draw_text_internal(instance, text, height, x, y, color, display_width, display_height, 
			scroll_x, scroll_y, caret_index, flags, params);
	}

	float draw_text(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const wchar_t* text, float height,
		float x, float y, float* color, float* outline_color, unsigned int flags, float display_width, float display_height,
		float scroll_x, float scroll_y, int caret_index, params_t* params)
	{
		if (outline_color != nullptr)
		{
			draw_wtext_internal(instance, text, height, x + 0.5f, y + 0.5f, outline_color, display_width, 
				display_height, scroll_x, scroll_y, caret_index, flags | text_flag_outline, params);
		}

		return draw_wtext_internal(instance, text, height, x, y, color, display_width, display_height, 
			scroll_x, scroll_y, caret_index, flags, params);
	}

	float draw_text_with_cursor(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const char* text, int cursor,
		float height, float x, float y, float* color, float* outline_color, unsigned int flags, float display_width, params_t* params)
	{
		static char buffer[0x2000]{};
		std::memset(buffer, 0, sizeof(buffer));

		const auto show_cursor = ((get_milliseconds() % 500) > 250);
		const auto len = std::strlen(text);

		cursor = std::min(cursor, static_cast<int>(len));

		std::memcpy(buffer, text, cursor);
		std::memcpy(&buffer[cursor + 1], &text[cursor], len - cursor);

		auto scroll_x = 0.f;

		buffer[cursor] = show_cursor ? '_' : ' ';

		auto caret_index = cursor;
		if (cursor == len)
		{
			caret_index = -1;
		}

		auto max_cursor = cursor - 1;
		if (max_cursor < 0)
		{
			max_cursor = 0;
		}

		const auto text_width = calc_text_width(buffer, height, flags, 0.f, nullptr, caret_index, -1);
		const auto text_width_to_cursor = calc_text_width(buffer, height, flags, 0.f, nullptr, caret_index, max_cursor);

		if (text_width > display_width)
		{
			scroll_x = text_width - display_width;

			if (text_width - text_width_to_cursor > display_width)
			{
				scroll_x -= text_width - text_width_to_cursor - display_width;
			}
		}

		return draw_text(instance, buffer, height, x, y, color, outline_color, flags, display_width, display_width, scroll_x, 0.f, caret_index, params);
	}

	float draw_text_with_cursor(game::fox::gr::dg::plugins::Draw2DRenderer* instance, const wchar_t* text, int cursor,
		float height, float x, float y, float* color, float* outline_color, unsigned int flags, float display_width, params_t* params)
	{
		static wchar_t buffer[0x2000]{};
		std::memset(buffer, 0, sizeof(buffer));

		const auto show_cursor = ((get_milliseconds() % 500) > 500 / 2);
		const auto len = std::wcslen(text);

		cursor = std::min(cursor, static_cast<int>(len));

		std::memcpy(buffer, text, cursor * sizeof(wchar_t));
		std::memcpy(&buffer[cursor + 1], &text[cursor], (len - cursor) * sizeof(wchar_t));

		auto scroll_x = 0.f;

		buffer[cursor] = show_cursor ? '_' : ' ';

		auto caret_index = cursor;
		if (cursor == len)
		{
			caret_index = -1;
		}

		auto max_cursor = cursor - 1;
		if (max_cursor < 0)
		{
			max_cursor = 0;
		}

		const auto text_width = calc_text_width(buffer, height, flags, 0.f, nullptr, caret_index, -1);
		const auto text_width_to_cursor = calc_text_width(buffer, height, flags, 0.f, nullptr, caret_index, max_cursor);

		if (text_width > display_width)
		{
			scroll_x = text_width - display_width;

			if (text_width - text_width_to_cursor > display_width)
			{
				scroll_x -= text_width - text_width_to_cursor - display_width;
			}
		}

		draw_text(instance, buffer, height, x, y, color, outline_color, flags, display_width, display_width, scroll_x, 0.f, caret_index, params);
		return text_width_to_cursor;
	}

	void draw_box(game::fox::gr::dg::plugins::Draw2DRenderer* instance, float x, float y, float width,
		float height, float* color, float* outline_color, float outline_thickness, params_t* params)
	{
		draw_box_internal(instance, 0, x, y, width, height, color, params);
		
		if (outline_color != nullptr)
		{
			draw_box_internal(instance, 0, x - outline_thickness, y, outline_thickness, height, outline_color, params);
			draw_box_internal(instance, 0, x + width, y, outline_thickness, height, outline_color, params);
		
			draw_box_internal(instance, 0, x - outline_thickness, y - outline_thickness, width + 2 * outline_thickness, outline_thickness, outline_color, params);
			draw_box_internal(instance, 0, x - outline_thickness, y + height, width + 2 * outline_thickness, outline_thickness, outline_color, params);
		}
	}

	void draw_material(game::fox::gr::dg::plugins::Draw2DRenderer* instance, unsigned int material, float x, float y, float width,
		float height, float* color, params_t* params)
	{
		draw_box_internal(instance, material, x, y, width, height, color, params);
	}

	void add_stencil(game::fox::gr::dg::plugins::Draw2DRenderer* instance, float x, float y, float width, float height)
	{
		set_cmd_31(instance, 0);
		set_clear_stencil(instance, 0);
		set_alpha(instance, 0);
		set_stencil(instance, 1, 7, 1, 255, 0, 0, 2, -1);
		add_box(instance, x, y, 0.f, width, height);
		set_cmd_31(instance, 15);
		set_stencil(instance, 1, 2, 1, 255, 0, 0, 0, -1);
	}

	void remove_stencil(game::fox::gr::dg::plugins::Draw2DRenderer* instance)
	{
		prepare_view(instance);
		set_stencil(instance, 0, 7, 1, 255, 0, 0, 0, -1);
	}

	std::unique_ptr<draw2d_t> register_draw(const draw_cb_t cb, const std::int32_t priority)
	{
		const auto default_scene = game::fox::gr::Scene_::GetDefaultScene();
		if (default_scene == nullptr)
		{
			console::error("could not register draw, no scene\n");
			return nullptr;
		}

		auto draw_2d = std::make_unique<draw2d_t>();
		auto draw_2d_base = reinterpret_cast<game::fox::gr::Draw2D*>(draw_2d.get());

		game::fox::gr::Draw2D_::Draw2D_(draw_2d_base);
		draw_2d->callback = cb;
		draw_2d_base->priority = priority;
		draw_2d_base->flags |= custom_draw2d_flag;

		game::fox::gr::Scene_::Queue(default_scene, draw_2d_base);

		return std::move(draw_2d);
	}

	void unregister_draw(draw2d_t* draw2d)
	{
		const auto default_scene = game::fox::gr::Scene_::GetDefaultScene();
		game::fox::gr::Scene_::Deqeue(default_scene, reinterpret_cast<game::fox::gr::Draw2D*>(draw2d));
	}

	namespace draw
	{
		class component final : public component_interface
		{
		public:
			void pre_load() override
			{
				r_custom_text_rendering = vars::register_bool("r_custom_text_rendering", true, vars::var_flag_saved,
					"enable custom text rendering (fixes languages not displaying + color codes)");

				r_draw_priority_test = vars::register_bool("r_draw_priority_test", false, vars::var_flag_saved | vars::var_flag_latched,
					"enable draw priority test overlay");
			}

			void start() override
			{
				if (game::environment::is_dedi())
				{
					return;
				}

				execute_packet2d_string_hook.create(
					game::fox::gr::dg::plugins::Draw2DRenderer_::ExecuteOnly_Packet2DString.get(), execute_packet2d_string_stub);

				draw_object_hook.create(SELECT_VALUE(0x1402E6BE0, 0x140BD94A0, 0x0, 0x0), draw_object_stub);
			}

			void game_initialized() override
			{
				if (!r_draw_priority_test->current.enabled())
				{
					return;
				}

				add_priority_test<0, 0>();
				add_priority_test<10, 1>();
				add_priority_test<20, 2>();
				add_priority_test<30, 3>();
				add_priority_test<40, 4>();
				add_priority_test<50, 5>();
				add_priority_test<60, 6>();
				add_priority_test<70, 7>();
				add_priority_test<80, 8>();
				add_priority_test<90, 9>();
				add_priority_test<100, 10>();
				add_priority_test<110, 11>();
				add_priority_test<120, 12>();
				add_priority_test<130, 13>();
				add_priority_test<140, 14>();
				add_priority_test<150, 15>();
				add_priority_test<160, 16>();
				add_priority_test<170, 17>();
				add_priority_test<180, 18>();
				add_priority_test<190, 19>();
				add_priority_test<200, 20>();
				add_priority_test<210, 21>();
				add_priority_test<220, 22>();
				add_priority_test<230, 23>();
				add_priority_test<240, 24>();
				add_priority_test<250, 25>();
				add_priority_test<255, 26>();
			}
		};
	}
}

REGISTER_COMPONENT(renderer::draw::component)
