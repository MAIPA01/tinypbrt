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
 * @return Error code (possible errors TPBRT_ERROR_INVALID_LOAD_OPTIONS, TPBRT_ERROR_NONE).
 * @ingroup load-options-private
 */
static tpbrt_error_t tpbrt_load_settings_segments(const tpbrt_uint_t value, const tpbrt_uint_t default_value,
												  const tpbrt_uint_t min_value, tpbrt_uint_t* const out) {
		if (value == 0u) {
			*out = default_value;
			return TPBRT_ERROR_NONE;
		}
		if (value < min_value) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }

	*out = value;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Resolves every number of segments of the options.
 * @ingroup load-options-private
 */
static tpbrt_error_t tpbrt_load_settings_init_segments(const tpbrt_load_options_t* const src,
													   tpbrt_load_settings_t* const settings) {
	// curves: 0 stays 0, the default depends on the curve (its splitdepth, ribbon or tube)
	static const tpbrt_uint_t PerCurveDefault = 0u;
	static const tpbrt_uint_t CurveMin		  = 1u;
	// around the axis of a quadric
	static const tpbrt_uint_t AroundDefault	  = 32u;
	static const tpbrt_uint_t AroundMin		  = 3u;
	// along a cylinder and between the radii of a disk
	static const tpbrt_uint_t AlongDefault	  = 1u;
	static const tpbrt_uint_t AlongMin		  = 1u;
	// from zmin to zmax of a sphere
	static const tpbrt_uint_t SphereVDefault  = 16u;
	static const tpbrt_uint_t SphereVMin	  = 2u;

	tpbrt_error_t err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_segments), PerCurveDefault, CurveMin,
													 &settings->curve_segments);
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_width_segments), PerCurveDefault, CurveMin,
											   &settings->curve_width_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_u_segments), AroundDefault, AroundMin,
											   &settings->cylinder_u_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_v_segments), AlongDefault, AlongMin,
											   &settings->cylinder_v_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_u_segments), AroundDefault, AroundMin,
											   &settings->disk_u_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_v_segments), AlongDefault, AlongMin,
											   &settings->disk_v_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_u_segments), AroundDefault, AroundMin,
											   &settings->sphere_u_segments);
		}
		if (err == TPBRT_ERROR_NONE) {
			err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_v_segments), SphereVDefault, SphereVMin,
											   &settings->sphere_v_segments);
		}
	return err;
}

/**
 * @brief Resolves the resolution of texture images and the resolution callback.
 * @ingroup load-options-private
 */
static tpbrt_error_t tpbrt_load_settings_init_texture_images(const tpbrt_load_options_t* const src,
															 tpbrt_load_settings_t* const settings) {
	static const tpbrt_uint_t DefaultSize = 512u;
	const tpbrt_uint_t width			  = TPBRT_LOAD_OPTIONS_GET(src, texture_image_width);
	const tpbrt_uint_t height			  = TPBRT_LOAD_OPTIONS_GET(src, texture_image_height);
		if (width > TPBRT_TEXTURE_IMAGE_MAX_SIZE || height > TPBRT_TEXTURE_IMAGE_MAX_SIZE) {
			return TPBRT_ERROR_INVALID_LOAD_OPTIONS;
		}
	settings->texture_image_width  = width == 0u ? DefaultSize : width;
	settings->texture_image_height = height == 0u ? DefaultSize : height;
	settings->texture_image_resolution =
	  TPBRT_LOAD_OPTIONS_HAS(src, texture_image_resolution) ? src->texture_image_resolution : TPBRT_NULL;
	settings->texture_image_user_data =
	  TPBRT_LOAD_OPTIONS_HAS(src, texture_image_user_data) ? src->texture_image_user_data : TPBRT_NULL;
	return TPBRT_ERROR_NONE;
}

tpbrt_uint_t tpbrt_supported_load_option_flags(void) {
#if defined(TINYPBRT_LOAD_IMAGES)
	return (tpbrt_uint_t)TPBRT_LOAD_OPTION_FLAG_ALL;
#else
	// generating textures needs no decoder
	return (tpbrt_uint_t)TPBRT_LOAD_OPTION_FLAG_ALL &
		   ~(tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES | TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR |
						   TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS);
#endif
}

tpbrt_error_t tpbrt_load_settings_init(const tpbrt_load_options_t* const options, tpbrt_load_settings_t* const settings) {
		if (settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_load_options_t Defaults = TPBRT_LOAD_OPTIONS_INIT;
	const tpbrt_load_options_t* const src	   = options != TPBRT_NULL ? options : &Defaults;

	// size and flags are required, a zeroed structure (not initialized with TPBRT_LOAD_OPTIONS_INIT) is an error
		if (TPBRT_LOAD_OPTIONS_HAS(src, flags) == 0) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
		// unknown flags come from a newer header than this library or from a typo
		if ((src->flags & ~(tpbrt_uint_t)TPBRT_LOAD_OPTION_FLAG_ALL) != 0u) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
		// flags of features left out of this build
		if ((src->flags & ~tpbrt_supported_load_option_flags()) != 0u) { return TPBRT_ERROR_FEATURE_DISABLED; }

	const tpbrt_allocator_t* const allocator = TPBRT_LOAD_OPTIONS_GET(src, allocator);
	settings->has_allocator					 = allocator != TPBRT_NULL ? TPBRT_TRUE : TPBRT_FALSE;
		if (settings->has_allocator == TPBRT_TRUE) {
				if (tpbrt_allocator_is_valid(allocator) == TPBRT_FALSE) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
			settings->allocator = *allocator;
		}

	settings->flags = src->flags;
		// rgb needs the samples of builtin spectra and of spectrum files
		if ((settings->flags & (tpbrt_uint_t)TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB) != 0u) {
			settings->flags |=
			  (tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA | TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES);
		}
		// both work on the decoded files
		if ((settings->flags & (tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR |
											  TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS)) != 0u) {
			settings->flags |= (tpbrt_uint_t)TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES;
		}
	// set by the loader, it knows the working directory
	settings->base_directory = (tpbrt_string_t) { .data = TPBRT_NULL, .size = 0u };

	const tpbrt_error_t err	 = tpbrt_load_settings_init_texture_images(src, settings);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_load_settings_init_segments(src, settings);
}
