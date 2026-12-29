// tpbrt::load_options: defaults like TPBRT_LOAD_OPTIONS_INIT, mstd::flags, compile time checks, both ways of passing
// the options to the load functions, texture image resolution callbacks and allocators. Also the values of the enums of
// images, extensions and load options.
#include <cpp_test_helpers.hpp>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace tpbrt_cpp_test;

namespace {
	constexpr const char* SphereScene		 = "WorldBegin\nShape \"sphere\"\n";

	/// @brief Sphere as a triangle mesh with 8 x 4 segments (valid options, checked at compile time when used as a
	/// template argument).
	constexpr tpbrt::uint_t SphereUSegments	 = 8u;
	constexpr tpbrt::uint_t SphereVSegments	 = 4u;
	constexpr tpbrt::load_options SphereMesh = tpbrt::load_options(tpbrt::load_option_flag::ConvertSphereToTriangleMesh)
												 .set_sphere_segments(SphereUSegments, SphereVSegments);

	constexpr std::string_view TexturesScene = "WorldBegin\n"
											   "Texture \"dots\" \"float\" \"dots\"\n"
											   "Texture \"skipped\" \"float\" \"checkerboard\"\n"
											   "Texture \"k\" \"float\" \"constant\"\n";

	/// @brief Resolution of the images of procedural textures in the tests.
	constexpr mstd::uvec2 ImageSize(6u, 3u);

	/// @brief Every procedural texture gets an image twice as wide (a callback without state).
	constexpr tpbrt::load_options WideImages =
	  tpbrt::load_options(tpbrt::load_option_flag::GenerateTextureImages)
		.set_texture_image_size(ImageSize)
		.set_texture_image_resolution([](const tpbrt::texture& /*texture*/, const tpbrt::textures_list& /*textures*/,
										const mstd::uvec2& size) -> std::optional<mstd::uvec2> {
			return mstd::uvec2(2u * size.width(), size.height());
		});

	/// @brief Callback with state: remembers the asked textures, gives no image to "skipped" and a width of 0 to "k".
	struct resolution_log {
		std::vector<std::string> names;

		std::optional<mstd::uvec2> operator()(const tpbrt::texture& texture, const tpbrt::textures_list& textures,
		  const mstd::uvec2& size) {
			EXPECT_EQ(textures.size(), 3u);
			names.emplace_back(texture.name().to_string_view());
				if (names.back() == "skipped") { return std::nullopt; }
				if (names.back() == "k") { return mstd::uvec2(0u, size.height()); }
			return size;
		}
	};

	/// @brief Width of the image of a texture (0 for a texture without an image).
	tpbrt::uint_t image_width(const tpbrt::scene& scene, const tpbrt::size_t texture) {
		const auto images = scene.texture_images();
			if (!images) { return 0u; }
		const auto image = images->at(images->textures()[texture]);
		return image ? image->width() : 0u;
	}

	/// @brief Number of shapes that make the lists of a scene grow.
	constexpr int ManyShapes = 100;

	/// @brief Numbers of the allocated, resized and freed blocks.
	struct counters {
		tpbrt::size_t allocated	  = 0u;
		tpbrt::size_t reallocated = 0u;
		tpbrt::size_t freed		  = 0u;
	};

	/// @brief Standard allocator with state: counts the allocated and the freed blocks.
	template<class T>
	struct counting_allocator {
		using value_type = T;

		counters* counted;

		explicit counting_allocator(counters& counters_of) noexcept : counted(&counters_of) {}

		template<class U>
		explicit counting_allocator(const counting_allocator<U>& other) noexcept : counted(other.counted) {}

		T* allocate(const std::size_t count) {
			++counted->allocated;
			return std::allocator<T>().allocate(count);
		}

		void deallocate(T* const ptr, const std::size_t count) noexcept {
			++counted->freed;
			std::allocator<T>().deallocate(ptr, count);
		}

		bool operator==(const counting_allocator& other) const noexcept { return counted == other.counted; }
	};

	/// @brief Allocator with state and reallocate (the convention of tpbrt::allocator), also counts resized blocks.
	template<class T>
	struct reallocating_allocator : counting_allocator<T> {
		using value_type = T;
		using counting_allocator<T>::counting_allocator;

		template<class U>
		explicit reallocating_allocator(const reallocating_allocator<U>& other) noexcept
			: counting_allocator<T>(*other.counted) {}

