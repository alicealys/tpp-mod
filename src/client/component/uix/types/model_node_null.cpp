#include <std_include.hpp>

#include "../main.hpp"

#include "model_node_common.hpp"
#include "model_node_null.hpp"

namespace uix::model_node_null
{
	namespace
	{

	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNodeNull>("fox::ui::ModelNodeNull*", 
			SELECT_VALUE(0x142553F00, 0x1419BC2B0, 0x0, 0x0));
	}

	void initialize()
	{
		const auto info = get_class_info();

		info->set_super(model_node_common::get_class_info());
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
