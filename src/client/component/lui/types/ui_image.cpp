#include <std_include.hpp>

#include "ui_image.hpp"

#include "../main.hpp"
#include "../renderer.hpp"
#include "../utils.hpp"

namespace lui
{
	namespace
	{
		struct material_param_names_t
		{
			std::uint32_t ucenter;
			std::uint32_t vcenter;
			std::uint32_t ushift;
			std::uint32_t vshift;
			std::uint32_t urepeat;
			std::uint32_t vrepeat;
			std::uint32_t blend;
		};

		std::uint32_t texture_type_names[texture_type_count]{};
		material_param_names_t material_param_names[texture_type_count]{};

		void initialize_names()
		{
			texture_type_names[texture_type_base] = game::Base_Texture;
			texture_type_names[texture_type_screen] = game::Screen_Texture;
			texture_type_names[texture_type_mask] = game::Mask_Texture;
			texture_type_names[texture_type_layer] = game::Layer_Texture;

			material_param_names[texture_type_base].ucenter = game::UCenter_BaseTex;
			material_param_names[texture_type_base].vcenter = game::VCenter_BaseTex;
			material_param_names[texture_type_base].ushift = game::UShift_BaseTex;
			material_param_names[texture_type_base].vshift = game::VShift_BaseTex;
			material_param_names[texture_type_base].urepeat = game::URepeat_BaseTex;
			material_param_names[texture_type_base].vrepeat = game::VRepeat_BaseTex;
			material_param_names[texture_type_base].blend = game::Blend_BaseTex;

			material_param_names[texture_type_screen].ucenter = game::UCenter_ScreenTex;
			material_param_names[texture_type_screen].vcenter = game::VCenter_ScreenTex;
			material_param_names[texture_type_screen].ushift = game::UShift_ScreenTex;
			material_param_names[texture_type_screen].vshift = game::VShift_ScreenTex;
			material_param_names[texture_type_screen].urepeat = game::URepeat_ScreenTex;
			material_param_names[texture_type_screen].vrepeat = game::VRepeat_ScreenTex;
			material_param_names[texture_type_screen].blend = game::Blend_ScreenTex;

			material_param_names[texture_type_mask].ucenter = game::UCenter_MaskTex;
			material_param_names[texture_type_mask].vcenter = game::VCenter_MaskTex;
			material_param_names[texture_type_mask].ushift = game::UShift_MaskTex;
			material_param_names[texture_type_mask].vshift = game::VShift_MaskTex;
			material_param_names[texture_type_mask].urepeat = game::URepeat_MaskTex;
			material_param_names[texture_type_mask].vrepeat = game::VRepeat_MaskTex;
			material_param_names[texture_type_mask].blend = game::Blend_MaskTex;

			material_param_names[texture_type_layer].ucenter = game::UCenter_LayerTex;
			material_param_names[texture_type_layer].vcenter = game::VCenter_LayerTex;
			material_param_names[texture_type_layer].ushift = game::UShift_LayerTex;
			material_param_names[texture_type_layer].vshift = game::VShift_LayerTex;
			material_param_names[texture_type_layer].urepeat = game::URepeat_LayerTex;
			material_param_names[texture_type_layer].vrepeat = game::VRepeat_LayerTex;
			material_param_names[texture_type_layer].blend = game::Blend_LayerTex;
		}

		class initializer
		{
		public:
			initializer()
			{
				initialize_names();
			}
		};

		initializer __;
	}

	ui_image::ui_image()
	{
		this->id_ = "UIImage";
		this->type_ = UI_IMAGE;
	}

	ui_image::~ui_image()
	{
		if (this->material_ != nullptr)
		{
			this->material_->__vftable->__destructor(this->material_, 1);
			this->material_ = nullptr;
		}

		this->free_texture_resource(texture_type_base);
		this->free_texture_resource(texture_type_screen);
		this->free_texture_resource(texture_type_mask);
		this->free_texture_resource(texture_type_layer);
	}

