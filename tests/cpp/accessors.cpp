// Every accessor of the wrapper over scenes with every type of every object: the values are read through reflect(),
// visit(), the is_*() / as_*() accessors, ranges and to_string(), and must be equal to themselves.
#include <cpp_test_helpers.hpp>

#include <climits>
#include <concepts>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <type_traits>
#include <variant>

using namespace tpbrt_cpp_test;

namespace {
	template<class T>
	void touch(const T& value);

	// the is_*() / as_*() accessors of every tagged union
	void touch_as(const tpbrt::accelerator& value);
	void touch_as(const tpbrt::camera_realistic_aperture& value);
	void touch_as(const tpbrt::camera& value);
	void touch_as(const tpbrt::spectrum& value);
	void touch_as(const tpbrt::film& value);
	void touch_as(const tpbrt::filter& value);
	void touch_as(const tpbrt::integrator& value);
	void touch_as(const tpbrt::light_source& value);
	void touch_as(const tpbrt::area_light& value);
	void touch_as(const tpbrt::material_bump_map_params& value);
	void touch_as(const tpbrt::material_coated_conductor_params& value);
	void touch_as(const tpbrt::material_conductor_params& value);
	void touch_as(const tpbrt::material_subsurface_scattering& value);
	void touch_as(const tpbrt::material& value);
	void touch_as(const tpbrt::media_scattering& value);
	void touch_as(const tpbrt::media& value);
	void touch_as(const tpbrt::sampler& value);
	void touch_as(const tpbrt::shape& value);
	void touch_as(const tpbrt::texture_handle& value);
	void touch_as(const tpbrt::texture& value);

	template<class T> concept reflectable = requires (const T& value) { value.reflect(); };

	template<class T> concept visitable	  = requires (const T& value) { value.visit([](const auto&) {}); };

	template<class T>
	struct is_optional : std::false_type {};

	template<class T>
	struct is_optional<std::optional<T>> : std::true_type {};

	template<class T>
	struct is_variant : std::false_type {};

	template<class... Ts>
	struct is_variant<std::variant<Ts...>> : std::true_type {};

	/// @brief Reads a value and everything reachable from it.
	template<class T>
	void touch(const T& value) {
			if constexpr (std::is_enum_v<T>) {
					if constexpr (requires { tpbrt::to_string(value); }) { EXPECT_FALSE(tpbrt::to_string(value).empty()); }
			}
			else if constexpr (is_optional<T>::value) {
					if (value.has_value()) { touch(*value); }
			}
			else if constexpr (requires { value.get_error(); }) {
					if (value) { touch(*value); }
			}
			else if constexpr (is_variant<T>::value) {
				std::visit([](const auto& alternative) { touch(alternative); }, value);
			}
			else {
					if constexpr (reflectable<T>) {
						std::apply([](const auto&... fields) { (touch(fields), ...); }, value.reflect());
						EXPECT_TRUE(value == value);
					}
					if constexpr (requires { touch_as(value); }) { touch_as(value); }
					if constexpr (visitable<T>) {
						value.visit([](const auto& alternative) { touch(alternative); });
					}
					if constexpr (std::ranges::range<T> && !std::convertible_to<T, std::string_view>) {
							for (const auto& element : value) { touch(element); }
					}
			}
	}

	void touch_as(const tpbrt::accelerator& value) {
		touch(value.as_bvh());
		touch(value.as_kd_tree());
	}

	void touch_as(const tpbrt::camera_realistic_aperture& value) {
		touch(value.as_file_name());
		touch(value.as_builtin());
	}

	void touch_as(const tpbrt::camera& value) {
		touch(value.as_orthographic());
		touch(value.as_perspective());
		touch(value.as_spherical());
		touch(value.as_realistic());
	}

	void touch_as(const tpbrt::spectrum& value) {
		touch(value.as_wavelengths());
		touch(value.as_rgb());
		touch(value.as_blackbody());
		touch(value.as_file());
		touch(value.as_builtin());
		touch(value.as_constant());
	}

