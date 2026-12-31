// .gz scene files (TINYPBRT_ENABLE_LOAD_GZIP, without it they are TPBRT_ERROR_FEATURE_DISABLED).
#include <pch.hpp>

#include <test_helpers.hpp>

#include <cstdint>
#include <string>
#include <string_view>

using namespace tpbrt_test;

namespace {
	/// @brief Flags of the header of a gzip file.
	enum gzip_flags : std::uint8_t {
		HeaderCrc = 1u << 1u,
		Extra	  = 1u << 2u,
		Name	  = 1u << 3u,
		Comment	  = 1u << 4u,
		Reserved  = 1u << 5u
	};

	/// @brief Offsets in the header of a gzip file.
	constexpr std::size_t FlagsOffset = 3;
	constexpr std::size_t HeaderSize  = 10;
	/// @brief Size of the size at the end of the file.
	constexpr std::size_t SizeSize	  = 4;

	/// @brief Three spheres of radius 2 compressed by gzip -9, with the name of the file in the header.
	constexpr std::uint8_t Spheres[] = { 0x1F, 0x8B, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00, 0x02, 0xFF, 0x70, 0x61, 0x72, 0x74, 0x2E,
		0x70, 0x62, 0x72, 0x74, 0x00, 0x0B, 0xCE, 0x48, 0x2C, 0x48, 0x55, 0x50, 0x2A, 0x2E, 0xC8, 0x48, 0x2D, 0x4A, 0x55, 0x52,
		0x50, 0x4A, 0xCB, 0xC9, 0x4F, 0x2C, 0x51, 0x28, 0x4A, 0x4C, 0xC9, 0x2C, 0x2D, 0x56, 0x52, 0x30, 0xE2, 0x0A, 0xA6, 0x50,
		0x1E, 0x00, 0x0D, 0x66, 0xE9, 0x55, 0x60, 0x00, 0x00, 0x00 };
	/// @brief Size of the name in the header of Spheres.
	constexpr std::size_t NameSize	 = sizeof("part.pbrt");

	std::string spheres() { return { reinterpret_cast<const char*>(Spheres), sizeof(Spheres) }; }

	/// @brief Spheres with other fields of the header (instead of the name).
	std::string spheres_with(const std::uint8_t flags, const std::string_view fields) {
		std::string file  = spheres();
		file[FlagsOffset] = static_cast<char>(flags);
		return file.replace(HeaderSize, NameSize, fields);
	}

	class gzip : public testing::Test {
	protected:
		void SetUp() override {
				if (load(spheres()).error() == TPBRT_ERROR_FEATURE_DISABLED) {
					GTEST_SKIP() << "built without TINYPBRT_ENABLE_LOAD_GZIP";
				}
		}

		/// @brief Loads a scene which includes the file.
		test_scene load(const std::string& file, const std::string& directive = "Include") const {
			std::ignore = _dir.write("part.pbrt.gz", file);
			return test_scene("WorldBegin\n" + directive + " \"part.pbrt.gz\"\n", path().c_str());
		}

		std::string path() const { return _dir.path(); }

		const temp_dir& dir() const { return _dir; }

	private:
		temp_dir _dir;
	};
} // namespace

TEST_F(gzip, include_and_import) {
		for (const char* const directive : { "Include", "Import" }) {
			const test_scene s = load(spheres(), directive);
			ASSERT_TRUE(s.ok()) << directive << ": " << s.error();
			ASSERT_EQ(s->shapes.count, 3u) << directive;
			EXPECT_FLOAT_EQ(s->shapes.shapes[2].as.sphere.radius, 2.0f) << directive;
		}
}

TEST_F(gzip, main_file) {
	const std::string file = dir().write("main.PBRT.GZ", spheres());
	tpbrt_scene_t scene;
	// the file is read: it is a scene without WorldBegin
	EXPECT_EQ(tpbrt_scene_load_from_file(file.c_str(), &scene), TPBRT_ERROR_UNEXPECTED_TOKEN);
}

TEST_F(gzip, fields_of_the_header) {
	using namespace std::string_view_literals;
	EXPECT_TRUE(load(spheres_with(0u, "")).ok());
	EXPECT_TRUE(load(spheres_with(Extra | Name | Comment | HeaderCrc, "\x02\0ab"
																	  "name\0"
																	  "comment\0"
																	  "12"sv))
		.ok());

	EXPECT_EQ(load(spheres_with(Reserved, "")).error(), TPBRT_ERROR_INVALID_GZIP);
	EXPECT_EQ(load(spheres_with(Extra, "\xFF\xFF"sv)).error(), TPBRT_ERROR_INVALID_GZIP);
}

TEST_F(gzip, damaged_files) {
	const std::string file = spheres();
		for (std::size_t size = 0; size != file.size(); ++size) {
			EXPECT_EQ(load(file.substr(0, size)).error(), TPBRT_ERROR_INVALID_GZIP) << size << " bytes";
		}
		for (std::size_t i = 0; i != file.size(); ++i) {
			std::string damaged = file;
			damaged[i]			= static_cast<char>(~damaged[i]);
			const test_scene s	= load(damaged);
				// the time, the system and the name are not checked
				if (s.ok()) { EXPECT_TRUE(i > FlagsOffset && i < HeaderSize + NameSize) << "byte " << i; }
				else { EXPECT_EQ(s.error(), TPBRT_ERROR_INVALID_GZIP) << "byte " << i; }
		}
	// a size which the data cannot have is not allocated
	EXPECT_EQ(load(file.substr(0, file.size() - SizeSize) + "\xFF\xFF\xFF\x7E").error(), TPBRT_ERROR_INVALID_GZIP);
}

TEST_F(gzip, only_the_extension_is_checked) {
	std::ignore = dir().write("text.pbrt.gz", "Shape \"sphere\"\n");
	EXPECT_EQ(test_scene("WorldBegin\nInclude \"text.pbrt.gz\"\n", path().c_str()).error(), TPBRT_ERROR_INVALID_GZIP);
	std::ignore = dir().write("gz", "Shape \"sphere\"\n");
	EXPECT_TRUE(test_scene("WorldBegin\nInclude \"gz\"\n", path().c_str()).ok());
	EXPECT_EQ(test_scene("WorldBegin\nInclude \"missing.gz\"\n", path().c_str()).error(), TPBRT_ERROR_FILE_NOT_FOUND);
}

TEST_F(gzip, out_of_memory) {
	std::ignore = dir().write("part.pbrt.gz", spheres());
	expect_no_leaks_when_memory_runs_out("WorldBegin\nInclude \"part.pbrt.gz\"\n", 0u, path().c_str());
}