	game::fox::EntityInfo* ui_image::get_entity_info()
	{
		return ui_image::get_class_entity_info();
	}

	game::fox::EntityInfo* ui_image::get_class_entity_info()
	{
		return ::utils::fox::entity::register_base<ui_image>("LUI", "UIImage", [](game::fox::EntityInfo* entity_info)
		{
			entity_info->super = ui_element::get_class_entity_info();
		});
	}

	void ui_image::export_scripts(game::fox::Lua* lua)
	{
		const auto entity_info = ui_image::get_class_entity_info();

		game::fox::LuaEntityBase lua_entity{};
		game::fox::LuaEntityBase_::LuaEntityBase_(&lua_entity, lua, entity_info);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "Create", &ui_image::l_create);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetTexture", &ui_image::l_set_texture);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetBaseTexture", &ui_image::l_set_texture_type<texture_type_base>);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetMaskTexture", &ui_image::l_set_texture_type<texture_type_mask>);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetLayerTexture", &ui_image::l_set_texture_type<texture_type_layer>);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetScreenTexture", &ui_image::l_set_texture_type<texture_type_screen>);
		game::fox::LuaEntityBase_::DefFunc(&lua_entity, "SetRandomUVShift", &ui_image::l_set_random_uv_shift);
	}

	void ui_image::draw_internal(const draw_info_t& draw_info) const
	{
		if (draw_info.renderer == nullptr)
		{
			return;
		}

		const auto& state = this->animation_state_.current_state;

		float color[4]{};
		color[0] = state.color.r;
		color[1] = state.color.g;
		color[2] = state.color.b;
		color[3] = draw_info.alpha;

		const auto width = (draw_info.rect.right - draw_info.rect.left);
		const auto height = (draw_info.rect.bottom - draw_info.rect.top);

		::renderer::params_t renderer_params{};
		renderer_params.rotation[0] = draw_info.rotation[0];
		renderer_params.rotation[1] = draw_info.rotation[1];
		renderer_params.rotation[2] = draw_info.rotation[2];
		renderer_params.origin[0] = draw_info.origin[0];
		renderer_params.origin[1] = draw_info.origin[1];
		renderer_params.origin[2] = draw_info.origin[2] + 1.f;
		renderer_params.world_draw = draw_info.use_world_coords;
		std::memcpy(&renderer_params.perspective, &draw_info.perspective, sizeof(renderer_params.perspective));

		draw_info.renderer->add_draw_material(this->material_->resource.data, draw_info.rect.left, draw_info.rect.top, 
			width, height, color, &renderer_params);
	}

	void ui_image::set_uv_center(float u, float v, const std::uint32_t type)
	{
		this->textures_[type].uv_center[0] = u;
		this->textures_[type].uv_center[1] = v;
		this->update_material();
	}

	void ui_image::set_uv_shift(float u, float v, const std::uint32_t type)
	{
		this->textures_[type].uv_shift[0] = u;
		this->textures_[type].uv_shift[1] = v;
		this->update_material();
	}

	void ui_image::set_uv_repeat(float u, float v, const std::uint32_t type)
	{
		this->textures_[type].uv_repeat[0] = u;
		this->textures_[type].uv_repeat[1] = v;
		this->update_material();
	}

	void ui_image::set_shader(const std::uint64_t hash)
	{
		this->shader_ = hash;
		this->update_material();
	}

	void ui_image::set_shader(const std::string& name)
	{
		const auto hash = game::fox::FoxStrHash32(name.data(), name.size());
		this->set_shader(hash.id);
	}

	void ui_image::set_texture(const std::uint64_t hash, const std::uint32_t type)
	{
		if (hash == 0)
		{
			return;
		}

		game::fox::Path path{};
		path.id = hash;

		const auto resource = game::fox::gr::dg::TextureManager_::CreateResourceFromFile(&path);
		const auto streamer = game::fox::gr::dg::DgTextureStreamer_::Instance();

		if (game::fox::gr::dg::DgTextureStreamer_::IsEnable(streamer))
		{
			game::fox::gr::dg::DgTextureStreamer_::RequestTextureDetailByDgTexture(streamer, resource, 2);
		}

		this->free_texture_resource(type);
		this->textures_[type].texture = resource;
		this->update_material();
	}

	void ui_image::set_texture(const char* path, const std::uint32_t type)
	{
		if (path == nullptr)
		{
			return;
		}

		if (std::strstr(path, "0x") == path)
		{
			const auto hash = std::strtoull(path, nullptr, 16);
			this->set_texture(hash, type);
		}
		else
		{
			const auto hash = game::fox::fs::PathCodeImpl_::FromString(path);
			this->set_texture(hash, type);
		}
	}

	void ui_image::set_texture(const std::string& path, const std::uint32_t type)
	{
		this->set_texture(path.data(), type);
	}

	void ui_image::set_blend(const float blend, const std::uint32_t type)
	{
		this->textures_[type].blend = blend;
		this->update_material();
	}

	void ui_image::bind_param(const std::uint32_t name, const float x, const float y, const float z, const float w)
	{
		game::Vectormath::Aos::Vector4 vec{};
		vec.values[0] = x;
		vec.values[1] = y;
		vec.values[2] = z;
		vec.values[3] = w;
		game::fox::gr::Material_::BindParameter(this->material_, name, &vec);
	}

	void ui_image::update_material()
	{
		game::fox::StringId technique{};
		technique.id = this->shader_;
		game::fox::gr::Material_::BindShaderTechnique(this->material_, &technique);

		for (auto i = 0; i < texture_type_count; i++)
		{
			if (this->textures_[i].texture.data == 0)
			{
				continue;
			}

			game::fox::gr::Texture texture{};
			texture.id = this->textures_[i].texture;

			game::fox::gr::Material_::BindTexture(this->material_, texture_type_names[i], &texture);

			this->bind_param(material_param_names[i].ucenter, this->textures_[i].uv_center[0], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].vcenter, this->textures_[i].uv_center[1], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].ushift, this->textures_[i].uv_shift[0], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].vshift, this->textures_[i].uv_shift[1], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].urepeat, this->textures_[i].uv_repeat[0], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].vrepeat, this->textures_[i].uv_repeat[1], 0.f, 0.f, 0.f);
			this->bind_param(material_param_names[i].blend, this->textures_[i].blend, 0.f, 0.f, 0.f);
		}
	}

	void ui_image::free_texture_resource(const std::uint32_t type)
	{
		if (this->textures_[type].texture.data != 0)
		{
			const auto streamer = game::fox::gr::dg::DgTextureStreamer_::Instance();
			if (game::fox::gr::dg::DgTextureStreamer_::IsEnable(streamer))
			{
				game::fox::gr::dg::DgTextureStreamer_::UnRequestTextureDetailByDgTexture(streamer, this->textures_[type].texture, 2);
			}

			// game::fox::gr::dg::ResourceManagerBase_::TextureResource_::DeleteResource(this->textures_[type].texture);
			this->textures_[type].texture.data = 0;
		}
	}

	void ui_image::set_random_uv_shift(bool enabled)
	{
		this->randomize_shift_ = enabled;
	}

	void ui_image::update()
	{
		ui_element::update();

		const auto now = get_current_msec();
		if (this->randomize_shift_ && (now - this->last_update_) > 20)
		{
			const auto x = static_cast<float>(rand() % 100) / 100.f;
			const auto y = static_cast<float>(rand() % 100) / 100.f;
			this->set_uv_shift(x, y, texture_type_base);
			this->bind_param(game::UShift_BaseTex, x, 0.f, 0.f, 0.f);
			this->bind_param(game::VShift_BaseTex, y, 0.f, 0.f, 0.f);
			this->last_update_ = now;
		}
	}

	void ui_image::create_material()
	{
		game::fox::StringId material_id{};
		material_id.id = 0x189F16095D8A;
		game::fox::gr::Material_::Create(&this->material_, &material_id);

		for (auto i = 0; i < texture_type_count; i++)
		{
			this->textures_[i].texture.data = 0;

			this->textures_[i].uv_center[0] = 0.f;
			this->textures_[i].uv_center[1] = 0.f;

			this->textures_[i].uv_shift[0] = 0.f;
			this->textures_[i].uv_shift[1] = 0.f;

			this->textures_[i].uv_repeat[0] = 1.f;
			this->textures_[i].uv_repeat[1] = 1.f;

			this->textures_[i].blend = 1.f;
		}

		this->set_shader("fox_2d_Basic_LyMUL");
		this->set_texture("/Assets/tpp/common_source/ui/common_texture/cm_wht_64.ftex", texture_type_base);
	}

	ui_image_ptr ui_image::create()
	{
		const auto image = ui_image_ptr::create();
		image->create_material();
		image->track();
		return image;
	}

	int ui_image::l_create(game::fox::Lua* lua)
	{
		const auto dg_instance = game::fox::gr::dg::GetDgInstance();
		if (dg_instance == nullptr)
		{
			game::lua::luaL_error(lua->state, "[LUI] cannot create UIImage instance, DgDx11 not initialized");
			return 0;
		}

		auto element = ui_image::create();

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

			const char* texture = nullptr;

			if (lua_getfield_string(lua->state, texture, "texture"))
			{
				element->set_texture(texture);
			}

			if (lua_getfield_string(lua->state, texture, "baseTexture"))
			{
				element->set_texture(texture, texture_type_base);
			}

			if (lua_getfield_string(lua->state, texture, "maskTexture"))
			{
				element->set_texture(texture, texture_type_mask);
			}

			if (lua_getfield_string(lua->state, texture, "layerTexture"))
			{
				element->set_texture(texture, texture_type_layer);
			}

			if (lua_getfield_string(lua->state, texture, "screenTexture"))
			{
				element->set_texture(texture, texture_type_screen);
			}
		}

		game::fox::LuaPushEntity(lua->state, element.get());
		return 1;
	}

	int ui_image::l_set_texture(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2)
		{
			game::lua::luaL_error(lua->state, "SetTexture: Invalid Arguments - Usage: SetTexture(path|hash: string, (optional) type: integer)");
			return 0;
		}

		const auto element = ::utils::fox::lua_check_entity<ui_image>(lua->state, 1);
		const auto path = game::lua::lua_tolstring(lua->state, 2, nullptr);

		if (path == nullptr)
		{
			game::lua::luaL_error(lua->state, "SetTexture: Invalid Arguments - Usage: SetTexture(path|hash: string, (optional) type: integer)");
			return 0;
		}

		std::uint32_t type = texture_type_base;
		if (game::lua::lua_gettop(lua->state) >= 3)
		{
			type = static_cast<std::uint32_t>(game::lua::lua_tonumber(lua->state, 2));
		}

		element->set_texture(path, type);
		return 0;
	}

	int ui_image::l_set_random_uv_shift(game::fox::Lua* lua)
	{
		if (game::lua::lua_gettop(lua->state) < 2 ||
			game::lua::lua_type(lua->state, 1) != LUA_TLIGHTUSERDATA ||
			game::lua::lua_type(lua->state, 2) != LUA_TBOOLEAN)
		{
			game::lua::luaL_error(lua->state, "SetRandomUVShift: Invalid Arguments - Usage: SetRandomUVShift(element: UIImage, enabled: boolean)");
		}

		const auto element = utils::fox::lua_check_entity<ui_image>(lua->state, 1);
		element->randomize_shift_ = game::lua::lua_toboolean(lua->state, 2);
		return 0;
	}
}
