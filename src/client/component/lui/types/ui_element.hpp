#pragma once

#include "game/game.hpp"

#include "../renderer.hpp"

#include "object.hpp"

#include "utils/entity.hpp"
#include "utils/lua.hpp"
#include "utils/weak_reference.hpp"

namespace lui
{
	enum anchor_type_t
	{
		ANCHOR_TOP = (1 << 0),
		ANCHOR_LEFT = (1 << 1),
		ANCHOR_RIGHT = (1 << 2),
		ANCHOR_BOTTOM = (1 << 3),

		ANCHOR_TOPLEFT = ANCHOR_TOP | ANCHOR_LEFT,
		ANCHOR_TOPRIGHT = ANCHOR_TOP | ANCHOR_RIGHT,
		ANCHOR_BOTTOMLEFT = ANCHOR_BOTTOM | ANCHOR_LEFT,
		ANCHOR_BOTTOMRIGHT = ANCHOR_BOTTOM | ANCHOR_RIGHT,

		ANCHOR_ALL = ANCHOR_TOP | ANCHOR_LEFT | ANCHOR_RIGHT | ANCHOR_BOTTOM,
	};

	enum alignment_type_t
	{
		ALIGN_LEFT = 0,
		ALIGN_RIGHT = 1,
		ALIGN_CENTER = 2,
		ALIGN_TOP = 0,
		ALIGN_MIDDLE = 1,
		ALIGN_BOTTOM = 2
	};

	enum animation_mode_t
	{
		animate_mode_once = 0,
		animate_mode_repeat = 1,
		animate_mode_loop = 2,
	};

	struct rect_t
	{
		float top;
		float left;
		float right;
		float bottom;
	};

	struct perspective_t
	{
		float params[5];
	};

	struct position_t
	{
		std::uint32_t anchor;
		std::uint32_t alignment;
		std::uint32_t vertical_alignment;
		rect_t rect;
		perspective_t perspective;
		float origin[3];
		float rotation[3];
	};

	struct color_t
	{
		float r;
		float g;
		float b;
		float a;
	};

	struct element_state_t
	{
		element_state_t();

		position_t position{};
		float width{};
		float height{};
		color_t color{};
	};

	struct draw_info_t
	{
		rect_t rect;
		perspective_t perspective;
		float alpha;
		float origin[3];
		float rotation[3];
		renderer* renderer;
		bool use_world_coords;
	};

	struct animation_state_t
	{
		element_state_t current_state;
		element_state_t start_state;
		element_state_t end_state;
		std::int32_t begin{};
		std::int32_t duration{};
		std::uint32_t mode{};
	};

	struct animation_sequence_t
	{
		struct parsed_entry_t
		{
			element_state_t* state;
			std::int32_t duration;
		};

		struct entry_t
		{
			std::string state;
			std::int32_t duration;
		};

		std::vector<parsed_entry_t> entries;
		std::int64_t current_entry;
	};

	struct mouse_move_params_t
	{
		float x{};
		float y{};
		float delta_x{};
		float delta_y{};
	};

	struct mouse_button_params_t
	{
		int button{};
		bool is_down{};
	};

	struct key_event_t
	{
		int key;
		bool is_down;
		bool is_char;
		bool is_mousewheel;
	};

	struct input_state_t
	{
		bool blocking = true;
		bool handle_mouse{};
		bool handle_mouse_move{};
		bool was_mouse_in{};
		bool did_mouse_down{};
		bool handle_keys{};
		bool needs_key_catcher{};
	};

	struct display_options_t
	{
		bool display = true;
		bool use_camera_inertia = false;
		bool use_world_coords = false;
		float camera_inertia_scale[3]{};
		std::uint32_t hide_flags = 0u;
		std::uint32_t unhide_flags = 0u;
	};

	class ui_element;
	using ui_element_ptr = ::utils::fox::entity_ptr<ui_element>;

	struct event_t
	{
		event_t() = default;
		event_t(const std::string& name);

		std::string name{};
		ui_element* target{};
		bool immediate{};
		bool dispatch_children{};
		object params{};
	};

	using event_handler_t = std::function<void(ui_element&, const event_t&)>;

	std::int32_t get_current_msec();
	bool is_in_rect(const rect_t& rect, const float x, const float y);

	enum ui_element_type_t
	{
		UI_ELEMENT,
		UI_TEXT,
		UI_TEXT_INPUT,
		UI_IMAGE,
		UI_BUTTON,
		UI_LIST,
		UI_MENU,
		UI_TIMER,
		UI_STENCIL,
	};

	using ui_element_ref = utils::weak_reference<ui_element>;

	class ui_element : public utils::fox::entity
	{
		friend class ui_button;
		friend class ui_image;
		friend class ui_text_input;
		friend class ui_list;
		friend class ui_menu;
		friend class ui_text;
		friend class ui_timer;
		friend class ui_stencil;
	public:
		ui_element();
		~ui_element();

		void destroy() override;
		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		ui_element(const ui_element&) = delete;
		ui_element(ui_element&&) = delete;

		ui_element& operator=(const ui_element&) = delete;
		ui_element& operator=(ui_element&&) = delete;

		void track();

		void draw(const draw_info_t& inherit);

		void add_child(ui_element_ptr child);
		void remove_child(ui_element_ptr child);
		void remove_all_children();
		virtual void close(bool recurse = true);

		ui_element_ptr get_first_child();
		std::list<ui_element_ptr>& get_all_children();
		ui_element_ptr get_last_child();

