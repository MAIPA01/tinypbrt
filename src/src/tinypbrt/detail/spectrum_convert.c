#include <tinypbrt/pch.h>

#include <tinypbrt/detail/spectrum_convert_internal.h>

#include <tinypbrt/detail/memory_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/spectrum_data_internal.h>

// Spectrum load options: builtin spectra and spectrum files become samples, then samples and blackbody become rgb.
// The math follows pbrt-v4: samples are extended with their first and last value to the visible range (pbrt-v4
// PiecewiseLinearSpectrum::FromInterleaved), integrals are sums over every nanometer from 360 to 830 nm.

#pragma region EVALUATION

/**
 * @brief Evaluates piecewise linear samples, outside the samples the first or the last value is used.
 * @ingroup spectrum-convert-private
 */
static double tpbrt_samples_eval(const tpbrt_wavelength_t* const samples, const tpbrt_size_t count, const double lambda) {
		if (count == 0u) { return 0.0; }
		if (lambda <= samples[0].wavelength) { return samples[0].value; }
		if (lambda >= samples[count - 1u].wavelength) { return samples[count - 1u].value; }

	tpbrt_size_t lo = 0u;
	tpbrt_size_t hi = count - 1u;
		while (hi - lo > 1u) {
			const tpbrt_size_t mid = (lo + hi) / 2u;
				if (samples[mid].wavelength <= lambda) { lo = mid; }
				else { hi = mid; }
		}
	const tpbrt_double_t t = (lambda - samples[lo].wavelength) / (samples[lo + 1u].wavelength - samples[lo].wavelength);
	return samples[lo].value * (1.0 - t) + samples[lo + 1u].value * t;
}

/**
 * @brief Planck's law (pbrt-v4 Blackbody()).
 * @param lambda Wavelength in nanometers.
 * @param temperature Temperature in kelvin.
 * @ingroup spectrum-convert-private
 */
static tpbrt_double_t tpbrt_blackbody(const tpbrt_double_t lambda, const tpbrt_double_t temperature) {
	// speed of light, Planck and Boltzmann constants (the values of pbrt-v4)
	static const tpbrt_double_t C		  = 299792458.0;
	static const tpbrt_double_t H		  = 6.62606957e-34;
	static const tpbrt_double_t Kb		  = 1.3806488e-23;
	static const tpbrt_double_t Nanometer = 1e-9;
		if (temperature <= 0.0) { return 0.0; }
	const tpbrt_double_t two_hc2 = 2.0 * H * C * C;
	const tpbrt_double_t l		 = lambda * Nanometer;
	const tpbrt_double_t l2		 = l * l;
	return two_hc2 / (l2 * l2 * l * (exp((H * C) / (l * Kb * temperature)) - 1.0));
}

/**
 * @brief Evaluates samples or a blackbody spectrum (normalized to a peak of 1 like pbrt-v4 BlackbodySpectrum).
 * @ingroup spectrum-convert-private
 */
static tpbrt_double_t tpbrt_spectrum_eval(const tpbrt_spectrum_t* const spectrum, const tpbrt_double_t lambda,
										  const tpbrt_double_t blackbody_norm) {
		if (spectrum->type == TPBRT_SPECTRUM_TYPE_BLACKBODY) {
			return tpbrt_blackbody(lambda, (tpbrt_double_t)spectrum->as.blackbody) * blackbody_norm;
		}
	return tpbrt_samples_eval(spectrum->as.wavelengths.data, spectrum->as.wavelengths.count, lambda);
}

#pragma endregion

#pragma region RGB

/**
 * @brief Converts samples or a blackbody spectrum to rgb in the color space.
 * @ingroup spectrum-convert-private
 */
