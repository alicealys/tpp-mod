#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "scheduler.hpp"
#include "game/game.hpp"

#include <utils/thread.hpp>
#include <utils/hook.hpp>
#include <utils/concurrency.hpp>

namespace scheduler
{
	std::chrono::steady_clock::time_point main_frame_begin;

	namespace
	{
		utils::hook::detour core_framework_enter_frame_hook;
		utils::hook::detour core_framework_quit_hook;
		utils::hook::detour net_daemon_update_hook;
		utils::hook::detour nt_daemon_update_first_hook;

		struct task
		{
			std::function<bool()> handler{};
			std::chrono::milliseconds interval{};
			std::chrono::high_resolution_clock::time_point last_call{};
		};

		using task_list = std::vector<task>;

		class task_pipeline
		{
		public:
			void add(task&& task)
			{
				new_callbacks_.access([&task](task_list& tasks)
				{
					tasks.emplace_back(std::move(task));
				});
			}

			void execute()
			{
				callbacks_.access([&](task_list& tasks)
				{
					this->merge_callbacks(tasks);

					for (auto i = tasks.begin(); i != tasks.end();)
					{
						const auto now = std::chrono::high_resolution_clock::now();
						const auto diff = now - i->last_call;

						if (diff < i->interval)
						{
							++i;
							continue;
						}

						i->last_call = now;

						const auto res = i->handler();
						if (res == cond_end)
						{
							i = tasks.erase(i);
						}
						else
						{
							++i;
						}
					}
				});
			}

		private:
			utils::concurrency::container<task_list> new_callbacks_;
			utils::concurrency::container<task_list, std::recursive_mutex> callbacks_;

			void merge_callbacks(task_list& tasks)
			{
				new_callbacks_.access([&](task_list& new_tasks)
				{
					tasks.insert(tasks.end(), std::move_iterator<task_list::iterator>(new_tasks.begin()), std::move_iterator<task_list::iterator>(new_tasks.end()));
					new_tasks = {};
				});
			}
		};

		volatile bool kill = false;
		std::thread thread;
		task_pipeline pipelines[pipeline::count];

		void execute(const pipeline type)
		{
			assert(type >= 0 && type < pipeline::count);
			pipelines[type].execute();
		}

		void core_framework_enter_frame_stub(void* a1, void* a2)
		{
			main_frame_begin = std::chrono::steady_clock::now();
			core_framework_enter_frame_hook.invoke<void>(a1, a2);
			execute(main);
		}

		void core_framework_quit_stub(void* a1)
		{
			component_loader::game_shutdown();
			core_framework_quit_hook.invoke<void>(a1);
		}

		void net_daemon_update_stub(void* a1)
		{
			net_daemon_update_hook.invoke<void>(a1);
			execute(net);
		}

		void nt_daemon_update_first_stub()
		{
			nt_daemon_update_first_hook.invoke<void>();
			execute(session);
		}
	}

	void schedule(const std::function<bool()>& callback, const pipeline type,
	              const std::chrono::milliseconds delay)
	{
		assert(type >= 0 && type < pipeline::count);

		task task;
		task.handler = callback;
		task.interval = delay;
		task.last_call = std::chrono::high_resolution_clock::now();

		pipelines[type].add(std::move(task));
	}

	void loop(const std::function<void()>& callback, const pipeline type,
	          const std::chrono::milliseconds delay)
	{
		schedule([callback]()
		{
			callback();
			return cond_continue;
		}, type, delay);
	}

	void once(const std::function<void()>& callback, const pipeline type,
	          const std::chrono::milliseconds delay)
	{
		schedule([callback]()
		{
			callback();
			return cond_end;
		}, type, delay);
	}

	class component final : public component_interface
	{
	public:
		void pre_load() override
		{
			thread = utils::thread::create_named_thread("Async Scheduler", []()
			{
				while (!kill)
				{
					execute(pipeline::async);
					std::this_thread::sleep_for(10ms);
				}
			});
		}

		void start() override
		{
			core_framework_enter_frame_hook.create(SELECT_VALUE(0x14007F840, 0x140080AF0, 0x0, 0x0), core_framework_enter_frame_stub);
			core_framework_quit_hook.create(SELECT_VALUE(0x14001FF30, 0x14001FED0, 0x0, 0x0), core_framework_quit_stub);
			net_daemon_update_hook.create(SELECT_VALUE(0x1407DED50, 0x14057C3B0, 0x0, 0x0), net_daemon_update_stub);
			nt_daemon_update_first_hook.create(SELECT_VALUE(0x141CEEF00, 0x140C5B090, 0x0, 0x0), nt_daemon_update_first_stub);
		}

		void end() override
		{
			kill = true;
			if (thread.joinable())
			{
				thread.join();
			}
		}
	};
}

REGISTER_COMPONENT(scheduler::component)
