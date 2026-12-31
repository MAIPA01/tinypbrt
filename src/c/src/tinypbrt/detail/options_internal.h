#pragma once
#ifndef _TINYPBRT_OPTIONS_INTERNAL_H_
#define _TINYPBRT_OPTIONS_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/options.h>

#include <tinypbrt/detail/result.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup options-private Options
	 * @ingroup tinypbrt-private
	 */

	/**
	 * @brief Initializes default options.
	 * @param options Options data.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
	 * @ingroup options-private
	 */
	tpbrt_result_t tpbrt_options_init(tpbrt_options_t* options);
	/**
	 * @brief Checks the name of an option like pbrt-v4: the case, '_' and '-' are ignored.
	 * @param name Name from the scene.
	 * @param option Name of the option in lower case, without '_' and '-'.
	 * @return TPBRT_TRUE if it is this option else TPBRT_FALSE.
	 * @ingroup options-private
	 */
	tpbrt_bool_t tpbrt_option_name_equals(tpbrt_string_t name, tpbrt_string_t option);
	/**
	 * @brief Applies option value.
	 * @param options Options data.
	 * @param param Option value.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_OPTION).
	 * @ingroup options-private
	 */
	tpbrt_result_t tpbrt_options_apply(tpbrt_options_t* options, const tpbrt_param_t* param);
	/**
	 * @brief Frees options data.
	 * @param options Options data to free.
	 * @ingroup options-private
	 */
	void tpbrt_options_free(tpbrt_options_t* options);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_OPTIONS_INTERNAL_H_
