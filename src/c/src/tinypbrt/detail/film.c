#include <tinypbrt/pch.h>

#include <tinypbrt/detail/film_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/coord_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>

/**
 * @brief Film default X resolution.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_uint_t TPBRT_FILM_X_RES_DEFAULT				 = 1280;
/**
 * @brief Film default Y resolution.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_uint_t TPBRT_FILM_Y_RES_DEFAULT				 = 720;
/**
 * @brief Film default diagonal.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_float_t TPBRT_FILM_DIAGONAL_DEFAULT			 = 35.0f;
/**
 * @brief Film default filename.
 * @ingroup film-private
 */
static const tpbrt_string_t TPBRT_FILM_FILE_NAME_DEFAULT			 = TPBRT_STRING_INIT("pbrt.exr");
/**
 * @brief Film default save fp16.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_bool_t TPBRT_FILM_SAVE_FP16_DEFAULT			 = TPBRT_TRUE;
/**
 * @brief Film default iso.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_float_t TPBRT_FILM_ISO_DEFAULT				 = 100.0f;
/**
 * @brief Film default white balance.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_float_t TPBRT_FILM_WHITE_BALANCE_DEFAULT		 = 0.0f;
/**
 * @brief Film default sensor.
 * @ingroup film-private
 */
static const tpbrt_film_sensor_t TPBRT_FILM_SENSOR_DEFAULT			 = TPBRT_FILM_SENSOR_CIE_1931;
/**
 * @brief Film default max component value.
 * @ingroup film-private
 */
_TPBRT_CONSTANT tpbrt_float_t TPBRT_FILM_MAX_COMPONENT_VALUE_DEFAULT = INFINITY;

