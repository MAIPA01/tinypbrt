#include <tinypbrt/pch.h>

#include <tinypbrt/detail/scene.h>

#include <tinypbrt/detail/accelerator_internal.h>
#include <tinypbrt/detail/camera_internal.h>
#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/coord_internal.h>
#include <tinypbrt/detail/film_internal.h>
#include <tinypbrt/detail/filter_internal.h>
#include <tinypbrt/detail/gzip_internal.h>
#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/integrator_internal.h>
#include <tinypbrt/detail/light_internal.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/material_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/media_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/object_instance_internal.h>
#include <tinypbrt/detail/object_internal.h>
#include <tinypbrt/detail/options_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/parser_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/sampler_internal.h>
#include <tinypbrt/detail/scene_internal.h>
#include <tinypbrt/detail/shape_internal.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>
#include <tinypbrt/detail/state_internal.h>
#include <tinypbrt/detail/texture_image_internal.h>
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
 * @brief Open scene file: the main one, or a file of Include or Import.
 * @ingroup scene-private
 */
typedef struct tpbrt_scene_file_t {
	/// @brief Parser of the file.
	tpbrt_parser_t parser;
	/// @brief Named coordinate systems of the file with Import (the imported file has its own ones).
	tpbrt_coord_system_map_t importer_coord_systems;
	/// @brief TPBRT_TRUE for a file of Import.
	tpbrt_bool_t is_import;
} tpbrt_scene_file_t;

/**
 * @brief Names used before their definition. Handles of the scene keep the position of the name counted down from the
 * highest index until the end of the scene, when every name is defined (like in pbrt-v4).
 * @ingroup scene-private
 */
typedef struct tpbrt_scene_pending_names_t {
	/// @brief Names (views on the buffers of the loader).
	tpbrt_string_t* names;
	/// @brief Number of names.
	tpbrt_size_t count;
} tpbrt_scene_pending_names_t;

/**
 * @brief Adds a name used before its definition.
 * @param pending Pending names.
 * @param name Name.
 * @param out_idx Output index for the handle.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_add_pending_name(tpbrt_scene_pending_names_t* const pending, const tpbrt_string_t name,
  tpbrt_idx_t* const out_idx) {
	tpbrt_string_t* const names = tpbrt_array_reserve_append(pending->names, pending->count, sizeof(tpbrt_string_t));
		if (names == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	names[pending->count] = name;
	pending->names		  = names;
	++pending->count;
	*out_idx = TPBRT_IDX_INVALID - (tpbrt_idx_t)pending->count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Finds the name of an index made by tpbrt_scene_add_pending_name().
 * @param pending Pending names.
 * @param idx Index of a handle.
 * @return Name or TPBRT_NULL for an index of an element (also for the invalid one).
 * @ingroup scene-private
 */
static const tpbrt_string_t* tpbrt_scene_pending_name(const tpbrt_scene_pending_names_t* const pending, const tpbrt_idx_t idx) {
	const tpbrt_size_t position = TPBRT_IDX_INVALID - idx;
	return position > 0u && position <= pending->count ? &pending->names[position - 1u] : TPBRT_NULL;
}

/**
 * @brief Material of the list created at the end of the scene, when every texture and material it uses is defined.
 * @ingroup scene-private
 */
typedef struct tpbrt_scene_pending_material_t {
	/// @brief Name of MakeNamedMaterial (empty for Material).
	tpbrt_string_t name;
	/// @brief Type of Material (empty for MakeNamedMaterial, whose type is a parameter).
	tpbrt_string_t type;
	/// @brief Parameters.
	tpbrt_params_list_t params;
	/// @brief Color space of the parameters.
	tpbrt_color_space_t color_space;
} tpbrt_scene_pending_material_t;

/**
 * @brief Data used while a scene is loaded.
 * @ingroup scene-private
 */
typedef struct tpbrt_scene_loader_t {
	/// @brief Load settings.
	const tpbrt_load_settings_t* settings;
	/// @brief Directory of the main file (used by Include and Import).
	const tpbrt_char_t* working_directory;
	/// @brief Loaded scene.
	tpbrt_scene_t* scene;
	/// @brief Current state.
	tpbrt_state_t state;
	/// @brief States of the open blocks.
	tpbrt_states_stack_t states;
	/// @brief Named coordinate systems.
	tpbrt_coord_system_map_t coord_systems;
	/// @brief Builder of the transforms of the scene.
	tpbrt_transforms_list_builder_t transforms;
	/// @brief Data of the camera (created at WorldBegin).
	tpbrt_camera_create_info_t camera;
	/// @brief Open files, the last one is parsed.
	tpbrt_scene_file_t files[TPBRT_MAX_INCLUDE_DEPTH];
	/// @brief Number of open files.
	tpbrt_size_t files_count;
	/// @brief Buffers the parsed strings point to.
	tpbrt_string_array_t buffers;
	/// @brief Names used before their definition.
	tpbrt_scene_pending_names_t pending;
	/// @brief Data of every material of the scene (in the order of its list).
	tpbrt_scene_pending_material_t* materials;
	/// @brief TPBRT_TRUE after WorldBegin.
	tpbrt_bool_t is_world_block;
	/// @brief TPBRT_TRUE when the last Sampler has its own seed.
	tpbrt_bool_t sampler_has_seed;
	/// @brief TPBRT_TRUE when the last Integrator has its own seed.
	tpbrt_bool_t integrator_has_seed;
} tpbrt_scene_loader_t;

