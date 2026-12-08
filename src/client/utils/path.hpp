#pragma once

#include "game/game.hpp"

namespace utils::fox
{
	class path
	{
	public:
		path(const char* str);
		path(const std::string& str);

		~path();

		game::fox::Path* get_instance();

		operator game::fox::Path*();

	private:
		game::fox::Path instance_{};

	};
}