	void touch_as(const tpbrt::film& value) {
		touch(value.as_gbuffer());
		touch(value.as_spectral());
	}

	void touch_as(const tpbrt::filter& value) {
		touch(value.as_gaussian());
		touch(value.as_mitchell());
		touch(value.as_sinc());
	}

	void touch_as(const tpbrt::integrator& value) {
		touch(value.as_ambient_occlusion());
		touch(value.as_bdpt());
		touch(value.as_light_path());
		touch(value.as_mlt());
		touch(value.as_path());
		touch(value.as_random_walk());
		touch(value.as_simple_path());
		touch(value.as_simple_vol_path());
		touch(value.as_sppm());
		touch(value.as_vol_path());
	}

	void touch_as(const tpbrt::light_source& value) {
		touch(value.as_distant());
		touch(value.as_goniometric());
		touch(value.as_infinite());
		touch(value.as_point());
		touch(value.as_projection());
		touch(value.as_spot());
	}

	void touch_as(const tpbrt::area_light& value) { touch(value.as_diffuse()); }

	void touch_as(const tpbrt::material_bump_map_params& value) {
		touch(value.as_displacement());
		touch(value.as_normal_map());
	}

	void touch_as(const tpbrt::material_coated_conductor_params& value) {
		touch(value.as_eta_k());
		touch(value.as_reflectance());
	}

	void touch_as(const tpbrt::material_conductor_params& value) {
		touch(value.as_eta_k());
		touch(value.as_reflectance());
	}

	void touch_as(const tpbrt::material_subsurface_scattering& value) {
		touch(value.as_sigma());
		touch(value.as_builtin());
	}

	void touch_as(const tpbrt::material& value) {
		touch(value.as_coated_diffuse());
		touch(value.as_coated_conductor());
		touch(value.as_conductor());
		touch(value.as_dielectric());
		touch(value.as_diffuse());
		touch(value.as_diffuse_transmission());
		touch(value.as_hair());
		touch(value.as_measured());
		touch(value.as_mix());
		touch(value.as_subsurface());
		touch(value.as_thin_dielectric());
	}

	void touch_as(const tpbrt::media_scattering& value) {
		touch(value.as_sigma());
		touch(value.as_preset());
	}

	void touch_as(const tpbrt::media& value) {
		touch(value.as_cloud());
		touch(value.as_homogeneous());
		touch(value.as_uniform_grid());
		touch(value.as_rgb_grid());
		touch(value.as_nano_vdb());
	}

	void touch_as(const tpbrt::sampler& value) {
		touch(value.as_halton());
		touch(value.as_independent());
		touch(value.as_padded_sobol());
		touch(value.as_sobol());
		touch(value.as_stratified());
		touch(value.as_z_sobol());
	}

	void touch_as(const tpbrt::shape& value) {
		touch(value.as_bilinear_mesh());
		touch(value.as_curve());
		touch(value.as_cylinder());
		touch(value.as_disk());
		touch(value.as_sphere());
		touch(value.as_triangle_mesh());
		touch(value.as_ply_mesh());
		touch(value.as_loop_subdiv());
	}

	void touch_as(const tpbrt::texture_handle& value) {
		touch(value.as_texture_idx());
		touch(value.as_spectrum());
	}

	void touch_as(const tpbrt::texture& value) {
		touch(value.as_bilerp());
		touch(value.as_checkerboard());
		touch(value.as_constant());
		touch(value.as_direction_mix());
		touch(value.as_dots());
		touch(value.as_fbm());
		touch(value.as_wrinkled());
		touch(value.as_windy());
		touch(value.as_image_map());
		touch(value.as_marble());
		touch(value.as_mix());
		touch(value.as_ptex());
		touch(value.as_scale());
		touch(value.mapping_as_uv());
		touch(value.mapping_as_spherical());
		touch(value.mapping_as_cylindrical());
		touch(value.mapping_as_planar());
		touch(value.mapping_to_variant());
	}

