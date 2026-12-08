#include <std_include.hpp>

#include "loader/component_loader.hpp"

#include "game/game.hpp"

#include "renderer/draw.hpp"
#include "scheduler.hpp"
#include "session.hpp"
#include "vars.hpp"
#include "mods.hpp"

#include <utils/hook.hpp>
#include <utils/memory.hpp>
#include <utils/string.hpp>

namespace overlay
{
	namespace
	{
		vars::var_ptr var_ui_draw_fps;
		vars::var_ptr var_ui_draw_ping;
		vars::var_ptr var_ui_draw_mod;

		float color_good[4] = {0.6f, 1.0f, 0.0f, 1.0f};
		float color_ok[4] = {1.0f, 0.7f, 0.3f, 1.0f};
		float color_bad[4] = {1.0f, 0.3f, 0.3f, 1.0f};
		float color_outline[4] = {0.f, 0.f, 0.f, 1.f};
		float color_text[4] = {1.f, 1.f, 1.f, 1.f};
		float color_bg[4] = {0.f, 0.f, 0.f, 0.5f};

		struct cg_perf_data
		{
			std::int32_t history[32];
			std::int32_t count;
			std::int32_t index;
			std::int32_t total;
			float average;
			std::int32_t min;
			std::int32_t max;
		};

		cg_perf_data cg_perf{};

		struct ping_text_cont_t
		{
			wchar_t buffer[0x40];
			float* color;
			std::mutex mutex;
		} ping_text_cont{};

		void perf_calc_fps(cg_perf_data* data, const std::int32_t value)
		{
			data->history[data->index % 32] = value;
			data->min = 0x7FFFFFFF;
			data->max = 0;
			data->average = 0.0f;
			data->total = 0;

			for (auto i = 0; i < data->count; ++i)
			{
				const std::int32_t idx = (data->index - i) % 32;

				if (idx < 0)
				{
					break;
				}

				data->total += data->history[idx];

				if (data->min > data->history[idx])
				{
					data->min = data->history[idx];
				}

				if (data->max < data->history[idx])
				{
					data->max = data->history[idx];
				}
			}

			data->average = static_cast<float>(data->total) / static_cast<float>(data->count);
			++data->index;
		}

		void perf_update()
		{
			cg_perf.count = 32;

			const auto time_system = game::fox::GetTimeSystem();

			perf_calc_fps(&cg_perf, static_cast<int>(1.f / time_system.frameTime));
		}

		game::fox::nt::Member* get_peer_member(game::fox::nt::impl::SessionImpl2* session)
		{
			for (auto i = 1u; i < session->allMembers.size; i++)
			{
				if (session->allMembers.members[i] != nullptr && session->allMembers.members[i]->flags != 0)
				{
					return session->allMembers.members[i];
				}
			}
			
			return nullptr;
		}

		void generate_ping_text(ping_text_cont_t& text)
		{
			static const auto steam_friends = (*game::SteamFriends)();
			const auto main_session = *game::s_pSession;
			if (main_session == nullptr)
			{
				return;
			}

			const auto session_state = session::get_state(main_session);
			const auto rtt = session::get_rtt(main_session);

			const auto calc_color = [&](const int rtt)
			{
				text.color = rtt < 100 ? color_good : (rtt < 200 ? color_ok : color_bad);
			};

			switch (session_state)
			{
			case 2:
			case 3:
			{
				text.color = color_good;
				const auto peer = get_peer_member(main_session);
				if (game::environment::is_tpp() && peer != nullptr && peer->sppSocket != nullptr && 
					peer->sppSocket->tpp.rtt_time != -1 && peer->sessionUserId->userId != 0)
				{
					game::steam_id user_id{};
					user_id.bits = peer->sessionUserId->userId;
					calc_color(peer->sppSocket->tpp.rtt_time);
					const auto name = steam_friends->__vftable->GetFriendPersonaName(steam_friends, user_id);
					const auto name_w = utils::string::utf8_to_utf16(name);
					_snwprintf_s(text.buffer, ARRAYSIZE(text.buffer), L"%s - %ims", name_w.data(), peer->sppSocket->tpp.rtt_time);
				}
				else
				{
					_snwprintf_s(text.buffer, ARRAYSIZE(text.buffer), L"HOST");
				}
				break;
			}
			case 4:
			case 5:
			{
				text.color = color_ok;
				_snwprintf_s(text.buffer, ARRAYSIZE(text.buffer), L"CONNECTING");
				break;
			}
			case 6:
			case 7:
			{
				calc_color(rtt);
				_snwprintf_s(text.buffer, ARRAYSIZE(text.buffer), L"%ims", rtt);
				break;
			}
			}
		}

		void update_ping_text()
		{
			ping_text_cont_t new_ping_text{};
			generate_ping_text(new_ping_text);
			std::lock_guard _0(ping_text_cont.mutex);
			std::memcpy(ping_text_cont.buffer, new_ping_text.buffer, sizeof(ping_text_cont.buffer));
			ping_text_cont.color = new_ping_text.color;
		}

