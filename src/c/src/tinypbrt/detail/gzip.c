// Decompression of .gz scene files with the zlib of stb_image (built only with TINYPBRT_ENABLE_LOAD_GZIP).
#include <tinypbrt/pch.h>

#include <tinypbrt/detail/gzip_internal.h>

// only the zlib of stb_image
#define STBI_NO_JPEG
#define STBI_NO_PNG
#define STBI_NO_BMP
#define STBI_NO_PSD
#define STBI_NO_TGA
#define STBI_NO_GIF
#define STBI_NO_HDR
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_SUPPORT_ZLIB
#include <tinypbrt/detail/stb_image_internal.h>

/**
 * @brief Bits of the flags of the header of a gzip file (RFC 1952).
 * @ingroup gzip-private
 */
enum {
	/// @brief The header has its own checksum.
	TPBRT_GZIP_FLAG_HEADER_CRC = 1 << 1,
	/// @brief The header has extra fields.
	TPBRT_GZIP_FLAG_EXTRA	   = 1 << 2,
	/// @brief The header has the name of the file.
	TPBRT_GZIP_FLAG_NAME	   = 1 << 3,
	/// @brief The header has a comment.
	TPBRT_GZIP_FLAG_COMMENT	   = 1 << 4,
	/// @brief Bits that must be zero.
	TPBRT_GZIP_FLAGS_RESERVED  = 0xE0,
};

/**
 * @brief Sizes of the parts of a gzip file (RFC 1952).
 * @ingroup gzip-private
 */
enum {
	/// @brief Size of the constant part of the header.
	TPBRT_GZIP_HEADER_SIZE	= 10,
	/// @brief Offset of the flags in the header.
	TPBRT_GZIP_FLAGS_OFFSET = 3,
	/// @brief Size of the checksum and of the size at the end of the file.
	TPBRT_GZIP_TRAILER_SIZE = 8,
	/// @brief Size of the header checksum and of the length of the extra fields.
	TPBRT_GZIP_SHORT_SIZE	= 2,
	/// @brief Highest compression ratio of deflate.
	TPBRT_GZIP_MAX_RATIO	= 1032,
};

/**
 * @brief Reads a little-endian 32-bit number.
 * @ingroup gzip-private
 */
static uint32_t tpbrt_gzip_read_u32(const tpbrt_uchar_t* const bytes) {
	return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) | ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

/**
 * @brief Skips the header.
 * @param bytes File.
 * @param size Size of the file without the trailer.
 * @return Offset of the compressed data, 0 when the header is not valid.
 * @ingroup gzip-private
 */
static tpbrt_size_t tpbrt_gzip_skip_header(const tpbrt_uchar_t* const bytes, const tpbrt_size_t size) {
	// gzip, compressed with deflate
	_TPBRT_CONSTANT tpbrt_uchar_t MAGIC[] = { 0x1Fu, 0x8Bu, 8u };
		if (size < TPBRT_GZIP_HEADER_SIZE || memcmp(bytes, MAGIC, sizeof(MAGIC)) != 0) { return 0u; }

	const tpbrt_uint_t flags = bytes[TPBRT_GZIP_FLAGS_OFFSET];
	tpbrt_size_t offset		 = TPBRT_GZIP_HEADER_SIZE;
		if ((flags & TPBRT_GZIP_FLAGS_RESERVED) != 0u) { return 0u; }
		if ((flags & TPBRT_GZIP_FLAG_EXTRA) != 0u) {
				if (size - offset < TPBRT_GZIP_SHORT_SIZE) { return 0u; }
			const tpbrt_size_t length = (tpbrt_size_t)bytes[offset] | ((tpbrt_size_t)bytes[offset + 1u] << 8u);
			offset += TPBRT_GZIP_SHORT_SIZE;
				if (size - offset < length) { return 0u; }
			offset += length;
		}

	// texts that end with '\0'
	_TPBRT_CONSTANT tpbrt_uint_t TEXTS[] = { TPBRT_GZIP_FLAG_NAME, TPBRT_GZIP_FLAG_COMMENT };
		for (tpbrt_size_t i = 0u; i < sizeof(TEXTS) / sizeof(TEXTS[0]); ++i) {
				if ((flags & TEXTS[i]) == 0u) { continue; }
			const tpbrt_uchar_t* const end = memchr(bytes + offset, 0, size - offset);
				if (end == TPBRT_NULL) { return 0u; }
			offset = (tpbrt_size_t)(end - bytes) + 1u;
		}

		if ((flags & TPBRT_GZIP_FLAG_HEADER_CRC) != 0u) {
				if (size - offset < TPBRT_GZIP_SHORT_SIZE) { return 0u; }
			offset += TPBRT_GZIP_SHORT_SIZE;
		}
	return offset;
}

