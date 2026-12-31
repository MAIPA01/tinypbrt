// NOLINTBEGIN(readability-function-cognitive-complexity, readability-magic-numbers)
#include <pch.hpp>

#include <test_helpers.hpp>

#include <tinypbrt/detail/noise_internal.h>

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

using namespace tpbrt_test;

namespace {
	// Expected values printed by the code of pbrt-v4 itself (InsidePolkaDot, Checkerboard and Noise of
	// src/pbrt/textures.cpp and src/pbrt/util/noise.cpp compiled on their own), not by the code under test.

	/* clang-format off */
	// "dots" with uscale = vscale = 4 at 32 x 32 pixels, '#' inside a dot
	const tpbrt_char_t* const PbrtDots[32] = {
		".............######..######.....",
		".............#####....#####.....",
		"..............###.....####......",
		"................................",
		"................................",
		"###....##..............##......#",
		"###...####.....###....####....##",
		"###..######...#####..######...##",
		"###..######...#####..######...##",
		"###...#####...#####...#####...##",
		".......###....#####...####......",
		"................#...............",
		"................................",
		"#......###.....###.....##.......",
		"##....#####...#####...####.....#",
		"###...######..#####..######...##",
		"###...######..#####..######...##",
		"###....####...#####...####....##",
		"##......##.....###.....##......#",
		"................................",
		"................................",
		"................................",
		"##..............................",
		"###.............................",
		"###.............................",
		"###.............................",
		"##..............................",
		"................................",
		"................................",
		"................................",
		"................................",
		"................................",
	};

	// weight of tex2 of a 2D "checkerboard" with uscale 3, vscale 2, udelta 0.25 at 8 x 8 pixels (filter width of a pixel)
	const tpbrt_float_t PbrtCheckerboard[64] = {
		0.764060378f, 0.654321015f, 0.345678985f, 0.235939622f, 0.441700965f, 0.722908139f, 0.722908139f, 0.441700965f,
		0.975308657f, 0.777777791f, 0.222222209f, 0.0246913433f, 0.395061731f, 0.901234567f, 0.901234567f, 0.395061731f,
		0.975308657f, 0.777777791f, 0.222222209f, 0.0246913433f, 0.395061731f, 0.901234567f, 0.901234567f, 0.395061731f,
		0.764060378f, 0.654321015f, 0.345678985f, 0.235939622f, 0.441700965f, 0.722908139f, 0.722908139f, 0.441700965f,
		0.235939622f, 0.345678985f, 0.654321015f, 0.764060378f, 0.558299065f, 0.277091891f, 0.277091891f, 0.558299065f,
		0.0246913433f, 0.222222209f, 0.777777791f, 0.975308657f, 0.604938269f, 0.0987654328f, 0.0987654328f, 0.604938269f,
		0.0246913433f, 0.222222209f, 0.777777791f, 0.975308657f, 0.604938269f, 0.0987654328f, 0.0987654328f, 0.604938269f,
		0.235939622f, 0.345678985f, 0.654321015f, 0.764060378f, 0.558299065f, 0.277091891f, 0.277091891f, 0.558299065f,
	};
	/* clang-format on */

	constexpr tpbrt_uint_t Generate = TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES;
	constexpr tpbrt_float_t Eps		= 1e-6f;

	test_scene load(const std::string& world, const tpbrt_uint_t width = 0u, const tpbrt_uint_t height = 0u,
	  const tpbrt_uint_t flags = Generate) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		options.texture_image_width	 = width;
		options.texture_image_height = height;
		return { "WorldBegin\n" + world, &options };
	}

	const tpbrt_scene_texture_images_t* texture_images_of(const tpbrt_scene_t& scene) {
		return reinterpret_cast<const tpbrt_scene_texture_images_t*>(tpbrt_scene_find_extension(&scene,
		  TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES));
	}

	/// Image of a texture (nullptr when it has none).
	const tpbrt_image_t* image_of(const tpbrt_scene_t& scene, const tpbrt_size_t texture) {
		const tpbrt_scene_texture_images_t* const images = texture_images_of(scene);
			if (images == nullptr || images->textures[texture].image_idx == TPBRT_IMAGE_IDX_INVALID) { return nullptr; }
		return &images->images[images->textures[texture].image_idx];
	}

	std::vector<tpbrt_float_t> values_of(const tpbrt_image_t& image) {
		return { image.f32_pixels, image.f32_pixels + (static_cast<tpbrt_size_t>(image.width) * image.height * image.channels) };
	}
} // namespace