	/// @brief to_string() of every value of an enum and of one value past the last (UNKNOWN).
	template<class Enum>
	void touch_enum() {
			for (tpbrt::int_t i = 0; i <= static_cast<tpbrt::int_t>(Enum::MaxNum) + 1; ++i) {
				EXPECT_FALSE(tpbrt::to_string(static_cast<Enum>(i)).empty());
			}
	}

	/// @brief Loads a scene, reports the text that fails and reads all of it.
	void touch_scene(const std::string& text) {
		auto loaded = tpbrt::load_scene_from_memory(text);
		ASSERT_TRUE(loaded) << tpbrt::to_string(loaded.get_error()) << "\n" << text;
		touch(*loaded);
	}

	/// @brief Parameters some types require.
	std::string required_params(const std::string& name) {
		static const std::map<std::string, std::string, std::less<>> Params = {
			{ "measured",	  R"("string filename" "brdf.bsdf")"										},
			{ "mix",		  R"("string materials" [ "a" "b" ])"										},
			{ "imagemap",	  R"("string filename" "image.png")"										},
			{ "goniometric",  R"("string filename" "light.exr")"										},
			{ "projection",	  R"("string filename" "light.exr")"										},
			{ "plymesh",	  R"("string filename" "mesh.ply")"											},
			{ "trianglemesh", R"("point3 P" [ 0 0 0 1 0 0 0 1 0 ] "integer indices" [ 0 1 2 ])"			},
			{ "loopsubdiv",	  R"("point3 P" [ 0 0 0 1 0 0 0 1 0 ] "integer indices" [ 0 1 2 ])"			},
			{ "bilinearmesh", R"("point3 P" [ 0 0 0 1 0 0 0 1 0 1 1 0 ] "integer indices" [ 0 1 2 3 ])" },
			{ "curve",		  R"("point3 P" [ 0 0 0 1 0 0 1 1 0 0 1 0 ])"								},
		};
		const auto found = Params.find(name);
		return found == Params.end() ? std::string() : " " + found->second;
	}

	/// @brief Name of an enum value as written in scene files.
	template<class Enum>
	std::string name_of(const tpbrt::int_t i) {
		return std::string(tpbrt::to_string(static_cast<Enum>(i)));
	}
} // namespace

TEST(cpp_accessors, every_enum_to_string) {
	touch_enum<tpbrt::accelerator_type>();
	touch_enum<tpbrt::accelerator_bvh_split_method>();
	touch_enum<tpbrt::camera_type>();
	touch_enum<tpbrt::camera_spherical_mapping>();
	touch_enum<tpbrt::camera_realistic_aperture_type>();
	touch_enum<tpbrt::camera_realistic_aperture_builtin>();
	touch_enum<tpbrt::color_space>();
	touch_enum<tpbrt::spectrum_type>();
	touch_enum<tpbrt::spectrum_builtin>();
	touch_enum<tpbrt::coord_system_type>();
	touch_enum<tpbrt::scene_extension_type>();
	touch_enum<tpbrt::filter_type>();
	touch_enum<tpbrt::film_type>();
	touch_enum<tpbrt::film_sensor>();
	touch_enum<tpbrt::image_format>();
	touch_enum<tpbrt::image_channels>();
	touch_enum<tpbrt::texture_handle_value_type>();
	touch_enum<tpbrt::texture_type>();
	touch_enum<tpbrt::texture_class>();
	touch_enum<tpbrt::texture_wrap>();
	touch_enum<tpbrt::texture_filter>();
	touch_enum<tpbrt::texture_encoding>();
	touch_enum<tpbrt::texture_mapping>();
	touch_enum<tpbrt::shape_type>();
	touch_enum<tpbrt::shape_curve_basis>();
	EXPECT_EQ(tpbrt::to_string(tpbrt::shape_curve_degree::Degree2), "2");
	EXPECT_EQ(tpbrt::to_string(tpbrt::shape_curve_degree::Degree3), "3");
	EXPECT_EQ(tpbrt::to_string(static_cast<tpbrt::shape_curve_degree>(0)), "UNKNOWN");
	touch_enum<tpbrt::shape_curve_type>();
	touch_enum<tpbrt::media_type>();
	touch_enum<tpbrt::media_scattering_value>();
	touch_enum<tpbrt::material_type>();
	touch_enum<tpbrt::material_bump_map_type>();
	touch_enum<tpbrt::material_conductor_value_type>();
	touch_enum<tpbrt::material_subsurface_scattering_value>();
	touch_enum<tpbrt::light_source_type>();
	touch_enum<tpbrt::area_light_type>();
	touch_enum<tpbrt::integrator_type>();
	touch_enum<tpbrt::integrator_light_sampler>();
	touch_enum<tpbrt::sampler_type>();
	touch_enum<tpbrt::sampler_random>();
	touch_enum<tpbrt::scattering_builtin>();
}