static tpbrt_rgb_t tpbrt_spectrum_rgb(const tpbrt_spectrum_t* const spectrum, const tpbrt_color_space_t color_space,
									  const tpbrt_spectrum_usage_t usage) {
	const tpbrt_color_space_data_t* const cs	  = &tpbrt_color_spaces[color_space];
	const tpbrt_builtin_spectrum_data_t* const il = &tpbrt_builtin_spectra[cs->illuminant];

	tpbrt_double_t blackbody_norm				  = 1.0;
		if (spectrum->type == TPBRT_SPECTRUM_TYPE_BLACKBODY && spectrum->as.blackbody > 0.0f) {
			// Wien's displacement law gives the peak (in meters, converted to nanometers)
			static const tpbrt_double_t WienConstant	   = 2.8977721e-3;
			static const tpbrt_double_t NanometersPerMeter = 1e9;
			const double lambda_max = WienConstant / (tpbrt_double_t)spectrum->as.blackbody * NanometersPerMeter;
			blackbody_norm			= 1.0 / tpbrt_blackbody(lambda_max, (tpbrt_double_t)spectrum->as.blackbody);
		}

	tpbrt_double_t xyz[3]	  = { 0.0, 0.0, 0.0 };
	tpbrt_double_t normalizer = 0.0;
		for (tpbrt_size_t i = 0u; i < TPBRT_CIE_SAMPLES; ++i) {
			const tpbrt_double_t lambda = (tpbrt_double_t)(TPBRT_CIE_LAMBDA_MIN + (int)i);
			tpbrt_double_t s			= tpbrt_spectrum_eval(spectrum, lambda, blackbody_norm);
				if (usage == TPBRT_SPECTRUM_USAGE_REFLECTANCE) {
					// reflectance under the illuminant of the color space, white (1) gives its white point
					const tpbrt_double_t illuminant = tpbrt_samples_eval(il->samples, il->count, lambda);
					s *= illuminant;
					normalizer += illuminant * (tpbrt_double_t)tpbrt_cie_y[i];
				}
				else if (usage == TPBRT_SPECTRUM_USAGE_LIGHT) {
					// pbrt-v4 lights divide their scale by the luminance of the spectrum
					normalizer += s * (tpbrt_double_t)tpbrt_cie_y[i];
				}
			xyz[0] += s * (tpbrt_double_t)tpbrt_cie_x[i];
			xyz[1] += s * (tpbrt_double_t)tpbrt_cie_y[i];
			xyz[2] += s * (tpbrt_double_t)tpbrt_cie_z[i];
		}
		if (usage == TPBRT_SPECTRUM_USAGE_EMISSION) { normalizer = TPBRT_CIE_Y_INTEGRAL; }

	tpbrt_rgb_t rgb = TPBRT_RGB_INIT(0.0f, 0.0f, 0.0f);
		if (normalizer <= 0.0) { return rgb; }

	tpbrt_double_t c[3];
		for (tpbrt_size_t r = 0u; r < 3u; ++r) {
			c[r] =
			  (cs->rgb_from_xyz[r][0] * xyz[0] + cs->rgb_from_xyz[r][1] * xyz[1] + cs->rgb_from_xyz[r][2] * xyz[2]) / normalizer;
		}
	rgb.r = (tpbrt_float_t)c[0];
	rgb.g = (tpbrt_float_t)c[1];
	rgb.b = (tpbrt_float_t)c[2];
	return rgb;
}

#pragma endregion

#pragma region FILES

/**
 * @brief Checks if a character separates numbers in a spectrum file.
 * @ingroup spectrum-convert-private
 */
