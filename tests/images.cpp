// NOLINTBEGIN(readability-function-cognitive-complexity, readability-magic-numbers)
#include <pch.hpp>

#include <test_helpers.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace tpbrt_test;

namespace {
	/* clang-format off */
	// test files made with zlib (PNG), by hand (HDR, PFM) and with tinyexr (EXR)
	// 2x1 RGB 8 bit: (255, 0, 0), (0, 128, 255)
	const unsigned char rgb8_png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02,
		0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x7b, 0x40, 0xe8, 0xdd, 0x00, 0x00, 0x00, 0x0f, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0xf8, 0xcf, 0xc0, 0xc0, 0xd0, 0xf0, 0x1f, 0x00, 0x08, 0x00, 0x02, 0x7f, 0x25, 0x3e, 0xfc, 0x09,
		0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 gray 16 bit: 32768
	const unsigned char gray16_png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x01, 0x10, 0x00, 0x00, 0x00, 0x00, 0x6a, 0xee, 0x47, 0x16, 0x00, 0x00, 0x00, 0x0b, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0x68, 0x60, 0x00, 0x00, 0x01, 0x03, 0x00, 0x81, 0xad, 0xe8, 0xb2, 0x74, 0x00, 0x00, 0x00, 0x00,
		0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 RGBA 8 bit: (128, 64, 255, 128)
	const unsigned char rgba8_png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0x1f, 0x15, 0xc4, 0x89, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0x68, 0x70, 0xf8, 0xdf, 0x00, 0x00, 0x05, 0x43, 0x02, 0x40, 0x9f, 0xc3, 0xd7, 0x1c, 0x00, 0x00,
		0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 Radiance RGBE (128, 64, 32, 129): (m + 0.5) / 256 * 2^(129 - 128)
	const unsigned char one_hdr[] = {
		0x23, 0x3f, 0x52, 0x41, 0x44, 0x49, 0x41, 0x4e, 0x43, 0x45, 0x0a, 0x46, 0x4f, 0x52, 0x4d, 0x41, 0x54, 0x3d, 0x33, 0x32,
		0x2d, 0x62, 0x69, 0x74, 0x5f, 0x72, 0x6c, 0x65, 0x5f, 0x72, 0x67, 0x62, 0x65, 0x0a, 0x0a, 0x2d, 0x59, 0x20, 0x31, 0x20,
		0x2b, 0x58, 0x20, 0x31, 0x0a, 0x80, 0x40, 0x20, 0x81,
	};

	// 1x2 gray little endian PFM, bottom 2, top 1
	const unsigned char le_pfm[] = {
		0x50, 0x66, 0x0a, 0x31, 0x20, 0x32, 0x0a, 0x2d, 0x31, 0x2e, 0x30, 0x0a, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x80, 0x3f,
	};

	// 1x1 RGB big endian PFM: (0.25, 0.5, 4)
	const unsigned char be_pfm[] = {
		0x50, 0x46, 0x0a, 0x31, 0x20, 0x31, 0x0a, 0x31, 0x2e, 0x30, 0x0a, 0x3e, 0x80, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x00, 0x40,
		0x80, 0x00, 0x00,
	};

