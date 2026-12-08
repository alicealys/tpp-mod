#include <std_include.hpp>

#include "game/game.hpp"

#include "loader/component_loader.hpp"

#include "shared_string.hpp"

namespace utils::fox
{
	shared_string::shared_string(const char* str)
	{
		game::fox::SharedString_::SharedString_(&this->instance_, str);
	}

	shared_string::shared_string(const std::string& str) : shared_string(str.data())
	{
	}

	shared_string::~shared_string()
	{
		game::fox::SharedString_::SharedString__destructor(&this->instance_);
	}

	game::fox::SharedString* shared_string::get_instance()
	{
		return &this->instance_;
	}

	shared_string::operator game::fox::SharedString* ()
	{
		return &this->instance_;
	}
}

