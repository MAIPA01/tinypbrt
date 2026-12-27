#include <tinypbrt/pch.h>

#include <tinypbrt/detail/camera_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/film_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/media_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/transform_internal.h>

tpbrt_result_t tpbrt_camera_type_from_string(const tpbrt_string_t type_str, tpbrt_camera_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_CAMERA_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("orthographic"),
		TPBRT_STRING_INIT("perspective"),
		TPBRT_STRING_INIT("realistic"),
		TPBRT_STRING_INIT("spherical"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_CAMERA_TYPE; }

		for (tpbrt_camera_type_t t = 0; t <= TPBRT_CAMERA_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_CAMERA_TYPE;
}

tpbrt_result_t tpbrt_camera_spherical_mapping_from_string(const tpbrt_string_t mapping_str,
  tpbrt_camera_spherical_mapping_t* const mapping) {
	static const tpbrt_string_t MAPPINGS_STRS[TPBRT_CAMERA_SPHERICAL_MAPPING_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("equalarea"),
		TPBRT_STRING_INIT("equirectangular"),
	};

		if (mapping == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(mapping_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_CAMERA_SPHERICAL_MAPPING; }

		for (tpbrt_camera_spherical_mapping_t m = 0; m <= TPBRT_CAMERA_SPHERICAL_MAPPING_MAX_NUM; ++m) {
				if (tpbrt_string_equals(mapping_str, MAPPINGS_STRS[m]) == TPBRT_TRUE) {
					*mapping = m;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_CAMERA_SPHERICAL_MAPPING;
}

tpbrt_result_t tpbrt_camera_realistic_aperture_builtin_from_string(const tpbrt_string_t builtin_str,
  tpbrt_camera_realistic_aperture_builtin_t* const builtin) {
	static const tpbrt_string_t BUILTINS_STRS[TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("circular"),
		TPBRT_STRING_INIT("gaussian"),
		TPBRT_STRING_INIT("square"),
		TPBRT_STRING_INIT("pentagon"),
		TPBRT_STRING_INIT("star"),
	};

		if (builtin == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(builtin_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_CAMERA_REALISTIC_APERTURE_BUILTIN; }

		for (tpbrt_camera_realistic_aperture_builtin_t b = 0; b <= TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MAX_NUM; ++b) {
				if (tpbrt_string_equals(builtin_str, BUILTINS_STRS[b]) == TPBRT_TRUE) {
					*builtin = b;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_CAMERA_REALISTIC_APERTURE_BUILTIN;
}

/**
 * @brief Reads image parameters.
 * @param frame_aspect_ratio Frame aspect ratio.
 * @param screen_window Screen window.
 * @param lens_radius Lens radius.
 * @param focal_distance Focal distance.
 * @param film Film data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup camera-private
 */
static tpbrt_result_t tpbrt_camera_read_image(tpbrt_float_t* const frame_aspect_ratio, tpbrt_float_t screen_window[4],
  tpbrt_float_t* const lens_radius, tpbrt_float_t* const focal_distance, const tpbrt_film_t* const film,
  const tpbrt_params_list_t* const params) {
		if (frame_aspect_ratio == TPBRT_NULL || screen_window == TPBRT_NULL || lens_radius == TPBRT_NULL ||
			focal_distance == TPBRT_NULL || film == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	static const tpbrt_string_t FRAME_ASPECT_RATIO_STR = TPBRT_STRING_INIT("frameaspectratio");
	static const tpbrt_string_t SCREEN_WINDOW_STR	   = TPBRT_STRING_INIT("screenwindow");
	static const tpbrt_string_t LENS_RADIUS_STR		   = TPBRT_STRING_INIT("lensradius");
	static const tpbrt_string_t FOCAL_DISTANCE_STR	   = TPBRT_STRING_INIT("focaldistance");

	const tpbrt_float_t default_aspect_ratio		   = (tpbrt_float_t)film->x_resolution / (tpbrt_float_t)film->y_resolution;
	static const tpbrt_float_t FOCAL_DISTANCE_DEFAULT  = 1e+30f;

	tpbrt_result_t res = tpbrt_params_list_get_float(params, FRAME_ASPECT_RATIO_STR, default_aspect_ratio, frame_aspect_ratio);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_float_array_t temp_array;
	res = tpbrt_params_list_get_floats_of_size(params, SCREEN_WINDOW_STR, 4u, &temp_array);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

		if (res == TPBRT_ERROR_NOT_FOUND) {
				if (film->x_resolution < film->y_resolution) {
					const tpbrt_float_t aspect = 1.0f / default_aspect_ratio;

					screen_window[0]		   = -1.0f;
					screen_window[1]		   = 1.0f;
					screen_window[2]		   = -aspect;
					screen_window[3]		   = aspect;
				}
				else {
					const tpbrt_float_t aspect = default_aspect_ratio;

					screen_window[0]		   = -aspect;
					screen_window[1]		   = aspect;
					screen_window[2]		   = -1.0f;
					screen_window[3]		   = 1.0f;
				}
		}
		else {
			tpbrt_memory_copy(screen_window, temp_array.data, sizeof(tpbrt_float_t) * 4u);
			tpbrt_float_array_free(&temp_array);
		}

	res = tpbrt_params_list_get_float(params, LENS_RADIUS_STR, 0.0f, lens_radius);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, FOCAL_DISTANCE_STR, FOCAL_DISTANCE_DEFAULT, focal_distance);
}

/**
 * @brief Reads orthographic parameters.
 * @param orthographic_params Orthographic data.
 * @param film Film data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup camera-private
 */
static tpbrt_result_t tpbrt_camera_read_orthographic(tpbrt_camera_orthographic_params_t* const orthographic_params,
  const tpbrt_film_t* const film, const tpbrt_params_list_t* const params) {
		if (orthographic_params == TPBRT_NULL || film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_camera_read_image(&orthographic_params->frame_aspect_ratio, orthographic_params->screen_window,
	  &orthographic_params->lens_radius, &orthographic_params->focal_distance, film, params);
}

/**
 * @brief Reads perspective parameters.
 * @param perspective_params Perspective data.
 * @param film Film data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup camera-private
 */
static tpbrt_result_t tpbrt_camera_read_perspective(tpbrt_camera_perspective_params_t* const perspective_params,
  const tpbrt_film_t* const film, const tpbrt_params_list_t* const params) {
		if (perspective_params == TPBRT_NULL || film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FOV_STR	   = TPBRT_STRING_INIT("fov");

	static const tpbrt_float_t FOV_DEFAULT = 90.0f;

	const tpbrt_result_t res = tpbrt_camera_read_image(&perspective_params->frame_aspect_ratio, perspective_params->screen_window,
	  &perspective_params->lens_radius, &perspective_params->focal_distance, film, params);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, FOV_STR, FOV_DEFAULT, &perspective_params->fov);
}

/**
 * @brief Reads realistic parameters.
 * @param realistic_params Realistic data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup camera-private
 */
static tpbrt_result_t tpbrt_camera_read_realistic(tpbrt_camera_realistic_params_t* const realistic_params,
  const tpbrt_params_list_t* const params) {
		if (realistic_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t LENS_FILE_STR			 = TPBRT_STRING_INIT("lensfile");
	static const tpbrt_string_t APERTURE_DIAMETER_STR	 = TPBRT_STRING_INIT("aperturediameter");
	static const tpbrt_string_t FOCUS_DISTANCE_STR		 = TPBRT_STRING_INIT("focusdistance");
	static const tpbrt_string_t APERTURE_STR			 = TPBRT_STRING_INIT("aperture");

	static const tpbrt_string_t LENS_FILE_DEFAULT		 = TPBRT_EMPTY_STRING_INIT;
	static const tpbrt_float_t APERTURE_DIAMETER_DEFAULT = 1.0f;
	static const tpbrt_float_t FOCUS_DISTANCE_DEFAULT	 = 10.0f;
	static const tpbrt_string_t APERTURE_DEFAULT		 = TPBRT_EMPTY_STRING_INIT;

	tpbrt_result_t res = tpbrt_params_list_get_string(params, LENS_FILE_STR, LENS_FILE_DEFAULT, &realistic_params->lens_file);
		if (res != TPBRT_SUCCESS) { return res; }

	res =
	  tpbrt_params_list_get_float(params, APERTURE_DIAMETER_STR, APERTURE_DIAMETER_DEFAULT, &realistic_params->aperture_diameter);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, FOCUS_DISTANCE_STR, FOCUS_DISTANCE_DEFAULT, &realistic_params->focus_distance);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t aperture_val;
	res = tpbrt_params_list_get_string(params, APERTURE_STR, APERTURE_DEFAULT, &aperture_val);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(aperture_val) == TPBRT_TRUE) {
			realistic_params->aperture.type		  = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN;
			realistic_params->aperture.as.builtin = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_CIRCULAR;
			return TPBRT_SUCCESS;
		}

	tpbrt_camera_realistic_aperture_builtin_t builtin = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MAX_NUM + 1;
	res = tpbrt_camera_realistic_aperture_builtin_from_string(aperture_val, &builtin);
		if (res == TPBRT_SUCCESS) {
			tpbrt_string_free(&aperture_val);
			realistic_params->aperture.type		  = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN;
			realistic_params->aperture.as.builtin = builtin;
			return TPBRT_SUCCESS;
		}

	realistic_params->aperture.type			= TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_FILE_NAME;
	realistic_params->aperture.as.file_name = aperture_val;

	return TPBRT_SUCCESS;
}

/**
 * @brief Reads spherical parameters.
 * @param spherical_params Spherical data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup camera-private
 */
static tpbrt_result_t tpbrt_camera_read_spherical(tpbrt_camera_spherical_params_t* const spherical_params,
  const tpbrt_params_list_t* const params) {
		if (spherical_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t MAPPING_STR	  = TPBRT_STRING_INIT("mapping");

	// read by pbrt-v4 (and not used), without fields in the C API
	static const tpbrt_string_t LENS_PARAMS[] = { TPBRT_STRING_INIT("lensradius"), TPBRT_STRING_INIT("focaldistance"),
		TPBRT_STRING_INIT("frameaspectratio"), TPBRT_STRING_INIT("screenwindow") };
		for (tpbrt_size_t i = 0u; i < sizeof(LENS_PARAMS) / sizeof(LENS_PARAMS[0]); ++i) {
			tpbrt_params_list_mark_used(params, LENS_PARAMS[i]);
		}

	static const tpbrt_string_t MAPPING_DEFAULT = TPBRT_EMPTY_STRING_INIT;

	tpbrt_string_t mapping_val;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, MAPPING_STR, MAPPING_DEFAULT, &mapping_val);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(mapping_val) == TPBRT_TRUE) {
			spherical_params->mapping = TPBRT_CAMERA_SPHERICAL_MAPPING_EQUAL_AREA;
			return TPBRT_SUCCESS;
		}

	tpbrt_camera_spherical_mapping_t spherical_mapping;
	res = tpbrt_camera_spherical_mapping_from_string(mapping_val, &spherical_mapping);
	tpbrt_string_free(&mapping_val);
		if (res != TPBRT_SUCCESS) { return res; }

	spherical_params->mapping = spherical_mapping;

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_camera_create_info_init_default(tpbrt_camera_create_info_t* const info) {
		if (info == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (info == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(info, sizeof(tpbrt_camera_create_info_t));

	info->type				 = TPBRT_CAMERA_TYPE_PERSPECTIVE;

	const tpbrt_result_t res = tpbrt_params_list_init(&info->params);
		if (res != TPBRT_SUCCESS) { return res; }

	info->camera_transform.start_transform = TPBRT_TRANSFORM_HANDLE_INVALID;
	info->camera_transform.end_transform   = TPBRT_TRANSFORM_HANDLE_INVALID;
	info->interior_media_handle			   = TPBRT_MEDIA_HANDLE_INVALID;
	info->exterior_media_handle			   = TPBRT_MEDIA_HANDLE_INVALID;

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_camera_create_info_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_transform_animated_t transform, const tpbrt_media_handle_t interior_media_handle,
  const tpbrt_media_handle_t exterior_media_handle, tpbrt_camera_create_info_t* const info) {
		if (info == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (info == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(info, sizeof(tpbrt_camera_create_info_t));

	tpbrt_result_t res = tpbrt_params_list_init(&info->params);
		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_create_info_free(info);
			return res;
		}
	res = tpbrt_params_list_extend(&info->params, params);
		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_create_info_free(info);
			return res;
		}

	info->camera_transform		= transform;
	info->interior_media_handle = interior_media_handle;
	info->exterior_media_handle = exterior_media_handle;

	tpbrt_camera_type_t type;
	res = tpbrt_camera_type_from_string(type_str, &type);
		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_create_info_free(info);
			return res;
		}
	info->type = type;

	return TPBRT_SUCCESS;
}

void tpbrt_camera_create_info_free(tpbrt_camera_create_info_t* const info) {
		if (info == TPBRT_NULL) { return; }

	tpbrt_params_list_free(&info->params);
}

tpbrt_result_t tpbrt_camera_init(const tpbrt_camera_create_info_t* const info, const tpbrt_film_t* const film,
  tpbrt_camera_t* const camera) {
		if (camera == TPBRT_NULL || film == TPBRT_NULL || info == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (camera == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(camera, sizeof(tpbrt_camera_t));

	camera->interior_media_handle				 = info->interior_media_handle;
	camera->exterior_media_handle				 = info->exterior_media_handle;
	camera->type								 = info->type;
	camera->transform							 = info->camera_transform;

	static const tpbrt_string_t SHUTTER_OPEN_STR = TPBRT_STRING_INIT("shutteropen");
	tpbrt_result_t res = tpbrt_params_list_get_float(&info->params, SHUTTER_OPEN_STR, 0.0f, &camera->shutter_open);
		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_free(camera);
			return res;
		}

	static const tpbrt_string_t SHUTTER_CLOSE_STR = TPBRT_STRING_INIT("shutterclose");
	res = tpbrt_params_list_get_float(&info->params, SHUTTER_CLOSE_STR, 1.0f, &camera->shutter_close);
		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_free(camera);
			return res;
		}

		switch (camera->type) {
		default:
			case TPBRT_CAMERA_TYPE_ORTHOGRAPHIC: {
				res = tpbrt_camera_read_orthographic(&camera->as.orthographic, film, &info->params);
				break;
			}
			case TPBRT_CAMERA_TYPE_PERSPECTIVE: {
				res = tpbrt_camera_read_perspective(&camera->as.perspective, film, &info->params);
				break;
			}
			case TPBRT_CAMERA_TYPE_REALISTIC: {
				res = tpbrt_camera_read_realistic(&camera->as.realistic, &info->params);
				break;
			}
			case TPBRT_CAMERA_TYPE_SPHERICAL: {
				res = tpbrt_camera_read_spherical(&camera->as.spherical, &info->params);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_camera_free(camera);
			return res;
		}

	return TPBRT_SUCCESS;
}

void tpbrt_camera_free(tpbrt_camera_t* const camera) {
		if (camera == TPBRT_NULL) { return; }

		if (camera->type == TPBRT_CAMERA_TYPE_REALISTIC) {
			tpbrt_string_free(&camera->as.realistic.lens_file);

				if (camera->as.realistic.aperture.type == TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_FILE_NAME) {
					tpbrt_string_free(&camera->as.realistic.aperture.as.file_name);
				}
		}
}
