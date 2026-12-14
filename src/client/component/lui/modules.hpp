#pragma once

#include "types/ui_element.hpp"
#include "renderer.hpp"
#include "utils/script.hpp"

#include <utils/concurrency.hpp>

namespace lui::modules
{
	using script_ptr = ::utils::fox::entity_ptr<::utils::fox::script>;

	class lui_module
	{
	public:
		lui_module(const std::string& path, const std::int32_t priority);

		lui_module(const lui_module&) = delete;
		lui_module(lui_module&&) = delete;

		lui_module& operator=(const lui_module&) = delete;
		lui_module& operator=(lui_module&&) = delete;

		void initialize();
		void stop();
		void draw_root();
		void reload_script();
		void reload_ui(game::fox::Lua* lua);
		void run_frame(game::fox::Lua* lua);

		ui_element_ptr& get_root();
		std::int32_t get_priority() const;

	private:
		std::string path_{};
		std::int32_t priority_{};
		script_ptr script_;
		ui_element_ptr root_;
		std::unique_ptr<renderer> renderer_;

	};

	void register_module(const std::string& path, const std::int32_t priority = ::renderer::priority_topmost + 1);

	void reload_scripts();
	void reload_ui(game::fox::Lua* lua);
	void run_frame(game::fox::Lua* lua);
	void initialize();
	void stop();
	void clear();

	extern ::utils::concurrency::container<std::vector<std::unique_ptr<lui_module>>> modules_container;

	template <typename F>
	void access(F&& accessor)
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				if (accessor(module))
				{
					break;
				}
			}
		});
	}
}
