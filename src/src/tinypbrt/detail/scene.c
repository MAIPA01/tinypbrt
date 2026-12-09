#include <tinypbrt/pch.h>

#include <tinypbrt/detail/scene.h>

#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/scene_internal.h>
#include <tinypbrt/detail/texture_image_internal.h>

#include <tinypbrt/detail/accelerator_internal.h>
#include <tinypbrt/detail/camera_internal.h>
#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/coord_internal.h>
#include <tinypbrt/detail/film_internal.h>
#include <tinypbrt/detail/filter_internal.h>
#include <tinypbrt/detail/integrator_internal.h>
#include <tinypbrt/detail/light_internal.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/material_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/media_internal.h>
#include <tinypbrt/detail/object_instance_internal.h>
#include <tinypbrt/detail/object_internal.h>
#include <tinypbrt/detail/options_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/parser_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/sampler_internal.h>
#include <tinypbrt/detail/shape_internal.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>
#include <tinypbrt/detail/state_internal.h>
#include <tinypbrt/detail/texture_internal.h>
#include <tinypbrt/detail/token_internal.h>
#include <tinypbrt/detail/transform_internal.h>

/**
 * @defgroup scene-private Scene
 * @ingroup tinypbrt-private
 */

/**
 * @brief Max include depth.
 * @ingroup scene-private
 */
#define TPBRT_MAX_INCLUDE_DEPTH 32u

/**
 * @brief Resolves include path from relative to full.
 * @param working_directory Current working directory.
 * @param path Path to include file.
 * @param out Output path.
 * @param out_size Output path size.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_resolve_include_path(const tpbrt_char_t* const working_directory, const tpbrt_string_t path,
												tpbrt_char_t* const out, const tpbrt_size_t out_size) {
	const tpbrt_bool_t is_absolute =
	  path.size > 0u && (path.data[0] == '/' || path.data[0] == '\\' || (path.size > 1u && path.data[1] == ':')) ? TPBRT_TRUE :
																												   TPBRT_FALSE;
	const tpbrt_size_t dir_len = (is_absolute == TPBRT_TRUE || working_directory == TPBRT_NULL) ? 0u : strlen(working_directory);
		if (dir_len + 1u + path.size + 1u > out_size) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_size_t pos = 0u;
		if (dir_len > 0u) {
			const tpbrt_error_t err = tpbrt_copy_chars(out, out_size, working_directory, dir_len);
				if (err != TPBRT_ERROR_NONE) { return err; }

			pos		   = dir_len;
			out[pos++] = '/';
		}
	return tpbrt_copy_chars(out + pos, out_size - (pos * sizeof(tpbrt_char_t)), path.data, path.size);
}

/**
 * @brief Adds buffer to includes array.
 * @param includes Included paths.
 * @param buffer Path buffer.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_keep_buffer(tpbrt_string_array_t* const includes, const tpbrt_string_t buffer) {
	tpbrt_string_t* const tmp = tpbrt_realloc(includes->data, (includes->count + 1u) * sizeof(tpbrt_string_t));
		if (tmp == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	includes->data					  = tmp;
	includes->data[includes->count++] = buffer;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Source of a scene: a file, or a string with its working directory.
 * @ingroup scene-private
 */
typedef struct tpbrt_scene_source_t {
	/// @brief Path to the scene file, TPBRT_NULL for a string.
	const tpbrt_char_t* filepath;
	/// @brief Scene string (must end with '\0') when filepath is TPBRT_NULL.
	const tpbrt_char_t* data;
	/// @brief Working directory of the string.
	const tpbrt_char_t* working_directory;
} tpbrt_scene_source_t;

static tpbrt_error_t tpbrt_scene_load_source(const tpbrt_scene_source_t* source, const tpbrt_load_options_t* options,
											 tpbrt_scene_t* out_scene);

tpbrt_error_t tpbrt_scene_load_from_file(const tpbrt_char_t* const filepath, tpbrt_scene_t* const out_scene) {
	return tpbrt_scene_load_from_file_ex(filepath, TPBRT_NULL, out_scene);
}