		const wchar_t* get_ping_text(float** color)
		{
			static wchar_t buffer[0x40]{};
			std::lock_guard _0(ping_text_cont.mutex);

			if (ping_text_cont.buffer[0] == 0)
			{
				return nullptr;
			}

			std::memcpy(buffer, ping_text_cont.buffer, sizeof(ping_text_cont.buffer));
			*color = ping_text_cont.color;
			return buffer;
		}

		void draw_fps_ping(game::fox::gr::dg::plugins::Draw2DRenderer* instance)
		{
			const auto fps = static_cast<int>(cg_perf.average);

			const auto fps_color = fps >= 60 ? color_good : (fps >= 30 ? color_ok : color_bad);

			auto margin = 8.f;
			auto offset_x = 1280.f - margin;
			auto box_width = 0.f;

			constexpr const auto font_size = 14.f;
			const auto line_height = 18.f;

			const auto draw_fps = var_ui_draw_fps->current.enabled();
			const auto draw_ping = var_ui_draw_ping->current.enabled();

			if (!draw_ping && !draw_fps)
			{
				return;
			}

			float* ping_color{};
			const auto ping_text = draw_ping
				? get_ping_text(&ping_color)
				: nullptr;

			const auto fps_text = utils::string::va("%i", fps);

			const auto fps_value_width = renderer::calc_text_width(fps_text, font_size, renderer::text_flag_unformatted);
			const auto fps_label_width = renderer::calc_text_width("fps: ", font_size, renderer::text_flag_unformatted);
			const auto fps_width = fps_label_width + fps_value_width;

			const auto ping_value_width = renderer::calc_text_width(ping_text, font_size, renderer::text_flag_unformatted);
			const auto ping_label_width = renderer::calc_text_width("ping: ", font_size, renderer::text_flag_unformatted);
			const auto ping_width = ping_label_width + ping_value_width;

			if (ping_width == 0.f && fps_width == 0.f)
			{
				return;
			}

			if (draw_fps)
			{
				box_width += fps_width;
			}

			if (ping_text != nullptr)
			{
				if (draw_fps)
				{
					box_width += margin;
				}

				box_width += ping_width;
			}

			if (box_width > 0.f)
			{
				box_width += margin * 2.f;
				renderer::draw_box(instance, offset_x - box_width, margin, box_width, line_height, color_bg);
			}

			offset_x -= margin;
			const auto text_y = margin + 1.5f;

			if (draw_fps)
			{
				offset_x -= fps_width;
				renderer::draw_text(instance, "fps:", font_size, offset_x, text_y, color_text, color_outline, renderer::text_flag_unformatted);
				renderer::draw_text(instance, utils::string::va("%i", fps), font_size, offset_x + fps_label_width, text_y, fps_color, color_outline, renderer::text_flag_unformatted);
			}

			if (ping_text != nullptr)
			{
				offset_x -= ping_width;
				if (draw_fps)
				{
					offset_x -= margin;
				}
				renderer::draw_text(instance, "ping:", font_size, offset_x, text_y, color_text, color_outline, renderer::text_flag_unformatted);
				renderer::draw_text(instance, ping_text, font_size, offset_x + ping_label_width, text_y, ping_color, color_outline, renderer::text_flag_unformatted);
			}
		}

		void draw_mod_name(game::fox::gr::dg::plugins::Draw2DRenderer* instance)
		{
			const auto& mod = mods::var_fs_mod_path->current.get_string();
			if (mod.empty())
			{
				return;
			}

			static float color[4]{};
			color[0] = 1.f;
			color[1] = 1.f;
			color[2] = 0.f;
			color[3] = 1.f;

			const auto font_size = 14.f;
			const auto x = 1280.f - 20.f;
			const auto y = 30.f;

			const auto text = utils::string::va("Mod loaded: %s", mod.data());
			const auto ping_value_width = renderer::calc_text_width(text, font_size);
			renderer::draw_text(instance, text, font_size, x - ping_value_width, y, color, color_outline);
		}

		void draw_overlay(renderer::draw2d_t*, game::fox::gr::dg::plugins::Draw2DRenderer* instance)
		{
			draw_fps_ping(instance);

			if (var_ui_draw_mod->current.enabled())
			{
				draw_mod_name(instance);
			}
		}
	}

	class component final : public component_interface
	{
	public:
		void pre_load() override
		{
			if (game::environment::is_dedi())
			{
				return;
			}

			var_ui_draw_fps = vars::register_bool("ui_draw_fps", 0, vars::var_flag_saved, "draw fps counter");
			var_ui_draw_ping = vars::register_bool("ui_draw_ping", 0, vars::var_flag_saved, "draw ping counter");
			var_ui_draw_mod = vars::register_bool("ui_draw_mod", 1, vars::var_flag_saved, "draw mod name");
		}

		void start() override
		{
			if (game::environment::is_dedi())
			{
				return;
			}

			scheduler::loop(perf_update, scheduler::main);
			scheduler::loop(update_ping_text, scheduler::session, 500ms);
		}

		void game_initialized() override
		{
			if (game::environment::is_dedi())
			{
				return;
			}

			component::draw_instance = renderer::register_draw(draw_overlay, renderer::priority_topmost + 1);
		}

	private:
		std::unique_ptr<renderer::draw2d_t> draw_instance;

	};
}

REGISTER_COMPONENT(overlay::component)
