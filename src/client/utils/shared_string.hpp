#pragma once

#include "game/game.hpp"

namespace utils::fox
{
	class shared_string
	{
	public:
		shared_string(const char* str);
		shared_string(const std::string& str);

		~shared_string();

		game::fox::SharedString* get_instance();

		operator game::fox::SharedString*();

	private:
		game::fox::SharedString instance_{};

	};
}