static tpbrt_bool_t tpbrt_spectrum_file_is_separator(const tpbrt_char_t c) {
	return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Finds the next number of a spectrum file, skips separators and "#" comments.
 * @param text File contents.
 * @param pos Position to start at, set to the end of the number.
 * @param out_token Text of the number.
 * @return TPBRT_FALSE at the end of the file.
 * @ingroup spectrum-convert-private
 */
static tpbrt_bool_t tpbrt_spectrum_file_next_token(const tpbrt_string_t text, tpbrt_size_t* const pos,
												   tpbrt_string_t* const out_token) {
	tpbrt_size_t i = *pos;
		while (i < text.size) {
				if (text.data[i] == '#') {
						while (i < text.size && text.data[i] != '\n') { ++i; }
				}
				else if (tpbrt_spectrum_file_is_separator(text.data[i]) == TPBRT_TRUE) { ++i; }
				else { break; }
		}
		if (i == text.size) { return TPBRT_FALSE; }

	tpbrt_size_t end = i;
		while (end < text.size && text.data[end] != '#' && tpbrt_spectrum_file_is_separator(text.data[end]) == TPBRT_FALSE) {
			++end;
		}
	*out_token = (tpbrt_string_t) { .data = text.data + i, .size = end - i };
	*pos	   = end;
	return TPBRT_TRUE;
}

/**
 * @brief Appends a sample, wavelengths have to increase.
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_spectrum_file_append(tpbrt_wavelength_array_t* const samples, tpbrt_size_t* const capacity,
												const tpbrt_wavelength_t sample) {
		if (samples->count > 0u && sample.wavelength <= samples->data[samples->count - 1u].wavelength) {
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}
		if (samples->count == *capacity) {
			static const tpbrt_size_t InitialCapacity = 64u;
			const tpbrt_size_t new_capacity			  = *capacity == 0u ? InitialCapacity : *capacity * 2u;
			tpbrt_wavelength_t* const grown			  = tpbrt_realloc(samples->data, new_capacity * sizeof(tpbrt_wavelength_t));
				if (grown == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
			samples->data = grown;
			*capacity	  = new_capacity;
		}
	samples->data[samples->count++] = sample;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Parses a spectrum file: numbers separated by whitespace or commas (pairs of wavelength and value), "#" starts a
 * comment (like pbrt-v4 ReadFloatFile()).
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_spectrum_parse_file(const tpbrt_string_t text, tpbrt_wavelength_array_t* const out) {
	*out					  = (tpbrt_wavelength_array_t) { .data = TPBRT_NULL, .count = 0u };
	tpbrt_size_t capacity	  = 0u;
	tpbrt_size_t values		  = 0u;
	tpbrt_size_t pos		  = 0u;
	tpbrt_wavelength_t sample = { .wavelength = 0.0f, .value = 0.0f };
	tpbrt_string_t token;
	tpbrt_error_t err = TPBRT_ERROR_NONE;
		while (err == TPBRT_ERROR_NONE && tpbrt_spectrum_file_next_token(text, &pos, &token) == TPBRT_TRUE) {
			tpbrt_float_t value;
				if (tpbrt_read_float_value(token, &value) == TPBRT_FALSE) {
					err = TPBRT_ERROR_PARSE_FLOAT;
					break;
				}
				if (values++ % 2u == 0u) { sample.wavelength = value; }
				else {
					sample.value = value;
					err			 = tpbrt_spectrum_file_append(out, &capacity, sample);
				}
		}

		// an odd number of values or nothing at all is not a spectrum
		if (err == TPBRT_ERROR_NONE && (values % 2u != 0u || out->count == 0u)) { err = TPBRT_ERROR_INVALID_PARAM_VALUE; }
		if (err != TPBRT_ERROR_NONE) { tpbrt_wavelength_array_free(out); }
	return err;
}

/**
 * @brief Reads the spectrum file of the spectrum (relative paths against base_directory).
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_spectrum_read_file(const tpbrt_string_t file_name, const tpbrt_string_t base_directory,
											  tpbrt_wavelength_array_t* const out) {
	tpbrt_string_t path;
	tpbrt_error_t err = tpbrt_path_resolve(base_directory, file_name, &path);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_t text;
	err = tpbrt_file_read(path.data, &text);
	tpbrt_string_free(&path);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_spectrum_parse_file(text, out);
	tpbrt_string_free(&text);
	return err;
}

#pragma endregion

tpbrt_error_t tpbrt_spectrum_apply_load_settings(tpbrt_spectrum_t* const spectrum, const tpbrt_load_settings_t* const settings,
												 const tpbrt_color_space_t color_space, const tpbrt_spectrum_usage_t usage) {
		if (spectrum == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (spectrum->type == TPBRT_SPECTRUM_TYPE_BUILTIN &&
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA) == TPBRT_TRUE &&
			spectrum->as.builtin < TPBRT_SPECTRUM_BUILTIN_MAX_NUM) {
			const tpbrt_builtin_spectrum_data_t* const data = &tpbrt_builtin_spectra[spectrum->as.builtin];
			tpbrt_wavelength_array_t samples;
			const tpbrt_error_t err = tpbrt_wavelengths_array_copy(
			  &samples, (tpbrt_wavelength_array_t) { .data = (tpbrt_wavelength_t*)data->samples, .count = data->count });
				if (err != TPBRT_ERROR_NONE) { return err; }
			spectrum->type			 = TPBRT_SPECTRUM_TYPE_WAVELENGTHS;
			spectrum->as.wavelengths = samples;
		}

		if (spectrum->type == TPBRT_SPECTRUM_TYPE_FILE &&
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES) == TPBRT_TRUE) {
			tpbrt_wavelength_array_t samples;
			const tpbrt_error_t err = tpbrt_spectrum_read_file(spectrum->as.file_name, settings->base_directory, &samples);
				if (err != TPBRT_ERROR_NONE) { return err; }
			tpbrt_spectrum_free(spectrum);
			spectrum->type			 = TPBRT_SPECTRUM_TYPE_WAVELENGTHS;
			spectrum->as.wavelengths = samples;
		}

		if ((spectrum->type == TPBRT_SPECTRUM_TYPE_WAVELENGTHS || spectrum->type == TPBRT_SPECTRUM_TYPE_BLACKBODY) &&
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB) == TPBRT_TRUE) {
			const tpbrt_rgb_t rgb = tpbrt_spectrum_rgb(spectrum, color_space, usage);
			tpbrt_spectrum_free(spectrum);
			spectrum->type	 = TPBRT_SPECTRUM_TYPE_RGB;
			spectrum->as.rgb = rgb;
		}
	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_spectrum_to_rgb(const tpbrt_spectrum_t* const spectrum, const tpbrt_string_t base_directory,
									const tpbrt_color_space_t color_space, const tpbrt_spectrum_usage_t usage,
									tpbrt_rgb_t* const out_rgb) {
		if (spectrum == TPBRT_NULL || out_rgb == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		switch (spectrum->type) {
		case TPBRT_SPECTRUM_TYPE_RGB:		   *out_rgb = spectrum->as.rgb; return TPBRT_ERROR_NONE;
			case TPBRT_SPECTRUM_TYPE_CONSTANT: {
				*out_rgb = TPBRT_RGB(spectrum->as.constant, spectrum->as.constant, spectrum->as.constant);
				return TPBRT_ERROR_NONE;
			}
			case TPBRT_SPECTRUM_TYPE_BUILTIN: {
					if (spectrum->as.builtin >= TPBRT_SPECTRUM_BUILTIN_MAX_NUM) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
				// a view of the static samples, nothing is allocated
				const tpbrt_builtin_spectrum_data_t* const data = &tpbrt_builtin_spectra[spectrum->as.builtin];
				tpbrt_spectrum_t samples;
				samples.type = TPBRT_SPECTRUM_TYPE_WAVELENGTHS;
				samples.as.wavelengths =
				  (tpbrt_wavelength_array_t) { .data = (tpbrt_wavelength_t*)data->samples, .count = data->count };
				*out_rgb = tpbrt_spectrum_rgb(&samples, color_space, usage);
				return TPBRT_ERROR_NONE;
			}
			case TPBRT_SPECTRUM_TYPE_FILE: {
				tpbrt_spectrum_t samples;
				samples.type = TPBRT_SPECTRUM_TYPE_WAVELENGTHS;
				const tpbrt_error_t err =
				  tpbrt_spectrum_read_file(spectrum->as.file_name, base_directory, &samples.as.wavelengths);
					if (err != TPBRT_ERROR_NONE) { return err; }
				*out_rgb = tpbrt_spectrum_rgb(&samples, color_space, usage);
				tpbrt_spectrum_free(&samples);
				return TPBRT_ERROR_NONE;
			}
		default: *out_rgb = tpbrt_spectrum_rgb(spectrum, color_space, usage); return TPBRT_ERROR_NONE;
		}
}

#pragma region OBJECTS

/**
 * @brief Applies the settings to a texture handle holding a constant spectrum (references to textures are kept).
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_handle_apply(tpbrt_texture_handle_t* const handle, const tpbrt_load_settings_t* const settings,
										const tpbrt_color_space_t color_space) {
		if (handle->value_type != TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM) { return TPBRT_ERROR_NONE; }
	return tpbrt_spectrum_apply_load_settings(&handle->as.spectrum, settings, color_space, TPBRT_SPECTRUM_USAGE_REFLECTANCE);
}

/**
 * @brief Applies the settings to a list of texture handles, stops at the first error.
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_handles_apply(tpbrt_texture_handle_t* const* const handles, const tpbrt_size_t count,
										 const tpbrt_load_settings_t* const settings, const tpbrt_color_space_t color_space) {
		for (tpbrt_size_t i = 0u; i < count; ++i) {
			const tpbrt_error_t err = tpbrt_handle_apply(handles[i], settings, color_space);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Number of items of an array.
 * @ingroup spectrum-convert-private
 */
#define TPBRT_COUNT_OF(array) (sizeof(array) / sizeof((array)[0]))

tpbrt_error_t tpbrt_material_apply_spectrum_settings(tpbrt_material_t* const material,
													 const tpbrt_load_settings_t* const settings,
													 const tpbrt_color_space_t color_space) {
		if (material == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	// float values (roughness, g, amount) are constants, which are never changed, so every handle can be passed
		switch (material->type) {
			case TPBRT_MATERIAL_TYPE_COATED_DIFFUSE: {
				tpbrt_material_coated_diffuse_params_t* const m = &material->as.coated_diffuse;
				tpbrt_texture_handle_t* const handles[]			= { &m->albedo, &m->eta, &m->reflectance };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_MATERIAL_TYPE_COATED_CONDUCTOR: {
				tpbrt_material_coated_conductor_params_t* const m = &material->as.coated_conductor;
				tpbrt_error_t err								  = tpbrt_handle_apply(&m->albedo, settings, color_space);
					if (err != TPBRT_ERROR_NONE) { return err; }
					if (m->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE) {
						return tpbrt_spectrum_apply_load_settings(&m->as.reflectance, settings, color_space,
																  TPBRT_SPECTRUM_USAGE_REFLECTANCE);
					}
				err = tpbrt_spectrum_apply_load_settings(&m->as.conductor.eta, settings, color_space,
														 TPBRT_SPECTRUM_USAGE_REFLECTANCE);
					if (err != TPBRT_ERROR_NONE) { return err; }
				return tpbrt_spectrum_apply_load_settings(&m->as.conductor.k, settings, color_space,
														  TPBRT_SPECTRUM_USAGE_REFLECTANCE);
			}
			case TPBRT_MATERIAL_TYPE_CONDUCTOR: {
				tpbrt_material_conductor_params_t* const m = &material->as.conductor;
					if (m->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE) {
						return tpbrt_handle_apply(&m->as.reflectance, settings, color_space);
					}
				tpbrt_texture_handle_t* const handles[] = { &m->as.conductor.eta, &m->as.conductor.k };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
		case TPBRT_MATERIAL_TYPE_DIELECTRIC:		  return tpbrt_handle_apply(&material->as.dielectric.eta, settings, color_space);
			case TPBRT_MATERIAL_TYPE_THIN_DIELECTRIC: {
				return tpbrt_handle_apply(&material->as.thin_dielectric.eta, settings, color_space);
			}
		case TPBRT_MATERIAL_TYPE_DIFFUSE:				   return tpbrt_handle_apply(&material->as.diffuse.reflectance, settings, color_space);
			case TPBRT_MATERIAL_TYPE_DIFFUSE_TRANSMISSION: {
				tpbrt_material_diffuse_transmission_params_t* const m = &material->as.diffuse_transmission;
				tpbrt_texture_handle_t* const handles[]				  = { &m->reflectance, &m->transmittance };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_MATERIAL_TYPE_HAIR: {
				tpbrt_material_hair_params_t* const m	= &material->as.hair;
				tpbrt_texture_handle_t* const handles[] = { &m->sigma_a, &m->reflectance, &m->eta };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_MATERIAL_TYPE_SUBSURFACE: {
				tpbrt_material_subsurface_params_t* const m = &material->as.subsurface;
				tpbrt_texture_handle_t* const handles[]		= { &m->eta, &m->mfp, &m->reflectance };
				const tpbrt_error_t err = tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
					if (err != TPBRT_ERROR_NONE || m->scattering.type != TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA) {
						return err;
					}
				tpbrt_texture_handle_t* const sigma[] = { &m->scattering.as.sigma.a, &m->scattering.as.sigma.s };
				return tpbrt_handles_apply(sigma, TPBRT_COUNT_OF(sigma), settings, color_space);
			}
		default: return TPBRT_ERROR_NONE;
		}
}

tpbrt_error_t tpbrt_texture_apply_spectrum_settings(tpbrt_texture_t* const texture, const tpbrt_load_settings_t* const settings,
													const tpbrt_color_space_t color_space) {
		if (texture == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		switch (texture->tex_class) {
			case TPBRT_TEXTURE_CLASS_BILERP: {
				tpbrt_texture_bilerp_params_t* const t	= &texture->as.bilerp;
				tpbrt_texture_handle_t* const handles[] = { &t->v00, &t->v01, &t->v10, &t->v11 };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_TEXTURE_CLASS_CHECKERBOARD: {
				tpbrt_texture_handle_t* const handles[] = { &texture->as.checkerboard.tex1, &texture->as.checkerboard.tex2 };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
		case TPBRT_TEXTURE_CLASS_CONSTANT:			return tpbrt_handle_apply(&texture->as.constant.value, settings, color_space);
			case TPBRT_TEXTURE_CLASS_DIRECTION_MIX: {
				tpbrt_texture_handle_t* const handles[] = { &texture->as.direction_mix.tex1, &texture->as.direction_mix.tex2 };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_TEXTURE_CLASS_DOTS: {
				tpbrt_texture_handle_t* const handles[] = { &texture->as.dots.inside, &texture->as.dots.outside };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
			case TPBRT_TEXTURE_CLASS_MIX: {
				tpbrt_texture_handle_t* const handles[] = { &texture->as.mix.tex1, &texture->as.mix.tex2 };
				return tpbrt_handles_apply(handles, TPBRT_COUNT_OF(handles), settings, color_space);
			}
		case TPBRT_TEXTURE_CLASS_SCALE: return tpbrt_handle_apply(&texture->as.scale.tex, settings, color_space);
		default:						return TPBRT_ERROR_NONE;
		}
}

tpbrt_error_t tpbrt_light_source_apply_spectrum_settings(tpbrt_light_source_t* const light,
														 const tpbrt_load_settings_t* const settings,
														 const tpbrt_color_space_t color_space) {
		if (light == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_spectrum_t* spectrum;
		switch (light->type) {
		case TPBRT_LIGHT_SOURCE_TYPE_DISTANT:	  spectrum = &light->as.distant.l; break;
		case TPBRT_LIGHT_SOURCE_TYPE_GONIOMETRIC: spectrum = &light->as.goniometric.i; break;
		case TPBRT_LIGHT_SOURCE_TYPE_INFINITE:	  spectrum = &light->as.infinite.l; break;
		case TPBRT_LIGHT_SOURCE_TYPE_POINT:		  spectrum = &light->as.point.i; break;
		case TPBRT_LIGHT_SOURCE_TYPE_PROJECTION:  spectrum = &light->as.projection.i; break;
		case TPBRT_LIGHT_SOURCE_TYPE_SPOT:		  spectrum = &light->as.spot.i; break;
		default:								  return TPBRT_ERROR_NONE;
		}
	return tpbrt_spectrum_apply_load_settings(spectrum, settings, color_space, TPBRT_SPECTRUM_USAGE_LIGHT);
}

tpbrt_error_t tpbrt_area_light_apply_spectrum_settings(tpbrt_area_light_t* const light,
													   const tpbrt_load_settings_t* const settings,
													   const tpbrt_color_space_t color_space) {
		if (light == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (light->type != TPBRT_AREA_LIGHT_TYPE_DIFFUSE) { return TPBRT_ERROR_NONE; }
	return tpbrt_spectrum_apply_load_settings(&light->as.diffuse.l, settings, color_space, TPBRT_SPECTRUM_USAGE_LIGHT);
}

/**
 * @brief Applies the settings to sigma_a and sigma_s of a medium.
 * @ingroup spectrum-convert-private
 */
static tpbrt_error_t tpbrt_media_sigma_apply(tpbrt_spectrum_t* const a, tpbrt_spectrum_t* const s,
											 const tpbrt_load_settings_t* const settings, const tpbrt_color_space_t color_space) {
	const tpbrt_error_t err = tpbrt_spectrum_apply_load_settings(a, settings, color_space, TPBRT_SPECTRUM_USAGE_REFLECTANCE);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_spectrum_apply_load_settings(s, settings, color_space, TPBRT_SPECTRUM_USAGE_REFLECTANCE);
}

tpbrt_error_t tpbrt_media_apply_spectrum_settings(tpbrt_media_t* const media, const tpbrt_load_settings_t* const settings,
												  const tpbrt_color_space_t color_space) {
		if (media == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_media_scattering_t* scattering;
	tpbrt_spectrum_t* le;
		switch (media->type) {
			case TPBRT_MEDIA_TYPE_CLOUD: {
				return tpbrt_media_sigma_apply(&media->as.cloud.sigma_a, &media->as.cloud.sigma_s, settings, color_space);
			}
			case TPBRT_MEDIA_TYPE_NANO_VDB: {
				return tpbrt_media_sigma_apply(&media->as.nano_vdb.sigma_a, &media->as.nano_vdb.sigma_s, settings, color_space);
			}
			case TPBRT_MEDIA_TYPE_HOMOGENEOUS: {
				scattering = &media->as.homogeneous.scattering;
				le		   = &media->as.homogeneous.le;
				break;
			}
			case TPBRT_MEDIA_TYPE_UNIFORM_GRID: {
				scattering = &media->as.uniform_grid.scattering;
				le		   = &media->as.uniform_grid.le;
				break;
			}
		// rgb grid stores rgb already
		default: return TPBRT_ERROR_NONE;
		}

		if (scattering->type == TPBRT_MEDIA_SCATTERING_VALUE_SIGMA) {
			const tpbrt_error_t err =
			  tpbrt_media_sigma_apply(&scattering->as.sigma.a, &scattering->as.sigma.s, settings, color_space);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return tpbrt_spectrum_apply_load_settings(le, settings, color_space, TPBRT_SPECTRUM_USAGE_EMISSION);
}

#pragma endregion
