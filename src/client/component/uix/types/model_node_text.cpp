#include <std_include.hpp>

#include "../main.hpp"

#include "utils/mutex.hpp"
#include "component/renderer/fonts.hpp"

#include "model_node_common.hpp"
#include "model_node_text.hpp"

namespace uix::model_node_text
{
	namespace
	{
		utils::hook::detour model_node_text_destructor_hook;
		utils::hook::detour model_node_text_update_packet_hook;

		struct model_node_text_t : game::fox::ui::ModelNodeText
		{
			struct
			{
				bool is_set;
				game::fox::Mutex mutex;
				game::fox::ui::TextUnit text_unit;
				std::string buffer;
			} custom;
		};

		model_node_text_t* model_node_text_create_stub(int a1, void* a2)
		{
			const auto node = reinterpret_cast<model_node_text_t*>(game::fox::BlockHeapAlloc(sizeof(model_node_text_t), 16, 0xB001E));
			if (node == nullptr)
			{
				return nullptr;
			}

			std::memset(node, 0, sizeof(model_node_text_t));
			game::fox::ui::ModelNodeText_::ModelNodeText_(reinterpret_cast<game::fox::ui::ModelNodeText*>(node), a1, a2);
			new (&node->custom.buffer) std::string();

			return node;
		}

		void model_node_text_destructor_stub(model_node_text_t* node)
		{
			utils::fox::scoped_spin_lock lock(node->custom.mutex);
			node->custom.buffer.~basic_string();
			model_node_text_destructor_hook.invoke<void>(node);
		}

		void model_node_text_update_packet_stub(model_node_text_t* node, int a2, int a3, int a4, __m128* a5)
		{
			utils::fox::scoped_spin_lock lock(node->custom.mutex);
			model_node_text_update_packet_hook.invoke<void>(node, a2, a3, a4, a5, a5);
		}

		template <typename VTable>
		void set_text(game::fox::ui::ModelNodeText* node, const std::string& text)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			const auto custom_node = reinterpret_cast<model_node_text_t*>(node);

			utils::fox::scoped_spin_lock lock(custom_node->custom.mutex);
			custom_node->custom.is_set = true;
			custom_node->custom.buffer = text;
			vtable->SetTextForModelNodeText(uix_utility, node, &custom_node->custom.text_unit, custom_node->custom.buffer.data(), false);
		}

		template <typename VTable>
		void set_scroll_text(game::fox::ui::ModelNodeText* node, const std::string& text)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			const auto custom_node = reinterpret_cast<model_node_text_t*>(node);

			utils::fox::scoped_spin_lock lock(custom_node->custom.mutex);
			custom_node->custom.is_set = true;
			custom_node->custom.buffer = text;
			vtable->SetScrollTextForModelNodeText(uix_utility, node, &custom_node->custom.text_unit, custom_node->custom.buffer.data(), false);
		}

		std::string get_text(game::fox::ui::ModelNodeText* node)
		{
			if (node->textUnit != nullptr && node->textUnit->text != nullptr)
			{
				return {node->textUnit->text, node->textUnit->textLength};
			}

			if (node->packetBuffer == nullptr)
			{
				return {};
			}

			auto packet = node->packetBuffer->packet;
			while (packet != nullptr && packet->type != 0)
			{
				if (packet->type == 8)
				{
					const auto string = reinterpret_cast<game::fox::gr::Packet2DString*>(packet);
					if (string->fontMetricsCache == nullptr)
					{
						return {};
					}

					const auto metrics = reinterpret_cast<renderer::custom_font_metrics_t*>(string->fontMetricsCache);
					if (metrics == nullptr || metrics->string == nullptr)
					{
						return {};
					}

					return utils::string::utf16_to_utf8(
						std::wstring{metrics->string, static_cast<std::size_t>(metrics->str_len)});
				}

				packet = packet->next<game::fox::gr::Packet2D>();
			}

			return {};
		}

		template <typename VTable>
		void set_font_size(game::fox::ui::ModelNodeText* node, float x, float y)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			vtable->SetFontSize(uix_utility, node, x, y);
		}

		template <typename VTable>
		float get_line_width(game::fox::ui::ModelNodeText* node, unsigned int index)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			return vtable->GetLineWidth(uix_utility, node, index);
		}

		template <typename VTable>
		float get_line_height(game::fox::ui::ModelNodeText* node, unsigned int index)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			return vtable->GetLineHeight(uix_utility, node, index);
		}

		template <typename VTable>
		void set_line_width(game::fox::ui::ModelNodeText* node, unsigned int index, float size)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			vtable->SetLineWidth(uix_utility, node, index, size);
		}

		template <typename VTable>
		void set_line_height(game::fox::ui::ModelNodeText* node, unsigned int index, float size)
		{
			const auto uix_utility = game::fox::uix::impl::GetUixUtilityToFeedQuarkEnvironment();
			const auto vtable = reinterpret_cast<VTable*>(uix_utility->__vftable);
			vtable->SetLineHeight(uix_utility, node, index, size);
		}
	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNodeText>("fox::ui::ModelNodeText*", 
			SELECT_VALUE(0x142544E50, 0x1419AD250, 0x0, 0x0));
	}

	void initialize()
	{
		utils::hook::jump(SELECT_VALUE(0x141DB2EF0, 0x140E23DC0, 0x0, 0x0), model_node_text_create_stub);
		model_node_text_destructor_hook.create(SELECT_VALUE(0x141DB2C60, 0x140E23B30, 0x0, 0x0), model_node_text_destructor_stub);
		model_node_text_update_packet_hook.create(SELECT_VALUE(0x141DB7A10, 0x140E28D50, 0x0, 0x0), model_node_text_update_packet_stub);

		const auto info = get_class_info();

		info->set_super(model_node_common::get_class_info());

		info->register_method("SetText", SELECT_VTABLE(set_text));
		info->register_method("SetScrollText", SELECT_VTABLE(set_scroll_text));
		info->register_method("GetText", get_text);
		info->register_method("SetFontSize", SELECT_VTABLE(set_font_size));
		info->register_method("SetVerticalAlign", SELECT_VTABLE(set_font_size));
		info->register_method("GetLineWidth", SELECT_VTABLE(get_line_width));
		info->register_method("GetLineHeight", SELECT_VTABLE(get_line_height));
		info->register_method("SetLineWidth", SELECT_VTABLE(set_line_width));
		info->register_method("SetLineHeight", SELECT_VTABLE(set_line_height));
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
