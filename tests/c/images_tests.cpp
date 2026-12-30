// NOLINTBEGIN(readability-function-cognitive-complexity, readability-magic-numbers)
#include <pch.hpp>

#include <test_helpers.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Another copy of stb_image in the program: the one in tinypbrt is private, so this does not clash with it when linking.
extern "C" const char* stbi_failure_reason();

extern "C" const char* stbi_failure_reason() { return "other copy"; }

using namespace tpbrt_test;

namespace {
	/* clang-format off */
	// test files made with zlib (PNG), by hand (HDR, PFM) and with tinyexr (EXR)
	// 2x1 RGB 8 bit: (255, 0, 0), (0, 128, 255)
	const tpbrt_uchar_t Rgb8Png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02,
		0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x7b, 0x40, 0xe8, 0xdd, 0x00, 0x00, 0x00, 0x0f, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0xf8, 0xcf, 0xc0, 0xc0, 0xd0, 0xf0, 0x1f, 0x00, 0x08, 0x00, 0x02, 0x7f, 0x25, 0x3e, 0xfc, 0x09,
		0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 gray 16 bit: 32768
	const tpbrt_uchar_t Gray16Png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x01, 0x10, 0x00, 0x00, 0x00, 0x00, 0x6a, 0xee, 0x47, 0x16, 0x00, 0x00, 0x00, 0x0b, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0x68, 0x60, 0x00, 0x00, 0x01, 0x03, 0x00, 0x81, 0xad, 0xe8, 0xb2, 0x74, 0x00, 0x00, 0x00, 0x00,
		0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 RGBA 8 bit: (128, 64, 255, 128)
	const tpbrt_uchar_t Rgba8Png[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01,
		0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0x1f, 0x15, 0xc4, 0x89, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x44, 0x41,
		0x54, 0x78, 0xda, 0x63, 0x68, 0x70, 0xf8, 0xdf, 0x00, 0x00, 0x05, 0x43, 0x02, 0x40, 0x9f, 0xc3, 0xd7, 0x1c, 0x00, 0x00,
		0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	// 1x1 Radiance RGBE (128, 64, 32, 129): (m + 0.5) / 256 * 2^(129 - 128)
	const tpbrt_uchar_t OneHdr[] = {
		0x23, 0x3f, 0x52, 0x41, 0x44, 0x49, 0x41, 0x4e, 0x43, 0x45, 0x0a, 0x46, 0x4f, 0x52, 0x4d, 0x41, 0x54, 0x3d, 0x33, 0x32,
		0x2d, 0x62, 0x69, 0x74, 0x5f, 0x72, 0x6c, 0x65, 0x5f, 0x72, 0x67, 0x62, 0x65, 0x0a, 0x0a, 0x2d, 0x59, 0x20, 0x31, 0x20,
		0x2b, 0x58, 0x20, 0x31, 0x0a, 0x80, 0x40, 0x20, 0x81,
	};

	// 1x2 gray little endian PFM, bottom 2, top 1
	const tpbrt_uchar_t LePfm[] = {
		0x50, 0x66, 0x0a, 0x31, 0x20, 0x32, 0x0a, 0x2d, 0x31, 0x2e, 0x30, 0x0a, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x80, 0x3f,
	};

	// 1x1 RGB big endian PFM: (0.25, 0.5, 4)
	const tpbrt_uchar_t BePfm[] = {
		0x50, 0x46, 0x0a, 0x31, 0x20, 0x31, 0x0a, 0x31, 0x2e, 0x30, 0x0a, 0x3e, 0x80, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x00, 0x40,
		0x80, 0x00, 0x00,
	};

	// 2x1 float RGBA EXR: (0.5, 1.5, 2.5, 1), (-1, 0, 8, 0.25)
	const tpbrt_uchar_t RgbaExr[] = {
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
	// 3x2 half BGR EXR with ZIP compression: pixel (x, y) = (x, y, x + y / 2)
	const tpbrt_uchar_t ZipExr[] = {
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
	// 2x2 luminance (Y = 0.5) and chroma subsampled 2x2 (RY = BY = 0), half, PIZ
	const tpbrt_uchar_t YcExr[] = {
		0x76, 0x2f, 0x31, 0x01, 0x02, 0x00, 0x00, 0x00, 0x63, 0x68, 0x61, 0x6e, 0x6e, 0x65, 0x6c, 0x73, 0x00, 0x63, 0x68, 0x6c,
		0x69, 0x73, 0x74, 0x00, 0x39, 0x00, 0x00, 0x00, 0x42, 0x59, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
		0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x52, 0x59, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x59, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x63, 0x6f, 0x6d,
		0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x01, 0x00, 0x00, 0x00, 0x04, 0x64, 0x61, 0x74, 0x61, 0x57, 0x69,
		0x6e, 0x64, 0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x79, 0x57, 0x69,
		0x6e, 0x64, 0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72,
		0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x70, 0x69, 0x78, 0x65,
		0x6c, 0x41, 0x73, 0x70, 0x65, 0x63, 0x74, 0x52, 0x61, 0x74, 0x69, 0x6f, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x43,
		0x65, 0x6e, 0x74, 0x65, 0x72, 0x00, 0x76, 0x32, 0x66, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x57, 0x69, 0x64, 0x74, 0x68, 0x00,
		0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x43, 0x01, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x38, 0x00,
		0x38, 0x00, 0x38,
	};
	// 2x1 one float channel Y (0.25, 3), RLE
	const tpbrt_uchar_t GrayExr[] = {
		0x76, 0x2f, 0x31, 0x01, 0x02, 0x00, 0x00, 0x00, 0x63, 0x68, 0x61, 0x6e, 0x6e, 0x65, 0x6c, 0x73, 0x00, 0x63, 0x68, 0x6c,
		0x69, 0x73, 0x74, 0x00, 0x13, 0x00, 0x00, 0x00, 0x59, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x63,
		0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x64, 0x61, 0x74, 0x61,
		0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x79,
		0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64,
		0x65, 0x72, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x70, 0x69,
		0x78, 0x65, 0x6c, 0x41, 0x73, 0x70, 0x65, 0x63, 0x74, 0x52, 0x61, 0x74, 0x69, 0x6f, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74,
		0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f,
		0x77, 0x43, 0x65, 0x6e, 0x74, 0x65, 0x72, 0x00, 0x76, 0x32, 0x66, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x57, 0x69, 0x64, 0x74,
		0x68, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x1d, 0x01, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3e, 0x00, 0x00, 0x40,
		0x40,
	};
	// 3x3 tiled (2x2 tiles) uint RGB, ZIP: R = x, G = y, B = 7
	const tpbrt_uchar_t TiledExr[] = {
		0x76, 0x2f, 0x31, 0x01, 0x02, 0x02, 0x00, 0x00, 0x63, 0x68, 0x61, 0x6e, 0x6e, 0x65, 0x6c, 0x73, 0x00, 0x63, 0x68, 0x6c,
		0x69, 0x73, 0x74, 0x00, 0x37, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x63, 0x6f, 0x6d, 0x70, 0x72,
		0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x64, 0x61, 0x74, 0x61, 0x57, 0x69, 0x6e, 0x64,
		0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x64, 0x69, 0x73, 0x70, 0x6c, 0x61, 0x79, 0x57, 0x69, 0x6e, 0x64,
		0x6f, 0x77, 0x00, 0x62, 0x6f, 0x78, 0x32, 0x69, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x6c, 0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x6c,
		0x69, 0x6e, 0x65, 0x4f, 0x72, 0x64, 0x65, 0x72, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x70, 0x69, 0x78, 0x65, 0x6c, 0x41,
		0x73, 0x70, 0x65, 0x63, 0x74, 0x52, 0x61, 0x74, 0x69, 0x6f, 0x00, 0x66, 0x6c, 0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x80, 0x3f, 0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x43, 0x65, 0x6e,
		0x74, 0x65, 0x72, 0x00, 0x76, 0x32, 0x66, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x73, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x57, 0x69, 0x6e, 0x64, 0x6f, 0x77, 0x57, 0x69, 0x64, 0x74, 0x68, 0x00, 0x66, 0x6c,
		0x6f, 0x61, 0x74, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x74, 0x69, 0x6c, 0x65, 0x73, 0x00, 0x74, 0x69,
		0x6c, 0x65, 0x64, 0x65, 0x73, 0x63, 0x00, 0x09, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x75, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xae, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xda, 0x01, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x25, 0x00, 0x00, 0x00, 0x78, 0x01, 0x65, 0xc8, 0x21, 0x12, 0x00,
		0x40, 0x08, 0xc3, 0x40, 0x79, 0x6f, 0x8e, 0xea, 0x55, 0xf5, 0xdb, 0x0c, 0x20, 0x59, 0x95, 0xc9, 0x23, 0xfc, 0x61, 0x85,
		0x60, 0x59, 0xdd, 0xfb, 0xae, 0x02, 0x34, 0x6e, 0x17, 0x81, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00,
		0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x07, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x07, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	};
	/* clang-format on */

	void append_text(std::string& out, const char* const text) { out.append(text, std::strlen(text) + 1u); }

	/// Appends the bytes of the values (EXR files are little endian like the machines of the tests).
	template<typename T>
	void append_values(std::string& out, const std::vector<T>& values) {
		out.append(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(T));
	}

	template<typename T>
	void append_attribute(std::string& out, const char* const name, const char* const type, const std::vector<T>& values) {
		append_text(out, name);
		append_text(out, type);
		append_values(out, std::vector<tpbrt_uint_t> { static_cast<tpbrt_uint_t>(values.size() * sizeof(T)) });
		append_values(out, values);
	}

	/// Red pixel as an uncompressed EXR file with "chromaticities" (x and y of red, green, blue and white).
	std::string red_exr(const std::vector<tpbrt_float_t>& chromaticities) {
		constexpr tpbrt_uint_t Magic   = 20'000'630u;
		constexpr tpbrt_uint_t Version = 2u;
		constexpr tpbrt_uint_t Float   = 2u;
		std::string channels;
			for (const char* const name : { "B", "G", "R" }) {
				append_text(channels, name);
				append_values(channels, std::vector<tpbrt_uint_t> { Float, 0u, 1u, 1u });
			}
		channels += '\0';

		std::string file;
		append_values(file, std::vector<tpbrt_uint_t> { Magic, Version });
		append_attribute(file, "channels", "chlist", std::vector<char>(channels.begin(), channels.end()));
		append_attribute(file, "chromaticities", "chromaticities", chromaticities);
		append_attribute(file, "compression", "compression", std::vector<tpbrt_uchar_t> { 0u });
		append_attribute(file, "dataWindow", "box2i", std::vector<tpbrt_uint_t>(4u, 0u));
		append_attribute(file, "displayWindow", "box2i", std::vector<tpbrt_uint_t>(4u, 0u));
		append_attribute(file, "lineOrder", "lineOrder", std::vector<tpbrt_uchar_t> { 0u });
		append_attribute(file, "pixelAspectRatio", "float", std::vector<tpbrt_float_t> { 1.0f });
		append_attribute(file, "screenWindowCenter", "v2f", std::vector<tpbrt_float_t> { 0.0f, 0.0f });
		append_attribute(file, "screenWindowWidth", "float", std::vector<tpbrt_float_t> { 1.0f });
		file += '\0';

		const std::vector<tpbrt_float_t> pixel { 0.0f, 0.0f, 1.0f };
		append_values(file, std::vector<std::uint64_t> { file.size() + sizeof(std::uint64_t) });
		append_values(file, std::vector<tpbrt_uint_t> { 0u, static_cast<tpbrt_uint_t>(pixel.size() * sizeof(tpbrt_float_t)) });
		append_values(file, pixel);
		return file;
	}

	/// Files of the tests written into a temporary directory.
	class image_files {
	public:
		image_files() {
			write("rgb8.png", Rgb8Png, sizeof(Rgb8Png));
			write("gray16.png", Gray16Png, sizeof(Gray16Png));
			write("rgba8.png", Rgba8Png, sizeof(Rgba8Png));
			write("one.hdr", OneHdr, sizeof(OneHdr));
			write("le.pfm", LePfm, sizeof(LePfm));
			write("be.pfm", BePfm, sizeof(BePfm));
			write("rgba.exr", RgbaExr, sizeof(RgbaExr));
			write("zip.exr", ZipExr, sizeof(ZipExr));
			write("yc.exr", YcExr, sizeof(YcExr));
			write("gray.exr", GrayExr, sizeof(GrayExr));
			write("tiled.exr", TiledExr, sizeof(TiledExr));
		}

		void write(const std::string& name, const tpbrt_uchar_t* const data, const tpbrt_size_t size) const {
			_dir.write(name, std::string(reinterpret_cast<const char*>(data), size));
		}

		void write(const std::string& name, const std::string& content) const { std::ignore = _dir.write(name, content); }

		std::string path() const { return _dir.path(); }

	private:
		temp_dir _dir;
	};

	/// test_scene loaded from the image directory with the given flags.
	test_scene load(const image_files& files, const std::string& world, const tpbrt_uint_t flags,
	  const tpbrt_allocator_t* const allocator = nullptr) {
		tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
		options.flags				 = flags;
		options.allocator			 = allocator;
		return { "Camera \"perspective\"\nWorldBegin\n" + world, &options, files.path().c_str() };
	}

	const tpbrt_scene_images_t* images_of(const tpbrt_scene_t& scene) {
		return reinterpret_cast<const tpbrt_scene_images_t*>(tpbrt_scene_find_extension(&scene,
		  TPBRT_SCENE_EXTENSION_TYPE_IMAGES));
	}

	/// Image of an index array item (nullptr for TPBRT_IMAGE_IDX_INVALID).
	const tpbrt_image_t* image_at(const tpbrt_scene_images_t* const images, const tpbrt_image_idx_t idx) {
		return idx == TPBRT_IMAGE_IDX_INVALID ? nullptr : &images->images[idx];
	}

	template<typename T>
	std::vector<T> values_of(const tpbrt_image_t& image) {
		const T* data;
			if constexpr (std::is_same_v<T, tpbrt_uchar_t>) { data = image.u8_pixels; }
			else if constexpr (std::is_same_v<T, tpbrt_ushort_t>) { data = image.u16_pixels; }
			else { data = image.f32_pixels; }
		return std::vector<T>(data, data + (static_cast<tpbrt_size_t>(image.width) * image.height * image.channels));
	}

	// the values as vectors (a braced list inside a test macro needs a function call around it)
	std::vector<tpbrt_uchar_t> u8s(const std::initializer_list<tpbrt_uchar_t> values) { return values; }

	std::vector<tpbrt_ushort_t> u16s(const std::initializer_list<tpbrt_ushort_t> values) { return values; }

	std::vector<tpbrt_float_t> f32s(const std::initializer_list<tpbrt_float_t> values) { return values; }

	tpbrt_float_t srgb_to_linear(const tpbrt_float_t v) {
		return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
	}

	bool images_supported() { return (tpbrt_supported_load_option_flags() & TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) != 0u; }

	constexpr tpbrt_uint_t LoadImages	 = TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES;
	constexpr tpbrt_uint_t ConvertLinear = TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR;
	constexpr tpbrt_uint_t ApplyParams	 = TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS;
	constexpr tpbrt_uint_t Generate		 = TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES;
	constexpr tpbrt_float_t Eps			 = 1e-6f;

	const tpbrt_scene_texture_images_t* texture_images_of(const tpbrt_scene_t& scene) {
		return reinterpret_cast<const tpbrt_scene_texture_images_t*>(tpbrt_scene_find_extension(&scene,
		  TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES));
	}

	/// Values of the image of a texture (empty when the texture has none).
	std::vector<tpbrt_float_t> texture_values(const tpbrt_scene_t& scene, const tpbrt_size_t texture) {
		const tpbrt_scene_texture_images_t* const images = texture_images_of(scene);
			if (images == nullptr || images->textures[texture].image_idx == TPBRT_IMAGE_IDX_INVALID) { return {}; }
		return values_of<tpbrt_float_t>(images->images[images->textures[texture].image_idx]);
	}
} // namespace

#define SKIP_WITHOUT_IMAGES()                                                                     \
		if (!images_supported()) { GTEST_SKIP() << "built without TINYPBRT_ENABLE_LOAD_IMAGES"; }

TEST(images, scene_without_the_flag_has_no_images) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files, "Texture \"t\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\"\n", 0u);
	ASSERT_TRUE(scene.ok()) << scene.error();
	EXPECT_EQ(images_of(*scene), nullptr);
}

TEST(images, every_format_keeps_the_values_of_the_file) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files,
	  "Texture \"rgb8\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
	  "Texture \"gray16\" \"float\" \"imagemap\" \"string filename\" \"gray16.png\"\n"
	  "Texture \"rgba8\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba8.png\"\n"
	  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\"\n"
	  "Texture \"le\" \"float\" \"imagemap\" \"string filename\" \"le.pfm\"\n"
	  "Texture \"be\" \"spectrum\" \"imagemap\" \"string filename\" \"be.pfm\"\n"
	  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba.exr\"\n"
	  "Texture \"zip\" \"spectrum\" \"imagemap\" \"string filename\" \"zip.exr\"\n",
	  LoadImages);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	ASSERT_EQ(images->images_count, 8u);
	ASSERT_EQ(scene->textures.count, 8u);

	const tpbrt_image_t& rgb8 = *image_at(images, images->textures[0].image_idx);
	EXPECT_EQ(to_std(rgb8.file_name), "rgb8.png");
	EXPECT_EQ(rgb8.format, TPBRT_IMAGE_FORMAT_U8);
	EXPECT_EQ(rgb8.linear, TPBRT_FALSE);
	EXPECT_EQ(rgb8.width, 2u);
	EXPECT_EQ(rgb8.height, 1u);
	EXPECT_EQ(rgb8.channels, 3u);
	EXPECT_EQ(values_of<tpbrt_uchar_t>(rgb8), u8s({ 255, 0, 0, 0, 128, 255 }));

	const tpbrt_image_t& gray16 = *image_at(images, images->textures[1].image_idx);
	EXPECT_EQ(gray16.format, TPBRT_IMAGE_FORMAT_U16);
	EXPECT_EQ(gray16.channels, 1u);
	EXPECT_EQ(values_of<tpbrt_ushort_t>(gray16), u16s({ 32768 }));

	const tpbrt_image_t& rgba8 = *image_at(images, images->textures[2].image_idx);
	EXPECT_EQ(rgba8.channels, 4u);
	EXPECT_EQ(values_of<tpbrt_uchar_t>(rgba8), u8s({ 128, 64, 255, 128 }));

	const tpbrt_image_t& hdr = *image_at(images, images->textures[3].image_idx);
	EXPECT_EQ(hdr.format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(hdr.linear, TPBRT_TRUE);
	EXPECT_EQ(values_of<tpbrt_float_t>(hdr), f32s({ 128.5f / 128.0f, 64.5f / 128.0f, 32.5f / 128.0f }));

	// PFM rows go from the bottom to the top in the file
	const tpbrt_image_t& le = *image_at(images, images->textures[4].image_idx);
	EXPECT_EQ(le.width, 1u);
	EXPECT_EQ(le.height, 2u);
	EXPECT_EQ(le.channels, 1u);
	EXPECT_EQ(values_of<tpbrt_float_t>(le), f32s({ 1.0f, 2.0f }));

	const tpbrt_image_t& be = *image_at(images, images->textures[5].image_idx);
	EXPECT_EQ(be.channels, 3u);
	EXPECT_EQ(values_of<tpbrt_float_t>(be), f32s({ 0.25f, 0.5f, 4.0f }));

	const tpbrt_image_t& exr = *image_at(images, images->textures[6].image_idx);
	EXPECT_EQ(exr.format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(exr.width, 2u);
	EXPECT_EQ(exr.channels, 4u);
	EXPECT_EQ(values_of<tpbrt_float_t>(exr), f32s({ 0.5f, 1.5f, 2.5f, 1.0f, -1.0f, 0.0f, 8.0f, 0.25f }));

	// the channels of the file are kept, half floats become floats
	const tpbrt_image_t& zip = *image_at(images, images->textures[7].image_idx);
	EXPECT_EQ(zip.width, 3u);
	EXPECT_EQ(zip.height, 2u);
	EXPECT_EQ(zip.channels, 3u);
	EXPECT_EQ(values_of<tpbrt_float_t>(zip), f32s({ 0, 0, 0, 1, 0, 1, 2, 0, 2, 0, 1, 0.5f, 1, 1, 1.5f, 2, 1, 2.5f }));
}

TEST(images, exr_files_of_every_kind) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files,
	  "Texture \"yc\" \"spectrum\" \"imagemap\" \"string filename\" \"yc.exr\"\n"
	  "Texture \"gray\" \"float\" \"imagemap\" \"string filename\" \"gray.exr\"\n"
	  "Texture \"tiled\" \"spectrum\" \"imagemap\" \"string filename\" \"tiled.exr\"\n",
	  LoadImages);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);

	// luminance and chroma become RGBA
	const tpbrt_image_t& yc = *image_at(images, images->textures[0].image_idx);
	EXPECT_EQ(yc.channels, 4u);
	const std::vector<tpbrt_float_t> yc_values = values_of<tpbrt_float_t>(yc);
	ASSERT_EQ(yc_values.size(), 16u);
		for (tpbrt_size_t i = 0; i < yc_values.size(); ++i) { EXPECT_NEAR(yc_values[i], i % 4u == 3u ? 1.0f : 0.5f, 1e-3f) << i; }

	const tpbrt_image_t& gray = *image_at(images, images->textures[1].image_idx);
	EXPECT_EQ(gray.channels, 1u);
	EXPECT_EQ(values_of<tpbrt_float_t>(gray), f32s({ 0.25f, 3.0f }));

	// tiles are put together, unsigned integers become floats
	const tpbrt_image_t& tiled = *image_at(images, images->textures[2].image_idx);
	EXPECT_EQ(tiled.width, 3u);
	EXPECT_EQ(tiled.height, 3u);
	EXPECT_EQ(tiled.format, TPBRT_IMAGE_FORMAT_F32);
	EXPECT_EQ(values_of<tpbrt_float_t>(tiled),
	  f32s({ 0, 0, 7, 1, 0, 7, 2, 0, 7, 0, 1, 7, 1, 1, 7, 2, 1, 7, 0, 2, 7, 1, 2, 7, 2, 2, 7 }));
}

