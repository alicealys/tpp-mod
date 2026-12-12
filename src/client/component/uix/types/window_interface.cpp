#include <std_include.hpp>

#include "../main.hpp"

#include "window_interface.hpp"

namespace uix::window_interface
{
	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::WindowInterface>("fox::ui::WindowInterface*",
			SELECT_VALUE(0x1425472F0, 0x1419D7870, 0x0, 0x0));
	}

	void initialize()
	{
		const auto class_info = get_class_info();

		class_info->set_virtual(true);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