/**
 * @brief Resolves include path from relative to full.
 * @param working_directory Current working directory.
 * @param path Path to include file.
 * @param out Output path.
 * @param out_size Output path size.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_resolve_include_path(const tpbrt_char_t* const working_directory, const tpbrt_string_t path,
  tpbrt_char_t* const out, const tpbrt_size_t out_size) {
	const tpbrt_bool_t is_absolute =
	  path.size > 0u && (path.data[0] == '/' || path.data[0] == '\\' || (path.size > 1u && path.data[1] == ':')) ? TPBRT_TRUE :
																												   TPBRT_FALSE;
	const tpbrt_size_t dir_len = (is_absolute == TPBRT_TRUE || working_directory == TPBRT_NULL) ? 0u : strlen(working_directory);
		if (dir_len + 1u + path.size + 1u > out_size) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_size_t pos = 0u;
		if (dir_len > 0u) {
			const tpbrt_result_t res = tpbrt_copy_chars(out, out_size, working_directory, dir_len);
				if (res != TPBRT_SUCCESS) { return res; }

			pos		   = dir_len;
			out[pos++] = '/';
		}
	return tpbrt_copy_chars(out + pos, out_size - (pos * sizeof(tpbrt_char_t)), path.data, path.size);
}

/**
 * @brief Adds buffer to includes array.
 * @param includes Included paths.
 * @param buffer Path buffer.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_keep_buffer(tpbrt_string_array_t* const includes, const tpbrt_string_t buffer) {
	tpbrt_string_t* const tmp = tpbrt_realloc(includes->data, (includes->count + 1u) * sizeof(tpbrt_string_t));
		if (tmp == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	includes->data					  = tmp;
	includes->data[includes->count++] = buffer;
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads a scene file, the ones with the extension ".gz" are decompressed.
 * @param path Path to the file.
 * @param out_data Output contents (end with '\0', must be freed with tpbrt_string_free()).
 * @return Result code (possible errors TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_GZIP,
 * TPBRT_ERROR_FEATURE_DISABLED for a ".gz" file without TINYPBRT_ENABLE_LOAD_GZIP).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_read_file(const tpbrt_char_t* const path, tpbrt_string_t* const out_data) {
	tpbrt_string_t file;
	tpbrt_result_t res = tpbrt_file_read(path, &file);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t length		 = strlen(path);
	const tpbrt_char_t* const ending = path + (length < 3u ? length : length - 3u);
		if (ending[0] != '.' || (ending[1] != 'g' && ending[1] != 'G') || (ending[2] != 'z' && ending[2] != 'Z')) {
			*out_data = file;
			return TPBRT_SUCCESS;
		}

#if defined(TPBRT_LOAD_GZIP)
	res = tpbrt_gzip_decompress(file, out_data);
#else
	res = TPBRT_ERROR_FEATURE_DISABLED;
#endif
	tpbrt_string_free(&file);
	return res;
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

static tpbrt_result_t tpbrt_scene_load_source(const tpbrt_scene_source_t* source, const tpbrt_load_options_t* options,
  tpbrt_scene_t* out_scene);

tpbrt_result_t tpbrt_scene_load_from_file(const tpbrt_char_t* const filepath, tpbrt_scene_t* const out_scene) {
	return tpbrt_scene_load_from_file_ex(filepath, TPBRT_NULL, out_scene);
}

tpbrt_result_t tpbrt_scene_load_from_file_ex(const tpbrt_char_t* const filepath, const tpbrt_load_options_t* const options,
  tpbrt_scene_t* const out_scene) {
		if (filepath == TPBRT_NULL || out_scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_scene_source_t source = { filepath, TPBRT_NULL, TPBRT_NULL };
	return tpbrt_scene_load_source(&source, options, out_scene);
}

static tpbrt_result_t tpbrt_scene_load_memory(const tpbrt_char_t* data, const tpbrt_char_t* working_directory,
  tpbrt_load_settings_t* settings, tpbrt_scene_t* out_scene);

/**
 * @brief Reads the scene file and loads it, the working directory is the directory of the file.
 * @param filepath Path to the scene file.
 * @param settings Load settings.
 * @param out_scene Output scene (zeroed, with its internal data).
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_load_file(const tpbrt_char_t* const filepath, tpbrt_load_settings_t* const settings,
  tpbrt_scene_t* const out_scene) {
	tpbrt_string_t file_data;
	tpbrt_result_t res = tpbrt_scene_read_file(filepath, &file_data);
		if (res != TPBRT_SUCCESS) { return res; }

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
					res =
					  tpbrt_copy_chars(working_directory, WORKING_DIRECTORY_MAX_LENGTH * sizeof(tpbrt_char_t), filepath, dir_len);
						if (res != TPBRT_SUCCESS) {
							tpbrt_string_free(&file_data);
							return res;
						}
				}
		}

	res = tpbrt_scene_load_memory(file_data.data, working_directory, settings, out_scene);
	tpbrt_string_free(&file_data);

	return res;
}

/**
 * @brief Creates camera.
 * @param info Camera create info.
 * @param transforms_list_builder Transforms list builder.
 * @param scene Current loading scene.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_create_camera(tpbrt_camera_create_info_t* const info,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, tpbrt_scene_t* const scene) {
		if (info->camera_transform.start_transform.transform_idx == TPBRT_TRANSFORM_IDX_INVALID) {
			tpbrt_mat4_animated_t identity;
			tpbrt_mat4_identity(&identity.start);
			tpbrt_mat4_identity(&identity.end);
			const tpbrt_result_t res =
			  tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &identity, &info->camera_transform);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	tpbrt_camera_free(&scene->camera);
	return tpbrt_camera_init(info, &scene->film, &scene->camera);
}

/**
 * @brief Initializes default scene values.
 * @param out_scene Output scene data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_init_defaults(tpbrt_scene_t* const out_scene) {
	out_scene->start_time = 0.0f;
	out_scene->end_time	  = 1.0f;

	tpbrt_result_t res	  = tpbrt_options_init(&out_scene->options);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_textures_list_init(&out_scene->textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_materials_list_init(&out_scene->materials);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_lights_list_init(&out_scene->lights);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_medias_list_init(&out_scene->medias);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_objects_list_init(&out_scene->objects);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_objects_instances_list_init(&out_scene->instances);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_accelerator_init_default(&out_scene->accelerator);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_integrator_init_default(&out_scene->integrator);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_sampler_init_default(&out_scene->sampler);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_film_init_default(&out_scene->film);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_filter_init_default(&out_scene->filter);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_shapes_list_init(&out_scene->shapes);
}

/**
 * @brief Set current transform matrix.
 * @param current_state Current state.
 * @param transform Transform to set.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_ctm_set(tpbrt_state_t* const current_state, const tpbrt_mat4_t* const transform) {
		if (current_state == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_START_TIME) {
			current_state->ctm.start = *transform;
		}

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_END_TIME) {
			current_state->ctm.end = *transform;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Multiply current transform matrix.
 * @param current_state Current state.
 * @param transform Transform to multiply.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_ctm_multiply(tpbrt_state_t* const current_state, const tpbrt_mat4_t* const transform) {
		if (current_state == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t product;

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_START_TIME) {
			tpbrt_mat4_multiply(&product, &current_state->ctm.start, transform);
			current_state->ctm.start = product;
		}

		if (current_state->active_ctm == TPBRT_ACTIVE_CTM_ALL || current_state->active_ctm == TPBRT_ACTIVE_CTM_END_TIME) {
			tpbrt_mat4_multiply(&product, &current_state->ctm.end, transform);
			current_state->ctm.end = product;
		}

	return TPBRT_SUCCESS;
}

/**
 * @brief Process identity directive.
 * @param current_state Current state.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_identity(tpbrt_state_t* const current_state) {
		if (current_state == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t identity;
	tpbrt_mat4_identity(&identity);

	return tpbrt_scene_ctm_set(current_state, &identity);
}

/**
 * @brief Process translate directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_translate(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t translation;
	tpbrt_mat4_from_translation(&translation, element->as.vector3.v);

	return tpbrt_scene_ctm_multiply(current_state, &translation);
}

/**
 * @brief Process scale directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_scale(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t scale;
	tpbrt_mat4_from_scale(&scale, element->as.vector3.v);

	return tpbrt_scene_ctm_multiply(current_state, &scale);
}

/**
 * @brief Process rotate directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_rotate(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t rotation;
	tpbrt_mat4_from_axis_angle(&rotation, element->as.rotate.v, element->as.rotate.angle);

	return tpbrt_scene_ctm_multiply(current_state, &rotation);
}

/**
 * @brief Process look at directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_PARAM_VALUE).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_look_at(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	// the viewing direction and "up" have to give a plane (like in pbrt-v4)
	const tpbrt_vec3_t dir	 = tpbrt_vec3_normalize(tpbrt_vec3_subtract(element->as.look_at.look_at, element->as.look_at.eye));
	const tpbrt_vec3_t right = tpbrt_vec3_cross(tpbrt_vec3_normalize(element->as.look_at.up), dir);
		if (!(tpbrt_vec3_dot(right, right) > 0.0f)) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }

	tpbrt_mat4_t look_at;
	tpbrt_mat4_look_at_lh(&look_at, element->as.look_at.eye, element->as.look_at.look_at, element->as.look_at.up);

	return tpbrt_scene_ctm_multiply(current_state, &look_at);
}

/**
 * @brief Process coordinate system directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinate systems map.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_coordintate_system(const tpbrt_state_t* const current_state,
  const tpbrt_element_t* const element, tpbrt_coord_system_map_t* const named_coord_systems) {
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
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_coord_sys_transform(tpbrt_state_t* const current_state,
  const tpbrt_element_t* const element, const tpbrt_coord_system_map_t* const named_coord_systems) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || named_coord_systems == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	// both transforms, also after ActiveTransform (like in pbrt-v4), an unknown name changes nothing
	(void)tpbrt_coord_system_map_get(named_coord_systems, element->as.named_entity.name, &current_state->ctm);
	return TPBRT_SUCCESS;
}

/**
 * @brief Process transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_transform(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_mat4_t transform;
	tpbrt_mat4_transpose(&transform, &element->as.transform.m);

	return tpbrt_scene_ctm_set(current_state, &transform);
}

/**
 * @brief Process concat transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_concat_transform(tpbrt_state_t* const current_state,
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
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_transform_times(const tpbrt_element_t* const element,
  const tpbrt_bool_t is_world_block, tpbrt_scene_t* const out_scene) {
		if (element == TPBRT_NULL || out_scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	out_scene->start_time = element->as.transform_times.start;
	out_scene->end_time	  = element->as.transform_times.end;
	return TPBRT_SUCCESS;
}

/**
 * @brief Process active transform directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_active_transform(tpbrt_state_t* const current_state,
  const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t START_TIME_STR = TPBRT_STRING_INIT("StartTime");
	static const tpbrt_string_t END_TIME_STR   = TPBRT_STRING_INIT("EndTime");
	static const tpbrt_string_t ALL_STR		   = TPBRT_STRING_INIT("All");

		if (tpbrt_string_equals(element->as.single_string.type_name, START_TIME_STR)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_START_TIME;
			return TPBRT_SUCCESS;
		}

		if (tpbrt_string_equals(element->as.single_string.type_name, END_TIME_STR)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_END_TIME;
			return TPBRT_SUCCESS;
		}

		if (tpbrt_string_equals(element->as.single_string.type_name, ALL_STR)) {
			current_state->active_ctm = TPBRT_ACTIVE_CTM_ALL;
			return TPBRT_SUCCESS;
		}

	return TPBRT_ERROR_UNEXPECTED_TOKEN;
}

/**
 * @brief Process include directive: opens the file.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INCLUDES_STACK_OVERFLOW, TPBRT_ERROR_FILE_NOT_FOUND,
 * TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_include(tpbrt_scene_loader_t* const loader, const tpbrt_element_t* const element) {
		if (loader->files_count >= TPBRT_MAX_INCLUDE_DEPTH) { return TPBRT_ERROR_INCLUDES_STACK_OVERFLOW; }

	enum { MAX_PATH_LENGTH = 4096 };

	tpbrt_char_t path[MAX_PATH_LENGTH];
	tpbrt_result_t res =
	  tpbrt_resolve_include_path(loader->working_directory, element->as.include_import.path, path, MAX_PATH_LENGTH);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t file_data;
	res = tpbrt_scene_read_file(path, &file_data);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_scene_keep_buffer(&loader->buffers, file_data);
		if (res != TPBRT_SUCCESS) {
			tpbrt_string_free(&file_data);
			return res;
		}

	tpbrt_scene_file_t* const file = &loader->files[loader->files_count];
	file->is_import				   = TPBRT_FALSE;
	res							   = tpbrt_parser_init(&file->parser, file_data);
		if (res != TPBRT_SUCCESS) { return res; }
	++loader->files_count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Pushes a copy of the current state on the states stack.
 * @param current_state Current state.
 * @param type Type of the opened block.
 * @param states States stack.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_push_state(const tpbrt_state_t* const current_state, const tpbrt_state_type_t type,
  tpbrt_states_stack_t* const states) {
	tpbrt_state_t cloned;
	tpbrt_result_t res = tpbrt_state_clone(&cloned, current_state);
		if (res != TPBRT_SUCCESS) { return res; }

	cloned.type = type;
	res			= tpbrt_states_stack_push(states, &cloned);
		if (res != TPBRT_SUCCESS) { tpbrt_state_free(&cloned); }
	return res;
}

/**
 * @brief Process import directive: the file starts with a copy of the current state and without named coordinate systems, its
 * changes of both end with it (like in pbrt-v4, where it is parsed in parallel).
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_TOKEN before WorldBegin and the ones of Include).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_import(tpbrt_scene_loader_t* const loader, const tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_result_t res = tpbrt_scene_directive_include(loader, element);
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_push_state(&loader->state, TPBRT_STATE_TYPE_IMPORT, &loader->states); }
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_scene_file_t* const file = &loader->files[loader->files_count - 1u];
	file->is_import				   = TPBRT_TRUE;
	file->importer_coord_systems   = loader->coord_systems;
	return tpbrt_coord_system_map_init(&loader->coord_systems);
}

/**
 * @brief Closes the current file, the end of an imported one restores the state and the named coordinate systems.
 * @param loader Loader data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_END_OF_FILE for a block opened in an imported file).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_end_file(tpbrt_scene_loader_t* const loader) {
	const tpbrt_scene_file_t* const file = &loader->files[loader->files_count - 1u];
		if (file->is_import == TPBRT_TRUE) {
				if (loader->states.states[loader->states.count - 1u].type != TPBRT_STATE_TYPE_IMPORT) {
					return TPBRT_ERROR_UNEXPECTED_END_OF_FILE;
				}

			tpbrt_coord_system_map_free(&loader->coord_systems);
			loader->coord_systems = file->importer_coord_systems;

			tpbrt_state_free(&loader->state);
			const tpbrt_result_t res = tpbrt_states_stack_pop(&loader->states, &loader->state);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	--loader->files_count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Process camera directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param camera_create_info Camera create info.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param named_coord_systems Named coordinates systems map.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_camera(const tpbrt_state_t* const current_state,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, tpbrt_camera_create_info_t* const camera_create_info,
  const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element, tpbrt_coord_system_map_t* const named_coord_systems) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || camera_create_info == TPBRT_NULL ||
			element == TPBRT_NULL || named_coord_systems == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_mat4_animated_t camera_to_world;
	tpbrt_mat4_inverse(&camera_to_world.start, &current_state->ctm.start);
	tpbrt_mat4_inverse(&camera_to_world.end, &current_state->ctm.end);

	tpbrt_transform_animated_t transform;
	tpbrt_result_t res = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &camera_to_world, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_camera_create_info_free(camera_create_info);
	res = tpbrt_camera_create_info_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
	  transform, current_state->current_inside_medium, current_state->current_outside_medium, camera_create_info);
		if (res != TPBRT_SUCCESS) { return res; }

	static const tpbrt_string_t CAM_STR = TPBRT_STRING_INIT("camera");
	return tpbrt_coord_system_map_insert(named_coord_systems, CAM_STR, &camera_to_world);
}

/**
 * @brief Checks if a sampler or an integrator has its own seed.
 * @param params Parameters list.
 * @return TPBRT_TRUE if there is a seed else TPBRT_FALSE.
 * @ingroup scene-private
 */
