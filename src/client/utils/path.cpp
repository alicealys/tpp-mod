#include <std_include.hpp>

#include "game/game.hpp"

#include "loader/component_loader.hpp"

#include "path.hpp"

namespace utils::fox
{
	path::path(const char* str)
	{
		game::fox::KernelString kernel_string{};
		game::fox::KernelString_::KernelString_(&kernel_string, str);
		const auto _0 = gsl::finally([&]
		{
			game::fox::KernelString_::KernelString__destructor(&kernel_string);
		});

		game::fox::Path_::CInitWithString(&this->instance_, &kernel_string);
	}

	path::path(const std::string& str) : path(str.data())
	{
	}

	path::~path()
	{
		game::fox::Path_::Path__destructor(&this->instance_);
	}

	game::fox::Path* path::get_instance()
	{
		return &this->instance_;
	}

	path::operator game::fox::Path* ()
	{
		return &this->instance_;
	}
}