TEST(cpp_accessors, every_camera) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::camera_type::MaxNum); ++i) {
			touch_scene("Camera \"" + name_of<tpbrt::camera_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_film) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::film_type::MaxNum); ++i) {
			touch_scene("Film \"" + name_of<tpbrt::film_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_sampler) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::sampler_type::MaxNum); ++i) {
			touch_scene("Sampler \"" + name_of<tpbrt::sampler_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_integrator) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::integrator_type::MaxNum); ++i) {
			touch_scene("Integrator \"" + name_of<tpbrt::integrator_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_filter) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::filter_type::MaxNum); ++i) {
			touch_scene("PixelFilter \"" + name_of<tpbrt::filter_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_accelerator) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::accelerator_type::MaxNum); ++i) {
			touch_scene("Accelerator \"" + name_of<tpbrt::accelerator_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_material) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::material_type::MaxNum); ++i) {
			const std::string name = name_of<tpbrt::material_type>(i);
			touch_scene("WorldBegin\nMakeNamedMaterial \"a\" \"string type\" \"diffuse\"\n"
						"MakeNamedMaterial \"b\" \"string type\" \"conductor\"\nMaterial \"" +
						name + "\"" + required_params(name) + "\n");
		}
}

TEST(cpp_accessors, every_texture) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::texture_class::MaxNum); ++i) {
			const std::string name = name_of<tpbrt::texture_class>(i);
			touch_scene("WorldBegin\nTexture \"f\" \"float\" \"" + name + "\"" + required_params(name) +
						"\nTexture \"s\" \"spectrum\" \"" + name + "\"" + required_params(name) + "\n");
		}
}

TEST(cpp_accessors, every_light) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::light_source_type::MaxNum); ++i) {
			const std::string name = name_of<tpbrt::light_source_type>(i);
			touch_scene("WorldBegin\nLightSource \"" + name + "\"" + required_params(name) + "\n");
		}
}

TEST(cpp_accessors, every_shape) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::shape_type::MaxNum); ++i) {
			const std::string name = name_of<tpbrt::shape_type>(i);
			touch_scene("WorldBegin\nShape \"" + name + "\"" + required_params(name) + "\n");
		}
}

TEST(cpp_accessors, every_medium) {
		for (tpbrt::int_t i = 0; i < static_cast<tpbrt::int_t>(tpbrt::media_type::MaxNum); ++i) {
			touch_scene("MakeNamedMedium \"m\" \"string type\" \"" + name_of<tpbrt::media_type>(i) + "\"\nWorldBegin\n");
		}
}

TEST(cpp_accessors, every_load_option_flag) {
	EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::None), "none");
	EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::All), "all");
		for (tpbrt::uint_t bit = 0; bit < sizeof(tpbrt::load_option_flags_t) * CHAR_BIT; ++bit) {
			const auto flag = static_cast<tpbrt::load_option_flag>(tpbrt::load_option_flags_t { 1 } << bit);
			EXPECT_FALSE(tpbrt::to_string(flag).empty()) << bit;
		}
}

