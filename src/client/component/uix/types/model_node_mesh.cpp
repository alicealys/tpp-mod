#include <std_include.hpp>

#include "../main.hpp"

#include "model_node_common.hpp"
#include "model_node_mesh.hpp"

namespace uix::model_node_mesh
{
	namespace
	{

	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNodeMesh>("fox::ui::ModelNodeMesh*", 
			SELECT_VALUE(0x142546A30, 0x1419AEE30, 0x0, 0x0));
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
