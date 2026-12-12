#include <std_include.hpp>

#include "../main.hpp"

#include "model_node.hpp"
#include "model_node_common.hpp"

namespace uix::model_node_common
{
	namespace
	{

	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNodeCommon>("fox::ui::ModelNodeCommon*", 
			SELECT_VALUE(0x142545F10, 0x1419AE340, 0x0, 0x0));
	}

	void initialize()
	{
		const auto info = get_class_info();
		info->set_super(model_node::get_class_info());

		info->register_field("id", &game::fox::ui::ModelNodeCommon::id);
		info->register_field("type", &game::fox::ui::ModelNodeCommon::type);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