static tpbrt_bool_t tpbrt_scene_has_seed(const tpbrt_params_list_t* const params) {
	static const tpbrt_string_t SEED_STR = TPBRT_STRING_INIT("seed");

	const tpbrt_param_t* param;
	return tpbrt_params_list_get_const(params, SEED_STR, &param) == TPBRT_SUCCESS ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Process sampler directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_TOKEN).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_sampler(tpbrt_scene_loader_t* const loader, const tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_params_list_t* const params = &element->as.generic_with_params.params;
	loader->sampler_has_seed				= tpbrt_scene_has_seed(params);
	return tpbrt_sampler_init(element->as.generic_with_params.type_name, params, &loader->scene->sampler);
}

/**
 * @brief Process color space directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_color_space(tpbrt_state_t* const current_state,
  const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_color_space_t color_space	   = TPBRT_COLOR_SPACE_MAX_NUM;
	const tpbrt_result_t res		   = tpbrt_color_space_from_string(element->as.single_string.type_name, &color_space);
	current_state->current_color_space = color_space;
	return res;
}

/**
 * @brief Process film directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param film Output film data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_film(const tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
  const tpbrt_element_t* const element, tpbrt_film_t* const film) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_film_free(film);

	const tpbrt_result_t res =
	  tpbrt_film_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, film);
	film->color_space = current_state->current_color_space;
	return res;
}

/**
 * @brief Process pixel filter directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param filter Output filter data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_pixel_filter(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
  tpbrt_filter_t* const filter) {
		if (element == TPBRT_NULL || filter == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_filter_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params, filter);
}

/**
 * @brief Process integrator directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_TOKEN).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_integrator(tpbrt_scene_loader_t* const loader, const tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_params_list_t* const params = &element->as.generic_with_params.params;
	loader->integrator_has_seed				= tpbrt_scene_has_seed(params);
	return tpbrt_integrator_init(element->as.generic_with_params.type_name, params, &loader->scene->integrator);
}

/**
 * @brief Process accelerator directive.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param accelerator Output accelerator data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_accelerator(const tpbrt_bool_t is_world_block, const tpbrt_element_t* const element,
  tpbrt_accelerator_t* const accelerator) {
		if (element == TPBRT_NULL || accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_accelerator_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
	  accelerator);
}

/**
 * @brief Checks that all parameters were used, unless the load options ignore unknown ones.
 * @param settings Load settings.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_UNUSED_PARAMETER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_check_params(const tpbrt_load_settings_t* const settings,
  const tpbrt_params_list_t* const params) {
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS) == TPBRT_TRUE) {
			return TPBRT_SUCCESS;
		}
	return tpbrt_params_list_check_used(params);
}

/**
 * @brief Process world begin directive: creates the camera and resets the current transforms.
 * @param loader Loader data.
 * @return Result code (possible errors TPBRT_ERROR_WORLD_ALREADY_STARTED and the ones of the camera parameters).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_world_begin(tpbrt_scene_loader_t* const loader) {
		if (loader->is_world_block == TPBRT_TRUE) { return TPBRT_ERROR_WORLD_ALREADY_STARTED; }

	tpbrt_result_t res = tpbrt_scene_create_camera(&loader->camera, &loader->transforms, loader->scene);
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_check_params(loader->settings, &loader->camera.params); }
		if (res != TPBRT_SUCCESS) { return res; }

	static const tpbrt_string_t WORLD_STR = TPBRT_STRING_INIT("world");
	loader->is_world_block				  = TPBRT_TRUE;
	tpbrt_mat4_identity(&loader->state.ctm.start);
	tpbrt_mat4_identity(&loader->state.ctm.end);
	loader->state.active_ctm = TPBRT_ACTIVE_CTM_ALL;
	return tpbrt_coord_system_map_insert(&loader->coord_systems, WORLD_STR, &loader->state.ctm);
}

/**
 * @brief Process attribute begin directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param states States stack.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_attribute_begin(const tpbrt_state_t* const current_state,
  const tpbrt_bool_t is_world_block, tpbrt_states_stack_t* const states) {
		if (current_state == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	return tpbrt_scene_push_state(current_state, TPBRT_STATE_TYPE_ATTRIBUTE, states);
}

/**
 * @brief Process transform begin directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param states States stack.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_transform_begin(const tpbrt_state_t* const current_state,
  const tpbrt_bool_t is_world_block, tpbrt_states_stack_t* const states) {
	return tpbrt_scene_directive_attribute_begin(current_state, is_world_block, states);
}

/**
 * @brief Process attribute end directive.
 * @param current_state Current state.
 * @param states Statest stack.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_attribute_end(tpbrt_state_t* const current_state,
  tpbrt_states_stack_t* const states) {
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
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_transform_end(tpbrt_state_t* const current_state,
  tpbrt_states_stack_t* const states) {
	return tpbrt_scene_directive_attribute_end(current_state, states);
}

/**
 * @brief Process attribute directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
 * TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_attribute(tpbrt_state_t* const current_state, const tpbrt_element_t* const element) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t SHAPE_STR	 = TPBRT_STRING_INIT("shape");
	static const tpbrt_string_t LIGHT_STR	 = TPBRT_STRING_INIT("light");
	static const tpbrt_string_t MATERIAL_STR = TPBRT_STRING_INIT("material");
	static const tpbrt_string_t TEXTURE_STR	 = TPBRT_STRING_INIT("texture");
	static const tpbrt_string_t MEDIUM_STR	 = TPBRT_STRING_INIT("medium");

	const tpbrt_params_list_t* const params	 = &element->as.attribute.params;
	tpbrt_params_list_set_color_space(params, current_state->current_color_space);

		if (tpbrt_string_equals(element->as.attribute.target, SHAPE_STR)) {
			return tpbrt_params_list_extend(&current_state->shape_params, params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, LIGHT_STR)) {
			return tpbrt_params_list_extend(&current_state->light_params, params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, MATERIAL_STR)) {
			return tpbrt_params_list_extend(&current_state->material_params, params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, TEXTURE_STR)) {
			return tpbrt_params_list_extend(&current_state->texture_params, params);
		}

		if (tpbrt_string_equals(element->as.attribute.target, MEDIUM_STR)) {
			return tpbrt_params_list_extend(&current_state->medium_params, params);
		}

	return TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET;
}

/**
 * @brief Process reverse orientation directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_reverse_orientation(tpbrt_state_t* const current_state,
  const tpbrt_bool_t is_world_block) {
		if (current_state == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	current_state->reverse_orientation = current_state->reverse_orientation == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
	return TPBRT_SUCCESS;
}

/**
 * @brief Finds the float texture of a shape, a texture that is not defined yet gets a pending name.
 * @param loader Loader data.
 * @param params Parameters of the shape.
 * @param param_name Name of the parameter with the texture.
 * @param handle Handle of the parameter: changed only when the value is the name of a texture.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_find_shape_texture(tpbrt_scene_loader_t* const loader, const tpbrt_params_list_t* const params,
  const tpbrt_string_t param_name, tpbrt_texture_handle_t* const handle) {
	const tpbrt_param_t* param;
		// references to skipped textures stay invalid
		if (handle->value_type != TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX ||
			tpbrt_load_settings_has(loader->settings, TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES) == TPBRT_TRUE ||
			tpbrt_params_list_get_const(params, param_name, &param) != TPBRT_SUCCESS) {
			return TPBRT_SUCCESS;
		}

	tpbrt_string_t name;
	tpbrt_result_t res = tpbrt_param_as_string(param, &name);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_textures_list_get_handle_with_type(&loader->scene->textures, name, TPBRT_TEXTURE_TYPE_FLOAT, handle) ==
			TPBRT_SUCCESS) {
			tpbrt_string_free(&name);
			return TPBRT_SUCCESS;
		}

	res = tpbrt_scene_keep_buffer(&loader->buffers, name);
		if (res != TPBRT_SUCCESS) {
			tpbrt_string_free(&name);
			return res;
		}
	return tpbrt_scene_add_pending_name(&loader->pending, name, &handle->as.texture_idx);
}

/**
 * @brief Finds the textures of a shape made by tpbrt_shape_init().
 * @param loader Loader data.
 * @param params Parameters of the shape.
 * @param shape Shape.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_find_shape_textures(tpbrt_scene_loader_t* const loader, const tpbrt_params_list_t* const params,
  tpbrt_shape_t* const shape) {
	static const tpbrt_string_t ALPHA_STR		 = TPBRT_STRING_INIT("alpha");
	static const tpbrt_string_t DISPLACEMENT_STR = TPBRT_STRING_INIT("displacement");

	const tpbrt_result_t res					 = tpbrt_scene_find_shape_texture(loader, params, ALPHA_STR, &shape->alpha);
		if (res != TPBRT_SUCCESS || shape->type != TPBRT_SHAPE_TYPE_PLY_MESH) { return res; }
	return tpbrt_scene_find_shape_texture(loader, params, DISPLACEMENT_STR, &shape->as.ply_mesh.displacement);
}

/**
 * @brief Process shape directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_shape(tpbrt_scene_loader_t* const loader, tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_state_t* const current_state = &loader->state;
	tpbrt_params_list_t* const params		 = &element->as.generic_with_params.params;
	tpbrt_result_t res =
	  tpbrt_params_list_extend_missing(params, &current_state->shape_params, current_state->current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_transform_animated_t transform;
	res = tpbrt_transforms_list_builder_append_animated(&loader->transforms, &current_state->ctm, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_shape_t shape;
	res = tpbrt_shape_init(element->as.generic_with_params.type_name, params, transform, current_state->material_handle,
	  current_state->current_area_light, current_state->current_inside_medium, current_state->current_outside_medium,
	  current_state->reverse_orientation, &shape);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_scene_find_shape_textures(loader, params, &shape);
		if (res == TPBRT_SUCCESS) { res = tpbrt_shape_apply_load_settings(&shape, &current_state->ctm.start, loader->settings); }
		if (res == TPBRT_SUCCESS) {
			res = current_state->active_object != TPBRT_NULL ? tpbrt_object_add_shape(current_state->active_object, &shape) :
															   tpbrt_shapes_list_append(&loader->scene->shapes, &shape);
		}
		// the list takes ownership only on success
		if (res != TPBRT_SUCCESS) { tpbrt_shape_free(&shape); }
	return res;
}

/**
 * @brief Process object begin directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param states States stack.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_object_begin(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
  const tpbrt_element_t* const element, tpbrt_states_stack_t* const states) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || states == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE || current_state->active_object != TPBRT_NULL) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_result_t res = tpbrt_scene_push_state(current_state, TPBRT_STATE_TYPE_OBJECT, states);
		if (res != TPBRT_SUCCESS) { return res; }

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
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_object_end(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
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
				if (tpbrt_objects_list_get(objects, current_state->active_object->name, &existing) == TPBRT_SUCCESS) {
					return TPBRT_ERROR_DUPLICATE_OBJECT_NAME;
				}

			const tpbrt_result_t res = tpbrt_objects_list_append(objects, current_state->active_object);
				if (res != TPBRT_SUCCESS) { return res; }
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
 * @param pending Names used before their definition.
 * @param out_scene Output scene data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_UNEXPECTED_TOKEN in an object).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_object_instance(const tpbrt_state_t* const current_state,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, const tpbrt_bool_t is_world_block,
  const tpbrt_element_t* const element, tpbrt_scene_pending_names_t* const pending, tpbrt_scene_t* const out_scene) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			out_scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		// pbrt-v4 has no instances in objects
		if (is_world_block == TPBRT_FALSE || current_state->active_object != TPBRT_NULL) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_transform_animated_t transform;
	tpbrt_result_t res = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &current_state->ctm, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_object_instance_t inst;
	res = tpbrt_object_instance_init(element->as.named_entity.name, &out_scene->objects, transform, &inst);
		if (res == TPBRT_ERROR_NOT_FOUND) {
			res = tpbrt_scene_add_pending_name(pending, element->as.named_entity.name, &inst.object.object_idx);
		}
		if (res != TPBRT_SUCCESS) { return res; }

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
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_light_source(const tpbrt_state_t* const current_state,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, const tpbrt_bool_t is_world_block,
  tpbrt_element_t* const element, const tpbrt_load_settings_t* const settings, tpbrt_lights_list_t* const lights) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || lights == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_result_t res = tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->light_params,
	  current_state->current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_transform_handle_t transform;
	res = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_light_source_t light;
	res = tpbrt_light_source_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
	  current_state->current_color_space, transform, current_state->current_inside_medium, current_state->current_outside_medium,
	  &light);
		if (res != TPBRT_SUCCESS) { return res; }

		if (light.type == TPBRT_LIGHT_SOURCE_TYPE_GONIOMETRIC &&
			tpbrt_string_empty(light.as.goniometric.file_name) == TPBRT_TRUE) {
			tpbrt_load_settings_warn(settings, TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE);
		}

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			res = tpbrt_light_source_apply_spectrum_settings(&light, settings, current_state->current_color_space);
				if (res != TPBRT_SUCCESS) {
					tpbrt_light_source_free(&light);
					return res;
				}
		}

	res = tpbrt_lights_list_append_light_source(lights, &light);
		// the list takes ownership only on success
		if (res != TPBRT_SUCCESS) { tpbrt_light_source_free(&light); }
	return res;
}

/**
 * @brief Process area light directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param lights Lights list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_area_light_source(tpbrt_state_t* const current_state,
  const tpbrt_bool_t is_world_block, tpbrt_element_t* const element, const tpbrt_load_settings_t* const settings,
  tpbrt_lights_list_t* const lights) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL || settings == TPBRT_NULL || lights == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_result_t res = tpbrt_params_list_extend_missing(&element->as.generic_with_params.params, &current_state->light_params,
	  current_state->current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_area_light_t area_light;
	res = tpbrt_area_light_init(element->as.generic_with_params.type_name, &element->as.generic_with_params.params,
	  current_state->current_color_space, &area_light);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			res = tpbrt_area_light_apply_spectrum_settings(&area_light, settings, current_state->current_color_space);
				if (res != TPBRT_SUCCESS) {
					tpbrt_area_light_free(&area_light);
					return res;
				}
		}

	res = tpbrt_lights_list_append_area_light(lights, &current_state->current_area_light, &area_light);
		// the list takes ownership only on success
		if (res != TPBRT_SUCCESS) { tpbrt_area_light_free(&area_light); }
	return res;
}

/**
 * @brief Adds a material to the list, it is created by tpbrt_scene_create_materials(). Takes the parameters.
 * @param loader Loader data.
 * @param name Name of the material (empty for Material).
 * @param type Type of the material (empty for MakeNamedMaterial).
 * @param params Parameters list.
 * @param out_handle Output handle.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_add_material(tpbrt_scene_loader_t* const loader, const tpbrt_string_t name,
  const tpbrt_string_t type, tpbrt_params_list_t* const params, tpbrt_material_handle_t* const out_handle) {
	tpbrt_materials_list_t* const materials = &loader->scene->materials;
	tpbrt_result_t res =
	  tpbrt_params_list_extend_missing(params, &loader->state.material_params, loader->state.current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_scene_pending_material_t* const pending =
	  tpbrt_array_reserve_append(loader->materials, materials->count, sizeof(tpbrt_scene_pending_material_t));
		if (pending == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	loader->materials = pending;

	// the name is needed by the materials and shapes which use this one
	tpbrt_material_t material;
	tpbrt_memory_zero(&material, sizeof(material));
	material.type = TPBRT_MATERIAL_TYPE_INTERFACE;
	res			  = tpbrt_string_copy(&material.name, name);
		if (res == TPBRT_SUCCESS) { res = tpbrt_materials_list_append(materials, &material, out_handle); }
		if (res != TPBRT_SUCCESS) {
			tpbrt_material_free(&material);
			return res;
		}

	pending[materials->count - 1u] = (tpbrt_scene_pending_material_t) {
		.name		 = name,
		.type		 = type,
		.params		 = *params,
		.color_space = loader->state.current_color_space,
	};
	return tpbrt_params_list_init(params);
}

/**
 * @brief Process material directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_TOKEN, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_material(tpbrt_scene_loader_t* const loader, tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	// Material "" is an old name of the interface material
	static const tpbrt_string_t INTERFACE_STR = TPBRT_STRING_INIT("interface");
	const tpbrt_string_t type				  = element->as.generic_with_params.type_name;
	return tpbrt_scene_add_material(loader, TPBRT_EMPTY_STRING, tpbrt_string_empty(type) == TPBRT_TRUE ? INTERFACE_STR : type,
	  &element->as.generic_with_params.params, &loader->state.material_handle);
}

/**
 * @brief Process make named material directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code (possible errors TPBRT_ERROR_UNEXPECTED_TOKEN, TPBRT_ERROR_INVALID_STRING,
 * TPBRT_ERROR_DUPLICATE_MATERIAL_NAME, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_make_named_material(tpbrt_scene_loader_t* const loader,
  tpbrt_element_t* const element) {
		if (loader->is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_string_t name = element->as.named_with_params.name;
		if (tpbrt_string_empty(name) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_STRING; }

	const tpbrt_material_t* existing = TPBRT_NULL;
		if (tpbrt_materials_list_get(&loader->scene->materials, name, &existing) == TPBRT_SUCCESS) {
			return TPBRT_ERROR_DUPLICATE_MATERIAL_NAME;
		}

	tpbrt_material_handle_t handle;
	return tpbrt_scene_add_material(loader, name, TPBRT_EMPTY_STRING, &element->as.named_with_params.params, &handle);
}

/**
 * @brief Creates a material of the list from its data.
 * @param loader Loader data.
 * @param idx Index of the material.
 * @param textures Textures list (TPBRT_NULL when textures are skipped).
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_create_material(const tpbrt_scene_loader_t* const loader, const tpbrt_size_t idx,
  const tpbrt_textures_list_t* const textures) {
	const tpbrt_scene_pending_material_t* const data = &loader->materials[idx];
	const tpbrt_materials_list_t* const materials	 = &loader->scene->materials;
	const tpbrt_bool_t is_named						 = tpbrt_string_empty(data->name) == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;

	tpbrt_material_t material;
	tpbrt_result_t res =
	  is_named == TPBRT_TRUE ?
		tpbrt_material_init_named(data->name, &data->params, data->color_space, textures, materials, &material) :
		tpbrt_material_init(data->type, &data->params, data->color_space, textures, materials, &material);
		if (res != TPBRT_SUCCESS) { return res; }

		// a named material can mix only the ones before it (like in pbrt-v4), so there are no cycles
		if (is_named == TPBRT_TRUE && material.type == TPBRT_MATERIAL_TYPE_MIX &&
			(material.as.mix.materials[0].material_idx >= idx || material.as.mix.materials[1].material_idx >= idx)) {
			res = TPBRT_ERROR_NOT_FOUND;
		}
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_check_params(loader->settings, &data->params); }
		if (res == TPBRT_SUCCESS && tpbrt_load_settings_has_spectrum_flags(loader->settings) == TPBRT_TRUE) {
			res = tpbrt_material_apply_spectrum_settings(&material, loader->settings, data->color_space);
		}
		if (res != TPBRT_SUCCESS) {
			tpbrt_material_free(&material);
			return res;
		}

	material.idx = (tpbrt_idx_t)idx;
	tpbrt_material_free(&materials->materials[idx]);
	materials->materials[idx] = material;
	return TPBRT_SUCCESS;
}

/**
 * @brief Creates the materials of the scene.
 * @param loader Loader data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_create_materials(const tpbrt_scene_loader_t* const loader) {
	// skipped textures: references to named textures become invalid handles
	const tpbrt_textures_list_t* const textures =
	  tpbrt_load_settings_has(loader->settings, TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES) == TPBRT_TRUE ? TPBRT_NULL :
																									  &loader->scene->textures;
		for (tpbrt_size_t i = 0u; i < loader->scene->materials.count; ++i) {
			const tpbrt_result_t res = tpbrt_scene_create_material(loader, i, textures);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Process named material directive.
 * @param current_state Current state.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param materials Materials list.
 * @param pending Names used before their definition.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_named_material(tpbrt_state_t* const current_state, const tpbrt_bool_t is_world_block,
  const tpbrt_element_t* const element, const tpbrt_materials_list_t* const materials,
  tpbrt_scene_pending_names_t* const pending) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	const tpbrt_string_t name = element->as.named_entity.name;
	const tpbrt_result_t res  = tpbrt_materials_list_get_handle(materials, name, &current_state->material_handle);
	return res == TPBRT_ERROR_NOT_FOUND ?
			 tpbrt_scene_add_pending_name(pending, name, &current_state->material_handle.material_idx) :
			 res;
}

/**
 * @brief Process texture directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param is_world_block TPBRT_TRUE if world begin directive was already processed else TPBRT_FALSE.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_texture(const tpbrt_state_t* const current_state,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, const tpbrt_bool_t is_world_block,
  tpbrt_element_t* const element, const tpbrt_load_settings_t* const settings, tpbrt_textures_list_t* const textures) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || textures == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

		if (is_world_block == TPBRT_FALSE) { return TPBRT_ERROR_UNEXPECTED_TOKEN; }

	tpbrt_result_t res = tpbrt_params_list_extend_missing(&element->as.texture.params, &current_state->texture_params,
	  current_state->current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_transform_handle_t transform;
	res = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_texture_t tex;
	res = tpbrt_texture_init(element->as.texture.name, element->as.texture.type_name, element->as.texture.class_name,
	  &element->as.texture.params, textures, transform, &tex);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_textures_list_contains(textures, tex.name, tex.type) == TPBRT_TRUE) {
			tpbrt_texture_free(&tex);
			return TPBRT_ERROR_DUPLICATE_TEXTURE_NAME;
		}
	tex.color_space = current_state->current_color_space;

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			res = tpbrt_texture_apply_spectrum_settings(&tex, settings, current_state->current_color_space);
				if (res != TPBRT_SUCCESS) {
					tpbrt_texture_free(&tex);
					return res;
				}
		}

	res = tpbrt_textures_list_append(textures, &tex);
		// the list takes ownership only on success
		if (res != TPBRT_SUCCESS) { tpbrt_texture_free(&tex); }
	return res;
}

/**
 * @brief Process make named medium directive.
 * @param current_state Current state.
 * @param transforms_list_builder Transforms list builder.
 * @param element Parsed element data.
 * @param settings Load settings.
 * @param medias Medias list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_make_named_medium(const tpbrt_state_t* const current_state,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, tpbrt_element_t* const element,
  const tpbrt_load_settings_t* const settings, tpbrt_medias_list_t* const medias) {
		if (current_state == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || element == TPBRT_NULL ||
			settings == TPBRT_NULL || medias == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	tpbrt_result_t res = tpbrt_params_list_extend_missing(&element->as.named_medium.params, &current_state->medium_params,
	  current_state->current_color_space);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_transform_handle_t transform;
	res = tpbrt_transforms_list_builder_append(transforms_list_builder, &current_state->ctm.start, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_media_t* existing = TPBRT_NULL;
		if (tpbrt_medias_list_get(medias, element->as.named_medium.name, &existing) == TPBRT_SUCCESS) {
			return TPBRT_ERROR_DUPLICATE_MEDIUM_NAME;
		}

	tpbrt_media_t media;
	res = tpbrt_media_init(element->as.named_medium.name, element->as.named_medium.type, &element->as.named_medium.params,
	  transform, &media);
		if (res != TPBRT_SUCCESS) { return res; }
	media.color_space = current_state->current_color_space;

		if (tpbrt_load_settings_has_spectrum_flags(settings) == TPBRT_TRUE) {
			res = tpbrt_media_apply_spectrum_settings(&media, settings, current_state->current_color_space);
				if (res != TPBRT_SUCCESS) {
					tpbrt_media_free(&media);
					return res;
				}
		}

	res = tpbrt_medias_list_append(medias, &media);
		// the list takes ownership only on success
		if (res != TPBRT_SUCCESS) { tpbrt_media_free(&media); }
	return res;
}

/**
 * @brief Finds the handle of a named medium of MediumInterface.
 * @param medias Medias list, TPBRT_NULL when media are skipped (TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS).
 * @param name Name of the medium, empty for no medium.
 * @param pending Names used before their definition.
 * @param out_handle Output handle (TPBRT_MEDIA_HANDLE_INVALID for no medium).
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_medium_handle(const tpbrt_medias_list_t* const medias, const tpbrt_string_t name,
  tpbrt_scene_pending_names_t* const pending, tpbrt_media_handle_t* const out_handle) {
		if (medias == TPBRT_NULL || tpbrt_string_empty(name) == TPBRT_TRUE) {
			*out_handle = TPBRT_MEDIA_HANDLE_INVALID;
			return TPBRT_SUCCESS;
		}
	const tpbrt_result_t res = tpbrt_medias_list_get_handle(medias, name, out_handle);
	return res == TPBRT_ERROR_NOT_FOUND ? tpbrt_scene_add_pending_name(pending, name, &out_handle->media_idx) : res;
}

/**
 * @brief Process medium interface directive.
 * @param current_state Current state.
 * @param element Parsed element data.
 * @param medias Medias list, TPBRT_NULL when media are skipped (both media become invalid handles).
 * @param pending Names used before their definition.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_directive_medium_interface(tpbrt_state_t* const current_state,
  const tpbrt_element_t* const element, const tpbrt_medias_list_t* const medias, tpbrt_scene_pending_names_t* const pending) {
		if (current_state == TPBRT_NULL || element == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_result_t res =
	  tpbrt_scene_medium_handle(medias, element->as.medium_interface.interior, pending, &current_state->current_inside_medium);
		if (res != TPBRT_SUCCESS) { return res; }
	return tpbrt_scene_medium_handle(medias, element->as.medium_interface.exterior, pending,
	  &current_state->current_outside_medium);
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
	static const tpbrt_string_t FILE_PARAMS[]		= { TPBRT_STRING_INIT("filename"), TPBRT_STRING_INIT("lensfile"),
		TPBRT_STRING_INIT("normalmap"), TPBRT_STRING_INIT("aperture"), TPBRT_STRING_INIT("emissionfilename") };
	static const tpbrt_string_t FILE_NAME			= TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t MSE_REFERENCE_IMAGE = TPBRT_STRING_INIT("msereferenceimage");

		// a list of numbers are wavelengths
		if (param->type == TPBRT_PARAM_TYPE_SPECTRUM) { return tpbrt_param_is_string(param); }

		if (param->type != TPBRT_PARAM_TYPE_STRING) { return TPBRT_FALSE; }
		if (directive == TPBRT_DIRECTIVE_OPTION) { return tpbrt_option_name_equals(param->name, MSE_REFERENCE_IMAGE); }
		// Film "filename" is the output image
		if (directive == TPBRT_DIRECTIVE_FILM && tpbrt_string_equals(param->name, FILE_NAME) == TPBRT_TRUE) {
			return TPBRT_FALSE;
		}

		for (tpbrt_size_t i = 0u; i < sizeof(FILE_PARAMS) / sizeof(FILE_PARAMS[0]); ++i) {
				if (tpbrt_string_equals(param->name, FILE_PARAMS[i]) == TPBRT_TRUE) { return TPBRT_TRUE; }
		}
	return TPBRT_FALSE;
}

/**
 * @brief Escapes '\\' and '"' so the path can be stored as a raw parameter value (values are unescaped when read).
 * @param path Path to escape.
 * @param out_escaped Output escaped string (must be freed with tpbrt_string_free()).
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_escape_path(const tpbrt_string_t path, tpbrt_string_t* const out_escaped) {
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
	return TPBRT_SUCCESS;
}

/**
 * @brief Replaces a relative file path in the parameter with an absolute one.
 * @param directive Directive of the parameter.
 * @param base_directory Absolute directory relative paths are resolved against.
 * @param includes Buffers kept alive until the end of loading (the new value is stored there).
 * @param param Parameter to change.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_param_path(const tpbrt_directive_t directive, const tpbrt_string_t base_directory,
  tpbrt_string_array_t* const includes, tpbrt_param_t* const param) {
	static const tpbrt_string_t APERTURE = TPBRT_STRING_INIT("aperture");

		if (tpbrt_scene_is_file_param(directive, param) == TPBRT_FALSE) { return TPBRT_SUCCESS; }

	tpbrt_string_t value;
		// not a single string: left as it is, the directive reports the error
		if (tpbrt_param_as_string(param, &value) != TPBRT_SUCCESS) { return TPBRT_SUCCESS; }

	tpbrt_bool_t is_path = tpbrt_string_empty(value) == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
		// builtin names are not files
		if (is_path == TPBRT_TRUE && param->type == TPBRT_PARAM_TYPE_SPECTRUM) {
			tpbrt_spectrum_builtin_t builtin;
				if (tpbrt_spectrum_builtin_from_string(value, &builtin) == TPBRT_SUCCESS) { is_path = TPBRT_FALSE; }
		}
		if (is_path == TPBRT_TRUE && tpbrt_string_equals(param->name, APERTURE) == TPBRT_TRUE) {
			tpbrt_camera_realistic_aperture_builtin_t builtin;
				if (tpbrt_camera_realistic_aperture_builtin_from_string(value, &builtin) == TPBRT_SUCCESS) {
					is_path = TPBRT_FALSE;
				}
		}
		if (is_path == TPBRT_FALSE) {
			tpbrt_string_free(&value);
			return TPBRT_SUCCESS;
		}

	tpbrt_string_t resolved;
	tpbrt_result_t res = tpbrt_path_resolve(base_directory, value, &resolved);
	tpbrt_string_free(&value);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t escaped;
	res = tpbrt_scene_escape_path(resolved, &escaped);
	tpbrt_string_free(&resolved);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_scene_keep_buffer(includes, escaped);
		if (res != TPBRT_SUCCESS) {
			tpbrt_string_free(&escaped);
			return res;
		}

	// parameter values are views into buffers kept until the end of loading, so the new value lives as long as the old one
	param->value	  = escaped;
	param->value_type = TPBRT_PARAM_VALUE_TYPE_STRING;
	return TPBRT_SUCCESS;
}

/**
 * @brief Replaces relative file paths in all parameters of the element with absolute ones.
 * @param element Parsed element.
 * @param base_directory Absolute directory relative paths are resolved against.
 * @param includes Buffers kept alive until the end of loading.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_element_paths(tpbrt_element_t* const element, const tpbrt_string_t base_directory,
  tpbrt_string_array_t* const includes) {
		if (element->type == TPBRT_DIRECTIVE_OPTION) {
			return tpbrt_scene_resolve_param_path(element->type, base_directory, includes, &element->as.option.param);
		}

	tpbrt_params_list_t* const params = tpbrt_scene_element_params(element);
		if (params == TPBRT_NULL) { return TPBRT_SUCCESS; }

		for (tpbrt_size_t i = 0u; i < params->count; ++i) {
			const tpbrt_result_t res =
			  tpbrt_scene_resolve_param_path(element->type, base_directory, includes, &params->params[i]);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region SKIP

/**
 * @brief Checks if the directive is skipped because of TPBRT_LOAD_OPTION_FLAG_SKIP_* (its syntax is still checked by the
 * parser). NamedMaterial, MediumInterface, ObjectBegin and ObjectEnd are handled by their own directives.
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
		case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM:	  return tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS);
		default:								  return TPBRT_FALSE;
		}
}

#pragma endregion

/**
 * @brief Runs the function of a directive.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_run_directive(tpbrt_scene_loader_t* const loader, tpbrt_element_t* const element) {
	const tpbrt_load_settings_t* const settings					   = loader->settings;
	tpbrt_scene_t* const out_scene								   = loader->scene;
	tpbrt_state_t* const current_state							   = &loader->state;
	tpbrt_states_stack_t* const states							   = &loader->states;
	tpbrt_coord_system_map_t* const named_coord_systems			   = &loader->coord_systems;
	tpbrt_transforms_list_builder_t* const transforms_list_builder = &loader->transforms;
	const tpbrt_bool_t is_world_block							   = loader->is_world_block;

		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS) == TPBRT_TRUE) {
			const tpbrt_result_t res = tpbrt_scene_resolve_element_paths(element, settings->base_directory, &loader->buffers);
				if (res != TPBRT_SUCCESS) { return res; }
		}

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
				return tpbrt_scene_directive_transform_times(element, is_world_block, out_scene);
			}
			case TPBRT_DIRECTIVE_ACTIVE_TRANSFORM: {
				return tpbrt_scene_directive_active_transform(current_state, element);
			}

			case TPBRT_DIRECTIVE_INCLUDE: {
				return tpbrt_scene_directive_include(loader, element);
			}
			case TPBRT_DIRECTIVE_IMPORT: {
				return tpbrt_scene_directive_import(loader, element);
			}

			case TPBRT_DIRECTIVE_OPTION: {
				return tpbrt_options_apply(&out_scene->options, &element->as.option.param);
			}

			case TPBRT_DIRECTIVE_CAMERA: {
				return tpbrt_scene_directive_camera(current_state, transforms_list_builder, &loader->camera, is_world_block,
				  element, named_coord_systems);
			}
			case TPBRT_DIRECTIVE_SAMPLER: {
				return tpbrt_scene_directive_sampler(loader, element);
			}
			case TPBRT_DIRECTIVE_COLOR_SPACE: {
				return tpbrt_scene_directive_color_space(current_state, element);
			}
			case TPBRT_DIRECTIVE_FILM: {
				return tpbrt_scene_directive_film(current_state, is_world_block, element, &out_scene->film);
			}
			case TPBRT_DIRECTIVE_PIXEL_FILTER: {
				return tpbrt_scene_directive_pixel_filter(is_world_block, element, &out_scene->filter);
			}
			case TPBRT_DIRECTIVE_INTEGRATOR: {
				return tpbrt_scene_directive_integrator(loader, element);
			}
			case TPBRT_DIRECTIVE_ACCELERATOR: {
				return tpbrt_scene_directive_accelerator(is_world_block, element, &out_scene->accelerator);
			}

			case TPBRT_DIRECTIVE_WORLD_BEGIN: {
				return tpbrt_scene_directive_world_begin(loader);
			}
			case TPBRT_DIRECTIVE_TRANSFORM_BEGIN: {
				return tpbrt_scene_directive_transform_begin(current_state, is_world_block, states);
			}
			case TPBRT_DIRECTIVE_ATTRIBUTE_BEGIN: {
				return tpbrt_scene_directive_attribute_begin(current_state, is_world_block, states);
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
				return tpbrt_scene_directive_reverse_orientation(current_state, is_world_block);
			}

			case TPBRT_DIRECTIVE_SHAPE: {
				return tpbrt_scene_directive_shape(loader, element);
			}
			case TPBRT_DIRECTIVE_OBJECT_BEGIN: {
				return tpbrt_scene_directive_object_begin(current_state, is_world_block, element, states);
			}
			case TPBRT_DIRECTIVE_OBJECT_END: {
				// skipped shapes: the object is only a scope (ObjectBegin still behaves like AttributeBegin)
				return tpbrt_scene_directive_object_end(current_state, is_world_block, states,
				  tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES) == TPBRT_TRUE ? TPBRT_NULL :
																										&out_scene->objects);
			}
			case TPBRT_DIRECTIVE_OBJECT_INSTANCE: {
				return tpbrt_scene_directive_object_instance(current_state, transforms_list_builder, is_world_block, element,
				  &loader->pending, out_scene);
			}

			case TPBRT_DIRECTIVE_LIGHT_SOURCE: {
				return tpbrt_scene_directive_light_source(current_state, transforms_list_builder, is_world_block, element,
				  settings, &out_scene->lights);
			}
			case TPBRT_DIRECTIVE_AREA_LIGHT_SOURCE: {
				return tpbrt_scene_directive_area_light_source(current_state, is_world_block, element, settings,
				  &out_scene->lights);
			}

			case TPBRT_DIRECTIVE_MATERIAL: {
				return tpbrt_scene_directive_material(loader, element);
			}
			case TPBRT_DIRECTIVE_MAKE_NAMED_MATERIAL: {
				return tpbrt_scene_directive_make_named_material(loader, element);
			}
			case TPBRT_DIRECTIVE_NAMED_MATERIAL: {
					// skipped materials: shapes get an invalid material handle
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS) == TPBRT_TRUE) {
						current_state->material_handle = TPBRT_MATERIAL_HANDLE_INVALID;
						return is_world_block == TPBRT_TRUE ? TPBRT_SUCCESS : TPBRT_ERROR_UNEXPECTED_TOKEN;
					}
				return tpbrt_scene_directive_named_material(current_state, is_world_block, element, &out_scene->materials,
				  &loader->pending);
			}

			case TPBRT_DIRECTIVE_TEXTURE: {
				return tpbrt_scene_directive_texture(current_state, transforms_list_builder, is_world_block, element, settings,
				  &out_scene->textures);
			}

			case TPBRT_DIRECTIVE_MAKE_NAMED_MEDIUM: {
				return tpbrt_scene_directive_make_named_medium(current_state, transforms_list_builder, element, settings,
				  &out_scene->medias);
			}
			case TPBRT_DIRECTIVE_MEDIUM_INTERFACE: {
				const tpbrt_bool_t skip = tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS);
				return tpbrt_scene_directive_medium_interface(current_state, element,
				  skip == TPBRT_TRUE ? TPBRT_NULL : &out_scene->medias, &loader->pending);
			}
			default: {
				return TPBRT_ERROR_INVALID_DIRECTIVE;
			}
		}
}

/**
 * @brief Process directive (if it is not skipped by the load options) and checks that it used all its parameters.
 * @param loader Loader data.
 * @param element Parsed element data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_process_directive(tpbrt_scene_loader_t* const loader, tpbrt_element_t* const element) {
		if (tpbrt_scene_is_skipped(loader->settings, element->type) == TPBRT_TRUE) { return TPBRT_SUCCESS; }

	const tpbrt_result_t res				= tpbrt_scene_run_directive(loader, element);
	const tpbrt_params_list_t* const params = tpbrt_scene_element_params(element);
		// Attribute can have parameters of other types, the ones of the camera are read at WorldBegin
		if (res != TPBRT_SUCCESS || params == TPBRT_NULL || element->type == TPBRT_DIRECTIVE_ATTRIBUTE ||
			element->type == TPBRT_DIRECTIVE_CAMERA) {
			return res;
		}
	return tpbrt_scene_check_params(loader->settings, params);
}

/**
 * @brief Resolves a media handle with a pending name.
 * @return Result code (possible errors TPBRT_ERROR_NOT_FOUND).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_medium(const tpbrt_scene_loader_t* const loader, tpbrt_media_handle_t* const handle) {
	const tpbrt_string_t* const name = tpbrt_scene_pending_name(&loader->pending, handle->media_idx);
	return name == TPBRT_NULL ? TPBRT_SUCCESS : tpbrt_medias_list_get_handle(&loader->scene->medias, *name, handle);
}

/**
 * @brief Resolves a handle of a float texture with a pending name.
 * @return Result code (possible errors TPBRT_ERROR_NOT_FOUND, TPBRT_ERROR_WRONG_TEXTURE_TYPE).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_texture(const tpbrt_scene_loader_t* const loader,
  tpbrt_texture_handle_t* const handle) {
		if (handle->value_type != TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX) { return TPBRT_SUCCESS; }

	const tpbrt_string_t* const name = tpbrt_scene_pending_name(&loader->pending, handle->as.texture_idx);
	return name == TPBRT_NULL ?
			 TPBRT_SUCCESS :
			 tpbrt_textures_list_get_handle_with_type(&loader->scene->textures, *name, TPBRT_TEXTURE_TYPE_FLOAT, handle);
}

/**
 * @brief Resolves the pending names of shapes: their materials, media and textures.
 * @return Result code (possible errors TPBRT_ERROR_NOT_FOUND, TPBRT_ERROR_WRONG_TEXTURE_TYPE).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_shapes(const tpbrt_scene_loader_t* const loader,
  const tpbrt_shapes_list_t* const shapes) {
		for (tpbrt_size_t i = 0u; i < shapes->count; ++i) {
			tpbrt_shape_t* const shape			 = &shapes->shapes[i];
			const tpbrt_string_t* const material = tpbrt_scene_pending_name(&loader->pending, shape->material.material_idx);

			tpbrt_result_t res = material == TPBRT_NULL ?
								   TPBRT_SUCCESS :
								   tpbrt_materials_list_get_handle(&loader->scene->materials, *material, &shape->material);
				if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_medium(loader, &shape->interior_media_handle); }
				if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_medium(loader, &shape->exterior_media_handle); }
				if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_texture(loader, &shape->alpha); }
				if (res == TPBRT_SUCCESS && shape->type == TPBRT_SHAPE_TYPE_PLY_MESH) {
					res = tpbrt_scene_resolve_texture(loader, &shape->as.ply_mesh.displacement);
				}
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Replaces every pending name in the scene with the handle of the element with the name. Names not used by anything
 * (e.g. NamedMaterial without a shape) do not have to be defined, like in pbrt-v4.
 * @param loader Loader data.
 * @return Result code (possible errors TPBRT_ERROR_NOT_FOUND).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_resolve_pending_names(const tpbrt_scene_loader_t* const loader) {
		if (loader->pending.count == 0u) { return TPBRT_SUCCESS; }

	tpbrt_scene_t* const scene = loader->scene;
	tpbrt_result_t res		   = tpbrt_scene_resolve_shapes(loader, &scene->shapes);
		for (tpbrt_size_t i = 0u; res == TPBRT_SUCCESS && i < scene->objects.count; ++i) {
			res = tpbrt_scene_resolve_shapes(loader, &scene->objects.objects[i].children);
		}

		for (tpbrt_size_t i = 0u; res == TPBRT_SUCCESS && i < scene->instances.count; ++i) {
			tpbrt_object_handle_t* const object = &scene->instances.instances[i].object;
			const tpbrt_string_t* const name	= tpbrt_scene_pending_name(&loader->pending, object->object_idx);
				if (name != TPBRT_NULL) { res = tpbrt_objects_list_get_handle(&scene->objects, *name, object); }
		}

		for (tpbrt_size_t i = 0u; res == TPBRT_SUCCESS && i < scene->lights.lights_sources.count; ++i) {
			tpbrt_light_source_t* const light = &scene->lights.lights_sources.lights[i];
			res								  = tpbrt_scene_resolve_medium(loader, &light->interior_media_handle);
				if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_medium(loader, &light->exterior_media_handle); }
		}

		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_medium(loader, &scene->camera.interior_media_handle); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_medium(loader, &scene->camera.exterior_media_handle); }
	return res;
}

/**
 * @brief Shrinks scene data to minimum.
 * @param scene Output scene data.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_shrink_to_fit(tpbrt_scene_t* const scene) {
	tpbrt_shapes_list_shrink_to_fit(&scene->shapes);
	tpbrt_objects_instances_list_shrink_to_fit(&scene->instances);
	tpbrt_lights_list_shrink_to_fit(&scene->lights);
		for (tpbrt_size_t i = 0u; i < scene->objects.count; ++i) {
			tpbrt_shapes_list_shrink_to_fit(&scene->objects.objects[i].children);
		}

	tpbrt_result_t res = tpbrt_materials_list_shrink_to_fit(&scene->materials);
		if (res != TPBRT_SUCCESS) { return res; }
	res = tpbrt_textures_list_shrink_to_fit(&scene->textures);
		if (res != TPBRT_SUCCESS) { return res; }
	res = tpbrt_medias_list_shrink_to_fit(&scene->medias);
		if (res != TPBRT_SUCCESS) { return res; }
	return tpbrt_objects_list_shrink_to_fit(&scene->objects);
}

/**
 * @brief Gives the seed of the options to the sampler and the integrator without their own seeds.
 * @param loader Loader data.
 * @ingroup scene-private
 */
