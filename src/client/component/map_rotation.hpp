#pragma once

#include "game/game.hpp"

namespace map_rotation
{
	void start_rotation(game::mgo_match_t* match);

	int l_set_next_slot(game::lua::lua_State* state);
}
