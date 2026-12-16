#include <std_include.hpp>

#include "ui_element.hpp"

#include "../main.hpp"
#include "../input.hpp"
#include "../utils.hpp"

namespace lui
{
	std::int32_t get_current_msec()
	{
		const auto now = std::chrono::steady_clock::now();
		return static_cast<std::int32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
	}
	
	bool is_in_rect(const rect_t& rect, const float x, const float y)
	{
		return x > rect.left && x < rect.right && y > rect.top && y < rect.bottom;
	}

	event_t::event_t(const std::string& name)
	{
		this->name = name;
	}

#ifdef DEBUG
	auto total_elems = 0;
	auto total_refs = 0;
#endif

	ui_element_ref* ui_element_ref::create(ui_element* element)
	{
#ifdef DEBUG
		console::debug("+ create reference (%i)\n", ++total_refs);
#endif

		const auto ref = new ui_element_ref();
		ref->pointer = element;
		ref->ref_count = 1;
		return ref;
	}

	void ui_element_ref::add_ref()
	{
		this->ref_count++;
	}

	void ui_element_ref::remove_ref()
	{
		if (--this->ref_count <= 0)
		{
#ifdef DEBUG
			console::debug("- delete reference (%i)\n", --total_refs);
#endif
			delete this;
		}
	}

	element_state_t::element_state_t()
	{
		this->position = {};
		this->position.perspective.params[0] = 1.f;
		this->position.perspective.params[1] = 0.f;
		this->position.perspective.params[2] = 0.f;
		this->position.perspective.params[3] = 0.f;
		this->position.perspective.params[4] = 0.f;
		this->position.origin[0] = 0.f;
		this->position.origin[1] = 0.f;
		this->position.origin[2] = 0.f;
		this->width = 0.f;
		this->height = 0.f;
		this->color.r = 1.f;
		this->color.g = 1.f;
		this->color.b = 1.f;
		this->color.a = 1.f;
	}

	ui_element::ui_element()
	{
		this->reference_ = ui_element_ref::create(this);
		this->id_ = "UIElement";
		this->type_ = UI_ELEMENT;
#ifdef DEBUG
		console::debug("+ create ui element (%i)\n", ++total_elems);
#endif
	}

	ui_element::~ui_element()
	{
#ifdef DEBUG
		console::debug("- delete ui element (%i, %s)\n", --total_elems, this->id_.data());
#endif
		this->set_parent(nullptr);
		this->children_.clear();

		this->reference_->pointer = nullptr;
		this->reference_->remove_ref();
		this->reference_ = nullptr;
	}

	void ui_element::destroy()
	{
		delete this;
	}

	game::fox::EntityInfo* ui_element::get_entity_info()
	{
		return ui_element::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_element::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_element>("LUI", "UIElement", [](game::fox::EntityInfo* entity_info)
		{
		});
	}

