#include <std_include.hpp>

#include "../main.hpp"

#include "layout_component.hpp"
#include "layout.hpp"

namespace uix::layout
{
	namespace
	{
		game::fox::ui::Layout* get_layout(game::fox::ui::Layout* layout, game::fox::StringId id)
		{
			for (auto i = 0u; i < layout->layouts.size; i++)
			{
				if (layout->layouts.array[i] != nullptr && layout->layouts.array[i]->id == id.f.l)
				{
					return layout->layouts.array[i];
				}
			}

			return nullptr;
		}

		game::fox::ui::Model* get_model(game::fox::ui::Layout* layout, game::fox::StringId id)
		{
			for (auto i = 0u; i < layout->models.size; i++)
			{
				if (layout->models.array[i] != nullptr && layout->models.array[i]->id == id.f.l)
				{
					return layout->models.array[i];
				}
			}

			return nullptr;
		}

		utils::lua::value get_models(game::fox::ui::Layout* layout, game::lua::lua_State* state)
		{
			const auto table = utils::lua::table::create(state);

			for (auto i = 0u; i < layout->models.size; i++)
			{
				table.set(i + 1, layout->models.array[i]);
			}

			return table;
		}

		utils::lua::value get_layouts(game::fox::ui::Layout* layout, game::lua::lua_State* state)
		{
			const auto table = utils::lua::table::create(state);

			for (auto i = 0u; i < layout->layouts.size; i++)
			{
				table.set(i + 1, layout->layouts.array[i]);
			}

			return table;
		}

		std::uint32_t get_layout_count(game::fox::ui::Layout* layout)
		{
			return layout->layouts.size;
		}

		game::fox::ui::Layout* get_layout_by_index(game::fox::ui::Layout* layout, const std::uint32_t index)
		{
			if (index >= layout->layouts.size)
			{
				return nullptr;
			}

			return layout->layouts.array[index];
		}

		std::uint32_t get_model_count(game::fox::ui::Layout* layout)
		{
			return layout->models.size;
		}

		game::fox::ui::Model* get_model_by_index(game::fox::ui::Layout* layout, const std::uint32_t index)
		{
			if (index >= layout->models.size)
			{
				return nullptr;
			}

			return layout->models.array[index];
		}

	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::Layout>("fox::ui::Layout*", 
			SELECT_VALUE(0x1425438A0, 0x1419ABC90, 0x0, 0x0));
	}

	void initialize()
	{
		const auto info = get_class_info();
		info->set_super(layout_component::get_class_info());

		info->register_dynamic_property("models", get_models);
		info->register_dynamic_property("layouts", get_layouts);

		info->register_method("GetLayout", get_layout);
		info->register_method("GetLayoutCount", get_layout_count);
		info->register_method("GetLayoutByIndex", get_layout_by_index);
		info->register_method("GetModel", get_model);
		info->register_method("GetModelCount", get_model_count);
		info->register_method("GetModelByIndex", get_model_by_index);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
