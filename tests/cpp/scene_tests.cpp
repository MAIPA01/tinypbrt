// Loading scenes with the C++ API: errors, ownership, scene_view over a C scene.
#include <cpp_test_helpers.hpp>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

using namespace tpbrt_cpp_test;

TEST(cpp_scene, load_from_memory) {
	const auto loaded = tpbrt::load_scene_from_memory("Film \"rgb\" \"integer xresolution\" 320\nWorldBegin\nShape \"sphere\"\n");
	ASSERT_TRUE(loaded.has_value()) << tpbrt::get_result_message(loaded.error());
	EXPECT_EQ(loaded->film().x_resolution(), 320u);
	EXPECT_EQ(loaded->shapes().size(), 1u);
	EXPECT_EQ(loaded->shapes()[0].type(), tpbrt::shape_type::Sphere);
}

TEST(cpp_scene, load_from_c_string_and_static_functions) {
	constexpr auto Text = "WorldBegin\nShape \"disk\"\n";
	const auto a		= tpbrt::load_scene_from_memory(Text);
	const auto b		= tpbrt::scene::load_from_memory(std::string(Text), ".");
	ASSERT_TRUE(a && b);
	EXPECT_EQ(a->shapes()[0].type(), tpbrt::shape_type::Disk);
	EXPECT_EQ(a->shapes(), b->shapes());
	EXPECT_EQ(tpbrt::load_scene_from_memory(static_cast<const tpbrt::char_t*>(nullptr)), tpbrt::result::InvalidPointer);
}

TEST(cpp_scene, errors_are_returned_not_thrown) {
	EXPECT_EQ(load_error("WorldBegin\nShape \"sphere\" \"string radius\" \"2\"\n"), tpbrt::result::ParamTypeMismatch);
	EXPECT_EQ(load_error("WorldBegin\nShape \"cube\"\n"), tpbrt::result::InvalidShapeType);
	EXPECT_EQ(load_error("WorldBegin\nWorldBegin\n"), tpbrt::result::WorldAlreadyStarted);
	EXPECT_EQ(tpbrt::load_scene_from_file("this/file/does/not/exist.pbrt"), tpbrt::result::FileNotFound);
}

TEST(cpp_scene, load_from_file_with_include) {
	const auto dir = std::filesystem::temp_directory_path() / "tinypbrt_cpp_scene_test";
	std::filesystem::create_directories(dir);
	std::ofstream(dir / "geometry.pbrt") << "Shape \"sphere\" \"float radius\" 4\n";
	std::ofstream(dir / "main.pbrt") << "WorldBegin\nInclude \"geometry.pbrt\"\n";

	const auto loaded = tpbrt::load_scene_from_file((dir / "main.pbrt").string());
	ASSERT_TRUE(loaded) << tpbrt::get_result_message(loaded.error());
	ASSERT_EQ(loaded->shapes().size(), 1u);
	EXPECT_FLOAT_EQ(loaded->shapes()[0].as_sphere()->radius(), 4.0f);

	// load_from_memory resolves Include relative to the working directory
	const auto from_memory = tpbrt::load_scene_from_memory("WorldBegin\nInclude \"geometry.pbrt\"\n", dir.string());
	ASSERT_TRUE(from_memory) << tpbrt::get_result_message(from_memory.error());
	EXPECT_EQ(from_memory->shapes(), loaded->shapes());
	std::filesystem::remove_all(dir);
}

TEST(cpp_scene, views_survive_moving_the_scene) {
	tpbrt::scene first				  = load("WorldBegin\nShape \"sphere\" \"float radius\" 7\n");
	const tpbrt::shapes_list shapes	  = first.shapes();
	const tpbrt_scene_t* const native = &first.native();

	tpbrt::scene second				  = std::move(first);
	EXPECT_EQ(&second.native(), native);
	EXPECT_FLOAT_EQ(shapes[0].as_sphere()->radius(), 7.0f);

	tpbrt::scene third = load("WorldBegin\n");
	third			   = std::move(second); // the empty scene held by third is freed (checked by the sanitizers)
	EXPECT_FLOAT_EQ(third.shapes()[0].as_sphere()->radius(), 7.0f);
}

TEST(cpp_scene, moved_from_scene_is_empty) {
	tpbrt::scene first	= load("WorldBegin\nMaterial \"diffuse\"\nShape \"sphere\"\n");
	tpbrt::scene second = std::move(first);
	// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): the state after the move is tested
	EXPECT_NE(&first.native(), &second.native()) << "it does not see the data of the new owner";
	EXPECT_TRUE(first.shapes().empty());
	EXPECT_TRUE(first.materials().empty());
	EXPECT_FALSE(first.images().has_value());

	first = std::move(second);
	EXPECT_EQ(first.shapes().size(), 1u);
	EXPECT_TRUE(second.shapes().empty());
	// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)

	tpbrt::scene& same = first;
	first			   = std::move(same);
	EXPECT_EQ(first.shapes().size(), 1u) << "moved to itself";
}

TEST(cpp_scene, scene_view_over_a_c_scene) {
	tpbrt_scene_t c_scene = {};
	ASSERT_EQ(tpbrt_scene_load_from_memory("WorldBegin\nMakeNamedMaterial \"m\" \"string type\" \"diffuse\"\n", ".", &c_scene),
	  TPBRT_SUCCESS);
	{
		const tpbrt::scene_view view = c_scene;
		ASSERT_EQ(view.materials().size(), 1u);
		EXPECT_EQ(view.materials()[0].name(), "m");
		EXPECT_EQ(&view.native(), &c_scene);
	}
	tpbrt_scene_free(&c_scene);
}