TEST(texture_images, scene_without_the_flags_has_none) {
	const test_scene scene = load("Texture \"c\" \"float\" \"checkerboard\"\n", 0u, 0u, 0u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	EXPECT_EQ(texture_images_of(*scene), nullptr);
}

TEST(texture_images, generating_works_in_every_build) { EXPECT_NE(tpbrt_supported_load_option_flags() & Generate, 0u); }

TEST(texture_images, noise_is_the_noise_of_pbrt) {
	EXPECT_NEAR(tpbrt_noise(0.3f, 1.7f, 0.5f), 0.375713289f, Eps);
	EXPECT_NEAR(tpbrt_noise(-12.25f, 3.5f, 0.75f), 0.134297371f, Eps);
	EXPECT_NEAR(tpbrt_noise(100.1f, -0.9f, 7.3f), -0.292790562f, Eps);
	EXPECT_EQ(tpbrt_noise(3.0f, -7.0f, 11.0f), 0.0f) << "0 at integer coordinates";
}

// pbrt-v4 uses "inside" outside of the dots and "outside" inside of them
TEST(texture_images, dots_are_the_dots_of_pbrt) {
	const test_scene scene = load("Texture \"d\" \"float\" \"dots\" \"float uscale\" 4 \"float vscale\" 4\n", 32u, 32u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_image_t* const image = image_of(*scene, 0);
	ASSERT_NE(image, nullptr);
	ASSERT_EQ(image->width, 32u);
	ASSERT_EQ(image->height, 32u);
	ASSERT_EQ(image->channels, 1u);
	EXPECT_EQ(image->format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(image->file_name.size, 0u);
		for (tpbrt_uint_t y = 0u; y < 32u; ++y) {
			std::string row;
				for (tpbrt_uint_t x = 0u; x < 32u; ++x) {
					// inside 1, outside 0 (the defaults)
					row += image->f32_pixels[(y * 32u) + x] == 0.0f ? '#' : '.';
				}
			EXPECT_EQ(row, PbrtDots[y]) << "row " << y;
		}
}

TEST(texture_images, inputs_get_the_color_space_of_the_texture) {
	const test_scene scene =
	  load("ColorSpace \"rec2020\"\n"
		   "Texture \"red\" \"spectrum\" \"constant\" \"rgb value\" [ 1 0 0 ]\n"
		   "Texture \"half\" \"float\" \"constant\" \"float value\" 0.5\n"
		   "ColorSpace \"srgb\"\n"
		   "Texture \"scaled\" \"spectrum\" \"scale\" \"texture tex\" \"red\" \"texture scale\" \"half\"\n",
		1u, 1u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_image_t* const red	  = image_of(*scene, 0);
	const tpbrt_image_t* const scaled = image_of(*scene, 2);
	ASSERT_NE(red, nullptr);
	ASSERT_NE(scaled, nullptr);
	EXPECT_EQ(red->color_space, TPBRT_COLOR_SPACE_REC_2020);
	EXPECT_EQ(scaled->color_space, TPBRT_COLOR_SPACE_SRGB);
	const std::vector<tpbrt_float_t> rec2020 { 1.0f, 0.0f, 0.0f };
	EXPECT_EQ(values_of(*red), rec2020);
	const std::vector<tpbrt_float_t> values = values_of(*scaled);
	ASSERT_EQ(values.size(), 3u);
	EXPECT_NEAR(values[0], 0.5f * 1.6605f, 1e-3f);
	EXPECT_NEAR(values[1], 0.5f * -0.1246f, 1e-3f);
	EXPECT_NEAR(values[2], 0.5f * -0.0182f, 1e-3f);
}

TEST(texture_images, checkerboard_is_antialiased_like_pbrt) {
	const test_scene scene = load("Texture \"c\" \"spectrum\" \"checkerboard\" \"float uscale\" 3 \"float vscale\" 2 "
								  "\"float udelta\" 0.25 \"rgb tex1\" [ 1 0.5 0 ] \"rgb tex2\" [ 0 0.25 1 ]\n",
	  8u, 8u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_image_t* const image = image_of(*scene, 0);
	ASSERT_NE(image, nullptr);
	ASSERT_EQ(image->channels, 3u);
	const std::vector<tpbrt_float_t> values = values_of(*image);
	ASSERT_EQ(values.size(), 64u * 3u);
		for (tpbrt_size_t i = 0; i < 64u; ++i) {
			const tpbrt_float_t w = PbrtCheckerboard[i];
			EXPECT_NEAR(values[(i * 3u) + 0u], 1.0f - w, Eps) << i;
			EXPECT_NEAR(values[(i * 3u) + 1u], ((1.0f - w) * 0.5f) + (w * 0.25f), Eps) << i;
			EXPECT_NEAR(values[(i * 3u) + 2u], w, Eps) << i;
		}
}

TEST(texture_images, sharp_checkerboard_far_from_the_edges) {
	// 2 x 2 checks of 64 x 64 pixels: pixel centers away from the edges are exactly tex1 or tex2
	const test_scene scene = load("Texture \"c\" \"float\" \"checkerboard\" \"float uscale\" 2 \"float vscale\" 2 "
								  "\"float tex1\" 0.25 \"float tex2\" 0.75\n",
	  128u, 128u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_image_t* const image = image_of(*scene, 0);
	ASSERT_NE(image, nullptr);
	// row 0 is v = 1: the top left check is cell (s, t) = (0, 1), odd, so tex2
	EXPECT_EQ(image->f32_pixels[(10u * 128u) + 10u], 0.75f);
	EXPECT_EQ(image->f32_pixels[(10u * 128u) + 100u], 0.25f);
	EXPECT_EQ(image->f32_pixels[(100u * 128u) + 10u], 0.25f);
	EXPECT_EQ(image->f32_pixels[(100u * 128u) + 100u], 0.75f);
}

TEST(texture_images, bilerp_constant_mix_and_scale) {
	const test_scene scene = load(
	  // 0: (1 - s)(1 - t) v00 + s (1 - t) v10 + (1 - s) t v01 + s t v11
	  "Texture \"b\" \"float\" \"bilerp\" \"float v00\" 0 \"float v10\" 1 \"float v01\" 2 \"float v11\" 4\n"
	  // 1, 2: constants are 1 x 1
	  "Texture \"k\" \"spectrum\" \"constant\" \"rgb value\" [ 0.1 0.2 0.3 ]\n"
	  "Texture \"f\" \"float\" \"constant\" \"float value\" 0.5\n"
	  // 3: mix of a texture and a constant gets the resolution of the texture
	  "Texture \"m\" \"float\" \"mix\" \"texture tex1\" \"b\" \"float tex2\" 10 \"float amount\" 0.25\n"
	  // 4: scale by a texture
	  "Texture \"s\" \"spectrum\" \"scale\" \"texture tex\" \"k\" \"texture scale\" \"f\"\n"
	  // 5: amount from a texture
	  "Texture \"a\" \"float\" \"mix\" \"float tex1\" 0 \"float tex2\" 1 \"texture amount\" \"b\"\n",
	  4u, 2u
	);
	ASSERT_TRUE(scene.ok()) << scene.error();

	const tpbrt_image_t* const bilerp = image_of(*scene, 0);
	ASSERT_NE(bilerp, nullptr);
	ASSERT_EQ(bilerp->width, 4u);
	ASSERT_EQ(bilerp->height, 2u);
	const auto bilerp_at = [](const tpbrt_float_t s, const tpbrt_float_t t) {
		return ((1 - s) * (1 - t) * 0.0f) + (s * (1 - t) * 1.0f) + ((1 - s) * t * 2.0f) + (s * t * 4.0f);
	};
		for (tpbrt_uint_t y = 0u; y < 2u; ++y) {
				for (tpbrt_uint_t x = 0u; x < 4u; ++x) {
					const tpbrt_float_t u = (static_cast<tpbrt_float_t>(x) + 0.5f) / 4.0f;
					const tpbrt_float_t v = 1.0f - ((static_cast<tpbrt_float_t>(y) + 0.5f) / 2.0f);
					EXPECT_NEAR(bilerp->f32_pixels[(y * 4u) + x], bilerp_at(u, v), Eps) << x << ", " << y;
				}
		}

	const tpbrt_image_t* const constant = image_of(*scene, 1);
	ASSERT_NE(constant, nullptr);
	EXPECT_EQ(constant->width, 1u);
	EXPECT_EQ(constant->height, 1u);
	const std::vector<tpbrt_float_t> constant_rgb { 0.1f, 0.2f, 0.3f };
	EXPECT_EQ(values_of(*constant), constant_rgb);
	EXPECT_EQ(values_of(*image_of(*scene, 2)), std::vector<tpbrt_float_t> { 0.5f });

	const tpbrt_image_t* const mix = image_of(*scene, 3);
	ASSERT_NE(mix, nullptr);
	EXPECT_EQ(mix->width, 4u);
	EXPECT_EQ(mix->height, 2u);
		for (tpbrt_size_t i = 0; i < 8u; ++i) { EXPECT_NEAR(mix->f32_pixels[i], (0.75f * bilerp->f32_pixels[i]) + 2.5f, Eps); }

	const tpbrt_image_t* const scaled = image_of(*scene, 4);
	ASSERT_NE(scaled, nullptr);
	EXPECT_EQ(scaled->width, 1u) << "every input is constant";
	const std::vector<tpbrt_float_t> scaled_values = values_of(*scaled);
	ASSERT_EQ(scaled_values.size(), 3u);
	EXPECT_NEAR(scaled_values[0], 0.05f, Eps);
	EXPECT_NEAR(scaled_values[1], 0.1f, Eps);
	EXPECT_NEAR(scaled_values[2], 0.15f, Eps);

	const tpbrt_image_t* const amount = image_of(*scene, 5);
	ASSERT_NE(amount, nullptr);
		for (tpbrt_size_t i = 0; i < 8u; ++i) { EXPECT_NEAR(amount->f32_pixels[i], bilerp->f32_pixels[i], Eps); }
}

TEST(texture_images, spectra_become_rgb_like_convert_spectra_to_rgb) {
	const std::string world	   = "ColorSpace \"rec2020\"\n"
								 "Texture \"k\" \"spectrum\" \"constant\" \"blackbody value\" 3000\n";
	const test_scene generated = load(world);
	ASSERT_TRUE(generated.ok()) << generated.error();
	EXPECT_EQ(generated->textures.textures[0].color_space, TPBRT_COLOR_SPACE_REC_2020);
	const tpbrt_image_t* const image = image_of(*generated, 0);
	ASSERT_NE(image, nullptr);

	const test_scene converted = load(world, 0u, 0u, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
	ASSERT_TRUE(converted.ok()) << converted.error();
	const tpbrt_spectrum_t& rgb = converted->textures.textures[0].as.constant.value.as.spectrum;
	ASSERT_EQ(rgb.type, TPBRT_SPECTRUM_TYPE_RGB);
	const std::vector<tpbrt_float_t> converted_rgb { rgb.as.rgb.r, rgb.as.rgb.g, rgb.as.rgb.b };
	EXPECT_EQ(values_of(*image), converted_rgb);
	EXPECT_EQ(generated->textures.textures[0].as.constant.value.as.spectrum.type, TPBRT_SPECTRUM_TYPE_BLACKBODY)
	  << "the texture itself is not changed";
}

TEST(texture_images, textures_that_need_the_surface_get_none) {
	const test_scene scene = load("Texture \"fbm\" \"float\" \"fbm\"\n"
								  "Texture \"wrinkled\" \"float\" \"wrinkled\"\n"
								  "Texture \"windy\" \"float\" \"windy\"\n"
								  "Texture \"marble\" \"spectrum\" \"marble\"\n"
								  "Texture \"checks3d\" \"float\" \"checkerboard\" \"integer dimension\" 3\n"
								  "Texture \"dir\" \"float\" \"directionmix\"\n"
								  "Texture \"sphere\" \"float\" \"checkerboard\" \"string mapping\" \"spherical\"\n"
								  "Texture \"planar\" \"float\" \"dots\" \"string mapping\" \"planar\"\n"
								  "Texture \"mixfbm\" \"float\" \"mix\" \"texture tex1\" \"fbm\"\n"
								  // the mapping of a mix is not used
								  "Texture \"ok\" \"float\" \"mix\" \"string mapping\" \"spherical\"\n",
	  4u, 4u);
	ASSERT_TRUE(scene.ok()) << scene.error();
		for (tpbrt_size_t i = 0u; i < 9u; ++i) {
			EXPECT_EQ(image_of(*scene, i), nullptr) << scene->textures.textures[i].name.data;
		}
	EXPECT_NE(image_of(*scene, 9), nullptr);
	EXPECT_EQ(texture_images_of(*scene)->images_count, 1u);
}

namespace {
	struct resolution_log {
		std::vector<tpbrt_size_t> textures;
	};

	tpbrt_bool_t choose_resolution(void* const user_data, const tpbrt_textures_list_t* const textures,
	  const tpbrt_size_t texture_idx, tpbrt_uint_t* const width, tpbrt_uint_t* const /*height*/) {
		static_cast<resolution_log*>(user_data)->textures.push_back(texture_idx);
		const std::string name(textures->textures[texture_idx].name.data, textures->textures[texture_idx].name.size);
			if (name == "skipped") { return TPBRT_FALSE; }
			if (name == "zero") { *width = 0u; }
			if (name == "dots") {
				// a resolution per type: twice the default across
				*width *= 2u;
			}
		return TPBRT_TRUE;
	}
} // namespace

TEST(texture_images, resolution_from_the_rules_and_the_callback) {
	resolution_log log;
	tpbrt_load_options_t options	 = TPBRT_LOAD_OPTIONS_INIT;
	options.flags					 = Generate;
	options.texture_image_width		 = 6u;
	options.texture_image_height	 = 3u;
	options.texture_image_resolution = choose_resolution;
	options.texture_image_user_data	 = &log;
	const test_scene scene("WorldBegin\n"
						   "Texture \"dots\" \"float\" \"dots\"\n"
						   "Texture \"skipped\" \"float\" \"checkerboard\"\n"
						   "Texture \"zero\" \"float\" \"bilerp\"\n"
						   "Texture \"fbm\" \"float\" \"fbm\"\n"
						   "Texture \"k\" \"float\" \"constant\"\n",
	  &options);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const std::vector<tpbrt_size_t> asked { 0u, 1u, 2u, 4u };
	EXPECT_EQ(log.textures, asked) << "only textures that can get an image";

	const tpbrt_image_t* const dots = image_of(*scene, 0);
	ASSERT_NE(dots, nullptr);
	EXPECT_EQ(dots->width, 12u);
	EXPECT_EQ(dots->height, 3u);
	EXPECT_EQ(image_of(*scene, 1), nullptr);
	EXPECT_EQ(image_of(*scene, 2), nullptr);
	EXPECT_EQ(image_of(*scene, 4)->width, 1u);

	// the default resolution
	const test_scene defaults = load("Texture \"c\" \"float\" \"checkerboard\"\n");
	ASSERT_TRUE(defaults.ok()) << defaults.error();
	EXPECT_EQ(image_of(*defaults, 0)->width, 512u);
	EXPECT_EQ(image_of(*defaults, 0)->height, 512u);

	// too large in the options
	EXPECT_EQ(load("", TPBRT_TEXTURE_IMAGE_MAX_SIZE + 1u).error(), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(texture_images, out_of_memory_leaks_nothing) {
	const std::string source = "WorldBegin\n"
							   "Texture \"c\" \"float\" \"checkerboard\" \"float uscale\" 4\n"
							   "Texture \"d\" \"spectrum\" \"dots\" \"blackbody inside\" 5000\n"
							   "Texture \"m\" \"spectrum\" \"mix\" \"texture tex1\" \"d\" \"texture amount\" \"c\"\n"
							   "Texture \"k\" \"float\" \"constant\" \"float value\" 2\n";
	bool loaded				 = false;
		for (tpbrt_longlong_t fail_after = 0; fail_after < 100'000 && !loaded; ++fail_after) {
			counting_allocator counter;
			counter.fail_after			 = fail_after;
			tpbrt_load_options_t options = options_with_allocator(&counter.native, Generate);
			options.texture_image_width	 = 4u;
			options.texture_image_height = 4u;
			{
				const test_scene scene(source, &options);
				loaded = scene.ok();
					if (!loaded) { ASSERT_EQ(scene.error(), TPBRT_ERROR_OUT_OF_MEMORY) << "failing call " << fail_after; }
			}
			ASSERT_EQ(counter.blocks.load(), 0) << "failing call " << fail_after;
		}
	EXPECT_TRUE(loaded);
}

// NOLINTEND(readability-function-cognitive-complexity, readability-magic-numbers)
