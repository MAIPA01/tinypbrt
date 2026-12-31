#pragma once
#ifndef _TINYPBRT_SCATTERING_INTERNAL_H_
#define _TINYPBRT_SCATTERING_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/color.h>
#include <tinypbrt/detail/result.h>
#include <tinypbrt/detail/scattering.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup scattering-private Scattering
	 * @ingroup tinypbrt-private
	 */

	/**
	 * @brief Returns scattering builtin based on string value.
	 * @param builtin_str String which is convertible to scattering builtin.
	 * @param builtin Output scattering builtin value.
	 * @return Result code (most possible TPBRT_ERROR_INVALID_SCATTERING_BUILTIN).
	 * @ingroup scattering-private
	 */
	tpbrt_result_t tpbrt_scattering_builtin_from_string(tpbrt_string_t builtin_str, tpbrt_scattering_builtin_t* builtin);

	/**
	 * @brief Measured scattering coefficients of a builtin (TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING), the values
	 * of pbrt-v4 in mm^-1 as rgb of the sRGB color space.
	 * @param builtin Scattering builtin (not greater than TPBRT_SCATTERING_BUILTIN_MAX_NUM).
	 * @param out_sigma_a Absorption coefficient.
	 * @param out_sigma_s Scattering coefficient (reduced scattering, pbrt-v4 uses g = 0 with it in subsurface materials).
	 * @ingroup scattering-private
	 */
	void tpbrt_scattering_builtin_sigma(tpbrt_scattering_builtin_t builtin, tpbrt_rgb_t* out_sigma_a, tpbrt_rgb_t* out_sigma_s);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SCATTERING_INTERNAL_H_