static void tpbrt_scene_apply_default_seed(const tpbrt_scene_loader_t* const loader) {
	tpbrt_scene_t* const scene = loader->scene;
		if (loader->sampler_has_seed == TPBRT_FALSE) { scene->sampler.seed = scene->options.seed; }
		if (loader->integrator_has_seed == TPBRT_FALSE && scene->integrator.type == TPBRT_INTEGRATOR_TYPE_SPPM) {
			scene->integrator.as.sppm.seed = scene->options.seed;
		}
}

/**
 * @brief Finishes a parsed scene: the materials, the pending names, the options working on the whole scene
 * (instances, final transforms), compact lists and at last the images, so their index arrays follow the final lists.
 * @param loader Loader data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_finish(tpbrt_scene_loader_t* const loader) {
	const tpbrt_load_settings_t* const settings = loader->settings;
	tpbrt_scene_t* const scene					= loader->scene;

		// every scene has WorldBegin and ends every block
		if (loader->is_world_block == TPBRT_FALSE || loader->states.count > 0u) { return TPBRT_ERROR_UNEXPECTED_END_OF_FILE; }

	// the last value of the option, also from the world
	tpbrt_scene_apply_default_seed(loader);

	tpbrt_result_t res = tpbrt_scene_create_materials(loader);
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_resolve_pending_names(loader); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_load_settings_apply_to_scene(settings, &loader->transforms, scene); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_shrink_to_fit(scene); }
#if defined(TPBRT_LOAD_IMAGES)
		if (res == TPBRT_SUCCESS && tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) == TPBRT_TRUE) {
			res = tpbrt_scene_load_images(settings, scene);
		}
#endif
		// after the images: image maps are sampled from them
		if (res == TPBRT_SUCCESS && tpbrt_load_settings_wants_texture_images(settings) == TPBRT_TRUE) {
			res = tpbrt_scene_make_texture_images(settings, scene);
		}
	return res;
}

static tpbrt_result_t tpbrt_scene_load(const tpbrt_char_t* data, const tpbrt_char_t* working_directory,
  const tpbrt_load_settings_t* settings, tpbrt_scene_t* out_scene);

tpbrt_result_t tpbrt_scene_load_from_memory(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
  tpbrt_scene_t* const out_scene) {
	return tpbrt_scene_load_from_memory_ex(data, working_directory, TPBRT_NULL, out_scene);
}

tpbrt_result_t tpbrt_scene_load_from_memory_ex(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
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
 * @return Result code. If not TPBRT_SUCCESS then out_scene is not initialized.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_load_source(const tpbrt_scene_source_t* const source, const tpbrt_load_options_t* const options,
  tpbrt_scene_t* const out_scene) {
	tpbrt_load_settings_t settings;
	tpbrt_result_t res = tpbrt_load_settings_init(options, &settings);
		if (res != TPBRT_SUCCESS) { return res; }

	// every block of the scene belongs to the copy of the allocator kept by the scene, so freeing works without the
	// options and without the internal data (each block knows its allocator)
	tpbrt_memory_zero(out_scene, sizeof(tpbrt_scene_t));
	tpbrt_scene_internal_t* const internal =
	  tpbrt_malloc_allocator_owner(settings.has_allocator == TPBRT_TRUE ? &settings.allocator : TPBRT_NULL,
		sizeof(tpbrt_scene_internal_t));
		if (internal == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	internal->has_allocator = settings.has_allocator;
	out_scene->internal		= internal;

	tpbrt_memory_scope_t scope;
	tpbrt_memory_scope_begin(internal->has_allocator == TPBRT_TRUE ? &internal->allocator : TPBRT_NULL, &scope);
	res = source->filepath != TPBRT_NULL ? tpbrt_scene_load_file(source->filepath, &settings, out_scene) :
										   tpbrt_scene_load_memory(source->data, source->working_directory, &settings, out_scene);
	tpbrt_memory_scope_end(&scope);

	// the temporary data is freed already, so the scene (and its allocator last) can go
		if (res != TPBRT_SUCCESS) { tpbrt_scene_free(out_scene); }
	return res;
}

/**
 * @brief Loads a scene string inside the memory scope of the scene.
 * @param data Scene string (must end with '\0').
 * @param working_directory Directory used by Include and Import.
 * @param settings Load settings (the base directory is set here).
 * @param out_scene Output scene (zeroed, with its internal data).
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_load_memory(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
  tpbrt_load_settings_t* const settings, tpbrt_scene_t* const out_scene) {
	// file paths are resolved against the absolute working directory (the directory of the main file, like Include)
	tpbrt_result_t res			  = TPBRT_SUCCESS;
	tpbrt_string_t base_directory = TPBRT_EMPTY_STRING;
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) == TPBRT_TRUE ||
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES) == TPBRT_TRUE) {
			res						 = tpbrt_path_absolute_directory(working_directory, &base_directory);
			settings->base_directory = base_directory;
		}

		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_load(data, working_directory, settings, out_scene); }
	tpbrt_string_free(&base_directory);
	settings->base_directory = TPBRT_EMPTY_STRING;
	return res;
}

/**
 * @brief Initializes the data of the loader (none of it allocates, so there is nothing to free after an error).
 * @param loader Loader data.
 * @param main_file Contents of the main file.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_loader_init(tpbrt_scene_loader_t* const loader, const tpbrt_string_t main_file) {
	tpbrt_result_t res = tpbrt_camera_create_info_init_default(&loader->camera);
		if (res == TPBRT_SUCCESS) { res = tpbrt_state_init(&loader->state); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_states_stack_init(&loader->states); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_coord_system_map_init(&loader->coord_systems); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_transforms_list_builder_init(&loader->transforms, &loader->scene->transforms); }
	loader->transforms.ignore_animations = tpbrt_load_settings_has(loader->settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS);
		if (res == TPBRT_SUCCESS) { res = tpbrt_parser_init(&loader->files[0].parser, main_file); }
	return res;
}

/**
 * @brief Frees the data of the loader.
 * @param loader Loader data.
 * @ingroup scene-private
 */