TEST(images, every_object_points_to_one_image_per_file) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files,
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
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	// without APPLY_IMAGE_TEXTURE_PARAMS the parameters do not change the pixels, so a file is read once
	EXPECT_EQ(images->images_count, 3u);

	EXPECT_EQ(images->textures[0].image_idx, images->textures[1].image_idx);
	EXPECT_EQ(images->textures[2].image_idx, TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(images->materials[0].image_idx, images->textures[0].image_idx);
	EXPECT_EQ(images->materials[1].image_idx, TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(images->light_sources[0].image_idx, TPBRT_IMAGE_IDX_INVALID);
	EXPECT_EQ(to_std(image_at(images, images->light_sources[1].image_idx)->file_name), "le.pfm");
	EXPECT_EQ(to_std(image_at(images, images->area_lights[0].image_idx)->file_name), "be.pfm");
}

TEST(images, images_become_linear_with_the_flag) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files,
	  // PNG: sRGB by default
	  "Texture \"srgb\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba8.png\"\n"
	  // scale and invert belong to the texture images
	  "Texture \"lin\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float scale\" 0.5 \"bool invert\" true\n"
	  "Texture \"gamma\" \"float\" \"imagemap\" \"string filename\" \"gray16.png\" \"string encoding\" \"gamma 2.2\"\n"
	  // the encoding is only for integer values
	  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\" \"string encoding\" \"sRGB\" \"float scale\" 2\n"
	  // normal maps are linear (the same image as "lin"), lights sRGB
	  "MakeNamedMaterial \"bumpy\" \"string type\" \"diffuse\" \"string normalmap\" \"rgb8.png\"\n"
	  "LightSource \"infinite\" \"string filename\" \"rgb8.png\"\n",
	  ConvertLinear);
	ASSERT_TRUE(scene.ok()) << scene.error();
	EXPECT_EQ(texture_images_of(*scene), nullptr) << "texture images are made only with their own flags";
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
	ASSERT_EQ(images->images_count, 5u);
	EXPECT_EQ(images->materials[0].image_idx, images->textures[1].image_idx);
		for (tpbrt_size_t i = 0u; i < images->images_count; ++i) {
			EXPECT_EQ(images->images[i].format, TPBRT_IMAGE_FORMAT_F32);
			EXPECT_EQ(images->images[i].linear, TPBRT_TRUE);
		}

	const std::vector<tpbrt_float_t> srgb = values_of<tpbrt_float_t>(*image_at(images, images->textures[0].image_idx));
	ASSERT_EQ(srgb.size(), 4u);
	EXPECT_NEAR(srgb[0], srgb_to_linear(128.0f / 255.0f), Eps);
	EXPECT_NEAR(srgb[0], 0.2158605f, Eps);
	EXPECT_NEAR(srgb[1], srgb_to_linear(64.0f / 255.0f), Eps);
	EXPECT_NEAR(srgb[2], 1.0f, Eps);
	EXPECT_NEAR(srgb[3], srgb_to_linear(128.0f / 255.0f), Eps) << "pbrt-v4 decodes the alpha too";

	const tpbrt_float_t half			 = 128.0f / 255.0f;
	const std::vector<tpbrt_float_t> lin = values_of<tpbrt_float_t>(*image_at(images, images->textures[1].image_idx));
	const std::vector<tpbrt_float_t> linear_rgb { 1.0f, 0.0f, 0.0f, 0.0f, half, 1.0f };
	ASSERT_EQ(lin.size(), linear_rgb.size());
		for (tpbrt_size_t i = 0; i < lin.size(); ++i) { EXPECT_NEAR(lin[i], linear_rgb[i], Eps) << i; }

	const std::vector<tpbrt_float_t> gamma = values_of<tpbrt_float_t>(*image_at(images, images->textures[2].image_idx));
	ASSERT_EQ(gamma.size(), 1u);
	EXPECT_NEAR(gamma[0], std::pow(32768.0f / 65535.0f, 2.2f), Eps);

	EXPECT_EQ(values_of<tpbrt_float_t>(*image_at(images, images->textures[3].image_idx)),
	  f32s({ 128.5f / 128.0f, 64.5f / 128.0f, 32.5f / 128.0f }));

	const std::vector<tpbrt_float_t> light = values_of<tpbrt_float_t>(*image_at(images, images->light_sources[0].image_idx));
	ASSERT_EQ(light.size(), 6u);
	EXPECT_NEAR(light[4], srgb_to_linear(half), Eps);
}