tpbrt_error_t tpbrt_scene_load_from_file_ex(const tpbrt_char_t* const filepath, const tpbrt_load_options_t* const options,
											tpbrt_scene_t* const out_scene) {
		if (filepath == TPBRT_NULL || out_scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_scene_source_t source = { filepath, TPBRT_NULL, TPBRT_NULL };
	return tpbrt_scene_load_source(&source, options, out_scene);
}

static tpbrt_error_t tpbrt_scene_load_memory(const tpbrt_char_t* data, const tpbrt_char_t* working_directory,
											 tpbrt_load_settings_t* settings, tpbrt_scene_t* out_scene);

/**
 * @brief Reads the scene file and loads it, the working directory is the directory of the file.
 * @param filepath Path to the scene file.
 * @param settings Load settings.
 * @param out_scene Output scene (zeroed, with its internal data).
 * @return Error code.
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_load_file(const tpbrt_char_t* const filepath, tpbrt_load_settings_t* const settings,
										   tpbrt_scene_t* const out_scene) {
	tpbrt_string_t file_data;
	tpbrt_error_t err = tpbrt_file_read(filepath, &file_data);
		if (err != TPBRT_ERROR_NONE) { return err; }

	enum { WORKING_DIRECTORY_MAX_LENGTH = 1024 };

	tpbrt_char_t working_directory[WORKING_DIRECTORY_MAX_LENGTH];
	working_directory[0]				  = '\0';

	const tpbrt_char_t* const last_slash  = strrchr(filepath, '/');
	const tpbrt_char_t* const last_bslash = strrchr(filepath, '\\');
	const tpbrt_char_t* sep				  = last_slash;
		if (last_bslash != TPBRT_NULL && (sep == TPBRT_NULL || last_bslash > sep)) { sep = last_bslash; }

		if (sep != TPBRT_NULL) {
			const tpbrt_size_t dir_len = sep - filepath;
				if (dir_len < WORKING_DIRECTORY_MAX_LENGTH) {
					err =
					  tpbrt_copy_chars(working_directory, WORKING_DIRECTORY_MAX_LENGTH * sizeof(tpbrt_char_t), filepath, dir_len);
						if (err != TPBRT_ERROR_NONE) {
							tpbrt_string_free(&file_data);
							return err;
						}
				}
		}

	err = tpbrt_scene_load_memory(file_data.data, working_directory, settings, out_scene);
	tpbrt_string_free(&file_data);

	return err;
}

/**
 * @brief Creates camera.
 * @param info Camera create info.
 * @param transforms_list_builder Transforms list builder.
 * @param scene Current loading scene.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_create_camera(tpbrt_camera_create_info_t* const info,
											   tpbrt_transforms_list_builder_t* const transforms_list_builder,
											   tpbrt_scene_t* const scene) {
		if (info->camera_transform.start_transform.transform_idx == TPBRT_TRANSFORM_IDX_INVALID) {
			tpbrt_mat4_animated_t identity;
			tpbrt_mat4_identity(&identity.start);
			tpbrt_mat4_identity(&identity.end);
			const tpbrt_error_t err =
			  tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &identity, &info->camera_transform);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	tpbrt_camera_free(&scene->camera);
	return tpbrt_camera_init(info, &scene->film, &scene->camera);
}

/**
 * @brief Initializes default scene values.
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_init_defaults(tpbrt_scene_t* const out_scene) {
	out_scene->start_time = 0.0f;
	out_scene->end_time	  = 1.0f;

	tpbrt_error_t err	  = tpbrt_options_init(&out_scene->options);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_textures_list_init(&out_scene->textures);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_materials_list_init(&out_scene->materials);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_lights_list_init(&out_scene->lights);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_medias_list_init(&out_scene->medias);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_objects_list_init(&out_scene->objects);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_objects_instances_list_init(&out_scene->instances);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_accelerator_init_default(&out_scene->accelerator);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_integrator_init_default(&out_scene->integrator);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_sampler_init_default(&out_scene->sampler);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_film_init_default(&out_scene->film);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_filter_init_default(&out_scene->filter);
		if (err != TPBRT_ERROR_NONE) { return err; }

	return tpbrt_shapes_list_init(&out_scene->shapes);
}

/**
 * @brief Set current transform matrix.
 * @param current_state Current state.
 * @param transform Transform to set.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_ctm_set(tpbrt_state_t* const current_state, const tpbrt_mat4_t* const transform) {
		if (current_state == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_START_TIME) {
			current_state->ctm.start = *transform;
		}

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_END_TIME) {
			current_state->ctm.end = *transform;
		}
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Set animated current transform matrix.
 * @param current_state Current state.
 * @param transform Animated transform to set.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_ctm_set_animated(tpbrt_state_t* const current_state,
												  const tpbrt_mat4_animated_t* const transform) {
		if (current_state == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_START_TIME) {
			current_state->ctm.start = transform->start;
		}

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_END_TIME) {
			current_state->ctm.end = transform->end;
		}

	return TPBRT_ERROR_NONE;
}

/**
 * @brief Multiply current transform matrix.
 * @param current_state Current state.
 * @param transform Transform to multiply.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_ctm_multiply(tpbrt_state_t* const current_state, const tpbrt_mat4_t* const transform) {
		if (current_state == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t res;

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_START_TIME) {
			tpbrt_mat4_multiply(&res, &current_state->ctm.start, transform);
			current_state->ctm.start = res;
		}

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_END_TIME) {
			tpbrt_mat4_multiply(&res, &current_state->ctm.end, transform);
			current_state->ctm.end = res;
		}

	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process identity directive.
 * @param current_state Current state.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_identity(tpbrt_state_t* const current_state) {
		if (current_state == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t identity;
	tpbrt_mat4_identity(&identity);

	return tpbrt_scene_ctm_set(current_state, &identity);
}

/**
 * @brief Process translate directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_translate(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t translation;
	tpbrt_mat4_from_translation(&translation, element->as.vector3.v);

	return tpbrt_scene_ctm_multiply(current_state, &translation);
}

/**
 * @brief Process scale directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_scale(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t scale;
	tpbrt_mat4_from_scale(&scale, element->as.vector3.v);

	return tpbrt_scene_ctm_multiply(current_state, &scale);
}

/**
 * @brief Process rotate directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_rotate(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t rotation;
	tpbrt_mat4_from_axis_angle(&rotation, element->as.rotate.v, element->as.rotate.angle);

	return tpbrt_scene_ctm_multiply(current_state, &rotation);
}

/**
 * @brief Process look at directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_look_at(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t look_at;
	tpbrt_mat4_look_at_lh(&look_at, element->as.look_at.eye, element->as.look_at.look_at, element->as.look_at.up);

	return tpbrt_scene_ctm_multiply(current_state, &look_at);
}

/**
 * @brief Process coordinate system directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinate systems map.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_coordintate_system(const tpbrt_state_t* const current_state,
															  const tpbrt_element_t* const element,
															  tpbrt_coord_system_map_t* const named_coord_systems) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || named_coord_systems == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	return tpbrt_coord_system_map_insert(named_coord_systems, element->as.named_entity.name, &current_state->ctm);
}

/**
 * @brief Process coordinate system transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinate systems map.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_coord_sys_transform(tpbrt_state_t* const current_state,
															   const tpbrt_element_t* const element,
															   const tpbrt_coord_system_map_t* const named_coord_systems) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || named_coord_systems == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	tpbrt_mat4_animated_t mat;
		if (tpbrt_coord_system_map_get(named_coord_systems, element->as.named_entity.name, &mat) != TPBRT_ERROR_NONE) {
			return TPBRT_ERROR_NONE;
		}

	return tpbrt_scene_ctm_set_animated(current_state, &mat);
}

/**
 * @brief Process transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_transform(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t transform;
	tpbrt_mat4_transpose(&transform, &element->as.transform.m);

	return tpbrt_scene_ctm_set(current_state, &transform);
}

/**
 * @brief Process concat transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_concat_transform(tpbrt_state_t* const current_state,
															const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t right;
	tpbrt_mat4_transpose(&right, &element->as.transform.m);

	return tpbrt_scene_ctm_multiply(current_state, &right);
}

/**
 * @brief Process transform times directive.
 * @param element Parsed element data.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_transform_times(const tpbrt_element_t* const element,
														   const tpbrt_bool_t is_world_block, tpbrt_scene_t* const out_scene) {
		if (element == TPBRT_NULL || out_scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	out_scene->start_time = element->as.transform_times.start;
	out_scene->end_time	  = element->as.transform_times.end;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process active transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_active_transform(tpbrt_state_t* const current_state,
															const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t StartTimeStr = TPBRT_STRING_INIT("StartTime");
	static const tpbrt_string_t EndTimeStr	 = TPBRT_STRING_INIT("EndTime");
	static const tpbrt_string_t AllStr		 = TPBRT_STRING_INIT("All");

		if (tpbrt_string_equals(element->as.single_string.type_name, StartTimeStr)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_START_TIME;
			return TPBRT_ERROR_NONE;
		}

		if (tpbrt_string_equals(element->as.single_string.type_name, EndTimeStr)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_END_TIME;
			return TPBRT_ERROR_NONE;
		}

		if (tpbrt_string_equals(element->as.single_string.type_name, AllStr)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_ALL;
			return TPBRT_ERROR_NONE;
		}

	return TPBRT_ERROR_UNEXPECTED_TOKEN;
}

/**
 * @brief Process include directive.
 * @param working_directory Current working directory path.
 * @param includes Includes array.
 * @param parsers Parsers array.
 * @param parsers_count Number of parsers.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_include(const tpbrt_char_t* const working_directory,
												   tpbrt_string_array_t* const includes,
												   tpbrt_parser_t parsers[TPBRT_MAX_INCLUDE_DEPTH],
												   tpbrt_size_t* const parsers_count, const tpbrt_element_t* const element) {
		if (working_directory == TPBRT_NULL || includes == TPBRT_NULL || parsers == TPBRT_NULL || element == TPBRT_NULL ||
			parsers_count == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (*parsers_count >= TPBRT_MAX_INCLUDE_DEPTH) { return TPBRT_ERROR_INCLUDES_STACK_OVERFLOW; }

	enum { MAX_PATH_LENGTH = 4096 };

	tpbrt_char_t path[MAX_PATH_LENGTH];
	tpbrt_error_t err = tpbrt_resolve_include_path(working_directory, element->as.include_import.path, path, MAX_PATH_LENGTH);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_t file_data;
	err = tpbrt_file_read(path, &file_data);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_scene_keep_buffer(includes, file_data);
		if (err != TPBRT_ERROR_NONE) {
			tpbrt_string_free(&file_data);
			return err;
		}

	err = tpbrt_parser_init(&parsers[*parsers_count], file_data);
		if (err != TPBRT_ERROR_NONE) { return err; }
	++(*parsers_count);

	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process import directive.
 * @param working_directory Current working directory path.
 * @param includes Includes array.
 * @param parsers Parsers array.
 * @param parsers_count Number of parsers.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_import(const tpbrt_char_t* const working_directory,
												  tpbrt_string_array_t* const includes,
												  tpbrt_parser_t parsers[TPBRT_MAX_INCLUDE_DEPTH],
												  tpbrt_size_t* const parsers_count, const tpbrt_element_t* const element) {
	return tpbrt_scene_directive_include(working_directory, includes, parsers, parsers_count, element);
}

/**
 * @brief Process option directive.
 * @param options Options data.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_option(tpbrt_options_t* const options, const tpbrt_bool_t is_world_block,
												  const tpbrt_element_t* const element) {
		if (options == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_options_apply(options, &element->as.option.param);
}

/**
 * @brief Process camera directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param camera_create_info Camera create info.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinates systems map.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_camera(const tpbrt_state_t* const current_state,
												  tpbrt_transforms_list_builder_t* const transforms_list_builder,
												  tpbrt_camera_create_info_t* const camera_create_info,
												  const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
												  tpbrt_coord_system_map_t* const named_coord_systems) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || camera_create_info == TPBRT_NULL ||
			element == TPBRT_NULL || named_coord_systems == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_mat4_animated_t camera_to_world;
	tpbrt_mat4_inverse(&camera_to_world.start, &current_state->ctm.start);
	tpbrt_mat4_inverse(&camera_to_world.end, &current_state->ctm.end);

	tpbrt_transform_animated_t transform;
	tpbrt_error_t err = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &camera_to_world, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_camera_create_info_free(camera_create_info);
	err = tpbrt_camera_create_info_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
										transform, current_state->current_inside_medium, current_state->current_outside_medium,
										camera_create_info);
		if (err != TPBRT_ERROR_NONE) { return err; }

	static const tpbrt_string_t CamStr = TPBRT_STRING_INIT("camera");
	return tpbrt_coord_system_map_insert(named_coord_systems, CamStr, &camera_to_world);
}

/**
 * @brief Process sampler directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param sampler Output sampler data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_sampler(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
												   tpbrt_sampler_t* const sampler) {
		if (element == TPBRT_NULL || sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_sampler_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, sampler);
}

/**
 * @brief Process color space directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_color_space(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_color_space_t color_space	   = TPBRT_COLOR_SPACE_MAX_NUM;
	const tpbrt_error_t err			   = tpbrt_color_space_from_string(element->as.single_string.type_name, &color_space);
	current_state->current_color_space = color_space;
	return err;
}

/**
 * @brief Process film directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param film Output film data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_film(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
												tpbrt_film_t* const film) {
		if (element == TPBRT_NULL || film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_film_free(film);

	return tpbrt_film_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, film);
}

/**
 * @brief Process pixel filter directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param filter Output filter data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_pixel_filter(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
														tpbrt_filter_t* const filter) {
		if (element == TPBRT_NULL || filter == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_filter_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, filter);
}

/**
 * @brief Process integrator directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param integrator Output integrator data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_integrator(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
													  tpbrt_integrator_t* const integrator) {
		if (element == TPBRT_NULL || integrator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_integrator_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, integrator);
}

/**
 * @brief Process accelerator directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param accelerator Output accelerator data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_accelerator(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
													   tpbrt_accelerator_t* const accelerator) {
		if (element == TPBRT_NULL || accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_accelerator_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
								  accelerator);
}

/**
 * @brief Process world begin directive.
 * @param current_state Current state.
 * @param camera_create_info Camera create info.
 * @param transforms_list_builder Transforms list builder.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param camera_created Sets camera create to true if camera was created.
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_world_begin(tpbrt_state_t* const current_state,
													   tpbrt_camera_create_info_t* const camera_create_info,
													   tpbrt_transforms_list_builder_t* const transforms_list_builder,
													   tpbrt_bool_t* const is_world_block, tpbrt_bool_t* const camera_created,
													   tpbrt_scene_t* const out_scene) {
		if (current_state == TPBRT_NULL || camera_create_info == TPBRT_NULL || transforms_list_builder == TPBRT_NULL ||
			is_world_block == TPBRT_NULL || camera_created == TPBRT_NULL || out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (*is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_WORLD_ALREADY_STARTED; }

	const tpbrt_error_t err = tpbrt_scene_create_camera(camera_create_info, transforms_list_builder, out_scene);
		if (err != TPBRT_ERROR_NONE) { return err; }
	*camera_created = TPBRT_TRUE;

	*is_world_block = TPBRT_TRUE;
	tpbrt_mat4_identity(&current_state->ctm.start);
	tpbrt_mat4_identity(&current_state->ctm.end);
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process attribute begin directive.
 * @param current_state Current state.
 * @param states States stack.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_attribute_begin(const tpbrt_state_t* const current_state,
														   tpbrt_states_stack_t* const states) {
		if (current_state == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_state_t cloned;

	const tpbrt_error_t err = tpbrt_state_clone(&cloned, current_state);
		if (err != TPBRT_ERROR_NONE) { return err; }

	cloned.type = TPBRT_STATE_TYPE_ATTRIBUTE;
	return tpbrt_states_stack_push(states, &cloned);
}

/**
 * @brief Process transform begin directive.
 * @param current_state Current state.
 * @param states States stack.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_transform_begin(const tpbrt_state_t* const current_state,
														   tpbrt_states_stack_t* const states) {
	return tpbrt_scene_directive_attribute_begin(current_state, states);
}

/**
 * @brief Process attribute end directive.
 * @param current_state Current state.
 * @param states Statest stack.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_attribute_end(tpbrt_state_t* const current_state, tpbrt_states_stack_t* const states) {
		if (current_state == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (states->count == 0) { return TPBRT_ERROR_TOO_MANY_END_ATTRIBUTES; }

		if (states->states[states->count - 1u].type != TPBRT_STATE_TYPE_ATTRIBUTE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_state_free(current_state);
	return tpbrt_states_stack_pop(states, current_state);
}

/**
 * @brief Process transform end directive.
 * @param current_state Current state.
 * @param states States stack.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_transform_end(tpbrt_state_t* const current_state, tpbrt_states_stack_t* const states) {
	return tpbrt_scene_directive_attribute_end(current_state, states);
}

/**
 * @brief Process attribute directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_attribute(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ShapeStr	= TPBRT_STRING_INIT("shape");
	static const tpbrt_string_t LightStr	= TPBRT_STRING_INIT("light");
	static const tpbrt_string_t MaterialStr = TPBRT_STRING_INIT("material");
	static const tpbrt_string_t TextureStr	= TPBRT_STRING_INIT("texture");
	static const tpbrt_string_t MediumStr	= TPBRT_STRING_INIT("medium");

		if (tpbrt_string_equals(element->as.attribute.target, ShapeStr)) {
			return tpbrt_params_list_extend(&current_state->shape_params, &element->as.attribute.params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, LightStr)) {
			return tpbrt_params_list_extend(&current_state->light_params, &element->as.attribute.params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, MaterialStr)) {
			return tpbrt_params_list_extend(&current_state->material_params, &element->as.attribute.params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, TextureStr)) {
			return tpbrt_params_list_extend(&current_state->texture_params, &element->as.attribute.params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, MediumStr)) {
			return tpbrt_params_list_extend(&current_state->medium_params, &element->as.attribute.params);
		}

	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process reverse orientation directive.
 * @param current_state Current state.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_reverse_orientation(tpbrt_state_t* const current_state) {
		if (current_state == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	current_state->reverse_orientation = current_state->reverse_orientation == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Process shape directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param transforms_list_builder Transforms list builder.
 * @param element Parsed element data.
 * @param textures Textures list (TPBRT_NULL when textures are skipped).
 * @param settings Load settings (shape conversions).
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_shape(const tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
												 tpbrt_transforms_list_builder_t* const transforms_list_builder,
												 tpbrt_element_t* const element, const tpbrt_textures_list_t* const textures,
												 const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const out_scene) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->shape_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_transform_animated_t transform;
	err = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &current_state->ctm, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_shape_t shape;
	err =
	  tpbrt_shape_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, textures, transform,
					   current_state->material_handle, current_state->current_area_light, current_state->current_inside_medium,
					   current_state->current_outside_medium, current_state->reverse_orientation, &shape);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_shape_apply_load_settings(&shape, settings);
		if (err == TPBRT_ERROR_NONE) {
			err = current_state->active_object != TPBRT_NULL ? tpbrt_object_add_shape(current_state->active_object, &shape) :
															   tpbrt_shapes_list_append(&out_scene->shapes, &shape);
		}
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_shape_free(&shape); }
	return err;
}

/**
 * @brief Process object begin directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param states States stack.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_object_begin(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
														const tpbrt_element_t* const element,
														tpbrt_states_stack_t* const states) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

		if (current_state->active_object != TPBRT_NULL) { return TPBRT_ERROR_INVALID_TOKEN; }

	tpbrt_state_t cloned;
	tpbrt_error_t err = tpbrt_state_clone(&cloned, current_state);
		if (err != TPBRT_ERROR_NONE) { return err; }
	cloned.type = TPBRT_STATE_TYPE_OBJECT;

	err			= tpbrt_states_stack_push(states, &cloned);
		if (err != TPBRT_ERROR_NONE) { return err; }

	current_state->active_object = tpbrt_malloc(sizeof(tpbrt_object_t));
		if (current_state->active_object == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	return tpbrt_object_init(element->as.named_entity.name, current_state->active_object);
}

/**
 * @brief Process object end directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param states States stack.
 * @param objects Objects list (TPBRT_NULL when shapes are skipped: the object is dropped).
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_object_end(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
													  tpbrt_states_stack_t* const states, tpbrt_objects_list_t* const objects) {
		if (current_state == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

		if (current_state->active_object == TPBRT_NULL || states->count == 0u ||
			states->states[states->count - 1u].type != TPBRT_STATE_TYPE_OBJECT) {
			return TPBRT_ERROR_UNEXPECTED_TOKEN;
		}

		if (objects == TPBRT_NULL) { tpbrt_object_free(current_state->active_object); }
		else {
			const tpbrt_object_t* existing = TPBRT_NULL;
				if (tpbrt_objects_list_get(objects, current_state->active_object->name, &existing) == TPBRT_ERROR_NONE) {
					return TPBRT_ERROR_DUPLICATE_OBJECT_NAME;
				}

			const tpbrt_error_t err = tpbrt_objects_list_append(objects, current_state->active_object);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}

	tpbrt_free(current_state->active_object);
	current_state->active_object = TPBRT_NULL;

	tpbrt_state_free(current_state);
	return tpbrt_states_stack_pop(states, current_state);
}

/**
 * @brief Process object instance directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_object_instance(const tpbrt_state_t* const current_state,
														   tpbrt_transforms_list_builder_t* const transforms_list_builder,
														   const tpbrt_bool_t is_world_block,
														   const tpbrt_element_t* const element, tpbrt_scene_t* const out_scene) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_transform_animated_t transform;
	tpbrt_error_t err = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &current_state->ctm, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_object_instance_t inst;
	err = tpbrt_object_instance_init(element->as.named_entity.name, &out_scene->objects, transform, &inst);
		if (err != TPBRT_ERROR_NONE) { return err; }

	return tpbrt_objects_instances_list_append(&out_scene->instances, &inst);
}

/**
 * @brief Process light source directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param lights Lights list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_light_source(const tpbrt_state_t* const current_state,
														tpbrt_transforms_list_builder_t* const transforms_list_builder,
														const tpbrt_bool_t is_world_block, tpbrt_element_t* const element,
														const tpbrt_load_settings_t* const settings,
														tpbrt_lights_list_t* const lights) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || lights == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->light_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_transform_handle_t transform;
	err = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_light_source_t light;
	err = tpbrt_light_source_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
								  current_state->current_color_space, transform, current_state->current_inside_medium,
								  current_state->current_outside_medium, &light);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			err = tpbrt_light_source_apply_spectrum_settings(&light, settings, current_state->current_color_space);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_light_source_free(&light);
					return err;
				}
		}

	err = tpbrt_lights_list_append_light_source(lights, &light);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_light_source_free(&light); }
	return err;
}

/**
 * @brief Process area light directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param lights Lights list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_area_light_source(tpbrt_state_t* const current_state,
															 const tpbrt_bool_t is_world_block, tpbrt_element_t* const element,
															 const tpbrt_load_settings_t* const settings,
															 tpbrt_lights_list_t* const lights) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || settings == TPBRT_NULL || lights == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->light_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_area_light_t area_light;
	err = tpbrt_area_light_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
								current_state->current_color_space, &area_light);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			err = tpbrt_area_light_apply_spectrum_settings(&area_light, settings, current_state->current_color_space);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_area_light_free(&area_light);
					return err;
				}
		}

	err = tpbrt_lights_list_append_area_light(lights, &current_state->current_area_light, &area_light);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_area_light_free(&area_light); }
	return err;
}

/**
 * @brief Applies the spectrum load options to a new material, frees it on error.
 * @param material Material.
 * @param settings Load settings.
 * @param color_space Current color space.
 * @return Error code, see tpbrt_spectrum_apply_load_settings().
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_material_apply_settings(tpbrt_material_t* const material,
														 const tpbrt_load_settings_t* const settings,
														 const tpbrt_color_space_t color_space) {
		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_FALSE) { return TPBRT_ERROR_NONE; }

	const tpbrt_error_t err = tpbrt_material_apply_spectrum_settings(material, settings, color_space);
		if (err != TPBRT_ERROR_NONE) { tpbrt_material_free(material); }
	return err;
}

/**
 * @brief Process material directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param textures Textures list (TPBRT_NULL when textures are skipped).
 * @param settings Load settings.
 * @param materials Materials list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_material(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
													tpbrt_element_t* const element, const tpbrt_textures_list_t* const textures,
													const tpbrt_load_settings_t* const settings,
													tpbrt_materials_list_t* const materials) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || settings == TPBRT_NULL || materials == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err =
	  tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->material_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_material_t mat;
	err = tpbrt_material_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, textures,
							  materials, &mat);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_scene_material_apply_settings(&mat, settings, current_state->current_color_space);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_materials_list_append(materials, &mat, &current_state->material_handle);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_material_free(&mat); }
	return err;
}

/**
 * @brief Process make named material directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param textures Textures list (TPBRT_NULL when textures are skipped).
 * @param settings Load settings.
 * @param materials Materials list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_make_named_material(const tpbrt_state_t* const current_state,
															   const tpbrt_bool_t is_world_block, tpbrt_element_t* const element,
															   const tpbrt_textures_list_t* const textures,
															   const tpbrt_load_settings_t* const settings,
															   tpbrt_materials_list_t* const materials) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || settings == TPBRT_NULL || materials == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.named_with_params.params, &current_state->material_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	const tpbrt_material_t* existing = TPBRT_NULL;
		if (tpbrt_materials_list_get(materials, element->as.named_with_params.name, &existing) == TPBRT_ERROR_NONE) {
			return TPBRT_ERROR_DUPLICATE_MATERIAL_NAME;
		}

	tpbrt_material_t mat;
	err = tpbrt_material_init_named(element->as.named_with_params.name, &element->as.named_with_params.params, textures,
									materials, &mat);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_scene_material_apply_settings(&mat, settings, current_state->current_color_space);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_material_handle_t mat_handle;
	err = tpbrt_materials_list_append(materials, &mat, &mat_handle);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_material_free(&mat); }
	return err;
}

/**
 * @brief Process named material directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param materials Materials list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_named_material(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
														  const tpbrt_element_t* const element,
														  const tpbrt_materials_list_t* const materials) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_materials_list_get_handle(materials, element->as.named_entity.name, &current_state->material_handle);
}

/**
 * @brief Process texture directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param textures Textures list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_texture(const tpbrt_state_t* const current_state,
												   tpbrt_transforms_list_builder_t* const transforms_list_builder,
												   const tpbrt_bool_t is_world_block, tpbrt_element_t* const element,
												   const tpbrt_load_settings_t* const settings,
												   tpbrt_textures_list_t* const textures) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || textures == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.texture.params, &current_state->texture_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_transform_handle_t transform;
	err = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_texture_t tex;
	err = tpbrt_texture_init(element->as.texture.name, element->as.texture.type_name, element->as.texture.class_name,
							 &element->as.texture.params, textures, transform, &tex);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_textures_list_contains(textures, tex.name, tex.type) == TPBRT_TRUE) {
			tpbrt_texture_free(&tex);
			return TPBRT_ERROR_DUPLICATE_TEXTURE_NAME;
		}
	tex.color_space = current_state->current_color_space;

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			err = tpbrt_texture_apply_spectrum_settings(&tex, settings, current_state->current_color_space);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_texture_free(&tex);
					return err;
				}
		}

	err = tpbrt_textures_list_append(textures, &tex);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_texture_free(&tex); }
	return err;
}

/**
 * @brief Process make named medium directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param medias Medias list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_make_named_medium(const tpbrt_state_t* const current_state,
															 tpbrt_transforms_list_builder_t* const transforms_list_builder,
															 tpbrt_element_t* const element,
															 const tpbrt_load_settings_t* const settings,
															 tpbrt_medias_list_t* const medias) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || medias == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	tpbrt_error_t err = tpbrt_params_list_extend_missing(&element->as.named_medium.params, &current_state->medium_params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_transform_handle_t transform;
	err = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (err != TPBRT_ERROR_NONE) { return err; }

	const tpbrt_media_t* existing = TPBRT_NULL;
		if (tpbrt_medias_list_get(medias, element->as.named_medium.name, &existing) == TPBRT_ERROR_NONE) {
			return TPBRT_ERROR_DUPLICATE_MEDIUM_NAME;
		}

	tpbrt_media_t media;
	err = tpbrt_media_init(element->as.named_medium.name, element->as.named_medium.type, &element->as.named_medium.params,
						   transform, &media);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			err = tpbrt_media_apply_spectrum_settings(&media, settings, current_state->current_color_space);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_media_free(&media);
					return err;
				}
		}

	err = tpbrt_medias_list_append(medias, &media);
		// the list takes ownership only on success
		if (err != TPBRT_ERROR_NONE) { tpbrt_media_free(&media); }
	return err;
}

/**
 * @brief Process medium interface directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param medias Medias list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_directive_medium_interface(tpbrt_state_t* const current_state,
															const tpbrt_element_t* const element,
															const tpbrt_medias_list_t* const medias) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(element->as.medium_interface.interior) == TPBRT_TRUE) {
			current_state->current_inside_medium = TPBRT_MEDIA_HANDLE_INVALID;
		}
		else {
			const tpbrt_error_t err =
			  tpbrt_medias_list_get_handle(medias, element->as.medium_interface.interior, &current_state->current_inside_medium);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}

		if (tpbrt_string_empty(element->as.medium_interface.exterior) == TPBRT_TRUE) {
			current_state->current_outside_medium = TPBRT_MEDIA_HANDLE_INVALID;
		}
		else {
			const tpbrt_error_t err =
			  tpbrt_medias_list_get_handle(medias, element->as.medium_interface.exterior, &current_state->current_outside_medium);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}

	return TPBRT_ERROR_NONE;
}

#pragma region RESOLVE_FILE_PATHS

/**
 * @brief Returns parameters list of the element or TPBRT_NULL if the directive has no parameters list.
 * @param element Parsed element.
 * @return Parameters list.
 * @ingroup scene-private
 */
static tpbrt_params_list_t* tpbrt_scene_element_params(tpbrt_element_t* const element) {
		switch (element->type) {
		case TPBRT_DIRECTIVE_CAMERA:
		case TPBRT_DIRECTIVE_SAMPLER:
		case TPBRT_DIRECTIVE_FILM:
		case TPBRT_DIRECTIVE_INTEGRATOR:
		case TPBRT_DIRECTIVE_ACCELERATOR:
		case TPBRT_DIRECTIVE_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_MATERIAL:
		case TPBRT_DIRECTIVE_PIXEL_FILTER:
		case TPBRT_DIRECTIVE_SHAPE:				  return &element->as.generic_with_params.params;
		case TPBRT_DIRECTIVE_ATTRIBUTE:			  return &element->as.attribute.params;
		case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: return &element->as.named_with_params.params;
		case TPBRT_DIRECTIVE_TEXTURE:			  return &element->as.texture.params;
		case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM:	  return &element->as.named_medium.params;
		default:								  return TPBRT_NULL;
		}
}

/**
 * @brief Checks if the parameter may hold an input file path (output files like Film "filename" are kept as written).
 * @param directive Directive of the parameter.
 * @param param Parameter.
 * @return TPBRT_TRUE if the parameter may hold a file path else TPBRT_FALSE.
 * @ingroup scene-private
 */
static tpbrt_bool_t tpbrt_scene_is_file_param(const tpbrt_directive_t directive, const tpbrt_param_t* const param) {
	static const tpbrt_string_t FileParams[] = { TPBRT_STRING_INIT("filename"), TPBRT_STRING_INIT("lensfile"),
												 TPBRT_STRING_INIT("normalmap"), TPBRT_STRING_INIT("aperture"),
												 TPBRT_STRING_INIT("msereferenceimage") };
	static const tpbrt_string_t FileName	 = TPBRT_STRING_INIT("filename");

		if (param->type == TPBRT_PARAM_TYPE_SPECTRUM) {
				// spectrum from a file is a single quoted string (a list of numbers are wavelengths)
				if (param->value_type == TPBRT_PARAM_VALUE_TYPE_STRING) { return TPBRT_TRUE; }
				if (param->value_type != TPBRT_PARAM_VALUE_TYPE_ARRAY) { return TPBRT_FALSE; }
				for (tpbrt_size_t i = 0u; i < param->value.size; ++i) {
					const tpbrt_char_t c = param->value.data[i];
						if (c != ' ' && c != '\t' && c != '\n' && c != '\r') { return c == '"' ? TPBRT_TRUE : TPBRT_FALSE; }
				}
			return TPBRT_FALSE;
		}

		if (param->type != TPBRT_PARAM_TYPE_STRING) { return TPBRT_FALSE; }
		// Film "filename" is the output image
		if (directive == TPBRT_DIRECTIVE_FILM && tpbrt_string_equals(param->name, FileName) == TPBRT_TRUE) { return TPBRT_FALSE; }

		for (tpbrt_size_t i = 0u; i < sizeof(FileParams) / sizeof(FileParams[0]); ++i) {
				if (tpbrt_string_equals(param->name, FileParams[i]) == TPBRT_TRUE) { return TPBRT_TRUE; }
		}
	return TPBRT_FALSE;
}

/**
 * @brief Escapes '\\' and '"' so the path can be stored as a raw parameter value (values are unescaped when read).
 * @param path Path to escape.
 * @param out_escaped Output escaped string (must be freed with tpbrt_string_free()).
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_escape_path(const tpbrt_string_t path, tpbrt_string_t* const out_escaped) {
	tpbrt_size_t size = path.size;
		for (tpbrt_size_t i = 0u; i < path.size; ++i) {
				if (path.data[i] == '\\' || path.data[i] == '"') { ++size; }
		}

	tpbrt_char_t* const buffer = tpbrt_malloc((size + 1u) * sizeof(tpbrt_char_t));
		if (buffer == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_size_t out = 0u;
		for (tpbrt_size_t i = 0u; i < path.size; ++i) {
				if (path.data[i] == '\\' || path.data[i] == '"') { buffer[out++] = '\\'; }
			buffer[out++] = path.data[i];
		}
	buffer[out]	 = '\0';
	*out_escaped = (tpbrt_string_t) { .data = buffer, .size = size };
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Replaces a relative file path in the parameter with an absolute one.
 * @param directive Directive of the parameter.
 * @param base_directory Absolute directory relative paths are resolved against.
 * @param includes Buffers kept alive until the end of loading (the new value is stored there).
 * @param param Parameter to change.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_resolve_param_path(const tpbrt_directive_t directive, const tpbrt_string_t base_directory,
													tpbrt_string_array_t* const includes, tpbrt_param_t* const param) {
	static const tpbrt_string_t Aperture = TPBRT_STRING_INIT("aperture");

		if (tpbrt_scene_is_file_param(directive, param) == TPBRT_FALSE) { return TPBRT_ERROR_NONE; }

	tpbrt_string_t value;
		// not a single string: left as it is, the directive reports the error
		if (tpbrt_param_as_string(param, &value) != TPBRT_ERROR_NONE) { return TPBRT_ERROR_NONE; }

	tpbrt_bool_t is_path = tpbrt_string_empty(value) == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
		// builtin names are not files
		if (is_path == TPBRT_TRUE && param->type == TPBRT_PARAM_TYPE_SPECTRUM) {
			tpbrt_spectrum_builtin_t builtin;
				if (tpbrt_spectrum_builtin_from_string(value, &builtin) == TPBRT_ERROR_NONE) { is_path = TPBRT_FALSE; }
		}
		if (is_path == TPBRT_TRUE && tpbrt_string_equals(param->name, Aperture) == TPBRT_TRUE) {
			tpbrt_camera_realistic_aperture_builtin_t builtin;
				if (tpbrt_camera_realistic_aperture_builtin_from_string(value, &builtin) == TPBRT_ERROR_NONE) {
					is_path = TPBRT_FALSE;
				}
		}
		if (is_path == TPBRT_FALSE) {
			tpbrt_string_free(&value);
			return TPBRT_ERROR_NONE;
		}

	tpbrt_string_t resolved;
	tpbrt_error_t err = tpbrt_path_resolve(base_directory, value, &resolved);
	tpbrt_string_free(&value);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_t escaped;
	err = tpbrt_scene_escape_path(resolved, &escaped);
	tpbrt_string_free(&resolved);
		if (err != TPBRT_ERROR_NONE) { return err; }

	err = tpbrt_scene_keep_buffer(includes, escaped);
		if (err != TPBRT_ERROR_NONE) {
			tpbrt_string_free(&escaped);
			return err;
		}

	// parameter values are views into buffers kept until the end of loading, so the new value lives as long as the old one
	param->value	  = escaped;
	param->value_type = TPBRT_PARAM_VALUE_TYPE_STRING;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Replaces relative file paths in all parameters of the element with absolute ones.
 * @param element Parsed element.
 * @param base_directory Absolute directory relative paths are resolved against.
 * @param includes Buffers kept alive until the end of loading.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_resolve_element_paths(tpbrt_element_t* const element, const tpbrt_string_t base_directory,
													   tpbrt_string_array_t* const includes) {
		if (element->type == TPBRT_DIRECTIVE_OPTION) {
			return tpbrt_scene_resolve_param_path(element->type, base_directory, includes, &element->as.option.param);
		}

	tpbrt_params_list_t* const params = tpbrt_scene_element_params(element);
		if (params == TPBRT_NULL) { return TPBRT_ERROR_NONE; }

		for (tpbrt_size_t i = 0u; i < params->count; ++i) {
			const tpbrt_error_t err = tpbrt_scene_resolve_param_path(element->type, base_directory, includes, &params->params[i]);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}
	return TPBRT_ERROR_NONE;
}

#pragma endregion

#pragma region SKIP

/**
 * @brief Checks if the directive is skipped because of TPBRT_LOAD_OPTION_FLAG_SKIP_* (its syntax is still checked by the
 * parser). NamedMaterial, ObjectBegin and ObjectEnd are handled by their own directives.
 * @param settings Load settings.
 * @param directive Directive.
 * @return TPBRT_TRUE if the directive has to be skipped else TPBRT_FALSE.
 * @ingroup scene-private
 */
static tpbrt_bool_t tpbrt_scene_is_skipped(const tpbrt_load_settings_t* const settings, const tpbrt_directive_t directive) {
		switch (directive) {
		case TPBRT_DIRECTIVE_MATERIAL:
		case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS);
		case TPBRT_DIRECTIVE_TEXTURE:			  return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES);
		case TPBRT_DIRECTIVE_LIGHT_SOURCE:
		case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE:	  return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS);
		case TPBRT_DIRECTIVE_SHAPE:
		case TPBRT_DIRECTIVE_OBJECT_INSTANCE:	  return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES);
		default:								  return TPBRT_FALSE;
		}
}

