#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>

#pragma region PFM

/**
 * @brief Cursor over the header of a PFM file.
 * @ingroup image-private
 */
typedef struct tpbrt_pfm_reader_t {
	/// @brief File contents.
	const tpbrt_byte_t* data;
	/// @brief File size.
	tpbrt_size_t size;
	/// @brief Current position.
	tpbrt_size_t pos;
} tpbrt_pfm_reader_t;

/**
 * @brief Reads the next whitespace separated word of the header.
 * @return The word (a view into the file), empty at the end of the file.
 * @ingroup image-private
 */
static tpbrt_string_t tpbrt_pfm_read_word(tpbrt_pfm_reader_t* const reader) {
		while (reader->pos < reader->size && isspace(reader->data[reader->pos]) != 0) { ++reader->pos; }

	const tpbrt_size_t start = reader->pos;
		while (reader->pos < reader->size && isspace(reader->data[reader->pos]) == 0) { ++reader->pos; }
	return (tpbrt_string_t) { .data = (const tpbrt_char_t*)reader->data + start, .size = reader->pos - start };
}

/**
 * @brief Reads the header: "PF" (RGB) or "Pf" (gray), width, height and the scale whose sign gives the byte order.
 * Numbers are read independently of the C locale.
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_pfm_read_header(tpbrt_pfm_reader_t* const reader, tpbrt_image_t* const out_image,
  tpbrt_bool_t* const out_little_endian) {
	static const tpbrt_string_t RGB_MAGIC  = TPBRT_STRING_INIT("PF");
	static const tpbrt_string_t GRAY_MAGIC = TPBRT_STRING_INIT("Pf");

	const tpbrt_string_t magic			   = tpbrt_pfm_read_word(reader);
		if (tpbrt_string_equals(magic, RGB_MAGIC) == TPBRT_TRUE) { out_image->channels = TPBRT_IMAGE_CHANNELS_RGB; }
		else if (tpbrt_string_equals(magic, GRAY_MAGIC) == TPBRT_TRUE) { out_image->channels = TPBRT_IMAGE_CHANNELS_GRAY; }
		else { return TPBRT_ERROR_INVALID_IMAGE; }

	tpbrt_int_t dimensions[2];
		for (tpbrt_size_t i = 0u; i < 2u; ++i) {
				if (tpbrt_read_int_value(tpbrt_pfm_read_word(reader), &dimensions[i]) == TPBRT_FALSE || dimensions[i] <= 0) {
					return TPBRT_ERROR_INVALID_IMAGE;
				}
		}

	tpbrt_float_t scale = 0.0f;
		if (tpbrt_read_float_value(tpbrt_pfm_read_word(reader), &scale) == TPBRT_FALSE || scale == 0.0f) {
			return TPBRT_ERROR_INVALID_IMAGE;
		}

	// exactly one whitespace character ends the header
		if (reader->pos >= reader->size) { return TPBRT_ERROR_INVALID_IMAGE; }
	++reader->pos;

	out_image->width   = (tpbrt_uint_t)dimensions[0];
	out_image->height  = (tpbrt_uint_t)dimensions[1];
	*out_little_endian = scale < 0.0f ? TPBRT_TRUE : TPBRT_FALSE;
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads a 32-bit float with the given byte order.
 * @ingroup image-private
 */
static tpbrt_float_t tpbrt_pfm_read_float(const tpbrt_byte_t* const bytes, const tpbrt_bool_t little_endian) {
	_TPBRT_CONSTANT tpbrt_uint_t BITS_PER_BYTE = 8u;

	// reading another member of a union reinterprets the bits in C
	_TPBRT_STATIC_ASSERT(sizeof(tpbrt_uint_t) == sizeof(tpbrt_float_t), "a float has 32 bits");

	union {
		tpbrt_uint_t bits;
		tpbrt_float_t value;
	} pun = { .bits = 0u };

		for (tpbrt_size_t i = 0u; i < sizeof(pun.bits); ++i) {
			const tpbrt_size_t byte = little_endian == TPBRT_TRUE ? sizeof(pun.bits) - 1u - i : i;
			pun.bits				= (pun.bits << BITS_PER_BYTE) | bytes[byte];
		}
	return pun.value;
}

