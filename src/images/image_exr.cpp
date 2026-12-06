// tinyexr glue (TINYPBRT_ENABLE_LOAD_IMAGES). The pixels are written straight into a block of the allocator of the scene,
// tinyexr allocates its own temporary data with malloc. TINYPBRT_TINYEXR_IMPLEMENTATION is set when tinyexr is built
// into tinypbrt (downloaded), an external tinyexr library brings its own implementation.
// LoadEXRFromMemory is not used: it always makes RGBA and leaks the header and the image on some errors.
#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/memory_internal.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <new>

#if defined(TINYPBRT_TINYEXR_IMPLEMENTATION)
// the zlib of stb_image (already in tinypbrt) instead of miniz, under names of tinypbrt
#define TINYEXR_USE_MINIZ		0
#define TINYEXR_USE_STB_ZLIB	1
#define stbi_zlib_decode_buffer tpbrt_image_zlib_decode_buffer
#define stbi_zlib_compress		tpbrt_image_zlib_compress
#define TINYEXR_IMPLEMENTATION
#endif
#include <tinyexr.h>

#if defined(TINYPBRT_TINYEXR_IMPLEMENTATION)
extern "C" unsigned char* tpbrt_image_zlib_compress(unsigned char* const /*data*/, const int /*data_size*/, int* const out_size,
  const int /*quality*/) {
		if (out_size != nullptr) { *out_size = 0; }
	return nullptr;
}
#endif

namespace {
	constexpr tpbrt_uint_t MaxChannels = 4u;

	/// Header and level 0 image of a file, freed by the destructor (also when tinyexr throws).
	struct ExrFile {
		EXRHeader header {};
		EXRImage image {};
		bool image_loaded = false;

		ExrFile() {
			InitEXRHeader(&header);
			InitEXRImage(&image);
		}

		ExrFile(const ExrFile&)			   = delete;
		ExrFile& operator=(const ExrFile&) = delete;
		ExrFile(ExrFile&&)				   = delete;
		ExrFile& operator=(ExrFile&&)	   = delete;

		~ExrFile() {
				// tinyexr frees a partly loaded image itself, so only a loaded one is freed here, while a header that failed
				// to parse may still hold memory (freeing an initialized header is safe)
				if (image_loaded) { FreeEXRImage(&image); }
			FreeEXRHeader(&header);
		}
	};

	/// Channels of the file in the order of the output image.
	struct ExrChannels {
		std::array<int, MaxChannels> index {};
		tpbrt_uint_t count = 0u;
	};

	/// Index of the channel with a name (-1 when there is none).
	int exr_find_channel(const EXRHeader& header, const char* const name) {
			for (int c = 0; c < header.num_channels; ++c) {
					if (std::strcmp(header.channels[c].name, name) == 0) { return c; }
			}
		return -1;
	}

	/// One channel is gray, otherwise R, G, B and the optional A are taken.
	bool exr_select_channels(const EXRHeader& header, ExrChannels* const out_channels) {
			if (header.num_channels == 1) {
				out_channels->index[0] = 0;
				out_channels->count	   = 1u;
				return true;
			}

		const int red	= exr_find_channel(header, "R");
		const int green = exr_find_channel(header, "G");
		const int blue	= exr_find_channel(header, "B");
		const int alpha = exr_find_channel(header, "A");
			if (red < 0 || green < 0 || blue < 0) { return false; }

		out_channels->index = { red, green, blue, alpha };
		out_channels->count = alpha < 0 ? MaxChannels - 1u : MaxChannels;
		return true;
	}

	/// Value of a channel as a float (HALF is loaded as FLOAT, UINT is converted).
	float exr_value(const unsigned char* const channel, const int pixel_type, const std::size_t idx) {
			if (pixel_type == TINYEXR_PIXELTYPE_UINT) {
				std::uint32_t value = 0u;
				std::memcpy(&value, channel + (idx * sizeof(value)), sizeof(value));
				return static_cast<float>(value);
			}
		float value = 0.0f;
		std::memcpy(&value, channel + (idx * sizeof(value)), sizeof(value));
		return value;
	}

	/// Block of pixels: the whole scanline image or one tile.
	struct ExrBlock {
		unsigned char* const* images;
		std::size_t x;
		std::size_t y;
		std::size_t width;
		std::size_t height;
		std::size_t stride;
	};

	/// Copies one block of pixels into the output image.
	void exr_copy_block(const EXRHeader& header, const ExrChannels& channels, const ExrBlock& block, const tpbrt_image_t& image,
	  float* const pixels) {
		const std::size_t width = image.width;
			for (std::size_t j = 0u; j < block.height; ++j) {
					for (std::size_t i = 0u; i < block.width; ++i) {
						const std::size_t src = i + (j * block.stride);
						const std::size_t dst = ((block.x + i) + ((block.y + j) * width)) * channels.count;
							for (tpbrt_uint_t c = 0u; c < channels.count; ++c) {
								const int index = channels.index[c];
								pixels[dst + c] = exr_value(block.images[index], header.pixel_types[index], src);
							}
					}
			}
	}

