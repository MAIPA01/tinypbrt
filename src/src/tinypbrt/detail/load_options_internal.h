#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_
#define _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/load_options.h>
#include <tinypbrt/detail/result.h>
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
		tpbrt_load_option_flags_t flags;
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
		/// TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES, images and spectrum files of generated textures), data
		/// TPBRT_NULL when no flag needs it. Owned by the loader.
		tpbrt_string_t base_directory;
		/// @brief Copy of the custom allocator (valid when has_allocator is TPBRT_TRUE).
		tpbrt_allocator_t allocator;
		/// @brief TPBRT_TRUE when the options give a custom allocator.
		tpbrt_bool_t has_allocator;
		/// @brief Width of the images of procedural textures (>= 1).
		tpbrt_uint_t texture_image_width;
		/// @brief Height of the images of procedural textures (>= 1).
		tpbrt_uint_t texture_image_height;
		/// @brief Optional callback changing the resolution of texture images.
		tpbrt_texture_image_resolution_t texture_image_resolution;
		/// @brief Passed to texture_image_resolution.
		void* texture_image_user_data;
		/// @brief Optional callback getting the warnings.
		tpbrt_warning_callback_t warning_callback;
		/// @brief Passed to warning_callback.
		void* warning_user_data;
	} tpbrt_load_settings_t;

	/**
	 * @brief Gives a warning to the callback of the options.
	 * @param settings Load settings.
	 * @param warning Warning.
	 * @ingroup load-options-private
	 */
	void tpbrt_load_settings_warn(const tpbrt_load_settings_t* settings, tpbrt_warning_t warning);

	/**
	 * @brief Resolves public load options to load settings.
	 * @param options Load options, TPBRT_NULL for the default options. Only fields within options->size are read.
	 * @param settings Output load settings.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_LOAD_OPTIONS).
	 * @ingroup load-options-private
	 */
	tpbrt_result_t tpbrt_load_settings_init(const tpbrt_load_options_t* options, tpbrt_load_settings_t* settings);

	/**
	 * @brief Applies the options that work on the whole loaded scene, in this order: TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS,
	 * TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS,
	 * TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION (baking can change reverse_orientation),
	 * TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS (baking changes the lengths of normals).
	 * @param settings Load settings.
	 * @param transforms_list_builder Builder of the scene transforms (new matrices are deduplicated like the others).
	 * @param scene Loaded scene.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup load-options-private
	 */
	tpbrt_result_t tpbrt_load_settings_apply_to_scene(const tpbrt_load_settings_t* settings,
	  tpbrt_transforms_list_builder_t* transforms_list_builder, tpbrt_scene_t* scene);

	/**
	 * @brief Checks if the given flag is set. A flag which implies other flags (e.g.
	 * TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB) is set only together with all of them.
	 * @param settings Load settings.
	 * @param flag Flag to check.
	 * @return TPBRT_TRUE if every bit of the flag is set else TPBRT_FALSE.
	 * @ingroup load-options-private
	 */
	tpbrt_bool_t tpbrt_load_settings_has(const tpbrt_load_settings_t* settings, tpbrt_load_option_flag_t flag);

	/**
	 * @brief Checks if any option changing spectra is set (builtin spectra and scattering, spectrum files, rgb).
	 * @param settings Load settings.
	 * @return TPBRT_TRUE when spectra of the objects have to be processed.
	 * @ingroup load-options-private
	 */
	tpbrt_bool_t tpbrt_load_settings_has_spectrum_flags(const tpbrt_load_settings_t* settings);

	/**
	 * @brief Checks if the scene gets a TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension.
	 * @param settings Load settings.
	 * @return TPBRT_TRUE when image map textures or procedural textures become images.
	 * @ingroup load-options-private
	 */
	tpbrt_bool_t tpbrt_load_settings_wants_texture_images(const tpbrt_load_settings_t* settings);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_LOAD_OPTIONS_INTERNAL_H_