tpbrt_result_t tpbrt_image_decode_pfm(const tpbrt_byte_t* const data, const tpbrt_size_t size, tpbrt_image_t* const out_image) {
		if (data == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_pfm_reader_t reader = {
		.data = data,
		.size = size,
		.pos  = 0u,
	};
	tpbrt_bool_t little_endian = TPBRT_TRUE;
	const tpbrt_result_t res   = tpbrt_pfm_read_header(&reader, out_image, &little_endian);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t row_values = (tpbrt_size_t)out_image->width * out_image->channels;
	tpbrt_size_t values			  = 0u;
	tpbrt_size_t bytes			  = 0u;
		if (tpbrt_size_mul(row_values, out_image->height, &values) == TPBRT_FALSE ||
			tpbrt_size_mul(values, sizeof(tpbrt_float_t), &bytes) == TPBRT_FALSE || size - reader.pos < bytes) {
			return TPBRT_ERROR_INVALID_IMAGE;
		}

	tpbrt_float_t* const pixels = tpbrt_malloc(bytes);
		if (pixels == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	// PFM stores rows from the bottom to the top
	const tpbrt_byte_t* src = data + reader.pos;
		for (tpbrt_size_t row = out_image->height; row-- > 0u;) {
			tpbrt_float_t* const dst = pixels + row * row_values;
				for (tpbrt_size_t i = 0u; i < row_values; ++i, src += sizeof(tpbrt_float_t)) {
					dst[i] = tpbrt_pfm_read_float(src, little_endian);
				}
		}

	out_image->f32_pixels = pixels;
	out_image->format	  = TPBRT_IMAGE_FORMAT_F32;
	out_image->linear	  = TPBRT_TRUE;
	return TPBRT_SUCCESS;
}

#pragma endregion

/**
 * @brief Checks the magic number of OpenEXR (0x76, 0x2f, 0x31, 0x01).
 * @ingroup image-private
 */
static tpbrt_bool_t tpbrt_image_is_exr(const tpbrt_byte_t* const data, const tpbrt_size_t size) {
	_TPBRT_CONSTANT tpbrt_byte_t MAGIC[] = { 0x76u, 0x2Fu, 0x31u, 0x01u };
	return size >= sizeof(MAGIC) && memcmp(data, MAGIC, sizeof(MAGIC)) == 0 ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Checks the magic number of PFM ("PF" or "Pf" followed by whitespace).
 * @ingroup image-private
 */
static tpbrt_bool_t tpbrt_image_is_pfm(const tpbrt_byte_t* const data, const tpbrt_size_t size) {
	_TPBRT_CONSTANT tpbrt_size_t MAGIC_SIZE = 3u;
	return size >= MAGIC_SIZE && data[0] == 'P' && (data[1] == 'F' || data[1] == 'f') && isspace(data[2]) != 0 ? TPBRT_TRUE :
																												 TPBRT_FALSE;
}

tpbrt_result_t tpbrt_image_decode(const tpbrt_byte_t* const data, const tpbrt_size_t size,
  const tpbrt_load_settings_t* const settings, tpbrt_image_t* const out_image) {
		if (data == TPBRT_NULL || settings == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	// only EXR files can have another color space
	out_image->color_space = TPBRT_COLOR_SPACE_SRGB;
		if (tpbrt_image_is_pfm(data, size) == TPBRT_TRUE) { return tpbrt_image_decode_pfm(data, size, out_image); }
		if (tpbrt_image_is_exr(data, size) == TPBRT_TRUE) { return tpbrt_image_decode_exr(data, size, settings, out_image); }
	return tpbrt_image_decode_stb(data, size, out_image);
}
