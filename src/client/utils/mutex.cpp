#include <std_include.hpp>

#include "mutex.hpp"

namespace utils::fox
{
	scoped_spin_lock::scoped_spin_lock(game::fox::Mutex* mutex)
	{
		this->mutex_ = mutex;
		auto result = 0;
		game::fox::Mutex_::SpinLock(this->mutex_, &result);
	}

	scoped_spin_lock::scoped_spin_lock(game::fox::Mutex& mutex)
		: scoped_spin_lock(&mutex)
	{
	}

	scoped_spin_lock::~scoped_spin_lock()
	{
		auto result = 0;
		game::fox::Mutex_::Unlock(this->mutex_, &result);
		this->mutex_ = nullptr;
	}
}

