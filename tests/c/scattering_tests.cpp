// Subsurface scattering: material "subsurface" ("name" / "sigma_a" + "sigma_s") and media "preset",
// semantics as in pbrt-v4 (SubsurfaceMaterial::Create, HomogeneousMedium::Create).
#include <pch.hpp>

#include <tinypbrt/detail/scene.h>

#include <test_helpers.hpp>

using namespace tpbrt_test;

namespace {
	const tpbrt_material_t& last_material(const test_scene& s) {
		EXPECT_GE(s->materials.count, 1u);
		return s->materials.materials[s->materials.count - 1u];
	}

	const tpbrt_spectrum_t& spectrum(const tpbrt_texture_handle_t& h) {
		EXPECT_EQ(h.value_type, TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM);
		return h.as.spectrum;
	}

	void expect_rgb(const tpbrt_spectrum_t& sp, const tpbrt_float_t r, const tpbrt_float_t g, const tpbrt_float_t b) {
		ASSERT_EQ(sp.type, TPBRT_SPECTRUM_TYPE_RGB);
		EXPECT_FLOAT_EQ(sp.as.rgb.r, r);
		EXPECT_FLOAT_EQ(sp.as.rgb.g, g);
		EXPECT_FLOAT_EQ(sp.as.rgb.b, b);
	}
} // namespace