TEST(images, image_maps_get_texture_images_with_their_parameters) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const test_scene scene = load(files,
	  // 0: the defaults: sRGB, scale 1, rgb kept
	  "Texture \"plain\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
	  // 1: scale and invert, spectrum values are clamped at 0
	  "Texture \"inv\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float scale\" 2 \"bool invert\" true\n"
	  // 2: a float texture averages rgb
	  "Texture \"avg\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\"\n"
	  // 3: ... and takes the alpha of an RGBA image whose alpha is not all 1
	  "Texture \"alpha\" \"float\" \"imagemap\" \"string filename\" \"rgba8.png\"\n"
	  // 4: the mapping is in the image: twice the file across
	  "Texture \"tiled\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float uscale\" 2\n"
	  // 5: outside of the file with the black wrap
	  "Texture \"black\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string wrap\" \"black\""
	  " \"float udelta\" 1\n"
	  // 6, 7: between the texels, bilinear and point
	  "Texture \"bilinear\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float udelta\" 0.1\n"
	  "Texture \"point\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"float udelta\" 0.1 \"string filter\" \"point\"\n"
	  // 8: float images ignore the encoding
	  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\" \"float scale\" 2\n"
	  // 9: other mappings need the point on the surface
	  "Texture \"sphere\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string mapping\" \"spherical\"\n"
	  // 10, 11, 12: right of, above and left of an octahedral map
	  "Texture \"right\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"string wrap\" \"octahedralsphere\" \"float udelta\" 1\n"
	  "Texture \"above\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"string wrap\" \"octahedralsphere\" \"float vdelta\" 1\n"
	  "Texture \"left\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\""
	  " \"string wrap\" \"octahedralsphere\" \"float udelta\" -1\n",
	  ApplyParams);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_texture_images_t* const images = texture_images_of(*scene);
	ASSERT_NE(images, nullptr);
	ASSERT_NE(images_of(*scene), nullptr) << "APPLY_IMAGE_TEXTURE_PARAMS implies LOAD_IMAGES";
	ASSERT_EQ(images->images_count, 12u);

	const tpbrt_float_t half = 128.0f / 255.0f;
	const auto expect_values = [&](const tpbrt_size_t texture, const std::vector<tpbrt_float_t>& expected) {
		const std::vector<tpbrt_float_t> values = texture_values(*scene, texture);
		ASSERT_EQ(values.size(), expected.size()) << "texture " << texture;
			for (tpbrt_size_t i = 0; i < values.size(); ++i) {
				EXPECT_NEAR(values[i], expected[i], Eps) << "texture " << texture << " value " << i;
			}
	};
	expect_values(0, { 1.0f, 0.0f, 0.0f, 0.0f, srgb_to_linear(half), 1.0f });
	// 1 - 2 * 128 / 255 is below 0
	expect_values(1, { 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f });
	expect_values(2, { 1.0f / 3.0f, (half + 1.0f) / 3.0f });
	expect_values(3, { srgb_to_linear(half) });
	expect_values(4, { 1.0f, 0.0f, 0.0f, 0.0f, half, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, half, 1.0f });
	expect_values(5, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f });
	// u = 0.25 and 0.75 become s = 0.35 and 0.85: 0.2 of the way to the next texel (repeated)
	const tpbrt_float_t t0 = 1.0f / 3.0f;
	const tpbrt_float_t t1 = (half + 1.0f) / 3.0f;
	expect_values(6, { (0.8f * t0) + (0.2f * t1), (0.8f * t1) + (0.2f * t0) });
	// pbrt-v4 reads only the red channel of a point
	expect_values(7, { 1.0f, 0.0f });
	expect_values(8, { 128.5f / 64.0f, 64.5f / 64.0f, 32.5f / 64.0f });
	EXPECT_EQ(images->textures[9].image_idx, TPBRT_IMAGE_IDX_INVALID);

	// mirrored over the edge, the file has one row
	expect_values(10, { 0.0f, half, 1.0f, 1.0f, 0.0f, 0.0f });
	expect_values(11, { 0.0f, half, 1.0f, 1.0f, 0.0f, 0.0f });
	expect_values(12, { 1.0f, 0.0f, 0.0f, 0.0f, half, 1.0f });

	const tpbrt_image_t& tiled = images->images[images->textures[4].image_idx];
	EXPECT_EQ(tiled.width, 4u) << "the resolution of the file times uscale";
	EXPECT_EQ(tiled.height, 1u);
	EXPECT_EQ(tiled.channels, 3u);
	EXPECT_EQ(std::string(tiled.file_name.data, tiled.file_name.size), "rgb8.png");
}

