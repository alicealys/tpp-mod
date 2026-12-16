#pragma once

#include "ui_element.hpp"

namespace lui
{
	class ui_stencil;
	using ui_stencil_ptr = utils::fox::entity_ptr<ui_stencil>;

	class ui_stencil : public ui_element
	{
	public:
		ui_stencil();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		static int l_create(game::fox::Lua* lua);

	private:
		void draw_internal(const draw_info_t& inherit) const override;
		void post_draw_internal(const draw_info_t& inherit) const override;

	};
}