	// 2x1 float RGBA EXR: (0.5, 1.5, 2.5, 1), (-1, 0, 8, 0.25)
	const unsigned char rgba_exr[] = {
		0x76, 0x2f, 0x31, 0x01, 0x02, 0x00, 0x00, 0x00, 0x63, 0x68, 0x61, 0x6e, 0x6e, 0x65, 0x6c, 0x73, 0x00, 0x63, 0x68, 0x6c,
		0x69, 0x73, 0x74, 0x00, 0x49, 0x00, 0x00, 0x00, 0x41, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x42, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x47, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x52, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73,
		0x73, 0x69, 0x6f, 0x6e, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x64, 0x61, 0x74, 0x61, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77,
		0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x79, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77,
		0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x6c, 0x69, 0x6e,
		0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x70, 0x69, 0x78, 0x65, 0x6c, 0x41, 0x73, 0x70,
		0x65, 0x63, 0x74, 0x52, 0x61, 0x74, 0x69, 0x6f, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x80, 0x3f, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x43, 0x65, 0x6e, 0x74, 0x65,
		0x72, 0x00, 0x76, 0x32, 0x66, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x73, 0x63,
		0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x57, 0x69, 0x64, 0x74, 0x68, 0x00, 0x66, 0x6c, 0x6f, 0x61,
		0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x53, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x80, 0x3e, 0x00, 0x00, 0x20, 0x40, 0x00,
		0x00, 0x00, 0x41, 0x00, 0x00, 0xc0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x80, 0xbf,
	};
	// 3x2 half RGB EXR with ZIP compression (the zlib of stb_image): pixel (x, y) = (x, y, x + y / 2)
	const unsigned char zip_exr[] = {
		0x76, 0x2f, 0x31, 0x01, 0x02, 0x00, 0x00, 0x00, 0x63, 0x68, 0x61, 0x6e, 0x6e, 0x65, 0x6c, 0x73, 0x00, 0x63, 0x68, 0x6c,
		0x69, 0x73, 0x74, 0x00, 0x37, 0x00, 0x00, 0x00, 0x42, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x47, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x52, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72,
		0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x64, 0x61, 0x74, 0x61, 0x57, 0x69, 0x6e, 0x64,
		0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x79, 0x57, 0x69, 0x6e, 0x64,
		0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x6c,
		0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x70, 0x69, 0x78, 0x65, 0x6c, 0x41,
		0x73, 0x70, 0x65, 0x63, 0x74, 0x52, 0x61, 0x74, 0x69, 0x6f, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x80, 0x3f, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x43, 0x65, 0x6e,
		0x74, 0x65, 0x72, 0x00, 0x76, 0x32, 0x66, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x57, 0x69, 0x64, 0x74, 0x68, 0x00, 0x66, 0x6c,
		0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x41, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00, 0x78, 0x9c, 0x63, 0x68, 0xc0, 0x00, 0x7b, 0x5a, 0x1c, 0xc0, 0x64,
		0x45, 0x5b, 0x73, 0x75, 0x43, 0x83, 0xcb, 0x9e, 0x16, 0x00, 0x3e, 0x12, 0x11, 0xc1,
	};
	/* clang-format on */

	/// Files of the tests written into a temporary directory.
	class image_files {
	public:
		image_files() {
			write("rgb8.png", rgb8_png, sizeof(rgb8_png));
			write("gray16.png", gray16_png, sizeof(gray16_png));
			write("rgba8.png", rgba8_png, sizeof(rgba8_png));
			write("one.hdr", one_hdr, sizeof(one_hdr));
			write("le.pfm", le_pfm, sizeof(le_pfm));
			write("be.pfm", be_pfm, sizeof(be_pfm));
			write("rgba.exr", rgba_exr, sizeof(rgba_exr));
			write("zip.exr", zip_exr, sizeof(zip_exr));
		}

		void write(const std::string& name, const unsigned char* const data, const std::size_t size) const {
			_dir.write(name, std::string(reinterpret_cast<const char*>(data), size));
		}

		void write(const std::string& name, const std::string& content) const { _dir.write(name, content); }

		std::string path() const { return _dir.path(); }

	private:
		TempDir _dir;
	};

	/// Scene loaded from the image directory with the given flags.
	Scene load(const image_files& files, const std::string& world, const tpbrt_uint_t flags,
	  const tpbrt_allocator_t* const allocator = nullptr) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		options.allocator			 = allocator;
		return Scene("Camera \"perspective\"\nWorldBegin\n" + world, &options, files.path().c_str());
	}

	const tpbrt_scene_images_t* images_of(const tpbrt_scene_t& scene) {
		return reinterpret_cast<const tpbrt_scene_images_t*>(tpbrt_scene_find_extension(&scene,
		  TPBRT_SCENE_EXTENSION_TYPE_IMAGES));
	}

	/// Image of an index array item (nullptr for TPBRT_IMAGE_IDX_INVALID).
	const tpbrt_image_t* image_at(const tpbrt_scene_images_t* const images, const tpbrt_idx_t idx) {
		return idx == TPBRT_IMAGE_IDX_INVALID ? nullptr : &images->images[idx];
	}

	template<typename T>
	std::vector<T> values_of(const tpbrt_image_t& image) {
		const auto* const data = static_cast<const T*>(image.pixels);
		return std::vector<T>(data, data + static_cast<std::size_t>(image.width) * image.height * image.channels);
	}

	// the values as vectors (a braced list inside a test macro needs a function call around it)
	std::vector<std::uint8_t> u8s(const std::initializer_list<std::uint8_t> values) { return values; }

	std::vector<std::uint16_t> u16s(const std::initializer_list<std::uint16_t> values) { return values; }

	std::vector<float> f32s(const std::initializer_list<float> values) { return values; }

	float srgb_to_linear(const float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }

	bool images_supported() { return (tpbrt_supported_load_option_flags() & TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) != 0u; }

	constexpr tpbrt_uint_t LoadImages  = TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES;
	constexpr tpbrt_uint_t ApplyParams = TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS;
	constexpr float Eps				   = 1e-6f;
} // namespace