TEST(images, exr_images_have_the_color_space_of_their_chromaticities) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	files.write("aces.exr", red_exr({ 0.7347f, 0.2653f, 0.0f, 1.0f, 0.0001f, -0.077f, 0.32168f, 0.33767f }));
	files.write("rec2020.exr", red_exr({ 0.708f, 0.292f, 0.170f, 0.797f, 0.131f, 0.046f, 0.3127f, 0.3290f }));
	files.write("p3.exr", red_exr({ 0.680f, 0.320f, 0.265f, 0.690f, 0.150f, 0.060f, 0.3127f, 0.3290f }));
	files.write("srgb.exr", red_exr({ 0.64f, 0.33f, 0.30f, 0.60f, 0.15f, 0.06f, 0.3127f, 0.3290f }));
	files.write("adobe.exr", red_exr({ 0.64f, 0.33f, 0.21f, 0.71f, 0.15f, 0.06f, 0.3127f, 0.3290f }));

	const std::array<std::pair<const char*, tpbrt_color_space_t>, 7> expected {
		{
		 { "aces.exr", TPBRT_COLOR_SPACE_ACES_2065_1 },
		 { "rec2020.exr", TPBRT_COLOR_SPACE_REC_2020 },
		 { "p3.exr", TPBRT_COLOR_SPACE_DCI_P3 },
		 { "srgb.exr", TPBRT_COLOR_SPACE_SRGB },
		 { "adobe.exr", TPBRT_COLOR_SPACE_SRGB },
		 { "rgba.exr", TPBRT_COLOR_SPACE_SRGB },
		 { "rgb8.png", TPBRT_COLOR_SPACE_SRGB },
		 }
	};
	std::string world;
		for (const auto& [name, color_space] : expected) {
			world += std::string("Texture \"") + name + R"(" "spectrum" "imagemap" "string filename" ")" + name + "\"\n";
		}

	std::vector<tpbrt_warning_t> warnings;
	tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
	options.flags				 = ApplyParams | TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR;
	options.warning_user_data	 = &warnings;
	options.warning_callback	 = [](void* const user_data, const tpbrt_warning_t warning) {
		static_cast<std::vector<tpbrt_warning_t>*>(user_data)->push_back(warning);
	};
	const test_scene scene("Camera \"perspective\"\nWorldBegin\n" + world, &options, files.path().c_str());
	ASSERT_TRUE(scene.ok()) << scene.error();
	const tpbrt_scene_images_t* const images = images_of(*scene);
	ASSERT_NE(images, nullptr);
		for (tpbrt_size_t i = 0u; i < expected.size(); ++i) {
			const tpbrt_image_t* const image = image_at(images, images->textures[i].image_idx);
			ASSERT_NE(image, nullptr) << expected[i].first;
			EXPECT_EQ(image->color_space, expected[i].second) << expected[i].first;
		}
	EXPECT_EQ(warnings, std::vector<tpbrt_warning_t>(1u, TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE)) << "adobe.exr";

	// texture images have the color space of the texture, here sRGB
	const std::vector<tpbrt_float_t> converted = texture_values(*scene, 1);
	ASSERT_EQ(converted.size(), 3u);
	EXPECT_NEAR(converted[0], 1.6605f, 1e-3f);
	EXPECT_NEAR(converted[1], -0.1246f, 1e-3f);
	EXPECT_NEAR(converted[2], -0.0182f, 1e-3f);
	const std::vector<tpbrt_float_t> kept = texture_values(*scene, 3);
	const std::vector<tpbrt_float_t> red { 1.0f, 0.0f, 0.0f };
	EXPECT_EQ(kept, red);
}