	/// Copies every tile of level 0 (tiles at the right and the bottom edge are smaller).
	void exr_copy_tiles(const ExrFile& file, const ExrChannels& channels, const tpbrt_image_t& image, float* const pixels) {
		const auto tile_width  = static_cast<std::size_t>(file.header.tile_size_x);
		const auto tile_height = static_cast<std::size_t>(file.header.tile_size_y);
			for (int t = 0; t < file.image.num_tiles; ++t) {
				const EXRTile& tile = file.image.tiles[t];
				const ExrBlock block { tile.images, static_cast<std::size_t>(tile.offset_x) * tile_width,
					static_cast<std::size_t>(tile.offset_y) * tile_height, static_cast<std::size_t>(tile.width),
					static_cast<std::size_t>(tile.height), tile_width };
				exr_copy_block(file.header, channels, block, image, pixels);
			}
	}

	/// Parses the header and the level 0 image of a single part file.
	tpbrt_error_t exr_load(const unsigned char* const data, const tpbrt_size_t size, ExrFile* const file) {
		EXRVersion version {};
			if (ParseEXRVersionFromMemory(&version, data, size) != TINYEXR_SUCCESS || version.multipart != 0 ||
				version.non_image != 0) {
				return TPBRT_ERROR_INVALID_IMAGE;
			}

		const char* message		 = nullptr;
		const bool header_parsed = ParseEXRHeaderFromMemory(&file->header, &version, data, size, &message) == TINYEXR_SUCCESS;
		FreeEXRErrorMessage(message);
			if (!header_parsed) { return TPBRT_ERROR_INVALID_IMAGE; }

			for (int c = 0; c < file->header.num_channels; ++c) {
					if (file->header.pixel_types[c] == TINYEXR_PIXELTYPE_HALF) {
						file->header.requested_pixel_types[c] = TINYEXR_PIXELTYPE_FLOAT;
					}
			}

		message			   = nullptr;
		file->image_loaded = LoadEXRImageFromMemory(&file->image, &file->header, data, size, &message) == TINYEXR_SUCCESS;
		FreeEXRErrorMessage(message);
		return file->image_loaded ? TPBRT_ERROR_NONE : TPBRT_ERROR_INVALID_IMAGE;
	}

	/// Decodes a file into out_image.
	tpbrt_error_t exr_decode(const unsigned char* const data, const tpbrt_size_t size, tpbrt_image_t* const out_image) {
		ExrFile file;
		const tpbrt_error_t err = exr_load(data, size, &file);
			if (err != TPBRT_ERROR_NONE) { return err; }

		ExrChannels channels;
			if (!exr_select_channels(file.header, &channels) || file.image.width <= 0 || file.image.height <= 0) {
				return TPBRT_ERROR_INVALID_IMAGE;
			}

		tpbrt_image_t image {};
		image.width				 = static_cast<tpbrt_uint_t>(file.image.width);
		image.height			 = static_cast<tpbrt_uint_t>(file.image.height);
		image.channels			 = channels.count;
		image.format			 = TPBRT_IMAGE_FORMAT_F32;
		image.linear			 = TPBRT_TRUE;
		const std::size_t values = static_cast<std::size_t>(image.width) * image.height * image.channels;
			if (values > SIZE_MAX / sizeof(float)) { return TPBRT_ERROR_OUT_OF_MEMORY; }
		auto* const pixels = static_cast<float*>(tpbrt_malloc(values * sizeof(float)));
			if (pixels == nullptr) { return TPBRT_ERROR_OUT_OF_MEMORY; }

			if (file.image.tiles != nullptr) { exr_copy_tiles(file, channels, image, pixels); }
			else {
				const ExrBlock block { file.image.images, 0u, 0u, image.width, image.height, image.width };
				exr_copy_block(file.header, channels, block, image, pixels);
			}

		// the file name belongs to the caller
		image.file_name = out_image->file_name;
		image.pixels	= pixels;
		*out_image		= image;
		return TPBRT_ERROR_NONE;
	}
} // namespace

extern "C" tpbrt_error_t tpbrt_image_decode_exr(const unsigned char* const data, const tpbrt_size_t size,
  tpbrt_image_t* const out_image) {
		if (data == nullptr || out_image == nullptr) { return TPBRT_ERROR_INVALID_POINTER; }

		// tinyexr uses the standard library, its exceptions stop here and never leave through the C API
		try {
			return exr_decode(data, size, out_image);
		}
		catch (const std::bad_alloc&) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
		catch (...) {
			return TPBRT_ERROR_INVALID_IMAGE;
		}
}