static void tpbrt_scene_loader_free(tpbrt_scene_loader_t* const loader) {
	tpbrt_camera_create_info_free(&loader->camera);

		if (loader->state.active_object != TPBRT_NULL) {
			tpbrt_object_free(loader->state.active_object);
			tpbrt_free(loader->state.active_object);
		}

		// imported files left open by an error
		for (tpbrt_size_t i = 0u; i < loader->files_count; ++i) {
				if (loader->files[i].is_import == TPBRT_TRUE) {
					tpbrt_coord_system_map_free(&loader->files[i].importer_coord_systems);
				}
		}

		for (tpbrt_size_t i = 0u; i < loader->scene->materials.count; ++i) {
			tpbrt_params_list_free(&loader->materials[i].params);
		}
	tpbrt_free(loader->materials);
	tpbrt_free(loader->pending.names);
	tpbrt_string_array_free(&loader->buffers);
	tpbrt_transforms_list_builder_finish(&loader->transforms);
	tpbrt_state_free(&loader->state);
	tpbrt_states_stack_free(&loader->states);
	tpbrt_coord_system_map_free(&loader->coord_systems);
}

/**
 * @brief Checks if the last directive of an included file has more parameters in the file which includes it: pbrt-v4 reads
 * both files as one text.
 * @param loader Loader data.
 * @param res Result of tpbrt_parser_next() for the included file.
 * @param element Read directive (when res is TPBRT_SUCCESS).
 * @return TPBRT_TRUE if the directive has to be read again with the rest of the including file else TPBRT_FALSE.
 * @ingroup scene-private
 */
