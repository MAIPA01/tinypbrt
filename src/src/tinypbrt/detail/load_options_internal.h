#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_
#define _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/error.h>
#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/transform_internal.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup load-options-private Load Options
	 * @ingroup tinypbrt-private
	 */

	/**
	 * @brief Load options resolved once per load: defaults applied and values validated, so the loader never checks them.
	 * @ingroup load-options-private
	 */
	typedef struct tpbrt_load_settings_t {
		/// @brief Combination of tpbrt_load_option_flag_t values.
		tpbrt_uint_t flags;
		/// @brief Segments along every Bezier segment of a converted curve (>= 1, 0 = 2^splitdepth of the curve).
		tpbrt_uint_t curve_segments;
		/// @brief Segments across a ribbon or around a tube (>= 1, 0 = 1 for a ribbon and 6 for a tube).
		tpbrt_uint_t curve_width_segments;
		/// @brief Segments around the axis of a converted cylinder (>= 3).
		tpbrt_uint_t cylinder_u_segments;
		/// @brief Segments along the height of a converted cylinder (>= 1).
		tpbrt_uint_t cylinder_v_segments;
		/// @brief Segments around the center of a converted disk (>= 3).
		tpbrt_uint_t disk_u_segments;
		/// @brief Rings of a converted disk (>= 1).
		tpbrt_uint_t disk_v_segments;
		/// @brief Segments around the axis of a converted sphere (>= 3).
		tpbrt_uint_t sphere_u_segments;
		/// @brief Segments from zmin to zmax of a converted sphere (>= 2).
		tpbrt_uint_t sphere_v_segments;
		/// @brief Absolute directory relative file paths are resolved against (TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS,
		/// TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES), data TPBRT_NULL when no flag needs it. Owned by the loader.
		tpbrt_string_t base_directory;
		/// @brief Copy of the custom allocator (valid when has_allocator is TPBRT_TRUE).
		tpbrt_allocator_t allocator;
		/// @brief TPBRT_TRUE when the options give a custom allocator.
		tpbrt_bool_t has_allocator;
	} tpbrt_load_settings_t;

	/**
	 * @brief Resolves public load options to load settings.
	 * @param options Load options, TPBRT_NULL for the default options. Only fields within options->size are read.
	 * @param settings Output load settings.
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_LOAD_OPTIONS, TPBRT_ERROR_NONE).
	 * @ingroup load-options-private
	 */
	/**
	 * @brief Returns the custom allocator of the options without resolving the rest of them (used before the scene file is
	 * read, so the file buffer comes from the allocator too).
	 * @param options Load options or TPBRT_NULL.
	 * @param out_allocator Allocator, TPBRT_NULL for malloc.
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_LOAD_OPTIONS, TPBRT_ERROR_NONE).
	 * @ingroup load-options-private
	 */
	tpbrt_error_t tpbrt_load_settings_get_allocator(const tpbrt_load_options_t* options, const tpbrt_allocator_t** out_allocator);

	tpbrt_error_t tpbrt_load_settings_init(const tpbrt_load_options_t* options, tpbrt_load_settings_t* settings);

	/**
	 * @brief Applies the options that work on the whole loaded scene, in this order: TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS,
	 * TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS,
	 * TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION (baking can change reverse_orientation, so it is applied last).
	 * @param settings Load settings.
	 * @param transforms_list_builder Builder of the scene transforms (new matrices are deduplicated like the others).
	 * @param scene Loaded scene.
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
	 * @ingroup load-options-private
	 */
	tpbrt_error_t tpbrt_load_settings_apply_to_scene(const tpbrt_load_settings_t* settings,
	  tpbrt_transforms_list_builder_t* transforms_list_builder, tpbrt_scene_t* scene);

	/**
	 * @brief Checks if the given flag is set.
	 * @param settings Load settings.
	 * @param flag Flag to check.
	 * @return TPBRT_TRUE if the flag is set else TPBRT_FALSE.
	 * @ingroup load-options-private
	 */
	static inline tpbrt_bool_t tpbrt_load_settings_has(const tpbrt_load_settings_t* const settings,
	  const tpbrt_load_option_flag_t flag) {
		return (settings->flags & (tpbrt_uint_t)flag) != 0u ? TPBRT_TRUE : TPBRT_FALSE;
	}

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_