TEST(images, image_maps_get_the_color_space_of_the_texture) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const std::string map  = " \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"string encoding\" \"linear\"\n";
	const test_scene scene = load(files,
	  "Texture \"srgb\"" + map + "ColorSpace \"rec2020\"\nTexture \"rec2020\"" + map +
		"Texture \"scaled\" \"spectrum\" \"scale\" \"texture tex\" \"rec2020\" \"float scale\" 0.5\n",
	  ApplyParams | Generate);
	ASSERT_TRUE(scene.ok()) << scene.error();
	const std::vector<tpbrt_float_t> srgb	 = texture_values(*scene, 0);
	const std::vector<tpbrt_float_t> rec2020 = texture_values(*scene, 1);
	const std::vector<tpbrt_float_t> scaled	 = texture_values(*scene, 2);
	ASSERT_EQ(srgb.size(), 6u);
	ASSERT_EQ(rec2020.size(), 6u);
	ASSERT_EQ(scaled.size(), 6u);
	// the first texel is the red of sRGB
	EXPECT_EQ(srgb[0], 1.0f);
	EXPECT_NEAR(rec2020[0], 0.6274f, 1e-3f);
	EXPECT_NEAR(rec2020[1], 0.0691f, 1e-3f);
	EXPECT_NEAR(rec2020[2], 0.0164f, 1e-3f);
		for (tpbrt_size_t i = 0u; i < scaled.size(); ++i) { EXPECT_NEAR(scaled[i], 0.5f * rec2020[i], Eps) << i; }
}

