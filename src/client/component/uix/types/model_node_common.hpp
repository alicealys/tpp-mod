#pragma once

namespace uix::model_node_common
{
	lightuserdata::class_info* get_class_info();
	void initialize();
	void export_scripts(game::fox::Lua* lua);
}
