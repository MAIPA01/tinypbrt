#include <tinypbrt/pch.h>

#include <tinypbrt/detail/sampler_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/param_internal.h>

tpbrt_error_t tpbrt_sampler_type_from_string(const tpbrt_string_t type_str, tpbrt_sampler_type_t* const type) {
	static const tpbrt_string_t TypesStrs[TPBRT_SAMPLER_TYPE_MAX_NUM] = {
		TPBRT_STRING_INIT("halton"), TPBRT_STRING_INIT("independent"), TPBRT_STRING_INIT("paddedsobol"),
		TPBRT_STRING_INIT("sobol"),	 TPBRT_STRING_INIT("stratified"),  TPBRT_STRING_INIT("zsobol"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SAMPLER_TYPE; }

		for (tpbrt_sampler_type_t t = 0; t < TPBRT_SAMPLER_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TypesStrs[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_ERROR_NONE;
				}
		}

	return TPBRT_ERROR_INVALID_SAMPLER_TYPE;
}

tpbrt_error_t tpbrt_sampler_random_from_string(const tpbrt_string_t random_str, tpbrt_sampler_random_t* const random) {
	static const tpbrt_string_t RandomsStrs[TPBRT_SAMPLER_RANDOM_MAX_NUM] = {
		TPBRT_STRING_INIT("none"),
		TPBRT_STRING_INIT("permutedigits"),
		TPBRT_STRING_INIT("owen"),
		TPBRT_STRING_INIT("fastowen"),
	};

		if (random == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(random_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SAMPLER_RANDOM; }

		for (tpbrt_sampler_random_t r = 0; r < TPBRT_SAMPLER_RANDOM_MAX_NUM; ++r) {
				if (tpbrt_string_equals(random_str, RandomsStrs[r]) == TPBRT_TRUE) {
					*random = r;
					return TPBRT_ERROR_NONE;
				}
		}

	return TPBRT_ERROR_INVALID_SAMPLER_RANDOM;
}

/**
 * @brief Reads pixel samples parameters.
 * @param pixel_samples Pixel samples data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_pixel_samples(tpbrt_uint_t* const pixel_samples,
													  const tpbrt_params_list_t* const params) {
		if (pixel_samples == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t PixelSamplesStr	  = TPBRT_STRING_INIT("pixelsamples");

	static const tpbrt_uint_t PixelSamplesDefault = 16u;

	return tpbrt_params_list_get_uint(params, PixelSamplesStr, PixelSamplesDefault, pixel_samples);
}

/**
 * @brief Reads randomization parameters.
 * @param randomization Randomization data.
 * @param params Parameters list.
 * @param default_random Default randomization value.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_randomization(tpbrt_sampler_random_t* const randomization,
													  const tpbrt_params_list_t* const params,
													  const tpbrt_sampler_random_t default_random) {
		if (randomization == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t RandomizationStr	 = TPBRT_STRING_INIT("randomization");

	static const tpbrt_string_t RandomizationDefault = TPBRT_EMPTY_STRING_INIT;

	tpbrt_string_t random_str;
	tpbrt_error_t err = tpbrt_params_list_get_string(params, RandomizationStr, RandomizationDefault, &random_str);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (tpbrt_string_empty(random_str) == TPBRT_TRUE) {
			*randomization = default_random;
			return TPBRT_ERROR_NONE;
		}

	err = tpbrt_sampler_random_from_string(random_str, randomization);
	tpbrt_string_free(&random_str);
	return err;
}

/**
 * @brief Reads halton parameters.
 * @param halton Halton data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_halton(tpbrt_sampler_halton_params_t* const halton,
											   const tpbrt_params_list_t* const params) {
		if (halton == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RandomizationDefault = TPBRT_SAMPLER_RANDOM_PERMUTE_DIGITS;

	tpbrt_error_t err										 = tpbrt_sampler_read_pixel_samples(&halton->pixel_samples, params);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM;
	err									 = tpbrt_sampler_read_randomization(&randomization, params, RandomizationDefault);
	halton->randomization				 = randomization;

	return err;
}

/**
 * @brief Reads independent parameters.
 * @param independent Independent data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_independent(tpbrt_sampler_independent_params_t* const independent,
													const tpbrt_params_list_t* const params) {
		if (independent == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_sampler_read_pixel_samples(&independent->pixel_samples, params);
}

/**
 * @brief Reads padded sobol parameters.
 * @param padded_sobol Padded sobol data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_padded_sobol(tpbrt_sampler_padded_sobol_params_t* const padded_sobol,
													 const tpbrt_params_list_t* const params) {
		if (padded_sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RandomizationDefault = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_error_t err = tpbrt_sampler_read_pixel_samples(&padded_sobol->pixel_samples, params);
		if (err != TPBRT_ERROR_NONE) { return err; }
	padded_sobol->pixel_samples			 = tpbrt_next_power_of_two(padded_sobol->pixel_samples);

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM;
	err									 = tpbrt_sampler_read_randomization(&randomization, params, RandomizationDefault);
	padded_sobol->randomization			 = randomization;

	return err;
}

/**
 * @brief Reads sobol parameters.
 * @param sobol Sobol data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_sobol(tpbrt_sampler_sobol_params_t* const sobol,
											  const tpbrt_params_list_t* const params) {
		if (sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RandomizationDefault = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_error_t err										 = tpbrt_sampler_read_pixel_samples(&sobol->pixel_samples, params);
		if (err != TPBRT_ERROR_NONE) { return err; }
	sobol->pixel_samples				 = tpbrt_next_power_of_two(sobol->pixel_samples);

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM;
	err									 = tpbrt_sampler_read_randomization(&randomization, params, RandomizationDefault);
	sobol->randomization				 = randomization;

	return err;
}

/**
 * @brief Reads stratified parameters.
 * @param stratified Stratified data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_stratified(tpbrt_sampler_stratified_params_t* const stratified,
												   const tpbrt_params_list_t* const params) {
		if (stratified == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t JitterStr	  = TPBRT_STRING_INIT("jitter");
	static const tpbrt_string_t XSamplesStr	  = TPBRT_STRING_INIT("xsamples");
	static const tpbrt_string_t YSamplesStr	  = TPBRT_STRING_INIT("ysamples");

	static const tpbrt_bool_t JitterDefault	  = TPBRT_TRUE;
	static const tpbrt_uint_t XSamplesDefault = 4u;
	static const tpbrt_uint_t YSamplesDefault = 4u;

	tpbrt_bool_t jitter;
	tpbrt_error_t err = tpbrt_params_list_get_bool(params, JitterStr, JitterDefault, &jitter);
		if (err != TPBRT_ERROR_NONE) { return err; }
	stratified->jitter = jitter;

	err				   = tpbrt_params_list_get_uint(params, XSamplesStr, XSamplesDefault, &stratified->x_samples);
		if (err != TPBRT_ERROR_NONE) { return err; }

	return tpbrt_params_list_get_uint(params, YSamplesStr, YSamplesDefault, &stratified->y_samples);
}

/**
 * @brief Reads z sobol parameters.
 * @param z_sobol Z sobol data.
 * @param params Parameters list.
 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_NONE).
 * @ingroup sampler-private
 */
static tpbrt_error_t tpbrt_sampler_read_z_sobol(tpbrt_sampler_z_sobol_params_t* const z_sobol,
												const tpbrt_params_list_t* const params) {
		if (z_sobol == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_sampler_random_t RandomizationDefault = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	tpbrt_error_t err										 = tpbrt_sampler_read_pixel_samples(&z_sobol->pixel_samples, params);
		if (err != TPBRT_ERROR_NONE) { return err; }
	z_sobol->pixel_samples				 = tpbrt_next_power_of_two(z_sobol->pixel_samples);

	tpbrt_sampler_random_t randomization = TPBRT_SAMPLER_RANDOM_MAX_NUM;
	err									 = tpbrt_sampler_read_randomization(&randomization, params, RandomizationDefault);
	z_sobol->randomization				 = randomization;

	return err;
}

tpbrt_error_t tpbrt_sampler_init_default(tpbrt_sampler_t* const sampler) {
		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (memset(sampler, 0, sizeof(tpbrt_sampler_t)) == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_uint_t PixelSamplesDefault = 16u;

	sampler->seed								  = 0;
	sampler->type								  = TPBRT_SAMPLER_TYPE_Z_SOBOL;
	sampler->as.z_sobol.pixel_samples			  = PixelSamplesDefault;
	sampler->as.z_sobol.randomization			  = TPBRT_SAMPLER_RANDOM_FAST_OWEN;

	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_sampler_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
								 tpbrt_sampler_t* sampler) {
		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (memset(sampler, 0, sizeof(tpbrt_sampler_t)) == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t SeedStr	 = TPBRT_STRING_INIT("seed");

	static const tpbrt_int_t SeedDefault = 0;

	tpbrt_error_t err					 = tpbrt_params_list_get_int(params, SeedStr, SeedDefault, &sampler->seed);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_sampler_type_t type;
	err = tpbrt_sampler_type_from_string(type_str, &type);
		if (err != TPBRT_ERROR_NONE) { return err; }
	sampler->type = type;

		switch (sampler->type) {
		default:
			case TPBRT_SAMPLER_TYPE_HALTON: {
				err = tpbrt_sampler_read_halton(&sampler->as.halton, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_INDEPENDENT: {
				err = tpbrt_sampler_read_independent(&sampler->as.independent, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_PADDED_SOBOL: {
				err = tpbrt_sampler_read_padded_sobol(&sampler->as.padded_sobol, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_SOBOL: {
				err = tpbrt_sampler_read_sobol(&sampler->as.sobol, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_STRATIFIED: {
				err = tpbrt_sampler_read_stratified(&sampler->as.stratified, params);
				break;
			}
			case TPBRT_SAMPLER_TYPE_Z_SOBOL: {
				err = tpbrt_sampler_read_z_sobol(&sampler->as.z_sobol, params);
				break;
			}
		}

	return err;
}
