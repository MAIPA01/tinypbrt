// Implementation of stb_image, private to the file which includes this header (image_decode_stb.c: images, gzip.c: only its
// zlib). Every allocation of stb_image goes through the allocator of the scene and STB_IMAGE_STATIC keeps its functions
// private, so another copy of stb_image in the program never clashes. Nothing else can include stb_image.h before it.
#pragma once
#ifndef _TINYPBRT_STB_IMAGE_INTERNAL_H_
#define _TINYPBRT_STB_IMAGE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/memory_internal.h>

#include <limits.h>

/**
 * @defgroup stb-image-private stb_image
 * @ingroup tinypbrt-private
 */

/**
 * @brief TPBRT_TRUE when an allocation of stb_image failed during the current call on this thread. stb_image does
 * not report every failed allocation as "outofmem" (its zlib returns without a reason), so the allocations are watched.
 * @ingroup stb-image-private
 */
static _TPBRT_THREAD_LOCAL tpbrt_bool_t TPBRT_STB_IMAGE_OUT_OF_MEMORY = TPBRT_FALSE;

/**
 * @brief malloc of stb_image.
 * @param size Size in bytes.
 * @return Block or TPBRT_NULL.
 * @ingroup stb-image-private
 */
static void* tpbrt_stb_image_malloc(const size_t size) {
	void* const block = tpbrt_malloc(size);
		if (block == TPBRT_NULL) { TPBRT_STB_IMAGE_OUT_OF_MEMORY = TPBRT_TRUE; }
	return block;
}

/**
 * @brief realloc of stb_image.
 * @param ptr Block or TPBRT_NULL.
 * @param size New size in bytes.
 * @return Block or TPBRT_NULL (ptr stays valid then).
 * @ingroup stb-image-private
 */
static void* tpbrt_stb_image_realloc(void* const ptr, const size_t size) {
	void* const block = tpbrt_realloc(ptr, size);
		if (block == TPBRT_NULL) { TPBRT_STB_IMAGE_OUT_OF_MEMORY = TPBRT_TRUE; }
	return block;
}

#define STBI_MALLOC(size)		tpbrt_stb_image_malloc(size)
#define STBI_REALLOC(ptr, size) tpbrt_stb_image_realloc(ptr, size)
#define STBI_FREE(ptr)			tpbrt_free(ptr)
#define STBI_NO_STDIO
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#endif // _TINYPBRT_STB_IMAGE_INTERNAL_H_