static tpbrt_bool_t tpbrt_scene_is_directive_open(tpbrt_scene_loader_t* const loader, const tpbrt_result_t res,
  const tpbrt_element_t* const element) {
	tpbrt_scene_file_t* const file = &loader->files[loader->files_count - 1u];
		if (loader->files_count == 1u || file->is_import == TPBRT_TRUE ||
			file->parser.directive_offset == file->parser.tokenizer.str.size) {
			return TPBRT_FALSE;
		}
		if (res == TPBRT_ERROR_UNEXPECTED_END_OF_FILE) { return TPBRT_TRUE; }
		// the last directive of the opened file is continued, this one is not closed before it (a file can include itself)
		if (res == TPBRT_SUCCESS && (element->type == TPBRT_DIRECTIVE_INCLUDE || element->type == TPBRT_DIRECTIVE_IMPORT)) {
			return TPBRT_FALSE;
		}

	tpbrt_token_t token;
		if ((res != TPBRT_SUCCESS && res != TPBRT_ERROR_END_OF_FILE) ||
			tpbrt_tokenizer_peek(&file->parser.tokenizer, &token) == TPBRT_TRUE) {
			return TPBRT_FALSE;
		}

	tpbrt_scene_file_t* const parent = file - 1;
		// nothing more in the including file: the one which includes it can have the parameters
		if (tpbrt_tokenizer_peek(&parent->parser.tokenizer, &token) == TPBRT_FALSE) {
			return loader->files_count > 2u && parent->is_import == TPBRT_FALSE ? TPBRT_TRUE : TPBRT_FALSE;
		}
	// END_OF_FILE: a skipped unknown directive, its arguments can be of any kind
	return res == TPBRT_ERROR_END_OF_FILE ? TPBRT_TRUE : tpbrt_token_is_quoted_string(&token);
}