#define SKIP_WITHOUT_IMAGES()                                                                     \
		if (!images_supported()) { GTEST_SKIP() << "built without TINYPBRT_ENABLE_LOAD_IMAGES"; }

TEST(images, scene_without_the_flag_has_no_images) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const Scene scene = load(files, "Texture \"t\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\"\n", 0u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	EXPECT_EQ(images_of(*scene), nullptr);
}

TEST(images, every_format_keeps_the_values_of_the_file) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	// clang-format off
	const Scene scene = load(files,
	  "Texture \"rgb8\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
	  "Texture \"gray16\" \"float\" \"imagemap\" \"string filename\" \"gray16.png\"\n"
	  "Texture \"rgba8\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba8.png\"\n"
	  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\"\n"
	  "Texture \"le\" \"float\" \"imagemap\" \"string filename\" \"le.pfm\"\n"
	  "Texture \"be\" \"spectrum\" \"imagemap\" \"string filename\" \"be.pfm\"\n"
	  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba.exr\"\n"
	  "Texture \"zip\" \"spectrum\" \"imagemap\" \"string filename\" \"zip.exr\"\n",
	  LoadImages);
	// clang-format on
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	ASSERT_EQ(images->images_count, 8u);
	ASSERT_EQ(scene->textures.count, 8u);

	const tpbrt_image_t& rgb8 = *image_at(images, images->textures[0]);
	EXPECT_EQ(to_std(rgb8.file_name), "rgb8.png");
	EXPECT_EQ(rgb8.format, TPBRT_IMAGE_FORMAT_U8);
	EXPECT_EQ(rgb8.linear, TPBRT_FALSE);
	EXPECT_EQ(rgb8.width, 2u);
	EXPECT_EQ(rgb8.height, 1u);
	EXPECT_EQ(rgb8.channels, 3u);
	EXPECT_EQ(values_of<std::uint8_t>(rgb8), u8s({ 255, 0, 0, 0, 128, 255 }));

	const tpbrt_image_t& gray16 = *image_at(images, images->textures[1]);
	EXPECT_EQ(gray16.format, TPBRT_IMAGE_FORMAT_U16);
	EXPECT_EQ(gray16.channels, 1u);
	EXPECT_EQ(values_of<std::uint16_t>(gray16), u16s({ 32768 }));

	const tpbrt_image_t& rgba8 = *image_at(images, images->textures[2]);
	EXPECT_EQ(rgba8.channels, 4u);
	EXPECT_EQ(values_of<std::uint8_t>(rgba8), u8s({ 128, 64, 255, 128 }));

	const tpbrt_image_t& hdr = *image_at(images, images->textures[3]);
	EXPECT_EQ(hdr.format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(hdr.linear, TPBRT_TRUE);
	EXPECT_EQ(values_of<float>(hdr), f32s({ 128.5f / 128.0f, 64.5f / 128.0f, 32.5f / 128.0f }));

	// PFM rows go from the bottom to the top in the file
	const tpbrt_image_t& le = *image_at(images, images->textures[4]);
	EXPECT_EQ(le.width, 1u);
	EXPECT_EQ(le.height, 2u);
	EXPECT_EQ(le.channels, 1u);
	EXPECT_EQ(values_of<float>(le), f32s({ 1.0f, 2.0f }));

	const tpbrt_image_t& be = *image_at(images, images->textures[5]);
	EXPECT_EQ(be.channels, 3u);
	EXPECT_EQ(values_of<float>(be), f32s({ 0.25f, 0.5f, 4.0f }));

	const tpbrt_image_t& exr = *image_at(images, images->textures[6]);
	EXPECT_EQ(exr.format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(exr.width, 2u);
	EXPECT_EQ(exr.channels, 4u);
	EXPECT_EQ(values_of<float>(exr), f32s({ 0.5f, 1.5f, 2.5f, 1.0f, -1.0f, 0.0f, 8.0f, 0.25f }));

	// the channels of the file are kept, half floats become floats
	const tpbrt_image_t& zip = *image_at(images, images->textures[7]);
	EXPECT_EQ(zip.width, 3u);
	EXPECT_EQ(zip.height, 2u);
	EXPECT_EQ(zip.channels, 3u);
	EXPECT_EQ(values_of<float>(zip), f32s({ 0, 0, 0, 1, 0, 1, 2, 0, 2, 0, 1, 0.5f, 1, 1, 1.5f, 2, 1, 2.5f }));
}

TEST(images, every_object_points_to_one_image_per_file) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	// clang-format off
	const Scene scene = load(files,
	  "Texture \"a\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
	  "Texture \"b\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"float scale\" 2\n"
	  "Texture \"c\" \"float\" \"constant\" \"float value\" 1\n"
	  "MakeNamedMaterial \"bumpy\" \"string type\" \"diffuse\" \"string normalmap\" \"rgb8.png\"\n"
	  "MakeNamedMaterial \"plain\" \"string type\" \"diffuse\"\n"
	  "LightSource \"point\"\n"
	  "LightSource \"infinite\" \"string filename\" \"le.pfm\"\n"
	  "AttributeBegin\n"
	  "  AreaLightSource \"diffuse\" \"string filename\" \"be.pfm\"\n"
	  "  Shape \"sphere\"\n"
	  "AttributeEnd\n",
	  LoadImages);
	// clang-format on
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	// without APPLY_IMAGE_TEXTURE_PARAMS the parameters do not change the pixels, so a file is read once
	EXPECT_EQ(images->images_count, 3u);

	EXPECT_EQ(images->textures[0], images->textures[1]);
	EXPECT_EQ(images->textures[2], TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(images->materials[0], images->textures[0]);
	EXPECT_EQ(images->materials[1], TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(images->light_sources[0], TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(to_std(image_at(images, images->light_sources[1])->file_name), "le.pfm");
	EXPECT_EQ(to_std(image_at(images, images->area_lights[0])->file_name), "be.pfm");
}

TEST(images, texture_parameters_are_applied_with_the_flag) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	// clang-format off
	const Scene scene = load(files,
	  // PNG: sRGB by default
	  "Texture \"srgb\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba8.png\"\n"
	  "Texture \"inv\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float scale\" 0.5 \"bool invert\" true\n"
	  "Texture \"gamma\" \"float\" \"imagemap\" \"string filename\" \"gray16.png\" \"string encoding\" \"gamma 2.2\"\n"
	  // the encoding is only for integer values
	  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\" \"string encoding\" \"sRGB\" \"float scale\" 2\n"
	  // normal maps are linear, lights sRGB
	  "MakeNamedMaterial \"bumpy\" \"string type\" \"diffuse\" \"string normalmap\" \"rgb8.png\"\n"
	  "LightSource \"infinite\" \"string filename\" \"rgb8.png\"\n",
	  ApplyParams);
	// clang-format on
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	ASSERT_EQ(images->images_count, 6u);
		for (tpbrt_size_t i = 0u; i < images->images_count; ++i) {
			EXPECT_EQ(images->images[i].format, TPBRT_IMAGE_FORMAT_F32);
			EXPECT_EQ(images->images[i].linear, TPBRT_TRUE);
		}

	const std::vector<float> srgb = values_of<float>(*image_at(images, images->textures[0]));
	ASSERT_EQ(srgb.size(), 4u);
	EXPECT_NEAR(srgb[0], srgb_to_linear(128.0f / 255.0f), Eps);
	EXPECT_NEAR(srgb[0], 0.2158605f, Eps);
	EXPECT_NEAR(srgb[1], srgb_to_linear(64.0f / 255.0f), Eps);
	EXPECT_NEAR(srgb[2], 1.0f, Eps);
	EXPECT_NEAR(srgb[3], 128.0f / 255.0f, Eps) << "alpha is only normalized";

	const std::vector<float> inv = values_of<float>(*image_at(images, images->textures[1]));
	ASSERT_EQ(inv.size(), 6u);
	const float half = 128.0f / 255.0f;
	const std::vector<float> expected_inv { 0.5f, 1.0f, 1.0f, 1.0f, 1.0f - 0.5f * half, 0.5f };
		for (std::size_t i = 0; i < inv.size(); ++i) { EXPECT_NEAR(inv[i], expected_inv[i], Eps) << i; }

	const std::vector<float> gamma = values_of<float>(*image_at(images, images->textures[2]));
	ASSERT_EQ(gamma.size(), 1u);
	EXPECT_NEAR(gamma[0], std::pow(32768.0f / 65535.0f, 2.2f), Eps);

	EXPECT_EQ(values_of<float>(*image_at(images, images->textures[3])), f32s({ 128.5f / 64.0f, 64.5f / 64.0f, 32.5f / 64.0f }));

	const std::vector<float> normal = values_of<float>(*image_at(images, images->materials[0]));
	const std::vector<float> expected_normal { 1.0f, 0.0f, 0.0f, 0.0f, half, 1.0f };
	ASSERT_EQ(normal.size(), expected_normal.size());
		for (std::size_t i = 0; i < normal.size(); ++i) { EXPECT_NEAR(normal[i], expected_normal[i], Eps) << i; }

	const std::vector<float> light = values_of<float>(*image_at(images, images->light_sources[0]));
	ASSERT_EQ(light.size(), 6u);
	EXPECT_NEAR(light[4], srgb_to_linear(half), Eps);
}

TEST(images, missing_and_damaged_files_are_reported) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	files.write("text.png", "this is not an image");
	files.write("short.pfm", "PF\n4 4\n-1.0\n0123");
	files.write("short.exr", std::string(reinterpret_cast<const char*>(rgba_exr), sizeof(rgba_exr) / 2));
	const auto load_texture = [&files](const std::string& file) {
		return load(files, "Texture \"t\" \"float\" \"imagemap\" \"string filename\" \"" + file + "\"\n", LoadImages).error();
	};
	EXPECT_EQ(load_texture("missing.png"), TPBRT_ERROR_FILE_NOT_FOUND);
	EXPECT_EQ(load_texture("text.png"), TPBRT_ERROR_INVALID_IMAGE);
	EXPECT_EQ(load_texture("short.pfm"), TPBRT_ERROR_INVALID_IMAGE);
	EXPECT_EQ(load_texture("short.exr"), TPBRT_ERROR_INVALID_IMAGE);
}

TEST(images, every_truncated_file_is_reported_without_crashing) {
	SKIP_WITHOUT_IMAGES();

	struct test_file {
		const char* name;
		const unsigned char* data;
		std::size_t size;
	};

	const test_file all[] = {
		{ "png", rgb8_png, sizeof(rgb8_png) },
		  { "hdr", one_hdr,	 sizeof(one_hdr)  },
		  { "pfm", be_pfm,	 sizeof(be_pfm)	  },
		{ "exr", rgba_exr, sizeof(rgba_exr) },
		  { "exr", zip_exr,	 sizeof(zip_exr)  }
	};
	const image_files files;
		for (const test_file& file : all) {
				for (std::size_t size = 0; size < file.size; ++size) {
					const std::string name = "cut." + std::string(file.name);
					files.write(name, file.data, size);
					const Scene scene =
					  load(files, "Texture \"t\" \"float\" \"imagemap\" \"string filename\" \"" + name + "\"\n", LoadImages);
					EXPECT_TRUE(scene.ok() || scene.error() == TPBRT_ERROR_INVALID_IMAGE)
					  << file.name << " cut at " << size << ": " << scene.error();
				}
		}
}

TEST(images, images_use_the_allocator_of_the_scene) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	// clang-format off
	const std::string world = "Texture \"png\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
							  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba.exr\"\n"
							  "Texture \"pfm\" \"spectrum\" \"imagemap\" \"string filename\" \"be.pfm\" \"float scale\" 3\n";
	// clang-format on
		for (const tpbrt_uint_t flags : { LoadImages, ApplyParams }) {
			counting_allocator counter;
			{
				const Scene scene = load(files, world, flags, &counter.native);
				ASSERT_TRUE(scene.ok()) << scene.error();
				EXPECT_GT(counter.blocks.load(), 0);
			}
			EXPECT_EQ(counter.blocks.load(), 0);
			EXPECT_EQ(counter.bytes.load(), 0);
		}
}

TEST(images, out_of_memory_while_reading_images_leaks_nothing) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	// clang-format off
	const std::string world = "Texture \"png\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
							  "Texture \"inv\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"bool invert\" true\n"
							  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\"\n"
							  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"zip.exr\"\n"
							  "LightSource \"infinite\" \"string filename\" \"le.pfm\"\n";
	// clang-format on
	bool loaded = false;
		for (long long fail_after = 0; fail_after < 100'000 && !loaded; ++fail_after) {
			counting_allocator counter;
			counter.fail_after = fail_after;
			{
				const Scene scene = load(files, world, ApplyParams, &counter.native);
				loaded			  = scene.ok();
					if (!loaded) {
						ASSERT_EQ(scene.error(), TPBRT_ERROR_OUT_OF_MEMORY)
						  << "failing call " << fail_after << " of " << counter.calls.load();
					}
			}
			ASSERT_EQ(counter.blocks.load(), 0) << "failing call " << fail_after;
			ASSERT_EQ(counter.bytes.load(), 0) << "failing call " << fail_after;
		}
	EXPECT_TRUE(loaded);
}

// NOLINTEND(readability-function-cognitive-complexity, readability-magic-numbers)
