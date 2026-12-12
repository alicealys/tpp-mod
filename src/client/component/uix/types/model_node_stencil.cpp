#include <std_include.hpp>

#include "../main.hpp"

#include "model_node_common.hpp"
#include "model_node_stencil.hpp"

namespace uix::model_node_stencil
{
	namespace
	{

	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNodeStencil>("fox::ui::ModelNodeStencil*", 
			SELECT_VALUE(0x142554130, 0x1419BC4E0, 0x0, 0x0));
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
