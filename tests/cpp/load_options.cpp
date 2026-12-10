// tpbrt::load_options: defaults like TPBRT_LOAD_OPTIONS_INIT, mstd::flags, compile time checks and both ways of passing
// the options to the load functions. Also the values of the enums of images, extensions and load options.
#include <cpp_test_helpers.hpp>

#include <string_view>

using namespace tpbrt_cpp_test;

namespace {
	constexpr std::string_view SphereScene	 = "WorldBegin\nShape \"sphere\"\n";

	/// @brief Sphere as a triangle mesh with 8 x 4 segments (valid options, checked at compile time when used as a
	/// template argument).
	constexpr tpbrt::uint_t SphereUSegments	 = 8u;
	constexpr tpbrt::uint_t SphereVSegments	 = 4u;
	constexpr tpbrt::load_options SphereMesh = tpbrt::load_options(tpbrt::load_option_flag::ConvertSphereToTriangleMesh)
												 .set_sphere_segments(SphereUSegments, SphereVSegments);
} // namespace

// the C++ enums have the values of the C enums
static_assert(static_cast<tpbrt::load_option_flags_t>(tpbrt::load_option_flag::All) == TPBRT_LOAD_OPTION_FLAG_ALL);
static_assert(static_cast<tpbrt::load_option_flags_t>(tpbrt::load_option_flag::ConvertSpectraToRgb) ==
			  TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
static_assert(static_cast<tpbrt::uint_t>(tpbrt::scene_extension_type::TextureImages) ==
			  TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES);
static_assert(static_cast<tpbrt::uint_t>(tpbrt::image_format::F32) == TPBRT_IMAGE_FORMAT_F32);
static_assert(static_cast<tpbrt::uint_t>(tpbrt::image_channels::RgbAlpha) == TPBRT_IMAGE_CHANNELS_RGB_ALPHA);
// options are checked at compile time
static_assert(tpbrt::load_options {}.validate() == tpbrt::result::Success);
static_assert(SphereMesh.sphere_u_segments() == SphereUSegments &&
			  SphereMesh.has(tpbrt::load_option_flag::ConvertSphereToTriangleMesh));

TEST(cpp_load_options, defaults_are_load_options_init) {
	const tpbrt_load_options_t init = TPBRT_LOAD_OPTIONS_INIT;
	const tpbrt::load_options options;
	EXPECT_EQ(options.native.size, init.size);
	EXPECT_EQ(options.flags(), tpbrt::load_option_flags());
	EXPECT_EQ(options.sphere_u_segments(), 0u);
	EXPECT_EQ(options.allocator(), nullptr);
	EXPECT_EQ(&static_cast<const tpbrt_load_options_t&>(options), &options.native);
}

TEST(cpp_load_options, flags) {
	tpbrt::load_options options = tpbrt::load_option_flag::SkipLights | tpbrt::load_option_flag::SkipShapes;
	EXPECT_TRUE(options.has(tpbrt::load_option_flag::SkipLights));
	EXPECT_FALSE(options.has(tpbrt::load_option_flag::SkipMedias));
	options.add_flags(tpbrt::load_option_flag::ConvertSpectraToRgb);
	// a flag containing other flags sets them too
	EXPECT_TRUE(options.has(tpbrt::load_option_flag::ResolveBuiltinSpectra));
	EXPECT_EQ(options.native.flags,
	  TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS | TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES | TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
	EXPECT_EQ(tpbrt::supported_load_option_flags().value(), tpbrt_supported_load_option_flags());
	EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::ConvertToRhs), "convert_to_rhs");
}

TEST(cpp_load_options, validate_like_the_c_library) {
	tpbrt::load_options options;
	options.native.sphere_u_segments = 2u;
	EXPECT_EQ(options.validate(), tpbrt::result::InvalidLoadOptions);
	options.native.sphere_u_segments   = 0u;
	options.native.texture_image_width = TPBRT_TEXTURE_IMAGE_MAX_SIZE + 1u;
	EXPECT_EQ(options.validate(), tpbrt::result::InvalidLoadOptions);
	options.native.texture_image_width = 0u;
	options.native.flags			   = TPBRT_LOAD_OPTION_FLAG_ALL + 1u;
	EXPECT_EQ(options.validate(), tpbrt::result::InvalidLoadOptions);

	// the C library gives the same answer
	tpbrt_scene_t c_scene {};
	EXPECT_EQ(tpbrt_scene_load_from_memory_ex(SphereScene.data(), ".", &options.native, &c_scene),
	  TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(cpp_load_options, template_argument_and_function_parameter) {
	const auto from_template  = tpbrt::load_scene_from_memory<SphereMesh>(SphereScene.data());
	const auto from_parameter = tpbrt::load_scene_from_memory(SphereScene.data(), ".", SphereMesh);
	const auto from_scene	  = tpbrt::scene::load_from_memory<SphereMesh>(std::string(SphereScene));
	ASSERT_TRUE(from_template && from_parameter && from_scene);
	ASSERT_EQ(from_template->shapes()[0].type(), tpbrt::shape_type::TriangleMesh);
	// (8 + 1) * (4 + 1) vertices: the seam and the poles are duplicated
	EXPECT_EQ(from_template->shapes()[0].as_triangle_mesh()->p().size(), 45u);
	EXPECT_EQ(from_template->shapes(), from_parameter->shapes());
	EXPECT_EQ(from_template->shapes(), from_scene->shapes());
	// without options the sphere stays a sphere
	EXPECT_EQ(load(std::string(SphereScene)).shapes()[0].type(), tpbrt::shape_type::Sphere);
}

TEST(cpp_load_options, handles) {
	const tpbrt::scene loaded = load("WorldBegin\nMaterial \"diffuse\"\nShape \"sphere\"\nAttributeBegin\nShape \"disk\"\n"
									 "AttributeEnd\n");
	const tpbrt::material_handle material = loaded.shapes()[0].material();
	EXPECT_TRUE(material.is_valid());
	EXPECT_EQ(material.idx(), 0u);
	EXPECT_FALSE(loaded.shapes()[0].interior_media_handle().is_valid());
	EXPECT_EQ(loaded.shapes()[0].interior_media_handle().idx(), tpbrt::MediaInvalidIdx);
	EXPECT_EQ(loaded.shapes()[1].material(), material);
}