#pragma endregion

/**
 * @brief Process directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinates systems map.
 * @param transforms_list_builder Transforms list builder.
 * @param states States stack.
 * @param camera_create_info Camera create info.
 * @param camera_created Indicates if camera was already created.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param working_directory Current working directory path.
 * @param includes Includes array.
 * @param parsers Parsers array.
 * @param parsers_count Number of parsers.
 * @param settings Load settings.
 * @param out_scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_process_directive(
  tpbrt_state_t* const current_state, tpbrt_element_t* const element, tpbrt_coord_system_map_t* const named_coord_systems,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, tpbrt_states_stack_t* const states,
  tpbrt_camera_create_info_t* const camera_create_info, tpbrt_bool_t* const camera_created, tpbrt_bool_t* const is_world_block,
  const tpbrt_char_t* const working_directory, tpbrt_string_array_t* const includes,
  tpbrt_parser_t parsers[TPBRT_MAX_INCLUDE_DEPTH], tpbrt_size_t* const parsers_count, const tpbrt_load_settings_t* const settings,
  tpbrt_scene_t* out_scene) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || named_coord_systems == TPBRT_NULL ||
			transforms_list_builder == TPBRT_NULL || states == TPBRT_NULL || camera_create_info == TPBRT_NULL ||
			camera_created == TPBRT_NULL || is_world_block == TPBRT_NULL || working_directory == TPBRT_NULL ||
			includes == TPBRT_NULL || parsers == TPBRT_NULL || parsers_count == TPBRT_NULL || settings == TPBRT_NULL ||
			out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS) == TPBRT_TRUE) {
			const tpbrt_error_t err = tpbrt_scene_resolve_element_paths(element, settings->base_directory, includes);
				if (err != TPBRT_ERROR_NONE) { return err; }
		}

		if (tpbrt_scene_is_skipped(settings, element->type) == TPBRT_TRUE) { return TPBRT_ERROR_NONE; }

	// skipped textures: references to named textures become invalid handles
	tpbrt_textures_list_t* const textures =
	  tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES) == TPBRT_TRUE ? TPBRT_NULL : &out_scene->textures;

		switch (element->type) {
			case TPBRT_DIRECTIVE_IDENTITY: {
				return tpbrt_scene_directive_identity(current_state);
			}
			case TPBRT_DIRECTIVE_TRANSLATE: {
				return tpbrt_scene_directive_translate(current_state, element);
			}
			case TPBRT_DIRECTIVE_SCALE: {
				return tpbrt_scene_directive_scale(current_state, element);
			}
			case TPBRT_DIRECTIVE_ROTATE: {
				return tpbrt_scene_directive_rotate(current_state, element);
			}
			case TPBRT_DIRECTIVE_LOOK_AT: {
				return tpbrt_scene_directive_look_at(current_state, element);
			}
			case TPBRT_DIRECTIVE_COORDINATE_SYSTEM: {
				return tpbrt_scene_directive_coordintate_system(current_state, element, named_coord_systems);
			}
			case TPBRT_DIRECTIVE_COORD_SYS_TRANSFORM: {
				return tpbrt_scene_directive_coord_sys_transform(current_state, element, named_coord_systems);
			}
			case TPBRT_DIRECTIVE_TRANSFORM: {
				return tpbrt_scene_directive_transform(current_state, element);
			}
			case TPBRT_DIRECTIVE_CONCAT_TRANSFORM: {
				return tpbrt_scene_directive_concat_transform(current_state, element);
			}
			case TPBRT_DIRECTIVE_TRANSFORM_TIMES: {
				return tpbrt_scene_directive_transform_times(element, *is_world_block, out_scene);
			}
			case TPBRT_DIRECTIVE_ACTIVE_TRANSFORM: {
				return tpbrt_scene_directive_active_transform(current_state, element);
			}

			case TPBRT_DIRECTIVE_INCLUDE: {
				return tpbrt_scene_directive_include(working_directory, includes, parsers, parsers_count, element);
			}
			case TPBRT_DIRECTIVE_IMPORT: {
				return tpbrt_scene_directive_import(working_directory, includes, parsers, parsers_count, element);
			}

			case TPBRT_DIRECTIVE_OPTION: {
				return tpbrt_scene_directive_option(&out_scene->options, *is_world_block, element);
			}

			case TPBRT_DIRECTIVE_CAMERA: {
				return tpbrt_scene_directive_camera(current_state, transforms_list_builder, camera_create_info, *is_world_block,
													element, named_coord_systems);
			}
			case TPBRT_DIRECTIVE_SAMPLER: {
				return tpbrt_scene_directive_sampler(*is_world_block, element, &out_scene->sampler);
			}
			case TPBRT_DIRECTIVE_COLOR_SPACE: {
				return tpbrt_scene_directive_color_space(current_state, element);
			}
			case TPBRT_DIRECTIVE_FILM: {
				return tpbrt_scene_directive_film(*is_world_block, element, &out_scene->film);
			}
			case TPBRT_DIRECTIVE_PIXEL_FILTER: {
				return tpbrt_scene_directive_pixel_filter(*is_world_block, element, &out_scene->filter);
			}
			case TPBRT_DIRECTIVE_INTEGRATOR: {
				return tpbrt_scene_directive_integrator(*is_world_block, element, &out_scene->integrator);
			}
			case TPBRT_DIRECTIVE_ACCELERATOR: {
				return tpbrt_scene_directive_accelerator(*is_world_block, element, &out_scene->accelerator);
			}

			case TPBRT_DIRECTIVE_WORLD_BEGIN: {
				return tpbrt_scene_directive_world_begin(current_state, camera_create_info, transforms_list_builder,
														 is_world_block, camera_created, out_scene);
			}
			case TPBRT_DIRECTIVE_TRANSFORM_BEGIN: {
				return tpbrt_scene_directive_transform_begin(current_state, states);
			}
			case TPBRT_DIRECTIVE_ATTRIBUTE_BEGIN: {
				return tpbrt_scene_directive_attribute_begin(current_state, states);
			}
			case TPBRT_DIRECTIVE_TRANSFORM_END: {
				return tpbrt_scene_directive_transform_end(current_state, states);
			}
			case TPBRT_DIRECTIVE_ATTRIBUTE_END: {
				return tpbrt_scene_directive_attribute_end(current_state, states);
			}
			case TPBRT_DIRECTIVE_ATTRIBUTE: {
				return tpbrt_scene_directive_attribute(current_state, element);
			}

			case TPBRT_DIRECTIVE_REVERSE_ORIENTATION: {
				return tpbrt_scene_directive_reverse_orientation(current_state);
			}

			case TPBRT_DIRECTIVE_SHAPE: {
				return tpbrt_scene_directive_shape(current_state, *is_world_block, transforms_list_builder, element, textures,
												   settings, out_scene);
			}
			case TPBRT_DIRECTIVE_OBJECT_BEGIN: {
				return tpbrt_scene_directive_object_begin(current_state, *is_world_block, element, states);
			}
			case TPBRT_DIRECTIVE_OBJECT_END: {
				// skipped shapes: the object is only a scope (ObjectBegin still behaves like AttributeBegin)
				return tpbrt_scene_directive_object_end(
				  current_state, *is_world_block, states,
				  tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES) == TPBRT_TRUE ? TPBRT_NULL :
																										&out_scene->objects);
			}
			case TPBRT_DIRECTIVE_OBJECT_INSTANCE: {
				return tpbrt_scene_directive_object_instance(current_state, transforms_list_builder, *is_world_block, element,
															 out_scene);
			}

			case TPBRT_DIRECTIVE_LIGHT_SOURCE: {
				return tpbrt_scene_directive_light_source(current_state, transforms_list_builder, *is_world_block, element,
														  settings, &out_scene->lights);
			}
			case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE: {
				return tpbrt_scene_directive_area_light_source(current_state, *is_world_block, element, settings,
															   &out_scene->lights);
			}

			case TPBRT_DIRECTIVE_MATERIAL: {
				return tpbrt_scene_directive_material(current_state, *is_world_block, element, textures, settings,
													  &out_scene->materials);
			}
			case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: {
				return tpbrt_scene_directive_make_named_material(current_state, *is_world_block, element, textures, settings,
																 &out_scene->materials);
			}
			case TPBRT_DIRECTIVE_NAMED_MATERIAL: {
					// skipped materials: shapes get an invalid material handle
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS) == TPBRT_TRUE) {
						current_state->material_handle = TPBRT_MATERIAL_HANDLE_INVALID;
						return *is_world_block == TPBRT_TRUE ? TPBRT_ERROR_NONE : TPBRT_ERROR_UNEXPECTED_TOKEN;
					}
				return tpbrt_scene_directive_named_material(current_state, *is_world_block, element, &out_scene->materials);
			}

			case TPBRT_DIRECTIVE_TEXTURE: {
				return tpbrt_scene_directive_texture(current_state, transforms_list_builder, *is_world_block, element, settings,
													 &out_scene->textures);
			}

			case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM: {
				return tpbrt_scene_directive_make_named_medium(current_state, transforms_list_builder, element, settings,
															   &out_scene->medias);
			}
			case TPBRT_DIRECTIVE_MEDIUM_INTERFACE: {
				return tpbrt_scene_directive_medium_interface(current_state, element, &out_scene->medias);
			}
			default: {
				return TPBRT_ERROR_INVALID_DIRECTIVE;
			}
		}
}

/**
 * @brief Shrinks scene data to minimum.
 * @param scene Output scene data.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_shrink_to_fit(tpbrt_scene_t* const scene) {
	tpbrt_shapes_list_shrink_to_fit(&scene->shapes);
	tpbrt_objects_instances_list_shrink_to_fit(&scene->instances);
	tpbrt_lights_list_shrink_to_fit(&scene->lights);
		for (tpbrt_size_t i = 0u; i < scene->objects.count; ++i) {
			tpbrt_shapes_list_shrink_to_fit(&scene->objects.objects[i].children);
		}

	tpbrt_error_t err = tpbrt_materials_list_shrink_to_fit(&scene->materials);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_textures_list_shrink_to_fit(&scene->textures);
		if (err != TPBRT_ERROR_NONE) { return err; }
	err = tpbrt_medias_list_shrink_to_fit(&scene->medias);
		if (err != TPBRT_ERROR_NONE) { return err; }
	return tpbrt_objects_list_shrink_to_fit(&scene->objects);
}

/**
 * @brief Finishes a parsed scene: the camera (when the scene has no WorldBegin), the options working on the whole scene
 * (instances, final transforms), compact lists and at last the images, so their index arrays follow the final lists.
 * @param settings Load settings.
 * @param camera_create_info Camera data.
 * @param camera_created TPBRT_TRUE if the camera was already created at WorldBegin.
 * @param transforms_list_builder Transforms list builder.
 * @param scene Scene.
 * @return Error code.
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_finish(const tpbrt_load_settings_t* const settings,
										tpbrt_camera_create_info_t* const camera_create_info, const tpbrt_bool_t camera_created,
										tpbrt_transforms_list_builder_t* const transforms_list_builder,
										tpbrt_scene_t* const scene) {
	tpbrt_error_t err = camera_created == TPBRT_FALSE ?
						  tpbrt_scene_create_camera(camera_create_info, transforms_list_builder, scene) :
						  TPBRT_ERROR_NONE;
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_load_settings_apply_to_scene(settings, transforms_list_builder, scene); }
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_scene_shrink_to_fit(scene); }
		if (err == TPBRT_ERROR_NONE && tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) == TPBRT_TRUE) {
			err = tpbrt_scene_load_images(settings, scene);
		}
		// after the images: image maps are sampled from them
		if (err == TPBRT_ERROR_NONE && tpbrt_load_settings_wants_texture_images(settings) == TPBRT_TRUE) {
			err = tpbrt_scene_make_texture_images(settings, scene);
		}
	return err;
}

static tpbrt_error_t tpbrt_scene_load(const tpbrt_char_t* data, const tpbrt_char_t* working_directory,
									  const tpbrt_load_settings_t* settings, tpbrt_scene_t* out_scene);

tpbrt_error_t tpbrt_scene_load_from_memory(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
										   tpbrt_scene_t* const out_scene) {
	return tpbrt_scene_load_from_memory_ex(data, working_directory, TPBRT_NULL, out_scene);
}

tpbrt_error_t tpbrt_scene_load_from_memory_ex(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
											  const tpbrt_load_options_t* const options, tpbrt_scene_t* const out_scene) {
		if (data == TPBRT_NULL || working_directory == TPBRT_NULL || out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	const tpbrt_scene_source_t source = { TPBRT_NULL, data, working_directory };
	return tpbrt_scene_load_source(&source, options, out_scene);
}

/**
 * @brief Loads a scene: the options are resolved and validated once, the scene gets its internal data (with its
 * allocator) first and everything else is allocated inside the memory scope of that allocator.
 * @param source File or string.
 * @param options Load options or TPBRT_NULL.
 * @param out_scene Output scene.
 * @return Error code. If not TPBRT_ERROR_NONE then out_scene is not initialized.
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_load_source(const tpbrt_scene_source_t* const source, const tpbrt_load_options_t* const options,
											 tpbrt_scene_t* const out_scene) {
	tpbrt_load_settings_t settings;
	tpbrt_error_t err = tpbrt_load_settings_init(options, &settings);
		if (err != TPBRT_ERROR_NONE) { return err; }

	// every block of the scene belongs to the copy of the allocator kept by the scene, so freeing works without the
	// options and without the internal data (each block knows its allocator)
	memset(out_scene, 0, sizeof(tpbrt_scene_t));
	tpbrt_scene_internal_t* const internal = tpbrt_malloc_allocator_owner(
	  settings.has_allocator == TPBRT_TRUE ? &settings.allocator : TPBRT_NULL, sizeof(tpbrt_scene_internal_t));
		if (internal == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	internal->has_allocator = settings.has_allocator;
	out_scene->internal		= internal;

	tpbrt_memory_scope_t scope;
	tpbrt_memory_scope_begin(internal->has_allocator == TPBRT_TRUE ? &internal->allocator : TPBRT_NULL, &scope);
	err = source->filepath != TPBRT_NULL ? tpbrt_scene_load_file(source->filepath, &settings, out_scene) :
										   tpbrt_scene_load_memory(source->data, source->working_directory, &settings, out_scene);
	tpbrt_memory_scope_end(&scope);

	// the temporary data is freed already, so the scene (and its allocator last) can go
		if (err != TPBRT_ERROR_NONE) { tpbrt_scene_free(out_scene); }
	return err;
}

/**
 * @brief Loads a scene string inside the memory scope of the scene.
 * @param data Scene string (must end with '\0').
 * @param working_directory Directory used by Include and Import.
 * @param settings Load settings (the base directory is set here).
 * @param out_scene Output scene (zeroed, with its internal data).
 * @return Error code.
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_load_memory(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
											 tpbrt_load_settings_t* const settings, tpbrt_scene_t* const out_scene) {
	// file paths are resolved against the absolute working directory (the directory of the main file, like Include)
	tpbrt_error_t err			  = TPBRT_ERROR_NONE;
	tpbrt_string_t base_directory = TPBRT_EMPTY_STRING;
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES) == TPBRT_TRUE) {
			err						 = tpbrt_path_absolute_directory(working_directory, &base_directory);
			settings->base_directory = base_directory;
		}

		if (err == TPBRT_ERROR_NONE) { err = tpbrt_scene_load(data, working_directory, settings, out_scene); }
	tpbrt_string_free(&base_directory);
	settings->base_directory = TPBRT_EMPTY_STRING;
	return err;
}

/**
 * @brief Loads scene from memory with resolved load settings.
 * @param data Scene string (must end with '\0').
 * @param working_directory Directory used by Include and Import.
 * @param settings Load settings.
 * @param out_scene Output scene (zeroed, with its internal data), freed by the caller on error.
 * @return Error code.
 * @ingroup scene-private
 */
