#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "mission.hpp"

#include "game/game.hpp"

#include <utils/hook.hpp>

namespace mission
{
	namespace
	{
		std::vector<std::function<void()>> on_initialize_callbacks;

		void mission_block_activate_stub(void* a1, void* a2)
		{
			utils::hook::invoke<void>(SELECT_VALUE(0x14006CFB0, 0x14006D760, 0x0, 0x0), a1, a2);

			for (const auto& callback : on_initialize_callbacks)
			{
				callback();
			}
		}
	}

	void on_initialize(const std::function<void()>& callback)
	{
		on_initialize_callbacks.emplace_back(callback);
	}

	class component final : public component_interface
	{
	public:
		void pre_load() override
		{
			utils::hook::call(SELECT_VALUE(0x140A1E59C, 0x1407493D7, 0x0, 0x0), mission_block_activate_stub);
		}
	};
}

REGISTER_COMPONENT(mission::component)
