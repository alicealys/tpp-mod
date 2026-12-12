#pragma once

namespace uix::uix_utility
{
	lightuserdata::class_info* get_class_info();
	void initialize();
	void export_scripts(game::fox::Lua* lua);
}