		void register_animation_state(const std::string& name, const element_state_t& state);
		bool animate_to_state(const std::string& name, const std::int32_t duration = 0, const std::uint32_t = animate_mode_once);
		void animate_in_sequence(const std::vector<animation_sequence_t::entry_t>& entries);

		void get_rect(rect_t& rect);
		void get_client_rect(rect_t& rect);
		void set_rect(const rect_t& rect);
		void set_color(const float r, const float g, const float b, const float a);

		bool handle_mouse_move(const mouse_move_params_t& params, bool has_target = false);
		void handle_mouse_button(const mouse_button_params_t& params);
		void handle_key_event(const key_event_t& params);

		void dispatch_event(const event_t& event);
		void dispatch_event(const std::string& name, bool immediate = true, bool dispatch_children = false);
		void register_event_handler(const std::string& name, const event_handler_t& handler);
		void run_queued_events();

		void set_needs_key_catcher(const bool enabled);
		void set_handle_mouse(const bool enabled);
		void set_handle_mouse_move(const bool enabled);
		void set_handle_keys(const bool enabled);
		void set_mouse_blocking(const bool enabled);
		bool is_mouse_in() const;
		bool is_mouse_down() const;

		void make_draggable(const std::optional<ui_element_ptr>& target_opt = {});

		void get_animation_state(const std::string& name, element_state_t& state, bool& found) const;
		void get_current_animation_state(element_state_t& state) const;

		ui_element_ptr get_parent() const;

		void set_id(const std::string& id);
		std::string get_id();
		ui_element_ptr get_first_descendant_by_id(const std::string& id);

		ui_element_type_t get_type() const;
		ui_element_ref get_reference() const;

		void set_parent(ui_element* parent);
		void create_lua_table(game::lua::lua_State* state);

		static ui_element_ptr create();

		object metadata{};
		std::optional<utils::lua::table> lua_table;

		static int l_create(game::fox::Lua* lua);

		static int l_get_id(game::fox::Lua* lua);
		static int l_set_id(game::fox::Lua* lua);

		static int l_get_first_child(game::fox::Lua* lua);
		static int l_get_last_child(game::fox::Lua* lua);
		static int l_get_all_children(game::fox::Lua* lua);
		static int l_get_first_descendant_by_id(game::fox::Lua* lua);
		static int l_add_element(game::fox::Lua* lua);
		static int l_remove_all_children(game::fox::Lua* lua);
		static int l_remove_element(game::fox::Lua* lua);
		static int l_close(game::fox::Lua* lua);

		static int l_animate_to_state(game::fox::Lua* lua);
		static int l_register_animation_state(game::fox::Lua* lua);

		static int l_set_handle_mouse(game::fox::Lua* lua);
		static int l_set_handle_mouse_move(game::fox::Lua* lua);
		static int l_set_handle_keys(game::fox::Lua* lua);
		static int l_set_mouse_blocking(game::fox::Lua* lua);
		static int l_set_needs_key_catcher(game::fox::Lua* lua);
		static int l_is_mouse_in(game::fox::Lua* lua);
		static int l_make_draggable(game::fox::Lua* lua);
		static int l_set_display(game::fox::Lua* lua);
		static int l_set_hide_flag(game::fox::Lua* lua);
		static int l_unset_hide_flag(game::fox::Lua* lua);
		static int l_set_unhide_flag(game::fox::Lua* lua);
		static int l_unset_unhide_flag(game::fox::Lua* lua);
		static int l_set_use_camera_inertia(game::fox::Lua* lua);
		static int l_set_use_world_coords(game::fox::Lua* lua);

		static int l_get_rect(game::fox::Lua* lua);
		static int l_set_rect(game::fox::Lua* lua);

		static int l_set_origin(game::fox::Lua* lua);
		static int l_set_rotation(game::fox::Lua* lua);

		static int l_register_event_handler(game::fox::Lua* lua);
		static int l_dispatch_event(game::fox::Lua* lua);

		static int l_get_metadata(game::fox::Lua* lua);
		static int l_set_metadata(game::fox::Lua* lua);

		template <typename T>
		T* cast()
		{
			if (this->is_kind_of<T>())
			{
				return reinterpret_cast<T*>(this);
			}

			throw std::runtime_error("UIElement not of required type");
		}

	private:
		virtual void update();
		void update_animation_state();
		void advance_animation_sequence();
		void animate_to_state_internal(const element_state_t& state, const std::int32_t duration, const std::uint32_t mode);

		virtual void draw_internal(const draw_info_t& inherit) const;
		virtual void post_draw_internal(const draw_info_t& inherit) const;

		void calculate_rect(const rect_t& parent_rect, rect_t& rect) const;
		bool set_camera_inertia_translation(rect_t& rect);
		void delete_removed_children();

		virtual bool handle_mouse_move_internal(const mouse_move_params_t& params, bool has_target = false);
		virtual void handle_mouse_button_internal(const mouse_button_params_t& params);
		virtual void handle_key_event_internal(const key_event_t& params);

		void dispatch_event_internal(const event_t& event);

		bool is_displayed() const;

		ui_element_type_t type_{};
		std::string id_{};

		std::list<ui_element_ptr> children_{};

		std::unordered_map<std::string, element_state_t> states_{};
		std::unordered_map<std::string, event_handler_t> event_handlers_{};
		std::vector<event_t> event_queue_{};

		animation_state_t animation_state_{};
		animation_sequence_t animation_sequence_{};
		input_state_t input_state_{};
		rect_t client_rect_{};
		display_options_t display_options_{};

		ui_element_ref reference_{};
		ui_element_ref parent_{};

	};
}
