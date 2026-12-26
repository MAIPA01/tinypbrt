#pragma once
#ifndef _TINYPBRT_SPECTRUM_DATA_INTERNAL_H_
#define _TINYPBRT_SPECTRUM_DATA_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/color.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup spectrum-data-private Spectrum data
	 * @ingroup tinypbrt-private
	 * @brief Spectral data from pbrt-v4 (Apache License 2.0, see spectrum_data.c and licenses/pbrt-v4-LICENSE.txt).
	 */

/**
 * @brief First wavelength of the CIE tables (nm), the others follow with a step of 1 nm.
 * @ingroup spectrum-data-private
 */
#define TPBRT_CIE_LAMBDA_MIN 360
/**
 * @brief Number of samples of the CIE tables (360 to 830 nm).
 * @ingroup spectrum-data-private
 */
#define TPBRT_CIE_SAMPLES 471
/**
 * @brief Integral of the CIE Y matching function (pbrt-v4 CIE_Y_integral).
 * @ingroup spectrum-data-private
 */
#define TPBRT_CIE_Y_INTEGRAL 106.856895

	/// @brief CIE 1931 X color matching function sampled every nanometer from 360 nm.
	/// @ingroup spectrum-data-private
	extern const tpbrt_float_t TPBRT_CIE_X[TPBRT_CIE_SAMPLES];
	/// @brief CIE 1931 Y color matching function sampled every nanometer from 360 nm.
	/// @ingroup spectrum-data-private
	extern const tpbrt_float_t TPBRT_CIE_Y[TPBRT_CIE_SAMPLES];
	/// @brief CIE 1931 Z color matching function sampled every nanometer from 360 nm.
	/// @ingroup spectrum-data-private
	extern const tpbrt_float_t TPBRT_CIE_Z[TPBRT_CIE_SAMPLES];

	/**
	 * @brief Samples of a builtin spectrum (piecewise linear, zero outside of the samples).
	 * @ingroup spectrum-data-private
	 */
	typedef struct tpbrt_builtin_spectrum_data_t {
		/// @brief Samples sorted by wavelength.
		const tpbrt_wavelength_t* samples;
		/// @brief Number of samples.
		tpbrt_size_t count;
	} tpbrt_builtin_spectrum_data_t;

	/// @brief Samples of every tpbrt_spectrum_builtin_t.
	/// @ingroup spectrum-data-private
	extern const tpbrt_builtin_spectrum_data_t TPBRT_BUILTIN_SPECTRA[TPBRT_SPECTRUM_BUILTIN_MAX_NUM + 1];

	/**
	 * @brief RGB color space data.
	 * @ingroup spectrum-data-private
	 */
	typedef struct tpbrt_color_space_data_t {
		/// @brief Matrix converting XYZ to RGB of the color space.
		tpbrt_double_t rgb_from_xyz[3][3];
		/// @brief Illuminant (white) of the color space.
		tpbrt_spectrum_builtin_t illuminant;
	} tpbrt_color_space_data_t;

	/// @brief Data of every tpbrt_color_space_t.
	/// @ingroup spectrum-data-private
	extern const tpbrt_color_space_data_t TPBRT_COLOR_SPACES[TPBRT_COLOR_SPACE_MAX_NUM + 1];

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SPECTRUM_DATA_INTERNAL_H_
