#pragma once

#include "ui_element.hpp"
#include "../main.hpp"

namespace lui
{
	class ui_image;
	using ui_image_ptr = utils::fox::entity_ptr<ui_image>;

	enum texture_type_t : std::uint32_t
	{
		texture_type_base,
		texture_type_screen,
		texture_type_mask,
		texture_type_layer,
		texture_type_count,
	};

	struct texture_t
	{
		game::fox::gr::ResourceId texture{};
		float uv_shift[2]{};
		float uv_repeat[2]{};
		float uv_center[2]{};
		float blend{};
	};

	class ui_image : public ui_element
	{
	public:
		ui_image();
		~ui_image();

		static ui_image_ptr create();

		game::fox::EntityInfo* get_entity_info() override;

		static game::fox::EntityInfo* get_class_entity_info();
		static void export_scripts(game::fox::Lua* lua);

		void set_shader(const std::uint64_t hash);
		void set_shader(const std::string& path);

		void set_texture(const std::uint64_t hash, const std::uint32_t type = texture_type_base);
		void set_texture(const std::string& path, const std::uint32_t type = texture_type_base);
		void set_texture(const char* path, const std::uint32_t type = texture_type_base);

		void set_uv_center(float u, float v, const std::uint32_t type = texture_type_base);
		void set_uv_shift(float u, float v, const std::uint32_t type = texture_type_base);
		void set_uv_repeat(float u, float v, const std::uint32_t type = texture_type_base);

		void set_blend(float blend, const std::uint32_t type = texture_type_base);

		void set_random_uv_shift(bool enabled);

		static int l_create(game::fox::Lua* lua);
		static int l_set_texture(game::fox::Lua* lua);
		static int l_set_random_uv_shift(game::fox::Lua* lua);

		template <std::uint32_t TextureType>
		static int l_set_texture_type(game::fox::Lua* lua)
		{
			if (game::lua::lua_gettop(lua->state) < 2)
			{
				game::lua::luaL_error(lua->state, "SetTexture: Invalid Arguments - Usage: SetTexture(path|hash: string, (optional) type: integer)\n");
			}

			const auto element = check_element<ui_image>(lua->state, 1);
			const auto path = game::lua::lua_tolstring(lua->state, 2, nullptr);

			if (path == nullptr)
			{
				game::lua::luaL_error(lua->state, "SetTexture: Invalid Arguments - Usage: SetTexture(path|hash: string, (optional) type: integer)\n");
				return 0;
			}

			if (std::strstr(path, "0x") == path)
			{
				const auto hash = std::strtoull(path, nullptr, 16);
				element->set_texture(hash, TextureType);
			}
			else
			{
				element->set_texture(path, TextureType);
			}

			return 0;
		}

	private:
		void draw_internal(const draw_info_t& inherit) const override;
		void update() override;

		void bind_param(const std::uint32_t param, const float x, const float y, const float z, const float w);
		void update_material();
		void free_texture_resource(const std::uint32_t type);
		void create_material();

		game::fox::gr::Material* material_{};
		std::uint64_t shader_{};
		texture_t textures_[texture_type_count]{};
		bool randomize_shift_{};
		std::uint32_t last_update_{};

	};
}
