#include <tinypbrt/pch.h>

#include <tinypbrt/detail/filter_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>

tpbrt_result_t tpbrt_filter_type_from_string(const tpbrt_string_t type_str, tpbrt_filter_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_FILTER_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("box"),
		TPBRT_STRING_INIT("gaussian"),
		TPBRT_STRING_INIT("mitchell"),
		TPBRT_STRING_INIT("sinc"),
		TPBRT_STRING_INIT("triangle"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_FILTER_TYPE; }

		for (tpbrt_filter_type_t t = 0; t <= TPBRT_FILTER_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_FILTER_TYPE;
}

tpbrt_result_t tpbrt_filter_init_default(tpbrt_filter_t* const filter) {
		if (filter == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	_TPBRT_CONSTANT tpbrt_float_t X_RADIUS_DEFAULT = 1.5f;
	_TPBRT_CONSTANT tpbrt_float_t Y_RADIUS_DEFAULT = 1.5f;
	_TPBRT_CONSTANT tpbrt_float_t SIGMA_DEFAULT	   = 0.5f;

	*filter										   = (tpbrt_filter_t) {
		.type			   = TPBRT_FILTER_TYPE_GAUSSIAN,
		.x_radius		   = X_RADIUS_DEFAULT,
		.y_radius		   = Y_RADIUS_DEFAULT,
		.as.gaussian.sigma = SIGMA_DEFAULT,
	};
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads box parameters.
 * @param default_radius Output default radius.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup filter-private
 */
static tpbrt_result_t tpbrt_filter_read_box(tpbrt_float_t* const default_radius) {
		if (default_radius == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	_TPBRT_CONSTANT tpbrt_float_t BOX_RADIUS = 0.5f;

	*default_radius							 = BOX_RADIUS;
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads gaussian parameters.
 * @param gaussian Gaussian data.
 * @param params Parameters list.
 * @param default_radius Output default radius.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup filter-private
 */
static tpbrt_result_t tpbrt_filter_read_gaussian(tpbrt_filter_gaussian_params_t* const gaussian,
  const tpbrt_params_list_t* const params, tpbrt_float_t* const default_radius) {
		if (gaussian == TPBRT_NULL || default_radius == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t SIGMA_STR		  = TPBRT_STRING_INIT("sigma");

	_TPBRT_CONSTANT tpbrt_float_t GAUSSIAN_RADIUS = 1.5f;
	_TPBRT_CONSTANT tpbrt_float_t SIGMA_DEFAULT	  = 0.5f;

	*default_radius								  = GAUSSIAN_RADIUS;

	return tpbrt_params_list_get_float(params, SIGMA_STR, SIGMA_DEFAULT, &gaussian->sigma);
}

/**
 * @brief Reads mitchell parameters.
 * @param mitchell Mitchell data.
 * @param params Parameters list.
 * @param default_radius Output default radius.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup filter-private
 */
static tpbrt_result_t tpbrt_filter_read_mitchell(tpbrt_filter_mitchell_params_t* const mitchell,
  const tpbrt_params_list_t* const params, tpbrt_float_t* const default_radius) {
		if (mitchell == TPBRT_NULL || default_radius == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t B_STR			  = TPBRT_STRING_INIT("B");
	static const tpbrt_string_t C_STR			  = TPBRT_STRING_INIT("C");

	_TPBRT_CONSTANT tpbrt_float_t MITCHELL_RADIUS = 2.f;
	_TPBRT_CONSTANT tpbrt_float_t B_DEFAULT		  = 1.f / 3.f;
	_TPBRT_CONSTANT tpbrt_float_t C_DEFAULT		  = 1.f / 3.f;

	*default_radius								  = MITCHELL_RADIUS;

	const tpbrt_result_t res					  = tpbrt_params_list_get_float(params, B_STR, B_DEFAULT, &mitchell->b);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, C_STR, C_DEFAULT, &mitchell->c);
}

/**
 * @brief Reads sinc parameters.
 * @param sinc Sinc data.
 * @param params Parameters list.
 * @param default_radius Output default radius.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup filter-private
 */
static tpbrt_result_t tpbrt_filter_read_sinc(tpbrt_filter_sinc_params_t* const sinc, const tpbrt_params_list_t* const params,
  tpbrt_float_t* const default_radius) {
		if (sinc == TPBRT_NULL || default_radius == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t TAU_STR		  = TPBRT_STRING_INIT("tau");

	_TPBRT_CONSTANT tpbrt_float_t SINC_RADIUS = 4.f;
	_TPBRT_CONSTANT tpbrt_float_t TAU_DEFAULT = 3.f;

	*default_radius							  = SINC_RADIUS;

	return tpbrt_params_list_get_float(params, TAU_STR, TAU_DEFAULT, &sinc->tau);
}

/**
 * @brief Reads triangle parameters.
 * @param default_radius Output default radius.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup filter-private
 */
static tpbrt_result_t tpbrt_filter_read_triangle(tpbrt_float_t* const default_radius) {
		if (default_radius == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	_TPBRT_CONSTANT tpbrt_float_t TRIANGLE_RADIUS = 2.f;

	*default_radius								  = TRIANGLE_RADIUS;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_filter_init(const tpbrt_string_t type, const tpbrt_params_list_t* const params,
  tpbrt_filter_t* const filter) {
		if (filter == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (filter == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(filter, sizeof(tpbrt_filter_t));

	static const tpbrt_string_t X_RADIUS_STR = TPBRT_STRING_INIT("xradius");
	static const tpbrt_string_t Y_RADIUS_STR = TPBRT_STRING_INIT("yradius");

	tpbrt_filter_type_t filter_type;
	tpbrt_result_t res = tpbrt_filter_type_from_string(type, &filter_type);
		if (res != TPBRT_SUCCESS) { return res; }
	filter->type				 = filter_type;

	tpbrt_float_t default_radius = 0.0f;
		switch (filter->type) {
			case TPBRT_FILTER_TYPE_BOX: {
				res = tpbrt_filter_read_box(&default_radius);
				break;
			}
		default:
			case TPBRT_FILTER_TYPE_GAUSSIAN: {
				res = tpbrt_filter_read_gaussian(&filter->as.gaussian, params, &default_radius);
				break;
			}
			case TPBRT_FILTER_TYPE_MITCHELL: {
				res = tpbrt_filter_read_mitchell(&filter->as.mitchell, params, &default_radius);
				break;
			}
			case TPBRT_FILTER_TYPE_SINC: {
				res = tpbrt_filter_read_sinc(&filter->as.sinc, params, &default_radius);
				break;
			}
			case TPBRT_FILTER_TYPE_TRIANGLE: {
				res = tpbrt_filter_read_triangle(&default_radius);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, X_RADIUS_STR, default_radius, &filter->x_radius);
		if (res != TPBRT_SUCCESS) { return res; }


	return tpbrt_params_list_get_float(params, Y_RADIUS_STR, default_radius, &filter->y_radius);
}
