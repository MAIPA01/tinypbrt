#pragma once
#ifndef _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_
#define _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/color.h>
#include <tinypbrt/detail/light.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/material.h>
#include <tinypbrt/detail/media.h>
#include <tinypbrt/detail/result.h>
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
		/// @brief Emission of lights and media, pbrt-v4 divides their scale by the luminance of the spectrum, so only the
		/// color is kept (rgb with luminance 1).
		TPBRT_SPECTRUM_USAGE_LIGHT		 = 1,
	} tpbrt_spectrum_usage_t;

	/**
	 * @brief Applies the spectrum load options to a spectrum: builtin spectra and spectrum files become samples, samples
	 * and blackbody become rgb. Rgb and constant spectra are never changed.
	 * @param spectrum Spectrum to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @param usage How the spectrum is used.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
	 * TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_PARAM_VALUE).
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_spectrum_apply_load_settings(tpbrt_spectrum_t* spectrum, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space, tpbrt_spectrum_usage_t usage);

	/**
	 * @brief Converts any spectrum to rgb without changing it (builtin spectra and spectrum files are read as needed).
	 * @param spectrum Spectrum.
	 * @param base_directory Directory of relative spectrum files.
	 * @param color_space Color space of the rgb result.
	 * @param usage How the spectrum is used.
	 * @param out_rgb Output rgb (rgb values are copied, a constant c gives (c, c, c)).
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
	 * TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_PARSE_FLOAT, TPBRT_ERROR_INVALID_PARAM_VALUE).
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_spectrum_to_rgb(const tpbrt_spectrum_t* spectrum, tpbrt_string_t base_directory,
	  tpbrt_color_space_t color_space, tpbrt_spectrum_usage_t usage, tpbrt_rgb_t* out_rgb);

	/**
	 * @brief Conversion of rgb between two color spaces through XYZ.
	 * @ingroup spectrum-convert-private
	 */
	typedef struct tpbrt_color_conversion_t {
		/// @brief Row major matrix, not set for the identity.
		tpbrt_double_t m[3][3];
		/// @brief TPBRT_TRUE when both color spaces are the same.
		tpbrt_bool_t is_identity;
	} tpbrt_color_conversion_t;

	/**
	 * @brief Makes the conversion between two color spaces.
	 * @param from Color space of the input.
	 * @param to Color space of the output.
	 * @param keep_white TPBRT_TRUE scales the output so that white stays white: rgb of reflectances and other unitless
	 * values are relative to the white of their color space. TPBRT_FALSE for emission, which has the color of the white.
	 * @param out_conversion Conversion.
	 * @ingroup spectrum-convert-private
	 */
	void tpbrt_color_conversion_init(tpbrt_color_space_t from, tpbrt_color_space_t to, tpbrt_bool_t keep_white,
	  tpbrt_color_conversion_t* out_conversion);

	/**
	 * @brief Converts rgb.
	 * @param conversion Conversion.
	 * @param rgb Value in the color space of the input.
	 * @return Value in the color space of the output.
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_rgb_t tpbrt_color_conversion_apply(const tpbrt_color_conversion_t* conversion, tpbrt_rgb_t rgb);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a material.
	 * @param material Material to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Result code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_material_apply_spectrum_settings(tpbrt_material_t* material, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a texture.
	 * @param texture Texture to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Result code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_texture_apply_spectrum_settings(tpbrt_texture_t* texture, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to the spectrum of a light source.
	 * @param light Light source to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Result code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_light_source_apply_spectrum_settings(tpbrt_light_source_t* light, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to the spectrum of an area light.
	 * @param light Area light to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Result code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_area_light_apply_spectrum_settings(tpbrt_area_light_t* light, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space);

	/**
	 * @brief Applies the spectrum load options to every spectrum of a medium.
	 * @param media Medium to change.
	 * @param settings Load settings.
	 * @param color_space Color space of the rgb result.
	 * @return Result code, see tpbrt_spectrum_apply_load_settings().
	 * @ingroup spectrum-convert-private
	 */
	tpbrt_result_t tpbrt_media_apply_spectrum_settings(tpbrt_media_t* media, const tpbrt_load_settings_t* settings,
	  tpbrt_color_space_t color_space);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SPECTRUM_CONVERT_INTERNAL_H_
