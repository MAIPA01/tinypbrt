#include <tinypbrt/pch.h>

#include <tinypbrt/detail/sampler_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>

tpbrt_result_t tpbrt_sampler_type_from_string(const tpbrt_string_t type_str, tpbrt_sampler_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_SAMPLER_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("halton"),
		TPBRT_STRING_INIT("independent"),
		TPBRT_STRING_INIT("paddedsobol"),
		TPBRT_STRING_INIT("sobol"),
		TPBRT_STRING_INIT("stratified"),
		TPBRT_STRING_INIT("zsobol"),
		TPBRT_STRING_INIT("pmj02bn"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SAMPLER_TYPE; }

		for (tpbrt_sampler_type_t t = 0; t <= TPBRT_SAMPLER_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_SAMPLER_TYPE;
}

tpbrt_result_t tpbrt_sampler_random_from_string(const tpbrt_string_t random_str, tpbrt_sampler_random_t* const random) {
	static const tpbrt_string_t RANDOMS_STRS[TPBRT_SAMPLER_RANDOM_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("none"),
		TPBRT_STRING_INIT("permutedigits"),
		TPBRT_STRING_INIT("owen"),
		TPBRT_STRING_INIT("fastowen"),
	};

		if (random == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(random_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SAMPLER_RANDOM; }

		for (tpbrt_sampler_random_t r = 0; r <= TPBRT_SAMPLER_RANDOM_MAX_NUM; ++r) {
				if (tpbrt_string_equals(random_str, RANDOMS_STRS[r]) == TPBRT_TRUE) {
					*random = r;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_SAMPLER_RANDOM;
}

/**
 * @brief Reads pixel samples parameters.
 * @param pixel_samples Pixel samples data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_pixel_samples(tpbrt_uint_t* const pixel_samples,
  const tpbrt_params_list_t* const params) {
		if (pixel_samples == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t PIXEL_SAMPLES_STR	   = TPBRT_STRING_INIT("pixelsamples");

	_TPBRT_CONSTANT tpbrt_uint_t PIXEL_SAMPLES_DEFAULT = 16u;

	return tpbrt_params_list_get_uint(params, PIXEL_SAMPLES_STR, PIXEL_SAMPLES_DEFAULT, pixel_samples);
}

/**
 * @brief Reads randomization parameters.
 * @param randomization Randomization data.
 * @param params Parameters list.
 * @param default_random Default randomization value.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_randomization(tpbrt_sampler_random_t* const randomization,
  const tpbrt_params_list_t* const params, const tpbrt_sampler_random_t default_random) {
		if (randomization == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t RANDOMIZATION_STR	  = TPBRT_STRING_INIT("randomization");

	static const tpbrt_string_t RANDOMIZATION_DEFAULT = TPBRT_EMPTY_STRING_INIT;

	tpbrt_string_t random_str;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, RANDOMIZATION_STR, RANDOMIZATION_DEFAULT, &random_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(random_str) == TPBRT_TRUE) {
			*randomization = default_random;
			return TPBRT_SUCCESS;
		}

	res = tpbrt_sampler_random_from_string(random_str, randomization);
	tpbrt_string_free(&random_str);
	return res;
}

/**
 * @brief Reads halton parameters.
 * @param halton Halton data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_halton(tpbrt_sampler_halton_params_t* const halton,
  const tpbrt_params_list_t* const params) {
		if (halton == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RANDOMIZATION_DEFAULT = TPBRT_SAMPLER_RANDOM_PERMUTE_DIGITS;

	tpbrt_result_t res										  = tpbrt_sampler_read_pixel_samples(&halton->pixel_samples, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM + 1;
	res									 = tpbrt_sampler_read_randomization(&randomization, params, RANDOMIZATION_DEFAULT);
	halton->randomization				 = randomization;

	return res;
}

/**
 * @brief Reads independent parameters.
 * @param independent Independent data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_independent(tpbrt_sampler_independent_params_t* const independent,
  const tpbrt_params_list_t* const params) {
		if (independent == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t PIXEL_SAMPLES_STR	   = TPBRT_STRING_INIT("pixelsamples");

	_TPBRT_CONSTANT tpbrt_uint_t PIXEL_SAMPLES_DEFAULT = 4u;

	return tpbrt_params_list_get_uint(params, PIXEL_SAMPLES_STR, PIXEL_SAMPLES_DEFAULT, &independent->pixel_samples);
}

/**
 * @brief Reads padded sobol parameters.
 * @param padded_sobol Padded sobol data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_padded_sobol(tpbrt_sampler_padded_sobol_params_t* const padded_sobol,
  const tpbrt_params_list_t* const params) {
		if (padded_sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RANDOMIZATION_DEFAULT = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_result_t res = tpbrt_sampler_read_pixel_samples(&padded_sobol->pixel_samples, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM + 1;
	res									 = tpbrt_sampler_read_randomization(&randomization, params, RANDOMIZATION_DEFAULT);
	padded_sobol->randomization			 = randomization;

	return res;
}

/**
 * @brief Reads sobol parameters.
 * @param sobol Sobol data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_sobol(tpbrt_sampler_sobol_params_t* const sobol,
  const tpbrt_params_list_t* const params) {
		if (sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RANDOMIZATION_DEFAULT = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_result_t res										  = tpbrt_sampler_read_pixel_samples(&sobol->pixel_samples, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM + 1;
	res									 = tpbrt_sampler_read_randomization(&randomization, params, RANDOMIZATION_DEFAULT);
	sobol->randomization				 = randomization;

	return res;
}

/**
 * @brief Reads stratified parameters.
 * @param stratified Stratified data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_stratified(tpbrt_sampler_stratified_params_t* const stratified,
  const tpbrt_params_list_t* const params) {
		if (stratified == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t JITTER_STR		   = TPBRT_STRING_INIT("jitter");
	static const tpbrt_string_t X_SAMPLES_STR	   = TPBRT_STRING_INIT("xsamples");
	static const tpbrt_string_t Y_SAMPLES_STR	   = TPBRT_STRING_INIT("ysamples");

	_TPBRT_CONSTANT tpbrt_bool_t JITTER_DEFAULT	   = TPBRT_TRUE;
	_TPBRT_CONSTANT tpbrt_uint_t X_SAMPLES_DEFAULT = 4u;
	_TPBRT_CONSTANT tpbrt_uint_t Y_SAMPLES_DEFAULT = 4u;

	tpbrt_bool_t jitter;
	tpbrt_result_t res = tpbrt_params_list_get_bool(params, JITTER_STR, JITTER_DEFAULT, &jitter);
		if (res != TPBRT_SUCCESS) { return res; }
	stratified->jitter = jitter;

	res				   = tpbrt_params_list_get_uint(params, X_SAMPLES_STR, X_SAMPLES_DEFAULT, &stratified->x_samples);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_uint(params, Y_SAMPLES_STR, Y_SAMPLES_DEFAULT, &stratified->y_samples);
}

/**
 * @brief Reads z sobol parameters.
 * @param z_sobol Z sobol data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup sampler-private
 */
static tpbrt_result_t tpbrt_sampler_read_z_sobol(tpbrt_sampler_z_sobol_params_t* const z_sobol,
  const tpbrt_params_list_t* const params) {
		if (z_sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RANDOMIZATION_DEFAULT = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_result_t res										  = tpbrt_sampler_read_pixel_samples(&z_sobol->pixel_samples, params);
		if (res != TPBRT_SUCCESS) { return res; }
	// pbrt-v4 keeps only the logarithm
	z_sobol->pixel_samples				 = tpbrt_previous_power_of_two(z_sobol->pixel_samples);

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM + 1;
	res									 = tpbrt_sampler_read_randomization(&randomization, params, RANDOMIZATION_DEFAULT);
	z_sobol->randomization				 = randomization;

	return res;
}

tpbrt_result_t tpbrt_sampler_init_default(tpbrt_sampler_t* const sampler) {
		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(sampler, sizeof(tpbrt_sampler_t));

	_TPBRT_CONSTANT tpbrt_uint_t PIXEL_SAMPLES_DEFAULT = 16u;

	sampler->seed									   = 0;
	sampler->type									   = TPBRT_SAMPLER_TYPE_Z_SOBOL;
	sampler->as.z_sobol.pixel_samples				   = PIXEL_SAMPLES_DEFAULT;
	sampler->as.z_sobol.randomization				   = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_sampler_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  tpbrt_sampler_t* sampler) {
		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(sampler, sizeof(tpbrt_sampler_t));

	static const tpbrt_string_t SEED_STR	 = TPBRT_STRING_INIT("seed");

	_TPBRT_CONSTANT tpbrt_int_t SEED_DEFAULT = 0;

	tpbrt_result_t res						 = tpbrt_params_list_get_int(params, SEED_STR, SEED_DEFAULT, &sampler->seed);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_sampler_type_t type;
	res = tpbrt_sampler_type_from_string(type_str, &type);
		if (res != TPBRT_SUCCESS) { return res; }
	sampler->type = type;

		switch (sampler->type) {
		default:
			case TPBRT_SAMPLER_TYPE_HALTON: {
				res = tpbrt_sampler_read_halton(&sampler->as.halton, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_INDEPENDENT: {
				res = tpbrt_sampler_read_independent(&sampler->as.independent, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_PADDED_SOBOL: {
				res = tpbrt_sampler_read_padded_sobol(&sampler->as.padded_sobol, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_SOBOL: {
				res = tpbrt_sampler_read_sobol(&sampler->as.sobol, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_STRATIFIED: {
				res = tpbrt_sampler_read_stratified(&sampler->as.stratified, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_Z_SOBOL: {
				res = tpbrt_sampler_read_z_sobol(&sampler->as.z_sobol, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_PMJ02BN: {
				res = tpbrt_sampler_read_pixel_samples(&sampler->as.pmj02bn.pixel_samples, params);
				break;
			}
		}

	return res;
}
