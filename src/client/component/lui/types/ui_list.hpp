#pragma once

#include "ui_element.hpp"

namespace lui
{
	class ui_list;
	using ui_list_ptr = utils::fox::entity_ptr<ui_list>;

	class ui_list : public ui_element
	{
	public:
		ui_list();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		static ui_list_ptr create(const float spacing);

		void add_child(const ui_element_ptr& child);
		void remove_child(const ui_element_ptr& child);
		void remove_all_children();

		static int l_create(game::fox::Lua* lua);
		static int l_add_element(game::fox::Lua* lua);
		static int l_remove_element(game::fox::Lua* lua);
		static int l_remove_all_children(game::fox::Lua* lua);

	private:
		void update_list();

		float spacing_{};

	};
}