TEST(cpp_accessors, load_options_segments) {
	constexpr tpbrt::uint_t Segments	  = 7;
	constexpr tpbrt::uint_t WidthSegments = 3;
	const tpbrt::load_options options	  = tpbrt::load_options()
											  .set_curve_segments(Segments, WidthSegments)
											  .set_cylinder_segments(Segments, WidthSegments)
											  .set_disk_segments(Segments, WidthSegments)
											  .set_sphere_segments(Segments, WidthSegments);
	EXPECT_EQ(options.curve_segments(), Segments);
	EXPECT_EQ(options.curve_width_segments(), WidthSegments);
	EXPECT_EQ(options.cylinder_u_segments(), Segments);
	EXPECT_EQ(options.cylinder_v_segments(), WidthSegments);
	EXPECT_EQ(options.disk_u_segments(), Segments);
	EXPECT_EQ(options.disk_v_segments(), WidthSegments);
	EXPECT_EQ(options.sphere_u_segments(), Segments);
	EXPECT_EQ(options.sphere_v_segments(), WidthSegments);
}

// the C structs can hold a type past the last one (e.g. from a newer library), the wrapper gives no alternative then
#define TOUCH_INVALID(WRAPPER, FIELD, ENUM)                                      \
	{                                                                            \
		tpbrt_##WRAPPER##_t native {};                                           \
		native.FIELD = static_cast<decltype(native.FIELD)>(tpbrt::ENUM::MaxNum); \
		const tpbrt::WRAPPER wrapped(native);                                    \
		touch(wrapped);                                                          \
		EXPECT_FALSE(wrapped.to_variant().has_value());                          \
	}

TEST(cpp_accessors, unknown_types_have_no_alternative) {
	TOUCH_INVALID(accelerator, type, accelerator_type)
	TOUCH_INVALID(camera, type, camera_type)
	TOUCH_INVALID(camera_realistic_aperture, type, camera_realistic_aperture_type)
	TOUCH_INVALID(spectrum, type, spectrum_type)
	TOUCH_INVALID(film, type, film_type)
	TOUCH_INVALID(filter, type, filter_type)
	TOUCH_INVALID(integrator, type, integrator_type)
	TOUCH_INVALID(light_source, type, light_source_type)
	TOUCH_INVALID(area_light, type, area_light_type)
	TOUCH_INVALID(material_bump_map_params, type, material_bump_map_type)
	TOUCH_INVALID(material_conductor_params, value_type, material_conductor_value_type)
	TOUCH_INVALID(material_coated_conductor_params, value_type, material_conductor_value_type)
	TOUCH_INVALID(material_subsurface_scattering, type, material_subsurface_scattering_value)
	TOUCH_INVALID(material, type, material_type)
	TOUCH_INVALID(media_scattering, type, media_scattering_value)
	TOUCH_INVALID(media, type, media_type)
	TOUCH_INVALID(sampler, type, sampler_type)
	TOUCH_INVALID(shape, type, shape_type)
	TOUCH_INVALID(texture_handle, value_type, texture_handle_value_type)
	TOUCH_INVALID(texture, tex_class, texture_class)

	tpbrt_texture_t texture {};
	texture.mapping = static_cast<tpbrt_texture_mapping_t>(tpbrt::texture_mapping::MaxNum);
	EXPECT_FALSE(tpbrt::texture(texture).mapping_to_variant().has_value());
}

#undef TOUCH_INVALID