TEST(scattering, subsurface_without_name_uses_default_sigma) {
	const test_scene s("WorldBegin\nMaterial \"subsurface\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_subsurface_scattering_t& sc = last_material(s).as.subsurface.scattering;
	ASSERT_EQ(sc.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA);
	/// NOLINTBEGIN(readability-magic-numbers)
	// pbrt-v4: RGB(.0011, .0024, .014) and RGB(2.55, 3.21, 3.77)
	expect_rgb(spectrum(sc.as.sigma.a), 0.0011f, 0.0024f, 0.014f);
	expect_rgb(spectrum(sc.as.sigma.s), 2.55f, 3.21f, 3.77f);
	/// NOLINTEND(readability-magic-numbers)
}

TEST(scattering, subsurface_sigma_a_and_sigma_s_are_separate) {
	const test_scene s("WorldBegin\nMaterial \"subsurface\" \"rgb sigma_a\" [ 1 2 3 ] \"rgb sigma_s\" [ 4 5 6 ]\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_subsurface_scattering_t& sc = last_material(s).as.subsurface.scattering;
	ASSERT_EQ(sc.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA);
	/// NOLINTBEGIN(readability-magic-numbers)
	expect_rgb(spectrum(sc.as.sigma.a), 1.0f, 2.0f, 3.0f);
	expect_rgb(spectrum(sc.as.sigma.s), 4.0f, 5.0f, 6.0f);
	/// NOLINTEND(readability-magic-numbers)
}

TEST(scattering, subsurface_named_builtin) {
	const test_scene s("WorldBegin\nMaterial \"subsurface\" \"string name\" \"Head & Shoulders Shampoo\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_subsurface_scattering_t& sc = last_material(s).as.subsurface.scattering;
	ASSERT_EQ(sc.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_BUILTIN);
	EXPECT_EQ(sc.as.builtin, TPBRT_SCATTERING_BUILTIN_HEAD_AND_SHOULDERS_SHAMPOO);
}

TEST(scattering, subsurface_empty_name_is_not_a_builtin) {
	// pbrt-v4: `if (!name.empty())` - an empty name falls back to sigma_a / sigma_s
	const test_scene s("WorldBegin\nMaterial \"subsurface\" \"string name\" \"\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(last_material(s).as.subsurface.scattering.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA);
}

TEST(scattering, subsurface_unknown_name_is_an_error) {
	EXPECT_EQ(test_scene("WorldBegin\nMaterial \"subsurface\" \"string name\" \"Lava\"\n").error(),
	  TPBRT_ERROR_INVALID_SCATTERING_BUILTIN);
}

TEST(scattering, named_subsurface_material) {
	const test_scene s("WorldBegin\nMakeNamedMaterial \"skin\" \"string type\" \"subsurface\" \"string name\" \"Skin1\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	EXPECT_EQ(last_material(s).as.subsurface.scattering.as.builtin, TPBRT_SCATTERING_BUILTIN_SKIN_1);
}

TEST(scattering, media_preset) {
	// clang-format off
	const test_scene s("MakeNamedMedium \"m\" \"string type\" \"homogeneous\" \"string preset\" \"Pacific Ocean Surface Water\"\n"
				  "MakeNamedMedium \"g\" \"string type\" \"uniformgrid\" \"string preset\" \"Ketchup\"\n"
				  "  \"integer nx\" 1 \"integer ny\" 1 \"integer nz\" 1 \"float density\" [ 1 ]\n"
				  "WorldBegin\n");
	// clang-format on
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->medias.count, 2u);
	const tpbrt_media_scattering_t& homogeneous = s->medias.medias[0].as.homogeneous.scattering;
	ASSERT_EQ(homogeneous.type, TPBRT_MEDIA_SCATTERING_VALUE_PRESET);
	EXPECT_EQ(homogeneous.as.preset, TPBRT_SCATTERING_BUILTIN_PACIFIC_OCEAN_SURFACE_WATER);
	const tpbrt_media_scattering_t& grid = s->medias.medias[1].as.uniform_grid.scattering;
	ASSERT_EQ(grid.type, TPBRT_MEDIA_SCATTERING_VALUE_PRESET);
	EXPECT_EQ(grid.as.preset, TPBRT_SCATTERING_BUILTIN_KETCHUP);
}

TEST(scattering, media_sigma_and_empty_preset) {
	// clang-format off
	const test_scene s("MakeNamedMedium \"m\" \"string type\" \"homogeneous\" \"string preset\" \"\"\n"
				  "  \"rgb sigma_a\" [ 1 2 3 ] \"rgb sigma_s\" [ 4 5 6 ]\nWorldBegin\n");
	// clang-format on
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_media_scattering_t& sc = s->medias.medias[0].as.homogeneous.scattering;
	ASSERT_EQ(sc.type, TPBRT_MEDIA_SCATTERING_VALUE_SIGMA);
	/// NOLINTBEGIN(readability-magic-numbers)
	expect_rgb(sc.as.sigma.a, 1.0f, 2.0f, 3.0f);
	expect_rgb(sc.as.sigma.s, 4.0f, 5.0f, 6.0f);
	/// NOLINTEND(readability-magic-numbers)
}

TEST(scattering, every_builtin_name_parses) {
	static const tpbrt_char_t* const NAMES[] = { "Apple", "Chicken1", "Chicken2", "Cream", "Ketchup", "Marble", "Potato",
		"Skimmilk", "Skin1", "Skin2", "Spectralon", "Wholemilk", "Lowfat Milk", "Reduced Milk", "Regular Milk", "Espresso",
		"Mint Mocha Coffee", "Lowfat Soy Milk", "Regular Soy Milk", "Lowfat Chocolate Milk", "Regular Chocolate Milk", "Coke",
		"Pepsi", "Sprite", "Gatorade", "Chardonnay", "White Zinfandel", "Merlot", "Budweiser Beer", "Coors Light Beer", "Clorox",
		"Apple Juice", "Cranberry Juice", "Grape Juice", "Ruby Grapefruit Juice", "White Grapefruit Juice", "Shampoo",
		"Strawberry Shampoo", "Head & Shoulders Shampoo", "Lemon Tea Powder", "Orange Powder", "Pink Lemonade Powder",
		"Cappuccino Powder", "Salt Powder", "Sugar Powder", "Suisse Mocha Powder", "Pacific Ocean Surface Water" };
	static_assert(std::size(NAMES) == TPBRT_SCATTERING_BUILTIN_MAX_NUM + 1, "pbrt-v4 has 47 measured media");
		for (tpbrt_size_t i = 0; i <= TPBRT_SCATTERING_BUILTIN_MAX_NUM; ++i) {
			const test_scene s(std::string("WorldBegin\nMaterial \"subsurface\" \"string name\" \"") + NAMES[i] + "\"\n");
			ASSERT_TRUE(s.ok()) << NAMES[i] << ": " << s.error();
			EXPECT_EQ(static_cast<tpbrt_size_t>(last_material(s).as.subsurface.scattering.as.builtin), i) << NAMES[i];
		}
}

TEST(scattering, coord_sys_transform_uses_the_stored_system) {
	// regression: tpbrt_coord_system_map_get returns tpbrt_result_t (TPBRT_SUCCESS == 0 == TPBRT_FALSE)
	const test_scene s("WorldBegin\n"
					   "Translate 1 2 3\n"
					   "CoordinateSystem \"a\"\n"
					   "Identity\n"
					   "CoordSysTransform \"a\"\n"
					   "Shape \"sphere\"\n");
	ASSERT_TRUE(s.ok()) << s.error();
	ASSERT_EQ(s->shapes.count, 1u);
}

// region RESOLVE_BUILTIN_SCATTERING
namespace {
	tpbrt_load_options_t resolve_scattering() {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING;
		return options;
	}

	void expect_rgb_near(const tpbrt_spectrum_t& sp, const tpbrt_float_t r, const tpbrt_float_t g, const tpbrt_float_t b) {
		constexpr tpbrt_float_t Eps = 1e-3f;
		ASSERT_EQ(sp.type, TPBRT_SPECTRUM_TYPE_RGB);
		EXPECT_NEAR(sp.as.rgb.r, r, Eps);
		EXPECT_NEAR(sp.as.rgb.g, g, Eps);
		EXPECT_NEAR(sp.as.rgb.b, b, Eps);
	}
} // namespace

/// NOLINTBEGIN(readability-magic-numbers)
TEST(scattering, resolve_media_preset) {
	const tpbrt_load_options_t options = resolve_scattering();
	const test_scene s("MakeNamedMedium \"m\" \"string type\" \"homogeneous\" \"string preset\" \"Apple\" \"float g\" 0.5\n"
					   "WorldBegin\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_media_homogeneous_params_t& m = s->medias.medias[0].as.homogeneous;
	ASSERT_EQ(m.scattering.type, TPBRT_MEDIA_SCATTERING_VALUE_SIGMA);
	// pbrt-v4 media.cpp: sigma_prime_s RGB(2.29, 2.39, 1.97), sigma_a RGB(0.0030, 0.0034, 0.046)
	expect_rgb(m.scattering.as.sigma.a, 0.0030f, 0.0034f, 0.046f);
	expect_rgb(m.scattering.as.sigma.s, 2.29f, 2.39f, 1.97f);
	EXPECT_FLOAT_EQ(m.g, 0.5f) << "media keep g, like pbrt-v4";
}

TEST(scattering, resolve_subsurface_name_sets_g_to_zero) {
	const tpbrt_load_options_t options = resolve_scattering();
	const test_scene s("WorldBegin\nMaterial \"subsurface\" \"string name\" \"Skin1\" \"float g\" 0.7\n", &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_material_subsurface_params_t& m = last_material(s).as.subsurface;
	ASSERT_EQ(m.scattering.type, TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA);
	expect_rgb(spectrum(m.scattering.as.sigma.a), 0.032f, 0.17f, 0.48f);
	expect_rgb(spectrum(m.scattering.as.sigma.s), 0.74f, 0.88f, 1.01f);
	ASSERT_EQ(spectrum(m.g).type, TPBRT_SPECTRUM_TYPE_CONSTANT);
	EXPECT_EQ(spectrum(m.g).as.constant, 0.0f) << "the values are reduced scattering coefficients";
}

TEST(scattering, resolve_converts_srgb_to_the_color_space) {
	const tpbrt_load_options_t options = resolve_scattering();
	const test_scene s("ColorSpace \"rec2020\"\n"
					   "MakeNamedMedium \"m\" \"string type\" \"homogeneous\" \"string preset\" \"Apple\"\nWorldBegin\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	// BT.709 to BT.2020 (both D65): [0.6274 0.3293 0.0433; 0.0691 0.9195 0.0114; 0.0164 0.0880 0.8956]
	expect_rgb_near(s->medias.medias[0].as.homogeneous.scattering.as.sigma.s, 2.3091f, 2.3783f, 2.0122f);
}

TEST(scattering, resolve_with_rgb_conversion) {
	tpbrt_load_options_t options = resolve_scattering();
	options.flags |= TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB;
	const test_scene s("MakeNamedMedium \"m\" \"string type\" \"uniformgrid\" \"string preset\" \"Ketchup\"\n"
					   "  \"integer nx\" 1 \"integer ny\" 1 \"integer nz\" 1 \"float density\" [ 1 ]\nWorldBegin\n",
	  &options);
	ASSERT_TRUE(s.ok()) << s.error();
	const tpbrt_media_scattering_t& sc = s->medias.medias[0].as.uniform_grid.scattering;
	ASSERT_EQ(sc.type, TPBRT_MEDIA_SCATTERING_VALUE_SIGMA);
	expect_rgb(sc.as.sigma.a, 0.061f, 0.97f, 1.45f);
}

/// NOLINTEND(readability-magic-numbers)

// endregion
