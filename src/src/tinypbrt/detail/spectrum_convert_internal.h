#pragma once
#ifndef _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_
#define _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/color.h>
#include <tinypbrt/detail/error.h>
#include <tinypbrt/detail/light.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/material.h>
#include <tinypbrt/detail/media.h>
#include <tinypbrt/detail/texture.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup spectrum-convert-private Spectrum conversion
	 * @ingroup tinypbrt-private
	 * @brief Load options for spectra: TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA,
	 * TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES and TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB.
	 */

	/**
	 * @brief How a spectrum is used, decides how it is normalized when it is converted to rgb.
	 * @ingroup spectrum-convert-private
	 */
	typedef enum tpbrt_spectrum_usage_t {
		/// @brief Reflectance or any unitless value (albedo, eta, k, sigma), seen under the illuminant of the color space, a
		/// constant spectrum c gives rgb (c, c, c).
		TPBRT_SPECTRUM_USAGE_REFLECTANCE = 0,
		/// @brief Light emission, pbrt-v4 lights divide their scale by the luminance of the spectrum, so only the color is
		/// kept (rgb with luminance 1).
		TPBRT_SPECTRUM_USAGE_LIGHT		 = 1,
		/// @brief Emission which is not normalized (media Le), divided by the integral of the CIE Y function.
		TPBRT_SPECTRUM_USAGE_EMISSION	 = 2,
	} tpbrt_spectrum_usage_t;

	/**
	 * @brief Checks if any spectrum load option is enabled.
	 * @param settings Load settings.
	 * @return TPBRT_TRUE when at least one spectrum flag is set.
	 * @ingroup spectrum-convert-private
	 */
	static inline tpbrt_bool_t tpbrt_load_settings_has_spectrum_flags(const tpbrt_load_settings_t* const settings) {
		const tpbrt_uint_t mask =
		  (tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA | TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES |
						 TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB);
		return (settings->flags & mask) != 0u ? TPBRT_TRUE : TPBRT_FALSE;
	}

	/**
	 * @brief Applies the spectrum load options to a spectrum: builtin spectra and spectrum files become samples, samples
	 * and blackbody become rgb. Rgb and constant spectra are never changed.
	 * @param spectrum Spectrum to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @param usage How the spectrum is used.
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
	 * TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_PARAM_VALUE, TPBRT_ERROR_NONE).
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_spectrum_apply_load_settings(tpbrt_spectrum_t* spectrum, const tpbrt_load_settings_t* settings,
													 tpbrt_color_space_t color_space, tpbrt_spectrum_usage_t usage);

	/**
	 * @brief Converts any spectrum to rgb without changing it (builtin spectra and spectrum files are read as needed).
	 * @param spectrum Spectrum.
	 * @param base_directory Directory of relative spectrum files.
	 * @param color_space Color space of the rgb result.
	 * @param usage How the spectrum is used.
	 * @param out_rgb Output rgb (rgb values are copied, a constant c gives (c, c, c)).
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
	 * TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_PARAM_VALUE, TPBRT_ERROR_NONE).
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_spectrum_to_rgb(const tpbrt_spectrum_t* spectrum, tpbrt_string_t base_directory,
										tpbrt_color_space_t color_space, tpbrt_spectrum_usage_t usage, tpbrt_rgb_t* out_rgb);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a material.
	 * @param material Material to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Error code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_material_apply_spectrum_settings(tpbrt_material_t* material, const tpbrt_load_settings_t* settings,
														 tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a texture.
	 * @param texture Texture to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Error code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_texture_apply_spectrum_settings(tpbrt_texture_t* texture, const tpbrt_load_settings_t* settings,
														tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to the spectrum of a light source.
	 * @param light Light source to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Error code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_light_source_apply_spectrum_settings(tpbrt_light_source_t* light, const tpbrt_load_settings_t* settings,
															 tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to the spectrum of an area light.
	 * @param light Area light to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Error code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_area_light_apply_spectrum_settings(tpbrt_area_light_t* light, const tpbrt_load_settings_t* settings,
														   tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a medium.
	 * @param media Medium to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Error code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_error_t tpbrt_media_apply_spectrum_settings(tpbrt_media_t* media, const tpbrt_load_settings_t* settings,
													  tpbrt_color_space_t color_space);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_