TEST(images, generated_textures_sample_image_maps) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const std::string world = "Texture \"map\" \"float\" \"imagemap\" \"string filename\" \"rgb8.png\""
							  " \"string encoding\" \"linear\"\n"
							  "Texture \"half\" \"float\" \"scale\" \"texture tex\" \"map\" \"float scale\" 0.5\n";
	// the image map is evaluated for "scale" but gets no image of its own without APPLY_IMAGE_TEXTURE_PARAMS
	const test_scene scene	= load(files, world, LoadImages | Generate);
	ASSERT_TRUE(scene.ok()) << scene.error();
	EXPECT_TRUE(texture_values(*scene, 0).empty());
	const std::vector<tpbrt_float_t> half = texture_values(*scene, 1);
	ASSERT_EQ(half.size(), 2u) << "the resolution of the image map input";
	EXPECT_NEAR(half[0], 0.5f / 3.0f, Eps);
	EXPECT_NEAR(half[1], 0.5f * ((128.0f / 255.0f) + 1.0f) / 3.0f, Eps);

	// without the images there is nothing to sample
	const test_scene without_images = load(files, world, Generate);
	ASSERT_TRUE(without_images.ok()) << without_images.error();
	EXPECT_TRUE(texture_values(*without_images, 1).empty());
}

