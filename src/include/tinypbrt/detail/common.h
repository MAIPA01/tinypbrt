#pragma once
#ifndef _TINYPBRT_COMMON_H_
#define _TINYPBRT_COMMON_H_

#include <tinypbrt/detail/fwd.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup common-public Common
	 * @ingroup tinypbrt-public
	 */

/**
 *	@brief Declares array of type.
 *	@ingroup common-public
 */
#define TPBRT_DECLARE_ARRAY(type)           \
	typedef struct tpbrt_##type##_array_t { \
		tpbrt_##type##_t* data;             \
		tpbrt_size_t count;                 \
	} tpbrt_##type##_array_t

	/**
	 * @brief Simple string representation (not always terminated with '\0', the size determines the length of the string).
	 * @ingroup common-public
	 */
	typedef struct tpbrt_string_t {
		/// @brief String characters.
		const tpbrt_char_t* data;
		/// @brief String size.
		tpbrt_size_t size;
	} tpbrt_string_t;

	/**
	 * @brief Array of strings.
	 * @ingroup common-public
	 */
	TPBRT_DECLARE_ARRAY(string);

	/**
	 * @brief Keeps name indexes for faster lookups.
	 * @ingroup common-public
	 */
	typedef struct tpbrt_name_index_t {
		/// @brief Indexes.
		tpbrt_idx_t* slots;
		/// @brief Slots capacity.
		tpbrt_uint_t capacity;
		/// @brief Slots count.
		tpbrt_uint_t count;
	} tpbrt_name_index_t;

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_TYPES_H_
