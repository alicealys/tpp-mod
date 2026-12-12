#include <std_include.hpp>

#include "../main.hpp"

#include "model_node.hpp"

namespace uix::model_node
{
	namespace
	{
		void set_color(game::fox::ui::ModelNode* node, game::fox::Color* color)
		{
			node->color.values[0] = color->values[0];
			node->color.values[1] = color->values[1];
			node->color.values[2] = color->values[2];
			node->color.values[3] = color->values[3];
		}

		void set_visible(game::fox::ui::ModelNode* node, bool visible)
		{
			if (visible)
			{
				node->flags |= 1;
			}
			else
			{
				node->flags &= ~1;
			}
		}

		void set_scale(game::fox::ui::ModelNode* node, const utils::lua::value& scale)
		{
			if (scale.is<game::Vectormath::Aos::Vector3>())
			{
				const auto vec = scale.as<game::Vectormath::Aos::Vector3*>();
				node->scale.values[0] = vec->values[0];
				node->scale.values[1] = vec->values[1];
				node->scale.values[2] = vec->values[2];
			}
			else if (scale.is<float>())
			{
				const auto scalar = scale.as<float>();
				node->scale.values[0] = scalar;
				node->scale.values[1] = scalar;
				node->scale.values[2] = scalar;
			}
		}

		game::fox::Color* get_color(game::fox::ui::ModelNode* node)
		{
			return &node->color;
		}

		bool get_visible(game::fox::ui::ModelNode* node)
		{
			return (node->flags & 1) != 0;
		}

		game::Vectormath::Aos::Vector3* get_scale(game::fox::ui::ModelNode* node)
		{
			return &node->scale;
		}
	}

	lightuserdata::class_info* get_class_info()
	{
		return lightuserdata::class_info::register_info<game::fox::ui::ModelNode>("fox::ui::ModelNode*", 
			SELECT_VALUE(0x14250B5A8, 0x14196B418, 0x0, 0x0));
	}

	void initialize()
	{
		const auto class_info = get_class_info();

		class_info->set_virtual(true);

		class_info->register_method("SetColor", set_color);
		class_info->register_method("SetVisible", set_visible);
		class_info->register_method("SetScale", set_scale);
		class_info->register_method("GetColor", get_color);
		class_info->register_method("GetVisible", get_visible);
		class_info->register_method("GetScale", get_scale);
	}

	void export_scripts(game::fox::Lua* lua)
	{

	}
}