static tpbrt_error_t tpbrt_scene_load(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
									  const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const out_scene) {
	tpbrt_error_t err = tpbrt_scene_init_defaults(out_scene);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_camera_create_info_t camera_create_info;
	tpbrt_bool_t camera_created = TPBRT_FALSE;
	err							= tpbrt_camera_create_info_init_default(&camera_create_info);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_t file_view;
	err = tpbrt_string_from_cstr(data, &file_view);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_state_t current_state;
	err = tpbrt_state_init(&current_state);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_states_stack_t states;
	err = tpbrt_states_stack_init(&states);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_coord_system_map_t named_coord_systems;
	err = tpbrt_coord_system_map_init(&named_coord_systems);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_transforms_list_builder_t transforms_list_builder;
	err = tpbrt_transforms_list_builder_init(&transforms_list_builder, &out_scene->transforms);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_parser_t parsers[TPBRT_MAX_INCLUDE_DEPTH];
	tpbrt_size_t parsers_count = 1u;
	err						   = tpbrt_parser_init(&parsers[0], file_view);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_array_t includes = TPBRT_EMPTY_STRING_ARRAY;

	tpbrt_bool_t is_world_block	  = TPBRT_FALSE;
	tpbrt_error_t last_error	  = TPBRT_ERROR_NONE;

		while (parsers_count > 0u) {
			tpbrt_element_t element;
			// parsers of included files are created by Include, so the flags are set on the current one
			parsers[parsers_count - 1u].ignore_unknown_directives =
			  tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES);
			parsers[parsers_count - 1u].ignore_unknown_parameters =
			  tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS);
			err = tpbrt_parser_next(&parsers[parsers_count - 1u], &element);

				if (err == TPBRT_ERROR_END_OF_FILE) {
					--parsers_count;
					continue;
				}

				if (err != TPBRT_ERROR_NONE) {
					last_error = err;
					break;
				}

			err = tpbrt_scene_process_directive(&current_state, &element, &named_coord_systems, &transforms_list_builder, &states,
												&camera_create_info, &camera_created, &is_world_block, working_directory,
												&includes, parsers, &parsers_count, settings, out_scene);

				if (err != TPBRT_ERROR_NONE) { last_error = err; }

			tpbrt_element_free(&element);
				if (last_error != TPBRT_ERROR_NONE) { break; }
		}

		if (last_error == TPBRT_ERROR_NONE) {
			last_error = tpbrt_scene_finish(settings, &camera_create_info, camera_created, &transforms_list_builder, out_scene);
		}
	tpbrt_camera_create_info_free(&camera_create_info);

		if (current_state.active_object != TPBRT_NULL) {
			tpbrt_object_free(current_state.active_object);
			tpbrt_free(current_state.active_object);
		}

	tpbrt_string_array_free(&includes);
	tpbrt_transforms_list_builder_finish(&transforms_list_builder);
	tpbrt_state_free(&current_state);
	tpbrt_states_stack_free(&states);
	tpbrt_coord_system_map_free(&named_coord_systems);

	return last_error;
}

void tpbrt_scene_free(tpbrt_scene_t* scene) {
		if (scene == TPBRT_NULL) { return; }

	// every block goes back to its own allocator, so no memory scope is needed here
	tpbrt_options_free(&scene->options);

	tpbrt_camera_free(&scene->camera);
	tpbrt_film_free(&scene->film);

	tpbrt_textures_list_free(&scene->textures);
	tpbrt_materials_list_free(&scene->materials);
	tpbrt_lights_list_free(&scene->lights);
	tpbrt_medias_list_free(&scene->medias);
	tpbrt_objects_list_free(&scene->objects);
	tpbrt_objects_instances_list_free(&scene->instances);
	tpbrt_transforms_list_free(&scene->transforms);

	tpbrt_shapes_list_free(&scene->shapes);

	tpbrt_scene_extensions_free(scene);
	// last: the allocator of the other blocks lives in it
	tpbrt_free(scene->internal);
	memset(scene, 0, sizeof(tpbrt_scene_t));
}