TEST(cpp_accessors, rich_scene_and_lookups) {
	/* clang-format off */
	const tpbrt::scene s = load(
		"Camera \"realistic\" \"string aperture\" \"aperture.exr\"\n"
		"MakeNamedMedium \"smoke\" \"string type\" \"homogeneous\" \"string preset\" \"Skin1\"\n"
		"WorldBegin\n"
		"Texture \"uv\" \"float\" \"checkerboard\" \"string mapping\" \"uv\"\n"
		"Texture \"sph\" \"float\" \"checkerboard\" \"string mapping\" \"spherical\"\n"
		"Texture \"cyl\" \"float\" \"checkerboard\" \"string mapping\" \"cylindrical\"\n"
		"Texture \"pla\" \"float\" \"checkerboard\" \"string mapping\" \"planar\" \"vector3 v1\" [ 1 0 0 ] \"vector3 v2\" [ 0 1 0 ]\n"
		"Texture \"cube\" \"spectrum\" \"checkerboard\" \"integer dimension\" 3\n"
		"MakeNamedMaterial \"bumpy\" \"string type\" \"diffuse\" \"texture displacement\" \"uv\" \"texture reflectance\" \"cube\"\n"
		"MakeNamedMaterial \"normal\" \"string type\" \"diffuse\" \"string normalmap\" \"normal.png\"\n"
		"MakeNamedMaterial \"copper\" \"string type\" \"conductor\" \"rgb reflectance\" [ .9 .5 .3 ]\n"
		"MakeNamedMaterial \"coated\" \"string type\" \"coatedconductor\" \"rgb reflectance\" [ .9 .5 .3 ]\n"
		"MakeNamedMaterial \"skin\" \"string type\" \"subsurface\" \"string name\" \"Skin1\"\n"
		"MakeNamedMaterial \"file\" \"string type\" \"diffuse\" \"spectrum reflectance\" \"reflectance.spd\"\n"
		"MakeNamedMaterial \"hot\" \"string type\" \"diffuse\" \"blackbody reflectance\" 3000\n"
		"NamedMaterial \"bumpy\"\n"
		"AttributeBegin\n"
		"  AreaLightSource \"diffuse\" \"rgb L\" [ 1 1 1 ] \"string filename\" \"emission.exr\"\n"
		"  MediumInterface \"smoke\" \"\"\n"
		"  Shape \"sphere\"\n"
		"AttributeEnd\n"
		"ObjectBegin \"ball\"\n"
		"  Shape \"sphere\"\n"
		"ObjectEnd\n"
		"ObjectInstance \"ball\"\n");
	/* clang-format on */
	touch(s);

		for (const tpbrt::shape shape : s.shapes()) {
			touch(s.transforms()[shape.transform().start_transform()]);
			touch(tpbrt::get_transform(s.transforms(), shape.transform().end_transform()));
			touch(s.materials()[shape.material()]);
			touch(tpbrt::get_material(s.materials(), shape.material()));
			touch(s.lights().area_lights()[shape.area_light()]);
			touch(tpbrt::get_area_light(s.lights().area_lights(), shape.area_light()));
			touch(s.medias()[shape.interior_media_handle()]);
			touch(tpbrt::get_media(s.medias(), shape.interior_media_handle()));
		}
		for (const tpbrt::material material : s.materials()) {
			EXPECT_TRUE(s.materials()[material.name().to_string_view()]);
			EXPECT_TRUE(tpbrt::get_material(s.materials(), material.name().to_string_view()));
				if (const auto diffuse = material.as_diffuse()) { touch(s.textures()[diffuse->reflectance()]); }
		}
		for (const tpbrt::texture texture : s.textures()) {
			EXPECT_TRUE(s.textures()[texture.name().to_string_view()]);
			EXPECT_TRUE(tpbrt::get_texture(s.textures(), texture.name().to_string_view()));
		}
		for (const tpbrt::media media : s.medias()) {
			EXPECT_TRUE(s.medias()[media.name().to_string_view()]);
			EXPECT_TRUE(tpbrt::get_media(s.medias(), media.name().to_string_view()));
		}
		for (const tpbrt::object object : s.objects()) {
			EXPECT_TRUE(s.objects()[object.name().to_string_view()]);
			EXPECT_TRUE(tpbrt::get_object(s.objects(), object.name().to_string_view()));
			touch(object.begin() == object.end());
		}
		for (const tpbrt::object_instance instance : s.instances()) {
			touch(s.objects()[instance.object()]);
			touch(tpbrt::get_object(s.objects(), instance.object()));
		}
}