/**
 * @brief Computes the CRC-32 of gzip.
 * @ingroup gzip-private
 */
static uint32_t tpbrt_gzip_crc32(const tpbrt_uchar_t* const bytes, const tpbrt_size_t size) {
	enum { TABLE_SIZE = 256, BYTE_BITS = 8 };

	_TPBRT_CONSTANT uint32_t POLYNOMIAL = 0xEDB88320u;
	_TPBRT_CONSTANT uint32_t BYTE_MASK	= 0xFFu;
	uint32_t table[TABLE_SIZE];
		for (uint32_t i = 0u; i < TABLE_SIZE; ++i) {
			table[i] = i;
				for (tpbrt_uint_t bit = 0u; bit < BYTE_BITS; ++bit) {
					table[i] = (table[i] >> 1u) ^ ((table[i] & 1u) != 0u ? POLYNOMIAL : 0u);
				}
		}

	uint32_t crc = UINT32_MAX;
		for (tpbrt_size_t i = 0u; i < size; ++i) { crc = (crc >> BYTE_BITS) ^ table[(crc ^ bytes[i]) & BYTE_MASK]; }
	return ~crc;
}

tpbrt_result_t tpbrt_gzip_decompress(const tpbrt_string_t file, tpbrt_string_t* const out_text) {
		if (file.data == TPBRT_NULL || out_text == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		// stb_image takes and writes int
		if (file.size < TPBRT_GZIP_HEADER_SIZE + TPBRT_GZIP_TRAILER_SIZE || file.size > (tpbrt_size_t)INT_MAX) {
			return TPBRT_ERROR_INVALID_GZIP;
		}

	const tpbrt_uchar_t* const bytes = (const tpbrt_uchar_t*)file.data;
	const tpbrt_size_t end			 = file.size - TPBRT_GZIP_TRAILER_SIZE;
	const tpbrt_size_t start		 = tpbrt_gzip_skip_header(bytes, end);
	const uint32_t crc				 = tpbrt_gzip_read_u32(bytes + end);
	const uint32_t size				 = tpbrt_gzip_read_u32(bytes + end + sizeof(crc));
		// a damaged size must not allocate more than the data can give
		if (start == 0u || size >= (uint32_t)INT_MAX || size / TPBRT_GZIP_MAX_RATIO > end - start) {
			return TPBRT_ERROR_INVALID_GZIP;
		}

	int text_size				  = 0;
	TPBRT_STB_IMAGE_OUT_OF_MEMORY = TPBRT_FALSE;
	tpbrt_char_t* const text =
	  stbi_zlib_decode_malloc_guesssize_headerflag(file.data + start, (int)(end - start), (int)size + 1, &text_size, 0);
		if (text == TPBRT_NULL) {
			return TPBRT_STB_IMAGE_OUT_OF_MEMORY == TPBRT_TRUE ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_INVALID_GZIP;
		}

		if ((uint32_t)text_size != size || tpbrt_gzip_crc32((const tpbrt_uchar_t*)text, size) != crc) {
			tpbrt_free(text);
			return TPBRT_ERROR_INVALID_GZIP;
		}
	text[size] = '\0'; // one more byte was allocated for it
	*out_text  = (tpbrt_string_t) { .data = text, .size = size };
	return TPBRT_SUCCESS;
}
