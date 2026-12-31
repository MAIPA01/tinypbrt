#include <tinypbrt/pch.h>

#include <tinypbrt/detail/integrator_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>

tpbrt_result_t tpbrt_integrator_type_from_string(const tpbrt_string_t type_str, tpbrt_integrator_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_INTEGRATOR_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("ambientocclusion"),
		TPBRT_STRING_INIT("bdpt"),
		TPBRT_STRING_INIT("lightpath"),
		TPBRT_STRING_INIT("mlt"),
		TPBRT_STRING_INIT("path"),
		TPBRT_STRING_INIT("randomwalk"),
		TPBRT_STRING_INIT("simplepath"),
		TPBRT_STRING_INIT("simplevolpath"),
		TPBRT_STRING_INIT("sppm"),
		TPBRT_STRING_INIT("volpath"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_INTEGRATOR_TYPE; }

		for (tpbrt_integrator_type_t t = 0; t <= TPBRT_INTEGRATOR_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_INTEGRATOR_TYPE;
}

tpbrt_result_t tpbrt_integrator_light_sampler_from_string(const tpbrt_string_t sampler_str,
  tpbrt_integrator_light_sampler_t* const sampler) {
	static const tpbrt_string_t SAMPLERS_STRS[TPBRT_INTEGRATOR_LIGHT_SAMPLER_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("bvh"),
		TPBRT_STRING_INIT("uniform"),
		TPBRT_STRING_INIT("power"),
		TPBRT_STRING_INIT("exhaustive"),
	};

		if (sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(sampler_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER; }

		for (tpbrt_integrator_light_sampler_t s = 0; s <= TPBRT_INTEGRATOR_LIGHT_SAMPLER_MAX_NUM; ++s) {
				if (tpbrt_string_equals(sampler_str, SAMPLERS_STRS[s]) == TPBRT_TRUE) {
					*sampler = s;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_INTEGRATOR_LIGHT_SAMPLER;
}

/**
 * @brief Reads Max depth parameters.
 * @param max_depth Output max depth.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_max_depth(tpbrt_uint_t* const max_depth, const tpbrt_params_list_t* const params) {
		if (max_depth == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t MAX_DEPTH_STR	   = TPBRT_STRING_INIT("maxdepth");

	_TPBRT_CONSTANT tpbrt_uint_t MAX_DEPTH_DEFAULT = 5u;

	return tpbrt_params_list_get_uint(params, MAX_DEPTH_STR, MAX_DEPTH_DEFAULT, max_depth);
}

/**
 * @brief Reads regularize parameters.
 * @param regularize Regularize data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_regularize(tpbrt_bool_t* const regularize, const tpbrt_params_list_t* const params) {
		if (regularize == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t REGULARIZE_STR		= TPBRT_STRING_INIT("regularize");

	_TPBRT_CONSTANT tpbrt_bool_t REGULARIZE_DEFAULT = TPBRT_FALSE;

	return tpbrt_params_list_get_bool(params, REGULARIZE_STR, REGULARIZE_DEFAULT, regularize);
}

/**
 * @brief Reads light sampler parameters.
 * @param light_sampler Light sampler data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_light_sampler(tpbrt_integrator_light_sampler_t* const light_sampler,
  const tpbrt_params_list_t* const params) {
		if (light_sampler == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t LIGHT_SAMPLER_STR	  = TPBRT_STRING_INIT("lightsampler");

	static const tpbrt_string_t LIGHT_SAMPLER_DEFAULT = TPBRT_EMPTY_STRING_INIT;

	tpbrt_string_t sampler_str;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, LIGHT_SAMPLER_STR, LIGHT_SAMPLER_DEFAULT, &sampler_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(sampler_str) == TPBRT_TRUE) {
			*light_sampler = TPBRT_INTEGRATOR_LIGHT_SAMPLER_BVH;
			return TPBRT_SUCCESS;
		}

	res = tpbrt_integrator_light_sampler_from_string(sampler_str, light_sampler);
	tpbrt_string_free(&sampler_str);
	return res;
}

/**
 * @brief Reads ambient occlusion parameters.
 * @param ambient_occlusion Ambient occlusion data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_ambient_occlusion(
  tpbrt_integrator_ambient_occlusion_params_t* const ambient_occlusion, const tpbrt_params_list_t* const params
) {
		if (ambient_occlusion == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t COS_SAMPLE_STR		   = TPBRT_STRING_INIT("cossample");
	static const tpbrt_string_t MAX_DISTANCE_STR	   = TPBRT_STRING_INIT("maxdistance");

	_TPBRT_CONSTANT tpbrt_bool_t COS_SAMPLE_DEFAULT	   = TPBRT_TRUE;
	_TPBRT_CONSTANT tpbrt_float_t MAX_DISTANCE_DEFAULT = TPBRT_INFINITY;

	tpbrt_bool_t cos_sample;
	const tpbrt_result_t res = tpbrt_params_list_get_bool(params, COS_SAMPLE_STR, COS_SAMPLE_DEFAULT, &cos_sample);
		if (res != TPBRT_SUCCESS) { return res; }
	ambient_occlusion->cos_sample = cos_sample;

	return tpbrt_params_list_get_float(params, MAX_DISTANCE_STR, MAX_DISTANCE_DEFAULT, &ambient_occlusion->max_distance);
}

/**
 * @brief Reads bdpt parameters.
 * @param bdpt Bdpt data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_bdpt(tpbrt_integrator_bdpt_params_t* const bdpt,
  const tpbrt_params_list_t* const params) {
		if (bdpt == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t VISUALIZE_STRATEGIES_STR	  = TPBRT_STRING_INIT("visualizestrategies");
	static const tpbrt_string_t VISUALIZE_WEIGHTS_STR		  = TPBRT_STRING_INIT("visualizeweights");

	_TPBRT_CONSTANT tpbrt_bool_t VISUALIZE_STRATEGIES_DEFAULT = TPBRT_FALSE;
	_TPBRT_CONSTANT tpbrt_bool_t VISUALIZE_WEIGHTS_DEFAULT	  = TPBRT_FALSE;

	tpbrt_result_t res										  = tpbrt_integrator_read_max_depth(&bdpt->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bool_t temp;
	res = tpbrt_integrator_read_regularize(&temp, params);
		if (res != TPBRT_SUCCESS) { return res; }
	bdpt->regularize = temp;

	res				 = tpbrt_params_list_get_bool(params, VISUALIZE_STRATEGIES_STR, VISUALIZE_STRATEGIES_DEFAULT, &temp);
		if (res != TPBRT_SUCCESS) { return res; }
	bdpt->visualize_strategies = temp;

	res						   = tpbrt_params_list_get_bool(params, VISUALIZE_WEIGHTS_STR, VISUALIZE_WEIGHTS_DEFAULT, &temp);
	bdpt->visualize_weights	   = temp;

	return res;
}

/**
 * @brief Reads light path parameters.
 * @param light_path Light path data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_light_path(tpbrt_integrator_light_path_params_t* const light_path,
  const tpbrt_params_list_t* const params) {
		if (light_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_integrator_read_max_depth(&light_path->max_depth, params);
}

/**
 * @brief Reads mlt parameters.
 * @param mlt Mlt data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_mlt(tpbrt_integrator_mlt_params_t* const mlt,
  const tpbrt_params_list_t* const params) {
		if (mlt == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t BOOTSTRAP_SAMPLES_STR			 = TPBRT_STRING_INIT("bootstrapsamples");
	static const tpbrt_string_t CHAINS_STR						 = TPBRT_STRING_INIT("chains");
	static const tpbrt_string_t MUTATIONS_PER_PIXEL_STR			 = TPBRT_STRING_INIT("mutationsperpixel");
	static const tpbrt_string_t LARGE_STEP_PROBABILITY_STR		 = TPBRT_STRING_INIT("largestepprobability");
	static const tpbrt_string_t SIGMA_STR						 = TPBRT_STRING_INIT("sigma");

	_TPBRT_CONSTANT tpbrt_uint_t BOOTSTRAP_SAMPLES_DEFAULT		 = 100u * 1000u;
	_TPBRT_CONSTANT tpbrt_uint_t CHAINS_DEFAULT					 = 1000u;
	_TPBRT_CONSTANT tpbrt_uint_t MUTATIONS_PER_PIXEL_DEFAULT	 = 100u;
	_TPBRT_CONSTANT tpbrt_float_t LARGE_STEP_PROBABILITY_DEFAULT = 0.3f;
	_TPBRT_CONSTANT tpbrt_float_t SIGMA_DEFAULT					 = 0.01f;

	tpbrt_result_t res											 = tpbrt_integrator_read_max_depth(&mlt->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bool_t regularize;
	res = tpbrt_integrator_read_regularize(&regularize, params);
		if (res != TPBRT_SUCCESS) { return res; }
	mlt->regularize = regularize;

	res = tpbrt_params_list_get_uint(params, BOOTSTRAP_SAMPLES_STR, BOOTSTRAP_SAMPLES_DEFAULT, &mlt->bootstrap_samples);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, CHAINS_STR, CHAINS_DEFAULT, &mlt->chains);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, MUTATIONS_PER_PIXEL_STR, MUTATIONS_PER_PIXEL_DEFAULT, &mlt->mutations_per_pixel);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, LARGE_STEP_PROBABILITY_STR, LARGE_STEP_PROBABILITY_DEFAULT,
	  &mlt->large_step_probability);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, SIGMA_STR, SIGMA_DEFAULT, &mlt->sigma);
}

/**
 * @brief Reads path parameters.
 * @param path Path data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_path(tpbrt_integrator_path_params_t* const path,
  const tpbrt_params_list_t* const params) {
		if (path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_result_t res = tpbrt_integrator_read_max_depth(&path->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_integrator_light_sampler_t light_sampler;
	res = tpbrt_integrator_read_light_sampler(&light_sampler, params);
		if (res != TPBRT_SUCCESS) { return res; }
	path->light_sampler = light_sampler;

	tpbrt_bool_t regularize;
	res = tpbrt_integrator_read_regularize(&regularize, params);
		if (res != TPBRT_SUCCESS) { return res; }
	path->regularize = regularize;

	return TPBRT_SUCCESS;
}

/**
 * @brief Reads random walk parameters.
 * @param random_walk Random walk data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_random_walk(tpbrt_integrator_random_walk_params_t* const random_walk,
  const tpbrt_params_list_t* const params) {
		if (random_walk == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_integrator_read_max_depth(&random_walk->max_depth, params);
}

/**
 * @brief Reads simple path parameters.
 * @param simple_path Simple path data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_simple_path(tpbrt_integrator_simple_path_params_t* const simple_path,
  const tpbrt_params_list_t* const params) {
		if (simple_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t SAMPLE_BSDF_STR		   = TPBRT_STRING_INIT("samplebsdf");
	static const tpbrt_string_t SAMPLE_LIGHTS_STR	   = TPBRT_STRING_INIT("samplelights");

	_TPBRT_CONSTANT tpbrt_bool_t SAMPLE_BSDF_DEFAULT   = TPBRT_TRUE;
	_TPBRT_CONSTANT tpbrt_bool_t SAMPLE_LIGHTS_DEFAULT = TPBRT_TRUE;

	tpbrt_result_t res								   = tpbrt_integrator_read_max_depth(&simple_path->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bool_t temp;
	res = tpbrt_params_list_get_bool(params, SAMPLE_BSDF_STR, SAMPLE_BSDF_DEFAULT, &temp);
		if (res != TPBRT_SUCCESS) { return res; }
	simple_path->sample_bsdf   = temp;

	res						   = tpbrt_params_list_get_bool(params, SAMPLE_LIGHTS_STR, SAMPLE_LIGHTS_DEFAULT, &temp);
	simple_path->sample_lights = temp;

	return res;
}

/**
 * @brief Reads simple vol path parameters.
 * @param simple_vol_path Simple vol path data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_simple_vol_path(tpbrt_integrator_simple_vol_path_params_t* const simple_vol_path,
  const tpbrt_params_list_t* const params) {
		if (simple_vol_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	return tpbrt_integrator_read_max_depth(&simple_vol_path->max_depth, params);
}

/**
 * @brief Reads sppm parameters.
 * @param sppm Sppm data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_sppm(tpbrt_integrator_sppm_params_t* const sppm,
  const tpbrt_params_list_t* const params) {
		if (sppm == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t PHOTONS_PER_ITERATION_STR	  = TPBRT_STRING_INIT("photonsperiteration");
	static const tpbrt_string_t RADIUS_STR					  = TPBRT_STRING_INIT("radius");
	static const tpbrt_string_t SEED_STR					  = TPBRT_STRING_INIT("seed");

	_TPBRT_CONSTANT tpbrt_int_t PHOTONS_PER_ITERATION_DEFAULT = -1;
	_TPBRT_CONSTANT tpbrt_float_t RADIUS_DEFAULT			  = 1.0f;
	_TPBRT_CONSTANT tpbrt_int_t SEED_DEFAULT				  = 0;

	tpbrt_result_t res										  = tpbrt_integrator_read_max_depth(&sppm->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	res =
	  tpbrt_params_list_get_int(params, PHOTONS_PER_ITERATION_STR, PHOTONS_PER_ITERATION_DEFAULT, &sppm->photons_per_iteration);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, RADIUS_STR, RADIUS_DEFAULT, &sppm->radius);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_int(params, SEED_STR, SEED_DEFAULT, &sppm->seed);
}

/**
 * @brief Reads vol path parameters.
 * @param vol_path Vol path data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup integrator-private
 */
static tpbrt_result_t tpbrt_integrator_read_vol_path(tpbrt_integrator_vol_path_params_t* const vol_path,
  const tpbrt_params_list_t* const params) {
		if (vol_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_result_t res = tpbrt_integrator_read_max_depth(&vol_path->max_depth, params);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_integrator_light_sampler_t light_sampler;
	res = tpbrt_integrator_read_light_sampler(&light_sampler, params);
		if (res != TPBRT_SUCCESS) { return res; }
	vol_path->light_sampler = light_sampler;

	tpbrt_bool_t regularize = TPBRT_FALSE;
	res						= tpbrt_integrator_read_regularize(&regularize, params);
	vol_path->regularize	= regularize;

	return res;
}

tpbrt_result_t tpbrt_integrator_init_default(tpbrt_integrator_t* const integrator) {
		if (integrator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (integrator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(integrator, sizeof(tpbrt_integrator_t));

	_TPBRT_CONSTANT tpbrt_uint_t MAX_DEPTH_DEFAULT = 5u;

	integrator->type							   = TPBRT_INTEGRATOR_TYPE_VOL_PATH;

	integrator->as.vol_path.max_depth			   = MAX_DEPTH_DEFAULT;
	integrator->as.vol_path.light_sampler		   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_BVH;

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_integrator_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  tpbrt_integrator_t* integrator) {
		if (integrator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (integrator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(integrator, sizeof(tpbrt_integrator_t));

	tpbrt_integrator_type_t integrator_type;
	tpbrt_result_t res = tpbrt_integrator_type_from_string(type_str, &integrator_type);
		if (res != TPBRT_SUCCESS) { return res; }
	integrator->type = integrator_type;

		switch (integrator->type) {
		default:
			case TPBRT_INTEGRATOR_TYPE_AMBIENT_OCCLUSION: {
				res = tpbrt_integrator_read_ambient_occlusion(&integrator->as.ambient_occlusion, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_BDPT: {
				res = tpbrt_integrator_read_bdpt(&integrator->as.bdpt, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_LIGHT_PATH: {
				res = tpbrt_integrator_read_light_path(&integrator->as.light_path, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_MLT: {
				res = tpbrt_integrator_read_mlt(&integrator->as.mlt, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_PATH: {
				res = tpbrt_integrator_read_path(&integrator->as.path, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_RANDOM_WALK: {
				res = tpbrt_integrator_read_random_walk(&integrator->as.random_walk, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_SIMPLE_PATH: {
				res = tpbrt_integrator_read_simple_path(&integrator->as.simple_path, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_SIMPLE_VOL_PATH: {
				res = tpbrt_integrator_read_simple_vol_path(&integrator->as.simple_vol_path, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_SPPM: {
				res = tpbrt_integrator_read_sppm(&integrator->as.sppm, params);
				break;
			}
			case TPBRT_INTEGRATOR_TYPE_VOL_PATH: {
				res = tpbrt_integrator_read_vol_path(&integrator->as.vol_path, params);
				break;
			}
		}

	return res;
}