		T* reallocate(T* const ptr, const std::size_t old_count, const std::size_t new_count) {
			++this->counted->reallocated;
			T* const resized = std::allocator<T>().allocate(new_count);
			std::copy_n(ptr, std::min(old_count, new_count), resized);
			std::allocator<T>().deallocate(ptr, old_count);
			return resized;
		}
	};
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
static_assert(tpbrt::load_options {}.validate().has_value());
static_assert(SphereMesh.sphere_u_segments() == SphereUSegments &&
			  SphereMesh.has(tpbrt::load_option_flag::ConvertSphereToTriangleMesh));

TEST(cpp_load_options, defaults_are_load_options_init) {
	const tpbrt_load_options_t init = TPBRT_LOAD_OPTIONS_INIT;
	const tpbrt::load_options options;
	EXPECT_EQ(options.native.size, init.size);
	EXPECT_EQ(options.flags(), tpbrt::load_option_flags());
	EXPECT_EQ(options.sphere_u_segments(), 0u);
	EXPECT_FALSE(options.allocator().has_value()) << "malloc, realloc and free of the library";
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
	EXPECT_EQ(tpbrt::to_string(tpbrt::load_option_flag::ConvertToRhs), "ConvertToRhs");
}

TEST(cpp_load_options, validate_like_the_c_library) {
	tpbrt::load_options options;
	options.native.sphere_u_segments = 2u;
	EXPECT_EQ(options.validate().error(), tpbrt::result::InvalidLoadOptions);
	options.native.sphere_u_segments   = 0u;
	options.native.texture_image_width = TPBRT_TEXTURE_IMAGE_MAX_SIZE + 1u;
	EXPECT_EQ(options.validate().error(), tpbrt::result::InvalidLoadOptions);
	options.native.texture_image_width = 0u;
	options.native.flags			   = TPBRT_LOAD_OPTION_FLAG_ALL + 1u;
	EXPECT_EQ(options.validate().error(), tpbrt::result::InvalidLoadOptions);

	// the C library gives the same answer
	tpbrt_scene_t c_scene {};
	EXPECT_EQ(tpbrt_scene_load_from_memory_ex(SphereScene, ".", &options.native, &c_scene), TPBRT_ERROR_INVALID_LOAD_OPTIONS);
}

TEST(cpp_load_options, template_argument_and_function_parameter) {
	const auto from_template  = tpbrt::load_scene_from_memory<SphereMesh>(SphereScene);
	const auto from_parameter = tpbrt::load_scene_from_memory(SphereScene, ".", SphereMesh);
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

TEST(cpp_load_options, texture_image_resolution_callbacks) {
	// without state: also in options checked at compile time
	const auto wide = tpbrt::load_scene_from_memory<WideImages>(TexturesScene.data());
	ASSERT_TRUE(wide);
	EXPECT_EQ(image_width(*wide, 0), 2u * ImageSize.width());
	EXPECT_EQ(image_width(*wide, 2), 2u) << "the rules give a constant texture 1 x 1, the callback doubles it";

	// with state: by reference
	resolution_log log;
	const auto logged = tpbrt::load_scene_from_memory(TexturesScene.data(), ".",
	  tpbrt::load_options(tpbrt::load_option_flag::GenerateTextureImages)
		.set_texture_image_size(ImageSize)
		.set_texture_image_resolution(log));
	ASSERT_TRUE(logged);
	const std::vector<std::string> asked { "dots", "skipped", "k" };
	EXPECT_EQ(log.names, asked);
	EXPECT_EQ(image_width(*logged, 0), ImageSize.width());
	EXPECT_EQ(image_width(*logged, 1), 0u) << "std::nullopt: no image";
	EXPECT_EQ(image_width(*logged, 2), 0u) << "a width of 0: no image";
	EXPECT_EQ(WideImages.texture_image_size(), ImageSize);
}

TEST(cpp_load_options, warning_callbacks) {
	constexpr const tpbrt_char_t* Scene = "WorldBegin\nLightSource \"goniometric\"\n";
	std::vector<tpbrt::warning> warnings;
	auto collect = [&warnings](const tpbrt::warning warning) { warnings.push_back(warning); };
	EXPECT_TRUE(tpbrt::load_scene_from_memory(Scene, ".", tpbrt::load_options().set_warning_callback(collect)));
	EXPECT_EQ(warnings, std::vector<tpbrt::warning>(1u, tpbrt::warning::GoniometricLightWithoutFile));

	// without state: also in options checked at compile time
	static int warnings_count = 0;
	constexpr auto Count	  = tpbrt::load_options().set_warning_callback([](tpbrt::warning) { ++warnings_count; });
	EXPECT_TRUE(tpbrt::load_scene_from_memory<Count>(Scene));
	EXPECT_EQ(warnings_count, 1);
}

TEST(cpp_load_options, allocators) {
	// with state: lives until the scene is freed
	counters counted;
	{
		counting_allocator<std::byte> counting(counted);
		const tpbrt::allocator adapter(counting);
		EXPECT_FALSE(adapter.has_reallocate()) << "standard allocators cannot resize a block";
		EXPECT_EQ(adapter.user_data(), &counting);
		const auto options = tpbrt::load_options().set_allocator(adapter);
		EXPECT_EQ(options.allocator(), adapter);
		EXPECT_FALSE(tpbrt::load_options(options).set_allocator(std::nullopt).allocator().has_value());
		const auto loaded = tpbrt::load_scene_from_memory(SphereScene, ".", options);
		ASSERT_TRUE(loaded);
		EXPECT_GT(counted.allocated, 0u);
	}
	EXPECT_EQ(counted.freed, counted.allocated);

	// with reallocate: resizes the blocks itself (many shapes make the lists of the scene grow)
	std::string many_shapes = "WorldBegin\n";
		for (int i = 0; i < ManyShapes; ++i) { many_shapes += "Shape \"sphere\"\n"; }
	counters resized;
	{
		reallocating_allocator<std::byte> reallocating(resized);
		const tpbrt::allocator adapter(reallocating);
		EXPECT_TRUE(adapter.has_reallocate());
		const auto loaded = tpbrt::load_scene_from_memory(many_shapes, ".", tpbrt::load_options().set_allocator(adapter));
		ASSERT_TRUE(loaded);
		EXPECT_EQ(loaded->shapes().size(), static_cast<tpbrt::size_t>(ManyShapes));
		EXPECT_GT(resized.reallocated, 0u);
	}
	EXPECT_EQ(resized.freed, resized.allocated);

	// std::pmr: every block comes from the memory resource
	std::pmr::monotonic_buffer_resource resource;
	std::pmr::polymorphic_allocator<std::byte> polymorphic(&resource);
	const tpbrt::allocator pmr_adapter(polymorphic);
	EXPECT_TRUE(tpbrt::load_scene_from_memory(SphereScene, ".", tpbrt::load_options().set_allocator(pmr_adapter)));

	// without state: also in options checked at compile time
	static constexpr tpbrt::allocator Standard	  = tpbrt::allocator::of<std::allocator<std::byte>>();
	constexpr tpbrt::load_options StandardOptions = tpbrt::load_options().set_allocator(Standard);
#if !defined(_MSC_VER) || defined(__clang__)
	// MSVC 19.52 crashes (C1001) on load options with an allocator as a template argument
	EXPECT_TRUE(tpbrt::load_scene_from_memory<StandardOptions>(SphereScene));
#endif
	EXPECT_EQ(StandardOptions.allocator(), Standard);
	EXPECT_EQ(Standard.user_data(), nullptr);
}

TEST(cpp_load_options, allocator_functions) {
	counters counted;
	reallocating_allocator<std::byte> reallocating(counted);
	counting_allocator<std::byte> counting(counted);
	constexpr tpbrt::size_t Size = 3u * sizeof(std::max_align_t);

		// with and without reallocate of the standard allocator: the data is kept
		for (const tpbrt::allocator allocator : { tpbrt::allocator(reallocating), tpbrt::allocator(counting) }) {
			auto* const block = static_cast<unsigned char*>(allocator.allocate(Size));
			ASSERT_NE(block, nullptr);
			block[0]			= 'a';
			block[Size - 1u]	= 'z';
			auto* const resized = static_cast<unsigned char*>(allocator.reallocate(block, Size, 2u * Size));
			ASSERT_NE(resized, nullptr);
			EXPECT_EQ(resized[0], 'a');
			EXPECT_EQ(resized[Size - 1u], 'z');
			allocator.deallocate(resized, 2u * Size);
		}
	EXPECT_EQ(counted.reallocated, 1u);
	EXPECT_EQ(counted.freed, counted.allocated);

	// sizes that overflow when they are rounded up to blocks
		for (const tpbrt::allocator allocator : { tpbrt::allocator(reallocating), tpbrt::allocator(counting) }) {
			constexpr tpbrt::size_t Huge = std::numeric_limits<tpbrt::size_t>::max();
			EXPECT_EQ(allocator.allocate(Huge), nullptr);
			void* const block = allocator.allocate(Size);
			EXPECT_EQ(allocator.reallocate(block, Size, Huge), nullptr) << "the old block stays valid";
			allocator.deallocate(block, Size);
		}
	EXPECT_EQ(counted.freed, counted.allocated);

	// a C allocator
	const tpbrt::allocator c_allocator(tpbrt::allocator::of<std::allocator<int>>().native());
	EXPECT_EQ(c_allocator, tpbrt::allocator::of<std::allocator<int>>());
	EXPECT_NE(c_allocator, tpbrt::allocator(counting));
}
