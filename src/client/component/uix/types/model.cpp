#include <std_include.hpp>

#include "../main.hpp"

#include "layout_component.hpp"
#include "model.hpp"

namespace uix::model
{
	namespace
	{
		utils::lua::value get_model_nodes(game::fox::ui::Model* model, game::lua::lua_State* state)
		{
			const auto table = utils::lua::table::create(state);

			for (auto i = 0u; i < model->modelNodes.size; i++)
			{
				table.set(i + 1, model->modelNodes.array[i]);
			}

			return table;
		}

		std::uint32_t get_model_node_count(game::fox::ui::Model* model)
		{
			return model->modelNodes.size;
		}

		game::fox::ui::ModelNodeCommon* get_model_node(game::fox::ui::Model* model, const game::fox::StringId id)
		{
			for (auto i = 0u; i < model->modelNodes.size; i++)
			{
				if (model->modelNodes.array[i] != nullptr && model->modelNodes.array[i]->id == id.f.l)
				{
					return model->modelNodes.array[i];
				}
			}

			return nullptr;
		}

		game::fox::ui::ModelNodeCommon* get_model_node_by_index(game::fox::ui::Model* model, const std::uint32_t index)
		{
			if (index >= model->modelNodes.size)
			{
				return nullptr;
			}

			return model->modelNodes.array[index];
		}
	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::Model>("fox::ui::Model*", 
			SELECT_VALUE(0x142546380, 0x1419AE7B0, 0x0, 0x0));
	}

	void initialize()
	{
		const auto class_info = get_class_info();
		class_info->set_super(layout_component::get_class_info());

		class_info->register_dynamic_property("modelNodes", get_model_nodes);

		class_info->register_method("GetModelNode", get_model_node);
		class_info->register_method("GetModelNodeCount", get_model_node_count);
		class_info->register_method("GetModelNodeByIndex", get_model_node_by_index);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
