#include <tinypbrt/pch.h>

#include <tinypbrt/detail/load_options_internal.h>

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
 * @brief Flags implemented by this version of the library (a subset of TPBRT_LOAD_OPTION_FLAG_ALL).
 * @ingroup load-options-private
 */
#define TPBRT_LOAD_OPTION_FLAGS_IMPLEMENTED                                                                                  \
	((tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH |                                          \
					TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH |                                               \
					TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH |                                                   \
					TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION | \
					TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION | TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES |    \
					TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS | TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS |           \
					TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS | TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES |                           \
					TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS | TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES |                                \
					TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES | TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS))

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

tpbrt_error_t tpbrt_load_settings_init(const tpbrt_load_options_t* const options, tpbrt_load_settings_t* const settings) {
		if (settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_load_options_t Defaults = TPBRT_LOAD_OPTIONS_INIT;
	const tpbrt_load_options_t* const src	   = options != TPBRT_NULL ? options : &Defaults;

	// size and flags are required, a zeroed structure (not initialized with TPBRT_LOAD_OPTIONS_INIT) is an error
		if (TPBRT_LOAD_OPTIONS_HAS(src, flags) == 0) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
		// unknown flags come from a newer header than this library or from a typo; declared but not implemented flags are
		// rejected too, so they never silently do nothing
		if ((src->flags & ~TPBRT_LOAD_OPTION_FLAGS_IMPLEMENTED) != 0u) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }
		// custom allocators are not supported yet
		if (TPBRT_LOAD_OPTIONS_HAS(src, allocator) && src->allocator != TPBRT_NULL) { return TPBRT_ERROR_INVALID_LOAD_OPTIONS; }

	settings->flags			 = src->flags;
	// set by the loader, it knows the working directory
	settings->base_directory = (tpbrt_string_t) { .data = TPBRT_NULL, .size = 0u };

	tpbrt_error_t err =
	  tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_segments), 32u, 3u, &settings->curve_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err =
	  tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, curve_width_segments), 1u, 1u, &settings->curve_width_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_u_segments), 32u, 3u, &settings->cylinder_u_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, cylinder_v_segments), 1u, 1u, &settings->cylinder_v_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_u_segments), 32u, 3u, &settings->disk_u_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, disk_v_segments), 1u, 1u, &settings->disk_v_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_u_segments), 32u, 3u, &settings->sphere_u_segments);
		if (err != TPBRT_ERROR_NONE) { return err; }

	return tpbrt_load_settings_segments(TPBRT_LOAD_OPTIONS_GET(src, sphere_v_segments), 16u, 2u, &settings->sphere_v_segments);
}
