#include <tinypbrt/pch.h>

#include <tinypbrt/detail/light_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/param_internal.h>

#pragma region LIGHT_SOURCE

tpbrt_result_t tpbrt_light_source_type_from_string(const tpbrt_string_t type_str, tpbrt_light_source_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_LIGHT_SOURCE_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("distant"),
		TPBRT_STRING_INIT("goniometric"),
		TPBRT_STRING_INIT("infinite"),
		TPBRT_STRING_INIT("point"),
		TPBRT_STRING_INIT("projection"),
		TPBRT_STRING_INIT("spot"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_LIGHT_SOURCE_TYPE; }

		for (tpbrt_light_source_type_t t = 0; t <= TPBRT_LIGHT_SOURCE_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_LIGHT_SOURCE_TYPE;
}

/**
 * @brief Reads distant parameters.
 * @param distant Distant data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_distant(tpbrt_light_source_distant_params_t* const distant,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (distant == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t L_STR	   = TPBRT_STRING_INIT("L");
	static const tpbrt_string_t FROM_STR   = TPBRT_STRING_INIT("from");
	static const tpbrt_string_t TO_STR	   = TPBRT_STRING_INIT("to");

	const tpbrt_spectrum_t l_default	   = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);
	static const tpbrt_vec3_t FROM_DEFAULT = TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);
	static const tpbrt_vec3_t TO_DEFAULT   = TPBRT_VEC3_INIT(0.0f, 0.0f, 1.0f);

	tpbrt_result_t res					   = tpbrt_params_list_get_spectrum(params, L_STR, &l_default, &distant->l);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point(params, FROM_STR, FROM_DEFAULT, &distant->from);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_point(params, TO_STR, TO_DEFAULT, &distant->to);
}

/**
 * @brief Reads goniometric parameters.
 * @param goniometric Goniometric data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_goniometric(tpbrt_light_source_goniometric_params_t* const goniometric,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (goniometric == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FILE_NAME_STR	  = TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t I_STR			  = TPBRT_STRING_INIT("I");

	static const tpbrt_string_t FILE_NAME_DEFAULT = TPBRT_EMPTY_STRING_INIT;
	const tpbrt_spectrum_t i_default			  = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);

	const tpbrt_result_t res = tpbrt_params_list_get_string(params, FILE_NAME_STR, FILE_NAME_DEFAULT, &goniometric->file_name);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_spectrum(params, I_STR, &i_default, &goniometric->i);
}

/**
 * @brief Reads infinite parameters.
 * @param infinite Infinite data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_infinite(tpbrt_light_source_infinite_params_t* const infinite,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (infinite == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FILE_NAME_STR	  = TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t PORTAL_STR		  = TPBRT_STRING_INIT("portal");
	static const tpbrt_string_t L_STR			  = TPBRT_STRING_INIT("L");

	static const tpbrt_string_t FILE_NAME_DEFAULT = TPBRT_EMPTY_STRING_INIT;
	const tpbrt_spectrum_t l_default			  = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);

	tpbrt_result_t res = tpbrt_params_list_get_string(params, FILE_NAME_STR, FILE_NAME_DEFAULT, &infinite->file_name);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_point3_array_t points;
	res = tpbrt_params_list_get_point3s_of_size(params, PORTAL_STR, 4u, &points);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

		if (res == TPBRT_SUCCESS) {
			tpbrt_memory_copy(infinite->portal, points.data, sizeof(tpbrt_point3_t) * 4u);
			tpbrt_vec3_array_free(&points);
		}

	return tpbrt_params_list_get_spectrum(params, L_STR, &l_default, &infinite->l);
}

/**
 * @brief Reads point parameters.
 * @param point Point data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_point(tpbrt_light_source_point_params_t* const point,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (point == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t I_STR	   = TPBRT_STRING_INIT("I");
	static const tpbrt_string_t FROM_STR   = TPBRT_STRING_INIT("from");

	const tpbrt_spectrum_t i_default	   = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);
	static const tpbrt_vec3_t FROM_DEFAULT = TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);

	const tpbrt_result_t res			   = tpbrt_params_list_get_spectrum(params, I_STR, &i_default, &point->i);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_point(params, FROM_STR, FROM_DEFAULT, &point->from);
}

/**
 * @brief Reads projection parameters.
 * @param projection Projection data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_projection(tpbrt_light_source_projection_params_t* const projection,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (projection == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t I_STR		  = TPBRT_STRING_INIT("I");
	static const tpbrt_string_t FOV_STR		  = TPBRT_STRING_INIT("fov");
	static const tpbrt_string_t FILE_NAME_STR = TPBRT_STRING_INIT("filename");

	const tpbrt_spectrum_t i_default		  = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);
	_TPBRT_CONSTANT tpbrt_float_t FOV_DEFAULT = 90.0f;

	tpbrt_result_t res						  = tpbrt_params_list_get_spectrum(params, I_STR, &i_default, &projection->i);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, FOV_STR, FOV_DEFAULT, &projection->fov);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_string_required(params, FILE_NAME_STR, &projection->file_name);
}

/**
 * @brief Reads spot parameters.
 * @param spot Spot data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_light_source_read_spot(tpbrt_light_source_spot_params_t* const spot,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (spot == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t I_STR					   = TPBRT_STRING_INIT("I");
	static const tpbrt_string_t FROM_STR				   = TPBRT_STRING_INIT("from");
	static const tpbrt_string_t TO_STR					   = TPBRT_STRING_INIT("to");
	static const tpbrt_string_t CONE_ANGLE_STR			   = TPBRT_STRING_INIT("coneangle");
	static const tpbrt_string_t CONE_DELTA_ANGLE_STR	   = TPBRT_STRING_INIT("conedeltaangle");

	const tpbrt_spectrum_t i_default					   = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);
	static const tpbrt_vec3_t FROM_DEFAULT				   = TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);
	static const tpbrt_vec3_t TO_DEFAULT				   = TPBRT_VEC3_INIT(0.0f, 0.0f, 1.0f);
	_TPBRT_CONSTANT tpbrt_float_t CONE_ANGLE_DEFAULT	   = 30.0f;
	_TPBRT_CONSTANT tpbrt_float_t CONE_DELTA_ANGLE_DEFAULT = 5.0f;

	tpbrt_result_t res									   = tpbrt_params_list_get_spectrum(params, I_STR, &i_default, &spot->i);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point(params, FROM_STR, FROM_DEFAULT, &spot->from);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point(params, TO_STR, TO_DEFAULT, &spot->to);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, CONE_ANGLE_STR, CONE_ANGLE_DEFAULT, &spot->cone_angle);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, CONE_DELTA_ANGLE_STR, CONE_DELTA_ANGLE_DEFAULT, &spot->cone_delta_angle);
}

tpbrt_result_t tpbrt_light_source_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_color_space_t color_space, const tpbrt_transform_handle_t transform,
  const tpbrt_media_handle_t interior_media_handle, const tpbrt_media_handle_t exterior_media_handle,
  tpbrt_light_source_t* const light_source) {
		if (light_source == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (light_source == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(light_source, sizeof(tpbrt_light_source_t));

	light_source->transform				= transform;
	light_source->color_space			= color_space;
	light_source->interior_media_handle = interior_media_handle;
	light_source->exterior_media_handle = exterior_media_handle;

	tpbrt_light_source_type_t light_type;
	tpbrt_result_t res = tpbrt_light_source_type_from_string(type_str, &light_type);
		if (res != TPBRT_SUCCESS) {
			tpbrt_light_source_free(light_source);
			return res;
		}
	light_source->type							= light_type;

	static const tpbrt_string_t POWER_STR		= TPBRT_STRING_INIT("power");
	static const tpbrt_string_t ILLUMINANCE_STR = TPBRT_STRING_INIT("illuminance");
	static const tpbrt_string_t SCALE_STR		= TPBRT_STRING_INIT("scale");

	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT = 1.0f;

	res = tpbrt_params_list_get_opt_float(params, POWER_STR, &light_source->power_illuminance);
		if (res != TPBRT_SUCCESS) {
			tpbrt_light_source_free(light_source);
			return res;
		}

		if (light_source->power_illuminance.has_value == TPBRT_FALSE) {
			res = tpbrt_params_list_get_opt_float(params, ILLUMINANCE_STR, &light_source->power_illuminance);
				if (res != TPBRT_SUCCESS) {
					tpbrt_light_source_free(light_source);
					return res;
				}
		}

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &light_source->scale);
		if (res != TPBRT_SUCCESS) {
			tpbrt_light_source_free(light_source);
			return res;
		}

	tpbrt_spectrum_builtin_t current_color_space_illuminant;
		switch (color_space) {
			case TPBRT_COLOR_SPACE_ACES_2065_1: {
				current_color_space_illuminant = TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60;
				break;
			}
		case TPBRT_COLOR_SPACE_REC_2020:
		case TPBRT_COLOR_SPACE_DCI_P3:
		default:
			case TPBRT_COLOR_SPACE_SRGB: {
				current_color_space_illuminant = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65;
				break;
			}
		}

		switch (light_source->type) {
		default:
			case TPBRT_LIGHT_SOURCE_TYPE_DISTANT: {
				res = tpbrt_light_source_read_distant(&light_source->as.distant, params, current_color_space_illuminant);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_GONIOMETRIC: {
				res = tpbrt_light_source_read_goniometric(&light_source->as.goniometric, params, current_color_space_illuminant);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_INFINITE: {
				res = tpbrt_light_source_read_infinite(&light_source->as.infinite, params, current_color_space_illuminant);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_POINT: {
				res = tpbrt_light_source_read_point(&light_source->as.point, params, current_color_space_illuminant);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_PROJECTION: {
				res = tpbrt_light_source_read_projection(&light_source->as.projection, params, current_color_space_illuminant);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_SPOT: {
				res = tpbrt_light_source_read_spot(&light_source->as.spot, params, current_color_space_illuminant);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_light_source_free(light_source);
			return res;
		}

	return TPBRT_SUCCESS;
}

void tpbrt_light_source_free(tpbrt_light_source_t* const light_source) {
		if (light_source == TPBRT_NULL) { return; }

		switch (light_source->type) {
			case TPBRT_LIGHT_SOURCE_TYPE_DISTANT: {
				tpbrt_light_source_distant_params_t* params = &light_source->as.distant;

				tpbrt_spectrum_free(&params->l);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_GONIOMETRIC: {
				tpbrt_light_source_goniometric_params_t* params = &light_source->as.goniometric;

				tpbrt_string_free(&params->file_name);
				tpbrt_spectrum_free(&params->i);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_INFINITE: {
				tpbrt_light_source_infinite_params_t* params = &light_source->as.infinite;

				tpbrt_string_free(&params->file_name);
				tpbrt_spectrum_free(&params->l);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_POINT: {
				tpbrt_light_source_point_params_t* params = &light_source->as.point;

				tpbrt_spectrum_free(&params->i);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_PROJECTION: {
				tpbrt_light_source_projection_params_t* params = &light_source->as.projection;

				tpbrt_string_free(&params->file_name);
				tpbrt_spectrum_free(&params->i);
				break;
			}
			case TPBRT_LIGHT_SOURCE_TYPE_SPOT: {
				tpbrt_light_source_spot_params_t* params = &light_source->as.spot;

				tpbrt_spectrum_free(&params->i);
				break;
			}
			default: {
				break;
			}
		}
}

#pragma endregion

#pragma region AREA_LIGHT

tpbrt_result_t tpbrt_area_light_type_from_string(const tpbrt_string_t type_str, tpbrt_area_light_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_AREA_LIGHT_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("diffuse"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_AREA_LIGHT_TYPE; }

		for (tpbrt_area_light_type_t t = 0; t <= TPBRT_AREA_LIGHT_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_AREA_LIGHT_TYPE;
}

/**
 * @brief Reads diffuse parameters.
 * @param diffuse Diffuse data.
 * @param params Parameters list.
 * @param current_color_space_illuminant Current color space illuminant.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup light-private
 */
static tpbrt_result_t tpbrt_area_light_read_diffuse(tpbrt_area_light_diffuse_params_t* const diffuse,
  const tpbrt_params_list_t* const params, const tpbrt_spectrum_builtin_t current_color_space_illuminant) {
		if (diffuse == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FILE_NAME_STR	   = TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t L_STR			   = TPBRT_STRING_INIT("L");
	static const tpbrt_string_t TWO_SIDED_STR	   = TPBRT_STRING_INIT("twosided");

	static const tpbrt_string_t FILE_NAME_DEFAULT  = TPBRT_EMPTY_STRING_INIT;
	const tpbrt_spectrum_t l_default			   = TPBRT_SPECTRUM_BUILTIN_INIT(current_color_space_illuminant);
	_TPBRT_CONSTANT tpbrt_bool_t TWO_SIDED_DEFAULT = TPBRT_FALSE;

	tpbrt_result_t res = tpbrt_params_list_get_string(params, FILE_NAME_STR, FILE_NAME_DEFAULT, &diffuse->file_name);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, L_STR, &l_default, &diffuse->l);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bool_t two_sided = TWO_SIDED_DEFAULT;
	res					   = tpbrt_params_list_get_bool(params, TWO_SIDED_STR, TWO_SIDED_DEFAULT, &two_sided);
	diffuse->two_sided	   = two_sided;

	return res;
}

tpbrt_result_t tpbrt_area_light_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_color_space_t color_space, tpbrt_area_light_t* const area_light) {
		if (area_light == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (area_light == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(area_light, sizeof(tpbrt_area_light_t));

	tpbrt_area_light_type_t area_light_type;
	tpbrt_result_t res = tpbrt_area_light_type_from_string(type_str, &area_light_type);
		if (res != TPBRT_SUCCESS) {
			tpbrt_area_light_free(area_light);
			return res;
		}
	area_light->type							= area_light_type;
	area_light->color_space						= color_space;

	static const tpbrt_string_t POWER_STR		= TPBRT_STRING_INIT("power");
	static const tpbrt_string_t SCALE_STR		= TPBRT_STRING_INIT("scale");

	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT = 1.0f;

	res											= tpbrt_params_list_get_opt_float(params, POWER_STR, &area_light->power);
		if (res != TPBRT_SUCCESS) {
			tpbrt_area_light_free(area_light);
			return res;
		}

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &area_light->scale);
		if (res != TPBRT_SUCCESS) {
			tpbrt_area_light_free(area_light);
			return res;
		}

	tpbrt_spectrum_builtin_t current_color_space_illuminant;
		switch (color_space) {
			case TPBRT_COLOR_SPACE_ACES_2065_1: {
				current_color_space_illuminant = TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60;
				break;
			}
		case TPBRT_COLOR_SPACE_REC_2020:
		case TPBRT_COLOR_SPACE_DCI_P3:
		default:
			case TPBRT_COLOR_SPACE_SRGB: {
				current_color_space_illuminant = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65;
				break;
			}
		}

		switch (area_light->type) {
		default:
			case TPBRT_AREA_LIGHT_TYPE_DIFFUSE: {
				res = tpbrt_area_light_read_diffuse(&area_light->as.diffuse, params, current_color_space_illuminant);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_area_light_free(area_light);
			return res;
		}

	return TPBRT_SUCCESS;
}

void tpbrt_area_light_free(tpbrt_area_light_t* const area_light) {
		if (area_light == TPBRT_NULL) { return; }

		if (area_light->type == TPBRT_AREA_LIGHT_TYPE_DIFFUSE) {
			tpbrt_area_light_diffuse_params_t* params = &area_light->as.diffuse;

			tpbrt_string_free(&params->file_name);
			tpbrt_spectrum_free(&params->l);
		}
}

#pragma endregion

#pragma region LIGHTS_LIST
/**
 * @brief Initializes empty light sources list with type conversion.
 * @ingroup light-private
 */
#define TPBRT_EMPTY_LIGHTS_SOURCES_LIST (tpbrt_lights_sources_list_t) { .lights = TPBRT_NULL, .count = 0 }
/**
 * @brief Initializes empty area lights list with type conversion.
 * @ingroup light-private
 */
#define TPBRT_EMPTY_AREA_LIGHTS_LIST (tpbrt_area_lights_list_t) { .lights = TPBRT_NULL, .count = 0 }

/**
 * @brief Initializes empty lights with type conversion.
 * @ingroup light-private
 */
#define TPBRT_EMPTY_LIGHTS_LIST                                                                                              \
	(tpbrt_lights_list_t) { .lights_sources = TPBRT_EMPTY_LIGHTS_SOURCES_LIST, .area_lights = TPBRT_EMPTY_AREA_LIGHTS_LIST }

tpbrt_result_t tpbrt_lights_list_init(tpbrt_lights_list_t* const lights_list) {
		if (lights_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*lights_list = TPBRT_EMPTY_LIGHTS_LIST;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_lights_list_append_light_source(tpbrt_lights_list_t* const lights_list,
  const tpbrt_light_source_t* const light_source) {
		if (light_source == TPBRT_NULL || lights_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_lights_sources_list_t* const lights_sources = &lights_list->lights_sources;

	tpbrt_light_source_t* const new_list =
	  tpbrt_array_reserve_append(lights_sources->lights, lights_sources->count, sizeof(tpbrt_light_source_t));
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	lights_sources->lights						  = new_list;
	lights_sources->lights[lights_sources->count] = *light_source;
	++lights_sources->count;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_lights_list_append_area_light(tpbrt_lights_list_t* const lights_list,
  tpbrt_area_light_handle_t* const handle, const tpbrt_area_light_t* const area_light) {
		if (area_light == TPBRT_NULL || lights_list == TPBRT_NULL || handle == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_area_lights_list_t* const area_lights = &lights_list->area_lights;

	const tpbrt_size_t new_count				= area_lights->count + 1u;

	tpbrt_area_light_t* const new_list =
	  tpbrt_array_reserve_append(area_lights->lights, area_lights->count, sizeof(tpbrt_area_light_t));
		if (new_list == TPBRT_NULL) {
			*handle = TPBRT_AREA_LIGHT_HANDLE_INVALID;
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	area_lights->lights							= new_list;
	area_lights->lights[area_lights->count]		= *area_light;
	area_lights->lights[area_lights->count].idx = (tpbrt_area_light_idx_t)area_lights->count;
	handle->area_light_idx						= (tpbrt_area_light_idx_t)area_lights->count;
	area_lights->count							= new_count;
	return TPBRT_SUCCESS;
}

void tpbrt_lights_list_shrink_to_fit(tpbrt_lights_list_t* const lights_list) {
		if (lights_list == TPBRT_NULL) { return; }
	lights_list->lights_sources.lights = tpbrt_array_shrink_to_fit(lights_list->lights_sources.lights,
	  lights_list->lights_sources.count, sizeof(tpbrt_light_source_t));
	lights_list->area_lights.lights =
	  tpbrt_array_shrink_to_fit(lights_list->area_lights.lights, lights_list->area_lights.count, sizeof(tpbrt_area_light_t));
}

void tpbrt_lights_list_free(tpbrt_lights_list_t* const lights_list) {
		if (lights_list == TPBRT_NULL) { return; }

	const tpbrt_lights_sources_list_t* const lights_sources = &lights_list->lights_sources;
		if (lights_sources->lights != TPBRT_NULL) {
				for (tpbrt_size_t i = 0; i < lights_sources->count; ++i) { tpbrt_light_source_free(lights_sources->lights + i); }

			tpbrt_free(lights_sources->lights);
		}

	const tpbrt_area_lights_list_t* const area_lights = &lights_list->area_lights;
		if (area_lights->lights != TPBRT_NULL) {
				for (tpbrt_size_t i = 0; i < area_lights->count; ++i) { tpbrt_area_light_free(area_lights->lights + i); }

			tpbrt_free(area_lights->lights);
		}

	*lights_list = TPBRT_EMPTY_LIGHTS_LIST;
}

/**
 * @brief Checks if light sources list is empty.
 * @param lights_sources Light sources list to check.
 * @return TPBRT_TRUE if light sources list is empty else TPBRT_FALSE.
 * @ingroup light-private
 */
static tpbrt_bool_t tpbrt_lights_list_lights_sources_empty(const tpbrt_lights_sources_list_t lights_sources) {
	return lights_sources.lights == TPBRT_NULL || lights_sources.count == 0 ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Checks if area lights list is empty.
 * @param area_lights Area lights list to check.
 * @return TPBRT_TRUE if area lights list is empty else TPBRT_FALSE.
 * @ingroup light-private
 */
static tpbrt_bool_t tpbrt_lights_list_area_lights_empty(const tpbrt_area_lights_list_t* const area_lights) {
	return area_lights->lights == TPBRT_NULL || area_lights->count == 0 ? TPBRT_TRUE : TPBRT_FALSE;
}

tpbrt_bool_t tpbrt_lights_list_empty(const tpbrt_lights_list_t* const lights_list) {
		if (lights_list == TPBRT_NULL) { return TPBRT_TRUE; }
	return tpbrt_lights_list_lights_sources_empty(lights_list->lights_sources) == TPBRT_TRUE &&
			   tpbrt_lights_list_area_lights_empty(&lights_list->area_lights) == TPBRT_TRUE ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

#pragma endregion

#pragma region API

tpbrt_result_t tpbrt_get_area_light_by_handle(const tpbrt_area_lights_list_t* const area_lights_list,
  const tpbrt_area_light_handle_t handle, const tpbrt_area_light_t** const area_light) {
		if (area_light == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (handle.area_light_idx == TPBRT_AREA_LIGHT_IDX_INVALID || handle.area_light_idx >= area_lights_list->count) {
			*area_light = TPBRT_NULL;
			return TPBRT_ERROR_INVALID_HANDLE;
		}

	*area_light = area_lights_list->lights + handle.area_light_idx;
	return TPBRT_SUCCESS;
}

#pragma endregion
