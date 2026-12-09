// stb_image glue (TINYPBRT_ENABLE_LOAD_IMAGES). Every allocation of stb_image goes through the allocator of the scene and
// STB_IMAGE_STATIC keeps its functions private to this file, so another copy of stb_image in the program never clashes.
#if defined(TINYPBRT_ENABLE_LOAD_IMAGES)
#include "tinypbrt/detail/image.h"

#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/memory_internal.h>

#include <limits.h>

/**
 * @brief TPBRT_TRUE when an allocation of stb_image failed during the current decoding on this thread. stb_image does
 * not report every failed allocation as "outofmem" (its zlib returns without a reason), so the allocations are watched.
 * @ingroup image-private
 */
static TPBRT_THREAD_LOCAL tpbrt_bool_t TPBRT_IMAGE_STB_OUT_OF_MEMORY = TPBRT_FALSE;

/**
 * @brief malloc of stb_image.
 * @param size Size in bytes.
 * @return Block or TPBRT_NULL.
 * @ingroup image-private
 */
static void* tpbrt_image_stb_malloc(const size_t size) {
	void* const block = tpbrt_malloc(size);
		if (block == TPBRT_NULL) { TPBRT_IMAGE_STB_OUT_OF_MEMORY = TPBRT_TRUE; }
	return block;
}

/**
 * @brief realloc of stb_image.
 * @param ptr Block or TPBRT_NULL.
 * @param size New size in bytes.
 * @return Block or TPBRT_NULL (ptr stays valid then).
 * @ingroup image-private
 */
static void* tpbrt_image_stb_realloc(void* const ptr, const size_t size) {
	void* const block = tpbrt_realloc(ptr, size);
		if (block == TPBRT_NULL) { TPBRT_IMAGE_STB_OUT_OF_MEMORY = TPBRT_TRUE; }
	return block;
}

#define STBI_MALLOC(size)		tpbrt_image_stb_malloc(size)
#define STBI_REALLOC(ptr, size) tpbrt_image_stb_realloc(ptr, size)
#define STBI_FREE(ptr)			tpbrt_free(ptr)
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

tpbrt_error_t tpbrt_image_decode_stb(const tpbrt_byte_t* const data, const tpbrt_size_t size, tpbrt_image_t* const out_image) {
		if (data == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (size > (tpbrt_size_t)INT_MAX) { return TPBRT_ERROR_INVALID_IMAGE; }

	const tpbrt_int_t length	  = (tpbrt_int_t)size;
	tpbrt_int_t width			  = 0;
	tpbrt_int_t height			  = 0;
	tpbrt_int_t channels		  = 0;
	void* pixels				  = TPBRT_NULL;
	TPBRT_IMAGE_STB_OUT_OF_MEMORY = TPBRT_FALSE;
		// the bit depth of the file is kept: floats for HDR, 16 bit for 16 bit PNG and PNM, 8 bit for the rest
		if (stbi_is_hdr_from_memory(data, length) != 0) {
			pixels			  = stbi_loadf_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_F32;
			out_image->linear = TPBRT_TRUE;
		}
		else if (stbi_is_16_bit_from_memory(data, length) != 0) {
			pixels			  = stbi_load_16_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_U16;
			out_image->linear = TPBRT_FALSE;
		}
		else {
			pixels			  = stbi_load_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_U8;
			out_image->linear = TPBRT_FALSE;
		}
		if (pixels == TPBRT_NULL) {
			return TPBRT_IMAGE_STB_OUT_OF_MEMORY == TPBRT_TRUE ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_INVALID_IMAGE;
		}

		switch (out_image->format) {
		case TPBRT_IMAGE_FORMAT_F32: out_image->u8_pixels = (tpbrt_uchar_t*)pixels; break;
		case TPBRT_IMAGE_FORMAT_U16: out_image->u16_pixels = (tpbrt_ushort_t*)pixels; break;
		case TPBRT_IMAGE_FORMAT_U8:	 out_image->f32_pixels = (tpbrt_float_t*)pixels; break;
		default:					 break;
		}
	out_image->width	= (tpbrt_uint_t)width;
	out_image->height	= (tpbrt_uint_t)height;
	out_image->channels = (tpbrt_uint_t)channels;
	return TPBRT_ERROR_NONE;
}
#endif
