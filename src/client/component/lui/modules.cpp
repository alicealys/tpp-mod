#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "modules.hpp"
#include "main.hpp"

namespace lui::modules
{
	namespace
	{
		bool post_initialization = false;
	}

	utils::concurrency::container<std::vector<std::unique_ptr<lui_module>>> modules_container;

	lui_module::lui_module(const std::string& path, const std::int32_t priority)
		: path_(path), priority_(priority)
	{
		this->reload_script();

		if (post_initialization)
		{
			const auto lock = utils::lua::acquire_lock();
			this->reload_ui(lock->get_lua());
		}
	}

	void lui_module::reload_script()
	{
		this->script_.reset();
		this->script_ = script_ptr::create(this->path_);
	}

	void lui_module::reload_ui(game::fox::Lua* lua)
	{
		this->root_.reset();

		this->root_ = ui_element::create();
		this->root_->set_id("UIRoot");

		element_state_t state{};
		state.position.anchor = ANCHOR_ALL;
		this->root_->register_animation_state("default", state);
		this->root_->animate_to_state("default");
	
		game::fox::LuaPushEntity(lua->state, this->root_.get());
		if (this->script_->call_func("OnStart", lua, 1, 0) == 0x84E89014)
		{
			console::error("[LUI] error starting module \"%s\"\n", this->path_.data());
		}
	}

	void lui_module::run_frame(game::fox::Lua* lua)
	{
		game::fox::LuaPushEntity(lua->state, this->root_.get());
		if (this->script_->call_func("OnFrame", lua, 1, 0) == 0x84E89014)
		{
			console::error("[LUI] error updating module \"%s\"\n", this->path_.data());
		}
	}

	void lui_module::draw_root()
	{
		if (this->root_ == nullptr)
		{
			return;
		}

		this->initialize();

		draw_info_t draw_info{};
		draw_info.rect.left = 0.f;
		draw_info.rect.top = 0.f;
		draw_info.rect.right = 1280.f;
		draw_info.rect.bottom = 720.f;
		draw_info.alpha = 1.f;
		draw_info.perspective.params[0] = 1.f;
		draw_info.perspective.params[1] = 0.f;
		draw_info.perspective.params[2] = 0.f;
		draw_info.perspective.params[3] = 0.f;
		draw_info.perspective.params[4] = 0.f;
		draw_info.renderer = this->renderer_.get();

		this->root_->draw(draw_info);
	}

	void lui_module::initialize()
	{
		if (this->renderer_ != nullptr)
		{
			return;
		}

		this->renderer_ = std::make_unique<renderer>();
		this->renderer_->initialize(this->priority_);
	}

	void lui_module::stop()
	{
		this->root_.reset();
		this->renderer_->end();
	}

	ui_element_ptr& lui_module::get_root()
	{
		return this->root_;
	}

	std::int32_t lui_module::get_priority() const
	{
		return this->priority_;
	}

	void register_module(const std::string& path, const std::int32_t priority)
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			list.emplace_back(std::make_unique<lui_module>(path, priority));

			std::sort(list.begin(), list.end(), [](const std::unique_ptr<lui_module>& a, const std::unique_ptr<lui_module>& b)
			{
				return a->get_priority() > b->get_priority();
			});
		});
	}

	void reload_scripts()
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				module->reload_script();
			}
		});
	}

	void reload_ui(game::fox::Lua* lua)
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				module->reload_ui(lua);
			}
		});
	}

	void run_frame(game::fox::Lua* lua)
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				module->run_frame(lua);
				module->draw_root();
			}
		});
	}

	void initialize()
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				module->initialize();
			}
		});

		post_initialization = true;
	}

	void stop()
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			for (auto& module : list)
			{
				module->stop();
			}
		});
	}

	void clear()
	{
		modules_container.access([&](std::vector<std::unique_ptr<lui_module>>& list)
		{
			list.clear();
		});
	}
}
