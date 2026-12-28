#pragma once
#ifndef _TINYPBRT_GZIP_INTERNAL_H_
#define _TINYPBRT_GZIP_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/result.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup gzip-private Gzip
	 * @ingroup tinypbrt-private
	 */

#if defined(TPBRT_LOAD_GZIP)
	/**
	 * @brief Decompresses a gzip file (RFC 1952) with one member, like pbrt-v4.
	 * @param file Contents of the file.
	 * @param out_text Output text (ends with '\0', must be freed with tpbrt_string_free()).
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_GZIP, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup gzip-private
	 */
	tpbrt_result_t tpbrt_gzip_decompress(tpbrt_string_t file, tpbrt_string_t* out_text);
#endif

#ifdef __cplusplus
}
#endif

#endif // _TINYPBRT_GZIP_INTERNAL_H_
