#pragma once
#ifndef _TINYPBRT_COMMON_H_
#define _TINYPBRT_COMMON_H_

#include <tinypbrt/detail/fwd.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_common Common
	 * @brief Common of the C API (<tinypbrt/detail/common.h>).
	 * @ingroup tinypbrt_c
	 */


	/**
	 * @brief Simple string representation (not always terminated with '\0', the size determines the length of the string).
	 * @ingroup tinypbrt_c_common
	 */
	typedef struct tpbrt_string_t {
		/// @brief String characters.
		const tpbrt_char_t* data;
		/// @brief String size.
		tpbrt_size_t size;
	} tpbrt_string_t;

	/**
	 * @brief Array of strings.
	 * @ingroup tinypbrt_c_common
	 */
	TPBRT_DECLARE_ARRAY(string);

	/**
	 * @var tpbrt_string_array_t::data
	 * @brief Elements of the array.
	 * @var tpbrt_string_array_t::count
	 * @brief Number of elements.
	 */

	/**
	 * @brief Keeps name indexes for faster lookups.
	 * @ingroup tinypbrt_c_common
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