TEST(cpp_scene, value_comparison) {
	const tpbrt::scene a	   = load("WorldBegin\nMaterial \"conductor\"\nShape \"sphere\"\n");
	const tpbrt::scene b	   = load("WorldBegin\nMaterial \"conductor\"\nShape \"sphere\"\n");
	const tpbrt::scene c	   = load("WorldBegin\nMaterial \"diffuse\"\nShape \"sphere\"\n");
	const tpbrt::scene_view va = a;
	const tpbrt::scene_view vb = b;
	const tpbrt::scene_view vc = c;
	EXPECT_EQ(va, vb);
	EXPECT_NE(va, vc);
	EXPECT_EQ(va.materials()[0], vb.materials()[0]);
	EXPECT_NE(va.materials()[0], vc.materials()[0]);
}

TEST(cpp_scene, extensions_of_a_scene) {
	const tpbrt::scene plain = load("WorldBegin\nShape \"sphere\"\n");
	EXPECT_FALSE(plain.find_extension(tpbrt::scene_extension_type::Images).has_value());
	EXPECT_FALSE(plain.images().has_value());
	EXPECT_FALSE(plain.texture_images().has_value());

	{
		const auto loaded = tpbrt::load_scene_from_memory(
		  "ColorSpace \"rec2020\"\nFilm \"rgb\"\nWorldBegin\nColorSpace \"dci-p3\"\nMaterial \"diffuse\"\n"
		  "LightSource \"point\"\nAreaLightSource \"diffuse\"\nMakeNamedMedium \"m\" \"string type\" \"homogeneous\"\n"
		);
		ASSERT_TRUE(loaded) << tpbrt::get_result_message(loaded.error());
		EXPECT_EQ(loaded->film().color_space(), tpbrt::color_space::Rec2020);
		EXPECT_EQ(loaded->materials()[0].color_space(), tpbrt::color_space::DciP3);
		EXPECT_EQ(loaded->lights().lights_sources()[0].color_space(), tpbrt::color_space::DciP3);
		EXPECT_EQ(loaded->lights().area_lights()[0].color_space(), tpbrt::color_space::DciP3);
		EXPECT_EQ(loaded->medias()[0].color_space(), tpbrt::color_space::DciP3);
	}

	{
		// generated textures need no image support; options as a template argument are checked at compile time
		constexpr tpbrt::load_options Generate = tpbrt::load_option_flag::GenerateTextureImages;
		const auto loaded					   = tpbrt::load_scene_from_memory<Generate>(
		  "WorldBegin\nColorSpace \"dci-p3\"\nTexture \"k\" \"float\" \"constant\" \"float value\" 0.5\n"
		);
		ASSERT_TRUE(loaded) << tpbrt::get_result_message(loaded.error());
		const auto images = loaded->find_extension<tpbrt::scene_extension_type::TextureImages>();
		ASSERT_TRUE(images.has_value());
		EXPECT_EQ(images->header().type(), tpbrt::scene_extension_type::TextureImages);
		EXPECT_FALSE(images->header().next().has_value());
		ASSERT_EQ(images->images().size(), 1u);
		ASSERT_EQ(images->textures().size(), 1u);
		EXPECT_EQ(images->textures()[0].idx(), 0u);
		const auto image = images->at(images->textures()[0]);
		ASSERT_TRUE(image);
		EXPECT_EQ(image->format(), tpbrt::image_format::F32);
		EXPECT_EQ(image->channels(), tpbrt::image_channels::Gray);
		EXPECT_TRUE(image->u8_pixels().empty());
		EXPECT_EQ(image->f32_pixels()[0], 0.5f);
		EXPECT_EQ(image->color_space(), tpbrt::color_space::DciP3);
		EXPECT_EQ(loaded->textures()[0].color_space(), tpbrt::color_space::DciP3);
	}

		if (!tpbrt::supported_load_option_flags().contains(tpbrt::load_option_flag::LoadImages)) {
			GTEST_SKIP() << "built without TINYPBRT_ENABLE_LOAD_IMAGES";
		}

	const auto dir = std::filesystem::temp_directory_path() / "tinypbrt_cpp_scene_images_test";
	std::filesystem::create_directories(dir);
	{
		// 1x1 RGB big endian PFM: (0.25, 0.5, 4)
		constexpr tpbrt::uchar_t Pfm[] = { 'P', 'F', '\n', '1', ' ', '1', '\n', '1', '\n', 0x3E, 0x80, 0, 0, 0x3F, 0, 0, 0, 0x40,
			0x80, 0, 0 };
		std::ofstream(dir / "light.pfm", std::ios::binary).write(reinterpret_cast<const char*>(Pfm), sizeof(Pfm));
	}

	// options as a function parameter
	const auto loaded = tpbrt::load_scene_from_memory("WorldBegin\nLightSource \"infinite\" \"string filename\" \"light.pfm\"\n",
	  dir.string(), tpbrt::load_option_flag::LoadImages);
	ASSERT_TRUE(loaded) << tpbrt::get_result_message(loaded.error());
	const auto images = loaded->find_extension<tpbrt::scene_images>();
	ASSERT_TRUE(images.has_value());
	EXPECT_EQ(&images->native(), &loaded->images()->native());
	EXPECT_EQ(images->textures().size(), 0u);
	ASSERT_EQ(images->light_sources().size(), 1u);
	const auto image = (*images)[images->light_sources()[0]];
	ASSERT_TRUE(image);
	EXPECT_EQ(image->file_name(), "light.pfm");
	EXPECT_EQ(image->format(), tpbrt::image_format::F32);
	EXPECT_EQ(image->width(), 1u);
	EXPECT_EQ(image->values_count(), 3u);
	EXPECT_FLOAT_EQ(image->f32_pixels()[2], 4.0f);
	EXPECT_EQ(images->at(images->light_sources()[0]), image);
	std::filesystem::remove_all(dir);
}