tpbrt_result_t tpbrt_film_type_from_string(const tpbrt_string_t type_str, tpbrt_film_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_FILM_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("rgb"),
		TPBRT_STRING_INIT("gbuffer"),
		TPBRT_STRING_INIT("spectral"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_FILM_TYPE; }

		for (tpbrt_film_type_t t = 0; t <= TPBRT_FILM_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_FILM_TYPE;
}

tpbrt_result_t tpbrt_film_sensor_from_string(const tpbrt_string_t sensor_str, tpbrt_film_sensor_t* const sensor) {
	static const tpbrt_string_t SENSORS_STRS[TPBRT_FILM_SENSOR_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("cie1931"),
		TPBRT_STRING_INIT("canon_eos_100d"),
		TPBRT_STRING_INIT("canon_eos_1dx_mkii"),
		TPBRT_STRING_INIT("canon_eos_200d"),
		TPBRT_STRING_INIT("canon_eos_200d_mkii"),
		TPBRT_STRING_INIT("canon_eos_5d"),
		TPBRT_STRING_INIT("canon_eos_5d_mkii"),
		TPBRT_STRING_INIT("canon_eos_5d_mkiii"),
		TPBRT_STRING_INIT("canon_eos_5d_mkiv"),
		TPBRT_STRING_INIT("canon_eos_5ds"),
		TPBRT_STRING_INIT("canon_eos_m"),
		TPBRT_STRING_INIT("hasselblad_l1d_20c"),
		TPBRT_STRING_INIT("nikon_d810"),
		TPBRT_STRING_INIT("nikon_d850"),
		TPBRT_STRING_INIT("sony_ilce_6400"),
		TPBRT_STRING_INIT("sony_ilce_7m3"),
		TPBRT_STRING_INIT("sony_ilce_7rm3"),
		TPBRT_STRING_INIT("sony_ilce_9"),
	};

		if (sensor == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(sensor_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_FILM_SENSOR; }

		for (tpbrt_film_sensor_t s = 0; s <= TPBRT_FILM_SENSOR_MAX_NUM; ++s) {
				if (tpbrt_string_equals(sensor_str, SENSORS_STRS[s]) == TPBRT_TRUE) {
					*sensor = s;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_FILM_SENSOR;
}

tpbrt_result_t tpbrt_film_init_default(tpbrt_film_t* film) {
		if (film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*film = (tpbrt_film_t) {
		.crop_window		 = { 0.0f, 1.0f,					 0.0f, 1.0f						},
		.pixel_bounds		 = { 0,	   TPBRT_FILM_X_RES_DEFAULT, 0,	   TPBRT_FILM_Y_RES_DEFAULT },
		.file_name			 = TPBRT_EMPTY_STRING,
		.sensor				 = TPBRT_FILM_SENSOR_DEFAULT,
		.x_resolution		 = TPBRT_FILM_X_RES_DEFAULT,
		.y_resolution		 = TPBRT_FILM_Y_RES_DEFAULT,
		.diagonal			 = TPBRT_FILM_DIAGONAL_DEFAULT,
		.save_fp16			 = TPBRT_FILM_SAVE_FP16_DEFAULT,
		.iso				 = TPBRT_FILM_ISO_DEFAULT,
		.white_balance		 = TPBRT_FILM_WHITE_BALANCE_DEFAULT,
		.max_component_value = TPBRT_FILM_MAX_COMPONENT_VALUE_DEFAULT,
		.type				 = TPBRT_FILM_TYPE_RGB,
		.color_space		 = TPBRT_COLOR_SPACE_SRGB,
	};

	const tpbrt_result_t res = tpbrt_string_copy(&film->file_name, TPBRT_FILM_FILE_NAME_DEFAULT);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	return TPBRT_SUCCESS;
}

/**
 * @brief Reads gbuffer parameters.
 * @param gbuffer Gbuffer data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup film-private
 */
static tpbrt_result_t tpbrt_film_read_gbuffer(tpbrt_film_gbuffer_params_t* const gbuffer,
  const tpbrt_params_list_t* const params) {
		if (gbuffer == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t COORD_SYS_STR				 = TPBRT_STRING_INIT("coordinatesystem");

	static const tpbrt_string_t COORD_SYS_DEFAULT_STR		 = TPBRT_EMPTY_STRING_INIT;
	static const tpbrt_coord_system_type_t COORD_SYS_DEFAULT = TPBRT_COORD_SYSTEM_TYPE_CAMERA;

	tpbrt_string_t coordinate_system_str;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, COORD_SYS_STR, COORD_SYS_DEFAULT_STR, &coordinate_system_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(coordinate_system_str) == TPBRT_TRUE) {
			gbuffer->coordinate_system = COORD_SYS_DEFAULT;
			return TPBRT_SUCCESS;
		}

	tpbrt_coord_system_type_t coordinate_system = TPBRT_COORD_SYSTEM_TYPE_MAX_NUM + 1;
	res											= tpbrt_coord_system_type_from_string(coordinate_system_str, &coordinate_system);
	tpbrt_string_free(&coordinate_system_str);
	gbuffer->coordinate_system = coordinate_system;

	return res;
}

/**
 * @brief Reads spectral parameters.
 * @param spectral Spectral data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup film-private
 */
static tpbrt_result_t tpbrt_film_read_spectral(tpbrt_film_spectral_params_t* const spectral,
  const tpbrt_params_list_t* const params) {
		if (spectral == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t N_BUCKETS_STR		 = TPBRT_STRING_INIT("nbuckets");
	static const tpbrt_string_t LAMBDA_MIN_STR		 = TPBRT_STRING_INIT("lambdamin");
	static const tpbrt_string_t LAMBDA_MAX_STR		 = TPBRT_STRING_INIT("lambdamax");

	_TPBRT_CONSTANT tpbrt_uint_t N_BUCKETS_DEFAULT	 = 16u;
	_TPBRT_CONSTANT tpbrt_float_t LAMBDA_MIN_DEFAULT = 360.0f;
	_TPBRT_CONSTANT tpbrt_float_t LAMBDA_MAX_DEFAULT = 830.0f;

	tpbrt_result_t res = tpbrt_params_list_get_uint(params, N_BUCKETS_STR, N_BUCKETS_DEFAULT, &spectral->nbuckets);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, LAMBDA_MIN_STR, LAMBDA_MIN_DEFAULT, &spectral->lambda_min);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, LAMBDA_MAX_STR, LAMBDA_MAX_DEFAULT, &spectral->lambda_max);
}

tpbrt_result_t tpbrt_film_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params, tpbrt_film_t* const film) {
		if (film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (film == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(film, sizeof(tpbrt_film_t));

	static const tpbrt_string_t X_RESOLUTION_STR		= TPBRT_STRING_INIT("xresolution");
	static const tpbrt_string_t Y_RESOLUTION_STR		= TPBRT_STRING_INIT("yresolution");
	static const tpbrt_string_t CROP_WINDOW_STR			= TPBRT_STRING_INIT("cropwindow");
	static const tpbrt_string_t PIXEL_BOUNDS_STR		= TPBRT_STRING_INIT("pixelbounds");
	static const tpbrt_string_t DIAGONAL_STR			= TPBRT_STRING_INIT("diagonal");
	static const tpbrt_string_t FILE_NAME_STR			= TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t SAVE_FP16_STR			= TPBRT_STRING_INIT("savefp16");
	static const tpbrt_string_t ISO_STR					= TPBRT_STRING_INIT("iso");
	static const tpbrt_string_t WHITE_BALANCE_STR		= TPBRT_STRING_INIT("whitebalance");
	static const tpbrt_string_t SENSOR_STR				= TPBRT_STRING_INIT("sensor");
	static const tpbrt_string_t MAX_COMPONENT_VALUE_STR = TPBRT_STRING_INIT("maxcomponentvalue");

	tpbrt_result_t res									= TPBRT_SUCCESS;
	film->type											= TPBRT_FILM_TYPE_RGB;
		if (tpbrt_string_empty(type_str) == TPBRT_FALSE) {
			tpbrt_film_type_t type = TPBRT_FILM_TYPE_MAX_NUM + 1;
			res					   = tpbrt_film_type_from_string(type_str, &type);
			film->type			   = type;
		}
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

		switch (film->type) {
		default:
			case TPBRT_FILM_TYPE_RGB: {
				res = TPBRT_SUCCESS;
				break;
			}
			case TPBRT_FILM_TYPE_GBUFFER: {
				res = tpbrt_film_read_gbuffer(&film->as.gbuffer, params);
				break;
			}
			case TPBRT_FILM_TYPE_SPECTRAL: {
				res = tpbrt_film_read_spectral(&film->as.spectral, params);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_uint(params, X_RESOLUTION_STR, TPBRT_FILM_X_RES_DEFAULT, &film->x_resolution);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_uint(params, Y_RESOLUTION_STR, TPBRT_FILM_Y_RES_DEFAULT, &film->y_resolution);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	tpbrt_float_array_t crop_window;
	res = tpbrt_params_list_get_floats_of_size(params, CROP_WINDOW_STR, 4u, &crop_window);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			film->crop_window[0] = 0.0f;
			film->crop_window[1] = 1.0f;
			film->crop_window[2] = 0.0f;
			film->crop_window[3] = 1.0f;
		}
		else if (res == TPBRT_SUCCESS) {
			tpbrt_memory_copy(film->crop_window, crop_window.data, sizeof(tpbrt_float_t) * 4u);
			tpbrt_float_array_free(&crop_window);
		}
		else {
			tpbrt_film_free(film);
			return res;
		}

	tpbrt_uint_array_t pixel_bounds;
	res = tpbrt_params_list_get_uints_of_size(params, PIXEL_BOUNDS_STR, 4u, &pixel_bounds);

		if (res == TPBRT_ERROR_NOT_FOUND) {
			film->pixel_bounds[0] = 0u;
			film->pixel_bounds[1] = film->x_resolution;
			film->pixel_bounds[2] = 0u;
			film->pixel_bounds[3] = film->y_resolution;
		}
		else if (res == TPBRT_SUCCESS) {
			tpbrt_memory_copy(film->pixel_bounds, pixel_bounds.data, sizeof(tpbrt_uint_t) * 4u);
			tpbrt_uint_array_free(&pixel_bounds);
		}
		else {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_float(params, DIAGONAL_STR, TPBRT_FILM_DIAGONAL_DEFAULT, &film->diagonal);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_string(params, FILE_NAME_STR, TPBRT_EMPTY_STRING, &film->file_name);
		if (res == TPBRT_SUCCESS && tpbrt_string_empty(film->file_name) == TPBRT_TRUE) {
			res = tpbrt_string_copy(&film->file_name, TPBRT_FILM_FILE_NAME_DEFAULT);
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	tpbrt_bool_t save_fp16;
	res = tpbrt_params_list_get_bool(params, SAVE_FP16_STR, TPBRT_FILM_SAVE_FP16_DEFAULT, &save_fp16);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}
	film->save_fp16 = save_fp16;

	res				= tpbrt_params_list_get_float(params, ISO_STR, TPBRT_FILM_ISO_DEFAULT, &film->iso);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_float(params, WHITE_BALANCE_STR, TPBRT_FILM_WHITE_BALANCE_DEFAULT, &film->white_balance);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	tpbrt_string_t sensor_str;
	res = tpbrt_params_list_get_string(params, SENSOR_STR, TPBRT_EMPTY_STRING, &sensor_str);
		if (tpbrt_string_empty(sensor_str) == TPBRT_TRUE) { film->sensor = TPBRT_FILM_SENSOR_DEFAULT; }
		else if (res == TPBRT_SUCCESS) {
			tpbrt_film_sensor_t sensor = TPBRT_FILM_SENSOR_MAX_NUM + 1;
			res						   = tpbrt_film_sensor_from_string(sensor_str, &sensor);
			tpbrt_string_free(&sensor_str);
			film->sensor = sensor;
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}

	res = tpbrt_params_list_get_float(params, MAX_COMPONENT_VALUE_STR, TPBRT_FILM_MAX_COMPONENT_VALUE_DEFAULT,
	  &film->max_component_value);
		if (res != TPBRT_SUCCESS) {
			tpbrt_film_free(film);
			return res;
		}
	return TPBRT_SUCCESS;
}

void tpbrt_film_free(tpbrt_film_t* const film) {
		if (film == TPBRT_NULL) { return; }

	tpbrt_string_free(&film->file_name);
}