	void ui_element::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_element::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_element::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetId", &ui_element::l_get_id);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetId", &ui_element::l_set_id);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetFirstChild", &ui_element::l_get_first_child);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetLastChild", &ui_element::l_get_last_child);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetAllChildren", &ui_element::l_get_all_children);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetFirstDescendantById", &ui_element::l_get_first_descendant_by_id);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "AddElement", &ui_element::l_add_element);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RemoveElement", &ui_element::l_remove_element);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RemoveAllChildren", &ui_element::l_remove_all_children);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Close", &ui_element::l_close);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RegisterAnimationState", &ui_element::l_register_animation_state);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "AnimateToState", &ui_element::l_animate_to_state);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetHandleMouse", &ui_element::l_set_handle_mouse);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetHandleMouseMove", &ui_element::l_set_handle_mouse_move);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetHandleKeys", &ui_element::l_set_handle_keys);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetMouseBlocking", &ui_element::l_set_mouse_blocking);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetNeedsKeyCatcher", &ui_element::l_set_needs_key_catcher);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetDisplay", &ui_element::l_set_display);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "IsMouseIn", &ui_element::l_is_mouse_in);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "MakeDraggable", &ui_element::l_make_draggable);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetRect", &ui_element::l_get_rect);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetRect", &ui_element::l_set_rect);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "RegisterEventHandler", &ui_element::l_register_event_handler);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "DispatchEvent", &ui_element::l_dispatch_event);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetHideFlag", &ui_element::l_set_hide_flag);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "UnsetHideFlag", &ui_element::l_unset_hide_flag);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetUnhideFlag", &ui_element::l_set_unhide_flag);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "UnsetUnhideFlag", &ui_element::l_unset_unhide_flag);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetUseCameraInertia", &ui_element::l_set_use_camera_inertia);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetUseWorldCoords", &ui_element::l_set_use_world_coords);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetOrigin", &ui_element::l_set_origin);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetRotation", &ui_element::l_set_rotation);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "GetMetadata", &ui_element::l_get_metadata);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetMetadata", &ui_element::l_set_metadata);
	}

	void ui_element::track()
	{

	}

	void ui_element::draw_internal(const draw_info_t& draw_info) const
	{

	}

	void ui_element::draw(const draw_info_t& parent_draw_info)
	{
		this->delete_removed_children();
		this->run_queued_events();

		if (!this->is_displayed())
		{
			return;
		}

		this->update();

		draw_info_t draw_info{};
		draw_info.renderer = parent_draw_info.renderer;
		draw_info.alpha = this->animation_state_.current_state.color.a * parent_draw_info.alpha;
		draw_info.rotation[0] = this->animation_state_.current_state.position.rotation[0] + parent_draw_info.rotation[0];
		draw_info.rotation[1] = this->animation_state_.current_state.position.rotation[1] + parent_draw_info.rotation[1];
		draw_info.rotation[2] = this->animation_state_.current_state.position.rotation[2] + parent_draw_info.rotation[2];
		draw_info.origin[0] = this->animation_state_.current_state.position.origin[0] + parent_draw_info.origin[0];
		draw_info.origin[1] = this->animation_state_.current_state.position.origin[1] + parent_draw_info.origin[1];
		draw_info.origin[2] = this->animation_state_.current_state.position.origin[2] + parent_draw_info.origin[2];
		draw_info.use_world_coords = this->display_options_.use_world_coords || parent_draw_info.use_world_coords;

		draw_info.perspective.params[0] = this->animation_state_.current_state.position.perspective.params[0] * parent_draw_info.perspective.params[0];
		draw_info.perspective.params[1] = this->animation_state_.current_state.position.perspective.params[1] + parent_draw_info.perspective.params[1];
		draw_info.perspective.params[2] = this->animation_state_.current_state.position.perspective.params[2] + parent_draw_info.perspective.params[2];
		draw_info.perspective.params[3] = this->animation_state_.current_state.position.perspective.params[3] + parent_draw_info.perspective.params[3];
		draw_info.perspective.params[4] = this->animation_state_.current_state.position.perspective.params[4] + parent_draw_info.perspective.params[4];

		if (draw_info.perspective.params[0] < 0.f)
		{
			draw_info.perspective.params[0] = 1.f;
		}

		this->calculate_rect(parent_draw_info.rect, draw_info.rect);

		if (this->display_options_.use_camera_inertia && !this->set_camera_inertia_translation(draw_info.rect))
		{
			return;
		}

		this->client_rect_ = draw_info.rect;
		this->client_rect_.left += draw_info.origin[0];
		this->client_rect_.right += draw_info.origin[0];
		this->client_rect_.top += draw_info.origin[1];
		this->client_rect_.bottom += draw_info.origin[1];

		this->draw_internal(draw_info);

		for (auto& child : this->children_)
		{
			child->draw(draw_info);
		}
	}

	void ui_element::add_child(ui_element_ptr child)
	{
		if (child.get() == this || child->get_parent() != nullptr)
		{
			return;
		}

		child->set_parent(this);
		this->children_.emplace_back(child);
	}

	void ui_element::remove_child(ui_element_ptr child)
	{
		if (child.get() == this || child->parent_ != this->reference_)
		{
			return;
		}

		child->set_parent(nullptr);
	}

	void ui_element::remove_all_children()
	{
		for (auto& child : this->children_)
		{
			this->remove_child(child);
		}
	}

	void ui_element::close(bool recurse)
	{
		if (recurse)
		{
			for (auto& child : this->children_)
			{
				child->close();
			}
		}

		this->set_parent(nullptr);
		this->event_handlers_.clear();
		this->event_queue_.clear();
		this->children_.clear();
		this->metadata = {};
	}

	ui_element_ptr ui_element::get_first_child()
	{
		if (this->children_.empty())
		{
			return nullptr;
		}

		return this->children_.front();
	}
	
	std::list<ui_element_ptr>& ui_element::get_all_children()
	{
		return this->children_;
	}

	ui_element_ptr ui_element::get_last_child()
	{
		if (this->children_.empty())
		{
			return nullptr;
		}

		return this->children_.back();
	}

	void ui_element::delete_removed_children()
	{
		for (auto i = this->children_.begin(); i != this->children_.end(); )
		{
			if (i->get()->get_parent() != this)
			{
				i = this->children_.erase(i);
			}
			else
			{
				++i;
			}
		}
	}

	void ui_element::register_animation_state(const std::string& name, const element_state_t& state)
	{
		this->states_[name] = state;
	}

	bool ui_element::animate_to_state(const std::string& name, const std::int32_t duration, const std::uint32_t mode)
	{
		const auto iter = this->states_.find(name);
		if (iter == this->states_.end())
		{
			return false;
		}

		this->animation_sequence_ = {};
		this->animate_to_state_internal(iter->second, duration, mode);
		this->update_animation_state();
		return true;
	}

	void ui_element::animate_to_state_internal(const element_state_t& state, const std::int32_t duration, const std::uint32_t mode)
	{
		this->animation_state_.start_state = this->animation_state_.current_state;
		this->animation_state_.end_state = state;

		this->animation_state_.begin = get_current_msec();
		this->animation_state_.duration = duration;
		this->animation_state_.mode = mode;
	}

	void ui_element::update()
	{
		if (this->input_state_.needs_key_catcher)
		{
			input::set_key_catcher();
		}

		this->update_animation_state();
	}

	void ui_element::update_animation_state()
	{
		const auto now = get_current_msec();
		auto diff_msec = now - this->animation_state_.begin;

		switch (this->animation_state_.mode)
		{
		case animate_mode_repeat:
			diff_msec %= this->animation_state_.duration;
			break;
		case animate_mode_loop:
		{
			const auto times_over = diff_msec / this->animation_state_.duration;
			const auto mod = diff_msec % this->animation_state_.duration;
			if ((times_over & 1) != 0)
			{
				diff_msec = this->animation_state_.duration - mod;
			}
			else
			{
				diff_msec = mod;
			}
			break;
		}
		}

		auto percent = this->animation_state_.duration > 0
			? std::min(1.f, static_cast<float>(diff_msec) / static_cast<float>(this->animation_state_.duration))
			: 1.f;

#define GET_SAMPLE(__name__) \
		this->animation_state_.current_state.__name__ = \
			this->animation_state_.start_state.__name__ + percent * (this->animation_state_.end_state.__name__ - this->animation_state_.start_state.__name__); \

		GET_SAMPLE(color.r);
		GET_SAMPLE(color.g);
		GET_SAMPLE(color.b);
		GET_SAMPLE(color.a);
		GET_SAMPLE(position.rect.top);
		GET_SAMPLE(position.rect.left);
		GET_SAMPLE(position.rect.left);
		GET_SAMPLE(position.rect.right);
		GET_SAMPLE(position.rect.bottom);
		GET_SAMPLE(position.rotation[0]);
		GET_SAMPLE(position.rotation[1]);
		GET_SAMPLE(position.rotation[2]);
		GET_SAMPLE(position.perspective.params[0]);
		GET_SAMPLE(position.perspective.params[1]);
		GET_SAMPLE(position.perspective.params[2]);
		GET_SAMPLE(position.perspective.params[3]);
		GET_SAMPLE(position.perspective.params[4]);
		GET_SAMPLE(position.origin[0]);
		GET_SAMPLE(position.origin[1]);
		GET_SAMPLE(position.origin[2]);
		GET_SAMPLE(width);
		GET_SAMPLE(height);

		if (percent >= 1.f)
		{
			this->animation_state_.current_state.position.anchor = this->animation_state_.end_state.position.anchor;
			this->animation_state_.current_state.position.alignment = this->animation_state_.end_state.position.alignment;
			this->animation_state_.current_state.position.vertical_alignment = this->animation_state_.end_state.position.vertical_alignment;
		}
		else
		{
			this->animation_state_.current_state.position.anchor = this->animation_state_.start_state.position.anchor;
			this->animation_state_.current_state.position.alignment = this->animation_state_.start_state.position.alignment;
			this->animation_state_.current_state.position.vertical_alignment = this->animation_state_.start_state.position.vertical_alignment;
		}

		if (percent >= 1.f)
		{
			this->advance_animation_sequence();
		}
	}

	void ui_element::animate_in_sequence(const std::vector<animation_sequence_t::entry_t>& entries)
	{
		this->animation_sequence_ = {};

		for (auto& entry : entries)
		{
			animation_sequence_t::parsed_entry_t parsed_entry{};
			const auto iter = this->states_.find(entry.state);
			if (iter == this->states_.end())
			{
				continue;
			}

			parsed_entry.state = &iter->second;
			parsed_entry.duration = entry.duration;
			this->animation_sequence_.entries.emplace_back(parsed_entry);
		}

		this->animation_sequence_.current_entry = -1;
		this->advance_animation_sequence();
	}

	void ui_element::advance_animation_sequence()
	{
		if (this->animation_sequence_.entries.empty())
		{
			return;
		}

		const auto next_index = (this->animation_sequence_.current_entry + 1) % this->animation_sequence_.entries.size();
		this->animation_sequence_.current_entry = next_index;
		const auto& entry = this->animation_sequence_.entries[next_index];
		this->animate_to_state_internal(*entry.state, entry.duration, animate_mode_once);
	}

	void ui_element::calculate_rect(const rect_t& parent_rect, rect_t& rect) const
	{
		const auto& current_state = this->animation_state_.current_state;
		const auto& current_pos = current_state.position;

		const bool anchor_left = (current_pos.anchor & ANCHOR_LEFT) != 0;
		const bool anchor_right = (current_pos.anchor & ANCHOR_RIGHT) != 0;
		const bool anchor_top = (current_pos.anchor & ANCHOR_TOP) != 0;
		const bool anchor_bottom = (current_pos.anchor & ANCHOR_BOTTOM) != 0;

		if (anchor_left && anchor_right)
		{
			rect.left = parent_rect.left + current_pos.rect.left;
			rect.right = parent_rect.right - current_pos.rect.right;
		}
		else if (anchor_right)
		{
			rect.right = parent_rect.right - current_pos.rect.right;
			rect.left = rect.right - current_state.width;
		}
		else
		{
			rect.left = parent_rect.left + current_pos.rect.left;
			rect.right = rect.left + current_state.width;
		}

		if (anchor_top && anchor_bottom)
		{
			rect.top = parent_rect.top + current_pos.rect.top;
			rect.bottom = parent_rect.bottom - current_pos.rect.bottom;
		}
		else if (anchor_bottom)
		{
			rect.bottom = parent_rect.bottom - current_pos.rect.bottom;
			rect.top = rect.bottom - current_state.height;
		}
		else
		{
			rect.top = parent_rect.top + current_pos.rect.top;
			rect.bottom = rect.top + current_state.height;
		}
	}

	bool ui_element::set_camera_inertia_translation(rect_t& rect)
	{
		const auto inertia = get_camera_inertia();
		if (inertia == nullptr)
		{
			return false;
		}

		rect.left += inertia->values[0] * this->display_options_.camera_inertia_scale[0];
		rect.top -= inertia->values[1] * this->display_options_.camera_inertia_scale[1];
		rect.right += inertia->values[0] * this->display_options_.camera_inertia_scale[0];
		rect.bottom -= inertia->values[1] * this->display_options_.camera_inertia_scale[1];

		return true;
	}

	void ui_element::get_rect(rect_t& rect)
	{
		rect = this->animation_state_.current_state.position.rect;
	}

	void ui_element::get_client_rect(rect_t& rect)
	{
		rect = this->client_rect_;
	}

	void ui_element::set_rect(const rect_t& rect)
	{
		this->animation_state_.start_state.position.rect = rect;
		this->animation_state_.end_state.position.rect = rect;
	}

	void ui_element::set_color(const float r, const float g, const float b, const float a)
	{
		this->animation_state_.start_state.color.r = r;
		this->animation_state_.start_state.color.g = g;
		this->animation_state_.start_state.color.b = b;
		this->animation_state_.start_state.color.a = a;
		this->animation_state_.end_state.color.r = r;
		this->animation_state_.end_state.color.g = g;
		this->animation_state_.end_state.color.b = b;
		this->animation_state_.end_state.color.a = a;
	}

	bool ui_element::handle_mouse_move(const mouse_move_params_t& params, bool has_target)
	{
		if (!this->is_displayed())
		{
			return false;
		}

		for (auto i = this->children_.rbegin(); i != this->children_.rend(); ++i)
		{
			has_target |= i->get()->handle_mouse_move(params, has_target);
		}

		return has_target || this->handle_mouse_move_internal(params, has_target);
	}

	bool ui_element::handle_mouse_move_internal(const mouse_move_params_t& params, bool has_target)
	{
		if (this->input_state_.handle_mouse_move)
		{
			static event_t event("mousemove");

			event.target = this;
			event.immediate = true;
			event.dispatch_children = false;

			event.params.set("x", params.x);
			event.params.set("y", params.y);
			event.params.set("deltaX", params.delta_x);
			event.params.set("deltaY", params.delta_y);

			this->dispatch_event(event);
		}

		if (!this->input_state_.handle_mouse)
		{
			return false;
		}

		const auto was_in = this->input_state_.was_mouse_in;
		const auto is_in = !has_target && is_in_rect(this->client_rect_, params.x, params.y);
		this->input_state_.was_mouse_in = is_in;

		if (is_in && !was_in)
		{
			static event_t event("mouseenter");
			event.target = this;
			event.immediate = true;
			event.dispatch_children = false;

			this->dispatch_event(event);
		}
		else if (!is_in && was_in)
		{
			static event_t event("mouseleave");
			event.target = this;
			event.immediate = true;
			event.dispatch_children = false;

			this->dispatch_event(event);
		}

		return is_in && this->input_state_.blocking;
	}

	void ui_element::set_mouse_blocking(const bool enabled)
	{
		this->input_state_.blocking = enabled;
	}

	void ui_element::handle_mouse_button(const mouse_button_params_t& params)
	{
		if (!this->display_options_.display)
		{
			return;
		}

		for (auto i = this->children_.rbegin(); i != this->children_.rend(); ++i)
		{
			i->get()->handle_mouse_button(params);
		}

		this->handle_mouse_button_internal(params);
		this->delete_removed_children();
	}

	void ui_element::handle_mouse_button_internal(const mouse_button_params_t& params)
	{
		if (!this->input_state_.handle_mouse)
		{
			return;
		}

		if (params.is_down && this->input_state_.was_mouse_in)
		{
			static event_t event("mousedown");
			event.immediate = true;
			event.name = "mousedown";
			event.target = this;
			event.params.set("button", params.button);

			this->dispatch_event(event);
			this->input_state_.did_mouse_down = true;
		}
		else if (!params.is_down && (this->input_state_.was_mouse_in || this->input_state_.did_mouse_down))
		{
			static event_t event("mouseup");
			event.immediate = true;
			event.target = this;
			event.params.set("button", params.button);

			this->dispatch_event(event);
			this->input_state_.did_mouse_down = false;
		}
	}

	void ui_element::handle_key_event(const key_event_t& params)
	{
		if (!this->is_displayed())
		{
			return;
		}

		for (auto i = this->children_.rbegin(); i != this->children_.rend(); ++i)
		{
			i->get()->handle_key_event(params);
		}

		this->handle_key_event_internal(params);
	}

	void ui_element::handle_key_event_internal(const key_event_t& params)
	{
		if (!this->input_state_.handle_keys)
		{
			return;
		}

		event_t event{};
		event.target = this;
		event.immediate = true;
		event.dispatch_children = false;

		if (params.is_char)
		{
			const auto c = utils::string::normalize_ascii_extended(static_cast<char>(params.key));
			if (utils::string::is_char_text(c))
			{
				event.name = "char";
				event.params.set("char", c);
			}
		}
		else if (params.is_mousewheel)
		{
			event.name = "mousewheel";
			event.params.set("down", params.is_down);
		}
		else
		{
			event.name = params.is_down ? "keydown" : "keyup";
			event.params.set("key", params.key);
		}

		this->dispatch_event(event);
	}

	void ui_element::set_needs_key_catcher(const bool enabled)
	{
		this->input_state_.needs_key_catcher = enabled;
	}

	void ui_element::set_handle_mouse(const bool enabled)
	{
		this->input_state_.handle_mouse = enabled;
	}

	void ui_element::set_handle_mouse_move(const bool enabled)
	{
		this->input_state_.handle_mouse_move = enabled;
	}

	void ui_element::set_handle_keys(const bool enabled)
	{
		this->input_state_.handle_keys = enabled;
	}

	bool ui_element::is_mouse_in() const
	{
		return this->input_state_.was_mouse_in;
	}

	bool ui_element::is_mouse_down() const
	{
		return this->input_state_.did_mouse_down;
	}

	void ui_element::make_draggable(const std::optional<ui_element_ptr>& target_opt)
	{
		this->set_handle_mouse(true);
		this->set_handle_mouse_move(true);
		this->set_needs_key_catcher(true);

		this->register_event_handler("mousemove", [=](ui_element& element, const event_t& event)
		{
			auto target = target_opt.has_value() ? target_opt.value().get() : &element;
			if (!element.is_mouse_down())
			{
				return;
			}

			const auto delta_x = event.params.get<float>("deltaX");
			const auto delta_y = event.params.get<float>("deltaY");

			rect_t rect{};
			target->get_rect(rect);

			rect.left += delta_x;
			rect.top += delta_y;
			rect.right -= delta_x;
			rect.bottom -= delta_y;

			target->set_rect(rect);

			static event_t next_event("drag");
			next_event.target = target;
			next_event.dispatch_children = false;
			next_event.immediate = true;

			next_event.params.set("left", rect.left);
			next_event.params.set("top", rect.top);
			next_event.params.set("right", rect.right);
			next_event.params.set("bottom", rect.bottom);

			target->dispatch_event(next_event);
		});
	}

	void ui_element::dispatch_event(const event_t& event)
	{
		if (!event.immediate)
		{
			this->event_queue_.emplace_back(event);
			return;
		}

		if (event.dispatch_children)
		{
			for (auto i = this->children_.rbegin(); i != this->children_.rend(); ++i)
			{
				i->get()->dispatch_event(event);
			}
		}

		this->dispatch_event_internal(event);
	}

	void ui_element::dispatch_event(const std::string& name, bool immediate, bool dispatch_children)
	{
		static event_t event{};
		event.target = this;
		event.name = name;
		event.immediate = immediate;
		event.dispatch_children = dispatch_children;
		this->dispatch_event(event);
	}

	void ui_element::dispatch_event_internal(const event_t& event)
	{
		const auto handler = this->event_handlers_.find(event.name);
		if (handler == this->event_handlers_.end())
		{
			return;
		}

		try
		{
			handler->second.operator()(*event.target, event);
		}
		catch (const std::exception& e)
		{
			console::error("[LUI] error handling event \"%s\": %s\n", event.name.data(), e.what());
		}
	}

	bool ui_element::is_displayed() const
	{
		return this->display_options_.display && !check_hide_flags(this->display_options_.hide_flags) && 
			check_unhide_flags(this->display_options_.unhide_flags);
	}

	void ui_element::run_queued_events()
	{
		for (auto& event : this->event_queue_)
		{
			event.immediate = true;
			this->dispatch_event(event);
		}

		this->event_queue_.clear();
	}

	void ui_element::register_event_handler(const std::string& name, const event_handler_t& handler)
	{
		this->event_handlers_[name] = handler;
	}

	ui_element_ptr ui_element::get_parent() const
	{
		if (this->parent_ == nullptr)
		{
			return nullptr;
		}

		return this->parent_->pointer;
	}

	void ui_element::set_id(const std::string& id)
	{
		this->id_ = id;
	}

	std::string ui_element::get_id()
	{
		return this->id_;
	}

	ui_element_ptr ui_element::get_first_descendant_by_id(const std::string& id)
	{
		for (auto& child : this->children_)
		{
			if (child->id_ == id)
			{
				return child;
			}
		}

		for (auto& child : this->children_)
		{
			const auto result = child->get_first_descendant_by_id(id);
			if (result != nullptr)
			{
				return result;
			}
		}

		return nullptr;
	}

	void ui_element::get_animation_state(const std::string& name, element_state_t& state, bool& found) const
	{
		const auto iter = this->states_.find(name);
		if (iter != this->states_.end())
		{
			found = true;
			state = iter->second;
		}
		else
		{
			found = false;
		}
	}

	void ui_element::get_current_animation_state(element_state_t& state) const
	{
		state = this->animation_state_.end_state;
	}

	ui_element_type_t ui_element::get_type() const
	{
		return this->type_;
	}

	ui_element_ref* ui_element::get_reference() const
	{
		return this->reference_;
	}

	void ui_element::set_parent(ui_element* parent)
	{
		const auto parent_ref = parent != nullptr ? parent->get_reference() : nullptr;
		if (this->parent_ == parent_ref)
		{
			return;
		}

		if (parent_ref != nullptr)
		{
			parent_ref->add_ref();
		}

		if (this->parent_ != nullptr)
		{
			this->parent_->remove_ref();
		}

		this->parent_ = parent_ref;
	}

	ui_element_ptr ui_element::create()
	{
		auto element = ui_element_ptr::create();
		element->track();
		return element;
	}

	int ui_element::l_create(game::fox::Lua* lua)
	{
		auto element = ui_element_ptr::create();

		if (game::lua::lua_gettop(lua->state) >= 1 && game::lua::lua_type(lua->state, 1) == LUA_TTABLE)
		{
			element_state_t default_state{};

			game::lua::lua_pushvalue(lua->state, 1);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			parse_animation_state(lua->state, default_state);
			element->register_animation_state("default", default_state);
			element->animate_to_state("default");
		}

		push_entity(lua->state, element.get());
		return 1;
	}

	int ui_element::l_get_id(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		game::lua::lua_pushlstring(lua->state, element->id_.data(), static_cast<int>(element->id_.size()));
		return 1;
	}

	int ui_element::l_set_id(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto name = game::lua::lua_tolstring(lua->state, 2, nullptr);

		if (name == nullptr)
		{
			return 0;
		}

		element->id_ = name;
		return 0;
	}

	int ui_element::l_get_first_child(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		push_entity(lua->state, element->get_first_child());
		return 1;
	}

	int ui_element::l_get_last_child(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		push_entity(lua->state, element->get_last_child());
		return 1;
	}

	int ui_element::l_get_all_children(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);

		game::lua::lua_createtable(lua->state, 0, 0);
		auto idx = 1;
		for (auto& child : element->children_)
		{
			game::lua::lua_pushinteger(lua->state, idx++);
			push_entity(lua->state, child.get());
			game::lua::lua_rawset(lua->state, -3);
		}

		return 1;
	}

	int ui_element::l_get_first_descendant_by_id(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto name = game::lua::lua_tolstring(lua->state, 2, nullptr);
		if (name == nullptr)
		{
			return 0;
		}

		push_entity(lua->state, element->get_first_descendant_by_id(name));
		return 1;
	}

	int ui_element::l_add_element(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto child = check_entity<ui_element>(lua->state, 2);

		if (element == child)
		{
			game::lua::luaL_error(lua->state, "AddElement: tried to add element to itself!");
		}

		element->add_child(child);
		return 0;
	}

	int ui_element::l_remove_element(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto child = check_entity<ui_element>(lua->state, 2);
		element->remove_child(child);
		return 0;
	}

	int ui_element::l_remove_all_children(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		element->remove_all_children();
		return 0;
	}

	int ui_element::l_close(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		element->close();
		return 0;
	}

	int ui_element::l_register_animation_state(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 3 ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING ||
			game::lua::lua_type(lua->state, 3) != LUA_TTABLE)
		{
			game::lua::luaL_error(lua->state,
				"RegisterAnimationState: invalid number of arguments - usage RegisterAnimationState(element: UIElement, name: string, state: table)");
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto name = game::lua::lua_tolstring(lua->state, 2, nullptr);

		element_state_t new_state{};
		auto has_this_state = false;
		element->get_animation_state(name, new_state, has_this_state);
		if (!has_this_state)
		{
			element->get_animation_state("default", new_state, has_this_state);
		}

		game::lua::lua_pushvalue(lua->state, 3);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(lua->state, 1);
		});

		parse_animation_state(lua->state, new_state);

		element->register_animation_state(name, new_state);
		return 0;
	}

	int ui_element::l_animate_to_state(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto name = game::lua::lua_tolstring(lua->state, 2, nullptr);

		std::int32_t duration{};
		std::uint32_t mode{};

		if (game::lua::lua_gettop(lua->state) >= 3 && game::lua::lua_type(lua->state, 3) == LUA_TNUMBER)
		{
			duration = game::lua::lua_tointeger(lua->state, 3);
		}

		if (game::lua::lua_gettop(lua->state) >= 4 && game::lua::lua_type(lua->state, 4) == LUA_TNUMBER)
		{
			mode = static_cast<std::uint32_t>(game::lua::lua_tointeger(lua->state, 4));
		}

		if (!element->animate_to_state(name, duration, mode))
		{
			game::lua::luaL_error(lua->state, "AnimateToState: state %s not found", name);
		}

		return 0;
	}

	int ui_element::l_set_handle_mouse(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->set_handle_mouse(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_handle_mouse_move(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->set_handle_mouse_move(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_handle_keys(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->set_handle_keys(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_mouse_blocking(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->set_mouse_blocking(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_needs_key_catcher(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->set_needs_key_catcher(game::lua::lua_toboolean(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_display(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.display = game::lua::lua_toboolean(lua->state, 2);
		return 0;
	}

	int ui_element::l_set_hide_flag(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.hide_flags |= static_cast<std::uint32_t>(game::lua::lua_tointeger(lua->state, 2));
		return 0;
	}

	int ui_element::l_unset_hide_flag(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.hide_flags &= ~static_cast<std::uint32_t>(game::lua::lua_tointeger(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_unhide_flag(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.unhide_flags |= static_cast<std::uint32_t>(game::lua::lua_tointeger(lua->state, 2));
		return 0;
	}

	int ui_element::l_unset_unhide_flag(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.unhide_flags &= ~static_cast<std::uint32_t>(game::lua::lua_tointeger(lua->state, 2));
		return 0;
	}

	int ui_element::l_set_use_camera_inertia(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.use_camera_inertia = game::lua::lua_toboolean(lua->state, 2);

		element->display_options_.camera_inertia_scale[0] = 1.f;
		element->display_options_.camera_inertia_scale[1] = 1.f;
		element->display_options_.camera_inertia_scale[2] = 1.f;

		if (game::lua::lua_gettop(lua->state) >= 3 && game::lua::lua_type(lua->state, 3) == LUA_TNUMBER)
		{
			element->display_options_.camera_inertia_scale[0] = static_cast<float>(game::lua::lua_tonumber(lua->state, 3));
		}

		if (game::lua::lua_gettop(lua->state) >= 4 && game::lua::lua_type(lua->state, 4) == LUA_TNUMBER)
		{
			element->display_options_.camera_inertia_scale[1] = static_cast<float>(game::lua::lua_tonumber(lua->state, 4));
		}
		else
		{
			element->display_options_.camera_inertia_scale[1] = element->display_options_.camera_inertia_scale[0];
		}

		if (game::lua::lua_gettop(lua->state) >= 5 && game::lua::lua_type(lua->state, 5) == LUA_TNUMBER)
		{
			element->display_options_.camera_inertia_scale[2] = static_cast<float>(game::lua::lua_tonumber(lua->state, 5));
		}
		else
		{
			element->display_options_.camera_inertia_scale[2] = element->display_options_.camera_inertia_scale[1];
		}

		return 0;
	}

	int ui_element::l_set_use_world_coords(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->display_options_.use_world_coords = game::lua::lua_toboolean(lua->state, 2);
		return 0;
	}

	int ui_element::l_is_mouse_in(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);
		game::lua::lua_pushboolean(lua->state, element->is_mouse_in());
		return 1;
	}

	int ui_element::l_make_draggable(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);

		if (game::lua::lua_gettop(lua->state) >= 2)
		{
			const auto target = check_entity<ui_element>(lua->state, 2);
			element->make_draggable(target);
		}
		else
		{
			element->make_draggable();
		}

		return 0;
	}

	int ui_element::l_get_rect(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);

		rect_t rect{};
		element->get_rect(rect);

		game::lua::lua_createtable(lua->state, 0, 4);

		game::lua::lua_pushstring(lua->state, "left");
		game::lua::lua_pushnumber(lua->state, rect.left);
		game::lua::lua_rawset(lua->state, -3);

		game::lua::lua_pushstring(lua->state, "right");
		game::lua::lua_pushnumber(lua->state, rect.right);
		game::lua::lua_rawset(lua->state, -3);

		game::lua::lua_pushstring(lua->state, "top");
		game::lua::lua_pushnumber(lua->state, rect.top);
		game::lua::lua_rawset(lua->state, -3);

		game::lua::lua_pushstring(lua->state, "bottom");
		game::lua::lua_pushnumber(lua->state, rect.bottom);
		game::lua::lua_rawset(lua->state, -3);

		return 1;
	}

	int ui_element::l_set_rect(game::fox::Lua* lua)
	{
		const auto element = check_entity<ui_element>(lua->state, 1);

		if (game::lua::lua_gettop(lua->state) < 2 || game::lua::lua_type(lua->state, 2) != LUA_TTABLE)
		{
			return 0;
		}

		const auto get_float = [&](float& dest, const char* field)
		{
			game::lua::lua_getfield(lua->state, -1, field);
			const auto _0 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			if (game::lua::lua_type(lua->state, -1) == LUA_TNUMBER)
			{
				dest = static_cast<float>(game::lua::lua_tonumber(lua->state, -1));
			}
		};

		game::lua::lua_pushvalue(lua->state, 2);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(lua->state, 1);
		});

		rect_t rect{};
		get_float(rect.left, "left");
		get_float(rect.right, "right");
		get_float(rect.top, "top");
		get_float(rect.bottom, "bottom");

		element->set_rect(rect);
		return 0;
	}

	int ui_element::l_register_event_handler(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 3 ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING ||
			game::lua::lua_type(lua->state, 3) != LUA_TFUNCTION)
		{
			game::lua::luaL_error(lua->state,
				"RegisterEventHandler: invalid number of arguments"
				" - usage RegisterEventHandler(element: UIElement, event: string, callback: function)");
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto name = game::lua::lua_tolstring(lua->state, 2, nullptr);

		game::lua::lua_pushvalue(lua->state, 3);
		utils::lua::reference callback(lua->state);

		element->register_event_handler(name, [state = lua->state, callback = std::move(callback)](ui_element& element, const event_t& event)
		{
			game::lua::lua_pushinteger(state, callback.get_reference());
			game::lua::lua_rawget(state, LUA_REGISTRYINDEX);

			push_entity(state, &element);

			const auto& param_values = event.params.get_values();
			game::lua::lua_createtable(state, 0, 3 + static_cast<int>(param_values.size()));

			game::lua::lua_pushstring(state, "immediate");
			game::lua::lua_pushboolean(state, event.immediate);
			game::lua::lua_rawset(state, -3);

			game::lua::lua_pushstring(state, "dispatchChildren");
			game::lua::lua_pushboolean(state, event.dispatch_children);
			game::lua::lua_rawset(state, -3);

			game::lua::lua_pushstring(state, "name");
			game::lua::lua_pushlstring(state, event.name.data(), static_cast<int>(event.name.size()));
			game::lua::lua_rawset(state, -3);

			for (auto& [key, value] : param_values)
			{
				game::lua::lua_pushlstring(state, key.data(), static_cast<int>(key.size()));
				switch (value.get_type())
				{
				case object_value::VALUE_TYPE_BOOL:
					game::lua::lua_pushboolean(state, value.as<bool>());
					break;
				case object_value::VALUE_TYPE_INTEGER:
					game::lua::lua_pushinteger(state, value.as<std::int32_t>());
					break;
				case object_value::VALUE_TYPE_FLOAT:
					game::lua::lua_pushnumber(state, value.as<float>());
					break;
				case object_value::VALUE_TYPE_STRING:
				{
					const auto str = value.as<std::string>();
					game::lua::lua_pushlstring(state, str.data(), static_cast<int>(str.size()));
					break;
				}
				default:
				{
					game::lua::lua_pushnil(state);
					break;
				}
				}
				game::lua::lua_rawset(state, -3);
			}

			if (game::lua::lua_pcall(state, 2, 0, 0) != 0)
			{
				const auto error = game::lua::lua_tolstring(state, -1, nullptr);
				console::error("[LUI] error handling event \"%s\": %s\n", event.name.data(), error);
				game_lua_pop(state, 1);
			}
		});

		return 0;
	}

	int ui_element::l_dispatch_event(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 2) != LUA_TTABLE)
		{
			game::lua::luaL_error(lua->state,
				"DispatchEvent: invalid number of arguments - usage DispatchEvent(element: UIElement, event: table)");
		}

		const auto element = check_entity<ui_element>(lua->state, 1);

		event_t event{};
		event.target = element;

		game::lua::lua_pushvalue(lua->state, 2);
		const auto _0 = gsl::finally([&]
		{
			game_lua_pop(lua->state, 1);
		});

		game::lua::lua_pushnil(lua->state);
		while (game::lua::lua_next(lua->state, -2) != 0)
		{
			const auto _1 = gsl::finally([&]
			{
				game_lua_pop(lua->state, 1);
			});

			if (game::lua::lua_type(lua->state, -2) != LUA_TSTRING)
			{
				continue;
			}

			const auto key = game::lua::lua_tolstring(lua->state, -2, nullptr);
			const auto type = game::lua::lua_type(lua->state, -1);

			if (!std::strcmp(key, "name") && type == LUA_TSTRING)
			{
				event.name = game::lua::lua_tolstring(lua->state, -1, nullptr);
			}
			else if (!std::strcmp(key, "dispatchChildren") && type == LUA_TBOOLEAN)
			{
				event.dispatch_children = game::lua::lua_toboolean(lua->state, -1);
			}
			else if (!std::strcmp(key, "immediate") && type == LUA_TBOOLEAN)
			{
				event.immediate = game::lua::lua_toboolean(lua->state, -1);
			}
			else
			{
				switch (type)
				{
				case LUA_TBOOLEAN:
					event.params.set(key, game::lua::lua_toboolean(lua->state, -1));
					break;
				case LUA_TSTRING:
					event.params.set(key, game::lua::lua_tolstring(lua->state, -1, nullptr));
					break;
				case LUA_TNUMBER:
				{
					const auto value = game::lua::lua_tonumber(lua->state, -1);
					if (static_cast<double>(static_cast<std::int32_t>(value)) == value)
					{
						event.params.set(key, static_cast<std::int32_t>(value));
					}
					else if (static_cast<double>(static_cast<std::int64_t>(value)) == value)
					{
						event.params.set(key, static_cast<std::int64_t>(value));
					}
					else
					{
						event.params.set(key, static_cast<float>(value));
					}
					break;
				}
				}
			}
		}

		element->dispatch_event(event);

		return 0;
	}

	int ui_element::l_get_metadata(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state,
				"GetMetdata: invalid number of arguments - usage GetMetdata(element: UIElement, key: string)");
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto key = game::lua::lua_tolstring(lua->state, 2, nullptr);
		const auto entry = element->metadata.get_raw(key);

		if (entry == nullptr)
		{
			game::lua::lua_pushnil(lua->state);
			return 1;
		}

		switch (entry->get_type())
		{
		case object_value::VALUE_TYPE_BOOL:
			game::lua::lua_pushboolean(lua->state, entry->as<bool>());
			return 1;
		case object_value::VALUE_TYPE_INTEGER:
			game::lua::lua_pushinteger(lua->state, entry->as<std::int32_t>());
			return 1;
		case object_value::VALUE_TYPE_FLOAT:
			game::lua::lua_pushnumber(lua->state, entry->as<float>());
			return 1;
		case object_value::VALUE_TYPE_STRING:
		{
			const auto& str = entry->as<std::string>();
			game::lua::lua_pushlstring(lua->state, str.data(), static_cast<int>(str.size()));
			return 1;
		}
		}

		game::lua::lua_pushnil(lua->state);
		return 1;
	}

	int ui_element::l_set_metadata(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 3 ||
			game::lua::lua_type(lua->state, 2) != LUA_TSTRING)
		{
			game::lua::luaL_error(lua->state,
				"SetMetadata: invalid number of arguments - usage SetMetadata(element: UIElement, key: string, value: int,string,float,bool)");
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		const auto key = game::lua::lua_tolstring(lua->state, 2, nullptr);

		switch (game::lua::lua_type(lua->state, 3))
		{
		case LUA_TNIL:
			element->metadata.set(key, object_value());
			return 0;
		case LUA_TBOOLEAN:
			element->metadata.set(key, game::lua::lua_toboolean(lua->state, 3));
			return 0;
		case object_value::VALUE_TYPE_INTEGER:
			element->metadata.set(key, game::lua::lua_tointeger(lua->state, 3));
			return 0;
		case object_value::VALUE_TYPE_FLOAT:
			element->metadata.set(key, static_cast<float>(game::lua::lua_tonumber(lua->state, 3)));
			return 0;
		case object_value::VALUE_TYPE_STRING:
			element->metadata.set(key, game::lua::lua_tolstring(lua->state, 3, nullptr));
			return 0;
		}

		return 0;
	}

	int ui_element::l_set_origin(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 4 ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER ||
			game::lua::lua_type(lua->state, 3) != LUA_TNUMBER ||
			game::lua::lua_type(lua->state, 4) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->animation_state_.end_state.position.origin[0] = static_cast<float>(game::lua::lua_tonumber(lua->state, 2));
		element->animation_state_.end_state.position.origin[1] = static_cast<float>(game::lua::lua_tonumber(lua->state, 3));
		element->animation_state_.end_state.position.origin[2] = static_cast<float>(game::lua::lua_tonumber(lua->state, 4));
		element->animation_state_.start_state.position.origin[0] = element->animation_state_.end_state.position.origin[0];
		element->animation_state_.start_state.position.origin[1] = element->animation_state_.end_state.position.origin[1];
		element->animation_state_.start_state.position.origin[2] = element->animation_state_.end_state.position.origin[2];

		return 0;
	}

	int ui_element::l_set_rotation(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 4 ||
			game::lua::lua_type(lua->state, 2) != LUA_TNUMBER ||
			game::lua::lua_type(lua->state, 3) != LUA_TNUMBER ||
			game::lua::lua_type(lua->state, 4) != LUA_TNUMBER)
		{
			return 0;
		}

		const auto element = check_entity<ui_element>(lua->state, 1);
		element->animation_state_.end_state.position.rotation[0] = static_cast<float>(game::lua::lua_tonumber(lua->state, 2));
		element->animation_state_.end_state.position.rotation[1] = static_cast<float>(game::lua::lua_tonumber(lua->state, 3));
		element->animation_state_.end_state.position.rotation[2] = static_cast<float>(game::lua::lua_tonumber(lua->state, 4));
		element->animation_state_.start_state.position.rotation[0] = element->animation_state_.end_state.position.rotation[0];
		element->animation_state_.start_state.position.rotation[1] = element->animation_state_.end_state.position.rotation[1];
		element->animation_state_.start_state.position.rotation[2] = element->animation_state_.end_state.position.rotation[2];

		return 0;
	}
}
