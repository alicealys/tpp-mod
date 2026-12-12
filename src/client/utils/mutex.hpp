#pragma once

#include "game/game.hpp"

namespace utils::fox
{
	class scoped_spin_lock
	{
	public:
		scoped_spin_lock(game::fox::Mutex* mutex);
		scoped_spin_lock(game::fox::Mutex& mutex);
		~scoped_spin_lock();

		scoped_spin_lock(const scoped_spin_lock&) = delete;
		scoped_spin_lock(scoped_spin_lock&&) = delete;

		scoped_spin_lock& operator=(const scoped_spin_lock&) = delete;
		scoped_spin_lock& operator=(scoped_spin_lock&&) = delete;

	private:
		game::fox::Mutex* mutex_{};

	};
}
