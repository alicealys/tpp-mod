#pragma once

#include "command.hpp"

namespace binds
{
	void add_action_command(const std::string& name, const command::callback& cb);
	void write_binds();
	bool is_player_action_blocked();
	void release_all_keys();
	unsigned int get_button_mask();
}