TEST(images, missing_and_damaged_files_are_reported) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	files.write("text.png", "this is not an image");
	files.write("short.pfm", "PF\n4 4\n-1.0\n0123");
	files.write("short.exr", std::string(reinterpret_cast<const char*>(RgbaExr), sizeof(RgbaExr) / 2));
	const auto load_texture = [&files](const std::string& file) {
		return load(files, R"(Texture "t" "float" "imagemap" "string filename" ")" + file + "\"\n", LoadImages).error();
	};
	EXPECT_EQ(load_texture("missing.png"), TPBRT_ERROR_FILE_NOT_FOUND);
	EXPECT_EQ(load_texture("text.png"), TPBRT_ERROR_INVALID_IMAGE);
	EXPECT_EQ(load_texture("short.pfm"), TPBRT_ERROR_INVALID_IMAGE);
	EXPECT_EQ(load_texture("short.exr"), TPBRT_ERROR_INVALID_IMAGE);
}

TEST(images, every_truncated_file_is_reported_without_crashing) {
	SKIP_WITHOUT_IMAGES();

	struct test_file {
		const tpbrt_char_t* name;
		const tpbrt_uchar_t* data;
		tpbrt_size_t size;
	};

	const test_file all[] = {
		{ "png", Rgb8Png, sizeof(Rgb8Png) },
		{ "hdr", OneHdr,  sizeof(OneHdr)  },
		  { "pfm", BePfm,	sizeof(BePfm)	},
		{ "exr", RgbaExr, sizeof(RgbaExr) },
		{ "exr", ZipExr,  sizeof(ZipExr)  }
	};
	const image_files files;
		for (const test_file& file : all) {
				for (tpbrt_size_t size = 0; size < file.size; ++size) {
					const std::string name = "cut." + std::string(file.name);
					files.write(name, file.data, size);
					const test_scene scene =
					  load(files, R"(Texture "t" "float" "imagemap" "string filename" ")" + name + "\"\n", LoadImages);
					EXPECT_TRUE(scene.ok() || scene.error() == TPBRT_ERROR_INVALID_IMAGE)
					  << file.name << " cut at " << size << ": " << scene.error();
				}
		}
}