/**
 * @brief Closes an included file and moves its last directive to the start of the rest of the including file.
 * @param loader Loader data.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_continue_directive(tpbrt_scene_loader_t* const loader) {
	const tpbrt_parser_t* const included = &loader->files[loader->files_count - 1u].parser;
	tpbrt_parser_t* const parent		 = &loader->files[loader->files_count - 2u].parser;
	const tpbrt_string_t directive		 = { .data = included->tokenizer.str.data + included->directive_offset,
		.size								 = included->tokenizer.str.size - included->directive_offset };
	const tpbrt_string_t rest			 = { .data = parent->tokenizer.str.data + parent->tokenizer.offset,
		.size							= parent->tokenizer.str.size - parent->tokenizer.offset };

	const tpbrt_size_t size				 = directive.size + 1u + rest.size;
	tpbrt_char_t* const text			 = tpbrt_malloc((size + 1u) * sizeof(tpbrt_char_t));
		if (text == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	tpbrt_memory_copy(text, directive.data, directive.size);
	text[directive.size] = '\n'; // the file can end with a comment
	tpbrt_memory_copy(text + directive.size + 1u, rest.data, rest.size);
	text[size]					= '\0';

	const tpbrt_string_t joined = { .data = text, .size = size };
	const tpbrt_result_t res	= tpbrt_scene_keep_buffer(&loader->buffers, joined);
		if (res != TPBRT_SUCCESS) {
			tpbrt_free(text);
			return res;
		}
	--loader->files_count;
	return tpbrt_parser_init(parent, joined);
}

/**
 * @brief Processes the directives of the main file and of the files it includes and imports.
 * @param loader Loader data.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_load_files(tpbrt_scene_loader_t* const loader) {
		while (loader->files_count > 0u) {
			tpbrt_element_t element;
			// parsers of included files are created by Include, so the flags are set on the current one
			tpbrt_parser_t* const parser = &loader->files[loader->files_count - 1u].parser;
			parser->ignore_unknown_directives =
			  tpbrt_load_settings_has(loader->settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES);
			parser->ignore_unknown_parameters =
			  tpbrt_load_settings_has(loader->settings, TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS);

			tpbrt_result_t res = tpbrt_parser_next(parser, &element);
				if (tpbrt_scene_is_directive_open(loader, res, &element) == TPBRT_TRUE) {
						if (res == TPBRT_SUCCESS) { tpbrt_element_free(&element); }
					res = tpbrt_scene_continue_directive(loader);
				}
				else if (res == TPBRT_ERROR_END_OF_FILE) { res = tpbrt_scene_end_file(loader); }
				else if (res == TPBRT_SUCCESS) {
					res = tpbrt_scene_process_directive(loader, &element);
					tpbrt_element_free(&element);
				}
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Loads scene from memory with resolved load settings.
 * @param data Scene string (must end with '\0').
 * @param working_directory Directory used by Include and Import.
 * @param settings Load settings.
 * @param out_scene Output scene (zeroed, with its internal data), freed by the caller on error.
 * @return Result code.
 * @ingroup scene-private
 */
static tpbrt_result_t tpbrt_scene_load(const tpbrt_char_t* const data, const tpbrt_char_t* const working_directory,
  const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const out_scene) {
	tpbrt_result_t res = tpbrt_scene_init_defaults(out_scene);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t file_view;
	res = tpbrt_string_from_cstr(data, &file_view);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_scene_loader_t loader = {
		.settings		   = settings,
		.working_directory = working_directory,
		.scene			   = out_scene,
		.files_count	   = 1u,
		.buffers		   = TPBRT_EMPTY_STRING_ARRAY_INIT,
		.pending		   = { .names = TPBRT_NULL, .count = 0u },
		.materials		   = TPBRT_NULL,
		.is_world_block	   = TPBRT_FALSE,
	};
	res = tpbrt_scene_loader_init(&loader, file_view);
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_load_files(&loader); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_scene_finish(&loader); }
	tpbrt_scene_loader_free(&loader);
	return res;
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
	tpbrt_memory_zero(scene, sizeof(tpbrt_scene_t));
}
