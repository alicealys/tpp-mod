#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "main.hpp"

#include "utils/entity.hpp"
#include "utils/script.hpp"

#include "types/uix_utility.hpp"
#include "types/window_interface.hpp"
#include "types/window.hpp"
#include "types/layout_component.hpp"
#include "types/layout.hpp"
#include "types/model.hpp"
#include "types/model_node.hpp"
#include "types/model_node_common.hpp"
#include "types/model_node_null.hpp"
#include "types/model_node_mesh.hpp"
#include "types/model_node_text.hpp"
#include "types/model_node_stencil.hpp"
#include "types/model_node_line.hpp"

#include "component/command.hpp"
#include "component/scheduler.hpp"
#include "component/lightuserdata.hpp"

namespace uix
{
	void bind_lua(game::fox::Lua* lua)
	{
		if (game::environment::is_dedi())
		{
			return;
		}

		uix_utility::export_scripts(lua);
		window_interface::export_scripts(lua);
		window::export_scripts(lua);
		layout_component::export_scripts(lua);
		layout::export_scripts(lua);
		model::export_scripts(lua);
		model_node::export_scripts(lua);
		model_node_common::export_scripts(lua);
		model_node_null::export_scripts(lua);
		model_node_mesh::export_scripts(lua);
		model_node_text::export_scripts(lua);
		model_node_stencil::export_scripts(lua);
		model_node_line::export_scripts(lua);
	}

	class component final : public component_interface
	{
	public:
		bool is_supported()
		{
			return !game::environment::is_dedi();
		}

		void pre_load() override
		{
			uix_utility::initialize();
			window_interface::initialize();
			window::initialize();
			layout_component::initialize();
			layout::initialize();
			model::initialize();
			model_node::initialize();
			model_node_common::initialize();
			model_node_null::initialize();
			model_node_mesh::initialize();
			model_node_text::initialize();
			model_node_stencil::initialize();
			model_node_line::initialize();
		}
	};
}

REGISTER_COMPONENT(uix::component)