TEST(images, images_use_the_allocator_of_the_scene) {
	SKIP_WITHOUT_IMAGES();
	const image_files files;
	const std::string world = "Texture \"png\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
							  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"rgba.exr\"\n"
							  "Texture \"pfm\" \"spectrum\" \"imagemap\" \"string filename\" \"be.pfm\" \"float scale\" 3\n";
		for (const tpbrt_uint_t flags : { LoadImages, ConvertLinear | ApplyParams | Generate }) {
			counting_allocator counter;
			{
				const test_scene scene = load(files, world, flags, &counter.native);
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
	const std::string world = "Texture \"png\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\"\n"
							  "Texture \"inv\" \"spectrum\" \"imagemap\" \"string filename\" \"rgb8.png\" \"bool invert\" true\n"
							  "Texture \"hdr\" \"spectrum\" \"imagemap\" \"string filename\" \"one.hdr\"\n"
							  "Texture \"exr\" \"spectrum\" \"imagemap\" \"string filename\" \"zip.exr\"\n"
							  "Texture \"yc\" \"spectrum\" \"imagemap\" \"string filename\" \"yc.exr\"\n"
							  "Texture \"tiled\" \"spectrum\" \"imagemap\" \"string filename\" \"tiled.exr\"\n"
							  "Texture \"mix\" \"spectrum\" \"mix\" \"texture tex1\" \"png\" \"texture tex2\" \"inv\"\n"
							  "LightSource \"infinite\" \"string filename\" \"le.pfm\"\n";
	bool loaded				= false;
		for (tpbrt_longlong_t fail_after = 0; fail_after < 100'000 && !loaded; ++fail_after) {
			counting_allocator counter;
			{
				const test_scene scene = load(files, world, ConvertLinear | ApplyParams | Generate, &counter.native);
				loaded				   = scene.ok();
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

TEST(images, another_copy_of_stb_image_in_the_program) { EXPECT_STREQ(stbi_failure_reason(), "other copy"); }
