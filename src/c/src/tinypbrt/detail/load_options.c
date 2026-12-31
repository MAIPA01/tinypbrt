#include <tinypbrt/pch.h>

#include <tinypbrt/detail/load_options_internal.h>

#include <tinypbrt/detail/memory_internal.h>

/**
 * @brief Checks if the caller's structure contains the given field (fields are only appended, so a smaller size means an
 * older version of the structure).
 * @ingroup load-options-private
 */
#define TPBRT_LOAD_OPTIONS_HAS(options, field)                                            \
	((options)->size >= offsetof(tpbrt_load_options_t, field) + sizeof((options)->field))

/**
 * @brief Reads the field if the caller's structure contains it, otherwise 0 (= default).
 * @ingroup load-options-private
 */
#define TPBRT_LOAD_OPTIONS_GET(options, field) (TPBRT_LOAD_OPTIONS_HAS(options, field) ? (options)->field : 0u)

/**
 * @brief Resolves a number of segments.
 * @param value Value from the options (0 = default).
 * @param default_value Default value.
 * @param min_value Minimal valid value.
 * @param out Output value.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_LOAD_OPTIONS).
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_load_settings_segments(const tpbrt_uint_t value, const tpbrt_uint_t default_value,
  const tpbrt_uint_t min_value, tpbrt_uint_t* const out) {
		if (value == 0u) {
			*out = default_value;
			return TPBRT_SUCCESS;
		}
		if (value < min_value) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }

	*out = value;
	return TPBRT_SUCCESS;
}

/**
 * @brief Resolves every number of segments of the options.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_load_settings_init_segments(const tpbrt_load_options_t* const src,
  tpbrt_load_settings_t* const settings) {
	// curves: 0 stays 0, the default depends on the curve (its splitdepth, ribbon or tube)
	_TPBRT_CONSTANT tpbrt_uint_t PER_CURVE_DEFAULT = 0u;
	_TPBRT_CONSTANT tpbrt_uint_t CURVE_MIN		   = 1u;
	// around the axis of a quadric
	_TPBRT_CONSTANT tpbrt_uint_t AROUND_DEFAULT	   = 32u;
	_TPBRT_CONSTANT tpbrt_uint_t AROUND_MIN		   = 3u;
	// along a cylinder and between the radii of a disk
	_TPBRT_CONSTANT tpbrt_uint_t ALONG_DEFAULT	   = 1u;
	_TPBRT_CONSTANT tpbrt_uint_t ALONG_MIN		   = 1u;
	// from zmin to zmax of a sphere
	_TPBRT_CONSTANT tpbrt_uint_t SPHERE_V_DEFAULT  = 16u;
	_TPBRT_CONSTANT tpbrt_uint_t SPHERE_V_MIN	   = 2u;

	tpbrt_result_t res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_segments), PER_CURVE_DEFAULT, CURVE_MIN,
	  &settings->curve_segments);
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_width_segments), PER_CURVE_DEFAULT, CURVE_MIN,
			  &settings->curve_width_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_u_segments), AROUND_DEFAULT, AROUND_MIN,
			  &settings->cylinder_u_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_v_segments), ALONG_DEFAULT, ALONG_MIN,
			  &settings->cylinder_v_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_u_segments), AROUND_DEFAULT, AROUND_MIN,
			  &settings->disk_u_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_v_segments), ALONG_DEFAULT, ALONG_MIN,
			  &settings->disk_v_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_u_segments), AROUND_DEFAULT, AROUND_MIN,
			  &settings->sphere_u_segments);
		}
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_v_segments), SPHERE_V_DEFAULT, SPHERE_V_MIN,
			  &settings->sphere_v_segments);
		}
	return res;
}

/**
 * @brief Resolves the resolution of texture images and the resolution callback.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_load_settings_init_texture_images(const tpbrt_load_options_t* const src,
  tpbrt_load_settings_t* const settings) {
	_TPBRT_CONSTANT tpbrt_uint_t DEFAULT_SIZE = 512u;
	const tpbrt_uint_t width				  = TPBRT_LOAD_OPTIONS_GET(src, texture_image_width);
	const tpbrt_uint_t height				  = TPBRT_LOAD_OPTIONS_GET(src, texture_image_height);
		if (width > TPBRT_TEXTURE_IMAGE_MAX_SIZE || height > TPBRT_TEXTURE_IMAGE_MAX_SIZE) {
			return TPBRT_ERROR_INVALID_LOAD_OPTIONS;
		}
	settings->texture_image_width  = width == 0u ? DEFAULT_SIZE : width;
	settings->texture_image_height = height == 0u ? DEFAULT_SIZE : height;
	settings->texture_image_resolution =
	  TPBRT_LOAD_OPTIONS_HAS(src, texture_image_resolution) ? src->texture_image_resolution : TPBRT_NULL;
	settings->texture_image_user_data =
	  TPBRT_LOAD_OPTIONS_HAS(src, texture_image_user_data) ? src->texture_image_user_data : TPBRT_NULL;
	return TPBRT_SUCCESS;
}

void tpbrt_load_settings_warn(const tpbrt_load_settings_t* const settings, const tpbrt_warning_t warning) {
		if (settings->warning_callback != TPBRT_NULL) { settings->warning_callback(settings->warning_user_data, warning); }
}

tpbrt_load_option_flags_t tpbrt_supported_load_option_flags(void) {
#if defined(TPBRT_LOAD_IMAGES)
	return TPBRT_LOAD_OPTION_FLAG_ALL;
#else
	// reading image files is not built, generating procedural textures needs no file
	return TPBRT_LOAD_OPTION_FLAG_ALL &
		   ~(tpbrt_load_option_flags_t)(TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES | TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR |
										TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS);
#endif
}

tpbrt_bool_t tpbrt_load_settings_has(const tpbrt_load_settings_t* const settings, const tpbrt_load_option_flag_t flag) {
	return (settings->flags & (tpbrt_load_option_flags_t)flag) == (tpbrt_load_option_flags_t)flag ? TPBRT_TRUE : TPBRT_FALSE;
}

tpbrt_bool_t tpbrt_load_settings_has_spectrum_flags(const tpbrt_load_settings_t* const settings) {
	// TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB contains the first two
	return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA) == TPBRT_TRUE ||
			   tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES) == TPBRT_TRUE ||
			   tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING) == TPBRT_TRUE ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

tpbrt_bool_t tpbrt_load_settings_wants_texture_images(const tpbrt_load_settings_t* const settings) {
	return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS) == TPBRT_TRUE ||
			   tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES) == TPBRT_TRUE ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

tpbrt_result_t tpbrt_load_settings_init(const tpbrt_load_options_t* const options, tpbrt_load_settings_t* const settings) {
		if (settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_load_options_t DEFAULTS = TPBRT_LOAD_OPTIONS_INIT;
	const tpbrt_load_options_t* const src	   = options != TPBRT_NULL ? options : &DEFAULTS;

	// size and flags are required, a zeroed structure (not initialized with TPBRT_LOAD_OPTIONS_INIT) is an error
		if (TPBRT_LOAD_OPTIONS_HAS(src, flags) == 0) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
		// unknown flags come from a newer header than this library or from a typo
		if ((src->flags & ~(tpbrt_load_option_flags_t)TPBRT_LOAD_OPTION_FLAG_ALL) != 0u) {
			return TPBRT_ERROR_INVALID_LOAD_OPTIONS;
		}
		// flags of features left out of this build
		if ((src->flags & ~tpbrt_supported_load_option_flags()) != 0u) { return TPBRT_ERROR_FEATURE_DISABLED; }

	const tpbrt_allocator_t* const allocator = TPBRT_LOAD_OPTIONS_GET(src, allocator);
	settings->has_allocator					 = allocator != TPBRT_NULL ? TPBRT_TRUE : TPBRT_FALSE;
		if (settings->has_allocator == TPBRT_TRUE) {
				if (tpbrt_allocator_is_valid(allocator) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
			settings->allocator = *allocator;
		}

	// flags implying other flags contain their bits (e.g. TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB)
	settings->flags				= src->flags;
	// set by the loader, it knows the working directory
	settings->base_directory	= (tpbrt_string_t) { .data = TPBRT_NULL, .size = 0u };

	settings->warning_callback	= TPBRT_LOAD_OPTIONS_HAS(src, warning_callback) ? src->warning_callback : TPBRT_NULL;
	settings->warning_user_data = TPBRT_LOAD_OPTIONS_HAS(src, warning_user_data) ? src->warning_user_data : TPBRT_NULL;

	const tpbrt_result_t res	= tpbrt_load_settings_init_texture_images(src, settings);
		if (res != TPBRT_SUCCESS) { return res; }
	return tpbrt_load_settings_init_segments(src, settings);
}
