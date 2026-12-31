#include <tinypbrt/pch.h>

#include <tinypbrt/detail/media_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/scattering_internal.h>

/**
 * @defgroup media-private Media
 * @ingroup tinypbrt-private
 */

#pragma region MEDIA

tpbrt_result_t tpbrt_media_type_from_string(const tpbrt_string_t type_str, tpbrt_media_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_MEDIA_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("cloud"),
		TPBRT_STRING_INIT("homogeneous"),
		TPBRT_STRING_INIT("nanovdb"),
		TPBRT_STRING_INIT("rgbgrid"),
		TPBRT_STRING_INIT("uniformgrid"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_MEDIA_TYPE; }

		for (tpbrt_media_type_t t = 0; t <= TPBRT_MEDIA_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_MEDIA_TYPE;
}

/**
 * @brief Reads scattering parameters.
 * @param scattering Scattering data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_SCATTERING_BUILTIN, TPBRT_ERROR_PARAM_TYPE_MISMATCH).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_scattering(tpbrt_media_scattering_t* const scattering,
  const tpbrt_params_list_t* const params) {
		if (scattering == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t PRESET_STR		  = TPBRT_STRING_INIT("preset");
	static const tpbrt_string_t SIGMA_A_STR		  = TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t SIGMA_S_STR		  = TPBRT_STRING_INIT("sigma_s");

	static const tpbrt_string_t PRESET_DEFAULT	  = TPBRT_EMPTY_STRING_INIT;
	static const tpbrt_spectrum_t SIGMA_A_DEFAULT = TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);
	static const tpbrt_spectrum_t SIGMA_S_DEFAULT = TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);

	// get_string returns the default ("") with TPBRT_SUCCESS when "preset" is missing - like pbrt-v4,
	// an empty preset means "no preset", so sigma_a / sigma_s are read instead
	tpbrt_string_t preset_str;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, PRESET_STR, PRESET_DEFAULT, &preset_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(preset_str) == TPBRT_FALSE) {
			scattering->type = TPBRT_MEDIA_SCATTERING_VALUE_PRESET;

			res				 = tpbrt_scattering_builtin_from_string(preset_str, &scattering->as.preset);
			tpbrt_string_free(&preset_str);
			return res;
		}
	tpbrt_string_free(&preset_str);

	scattering->type = TPBRT_MEDIA_SCATTERING_VALUE_SIGMA;

	res				 = tpbrt_params_list_get_spectrum(params, SIGMA_A_STR, &SIGMA_A_DEFAULT, &scattering->as.sigma.a);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_spectrum(params, SIGMA_S_STR, &SIGMA_S_DEFAULT, &scattering->as.sigma.s);
}

/**
 * @brief Reads cloud parameters
 * @param cloud Cloud data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_cloud(tpbrt_media_cloud_params_t* const cloud, const tpbrt_params_list_t* const params) {
		if (cloud == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t DENSITY_STR			= TPBRT_STRING_INIT("density");
	static const tpbrt_string_t FREQUENCY_STR		= TPBRT_STRING_INIT("frequency");
	static const tpbrt_string_t G_STR				= TPBRT_STRING_INIT("g");
	static const tpbrt_string_t P0_STR				= TPBRT_STRING_INIT("p0");
	static const tpbrt_string_t P1_STR				= TPBRT_STRING_INIT("p1");
	static const tpbrt_string_t SIGMA_A_STR			= TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t SIGMA_S_STR			= TPBRT_STRING_INIT("sigma_s");
	static const tpbrt_string_t WISPINESS_STR		= TPBRT_STRING_INIT("wispiness");

	_TPBRT_CONSTANT tpbrt_float_t DENSITY_DEFAULT	= 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t FREQUENCY_DEFAULT = 5.0f;
	_TPBRT_CONSTANT tpbrt_float_t G_DEFAULT			= 0.0f;
	static const tpbrt_vec3_t P0_DEFAULT			= TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);
	static const tpbrt_vec3_t P1_DEFAULT			= TPBRT_VEC3_INIT(1.0f, 1.0f, 1.0f);
	static const tpbrt_spectrum_t SIGMA_A_DEFAULT	= TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);
	static const tpbrt_spectrum_t SIGMA_S_DEFAULT	= TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);
	_TPBRT_CONSTANT tpbrt_float_t WISPINESS_DEFAULT = 1.0f;

	tpbrt_result_t res = tpbrt_params_list_get_float(params, DENSITY_STR, DENSITY_DEFAULT, &cloud->density);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, FREQUENCY_STR, FREQUENCY_DEFAULT, &cloud->frequency);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, G_STR, G_DEFAULT, &cloud->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3(params, P0_STR, P0_DEFAULT, &cloud->p0);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3(params, P1_STR, P1_DEFAULT, &cloud->p1);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, SIGMA_A_STR, &SIGMA_A_DEFAULT, &cloud->sigma_a);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, SIGMA_S_STR, &SIGMA_S_DEFAULT, &cloud->sigma_s);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, WISPINESS_STR, WISPINESS_DEFAULT, &cloud->wispiness);
}

/**
 * @brief Reads homogeneous parameters.
 * @param homogeneous Homogeneous data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_homogeneous(tpbrt_media_homogeneous_params_t* const homogeneous,
  const tpbrt_params_list_t* const params) {
		if (homogeneous == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t G_STR			   = TPBRT_STRING_INIT("g");
	static const tpbrt_string_t LE_STR			   = TPBRT_STRING_INIT("Le");
	static const tpbrt_string_t LE_SCALE_STR	   = TPBRT_STRING_INIT("Lescale");
	static const tpbrt_string_t SCALE_STR		   = TPBRT_STRING_INIT("scale");

	_TPBRT_CONSTANT tpbrt_float_t G_DEFAULT		   = 0.0f;
	static const tpbrt_spectrum_t LE_DEFAULT	   = TPBRT_SPECTRUM_CONSTANT_INIT(0.0f);
	_TPBRT_CONSTANT tpbrt_float_t LE_SCALE_DEFAULT = 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT	   = 1.0f;

	tpbrt_result_t res							   = tpbrt_params_list_get_float(params, G_STR, G_DEFAULT, &homogeneous->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, LE_STR, &LE_DEFAULT, &homogeneous->le);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, LE_SCALE_STR, LE_SCALE_DEFAULT, &homogeneous->le_scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_media_read_scattering(&homogeneous->scattering, params);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &homogeneous->scale);
}

/**
 * @brief Reads the temperature offset of a grid.
 * @param params Parameters list.
 * @param out_offset Output offset.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_temperature_offset(const tpbrt_params_list_t* const params,
  tpbrt_float_t* const out_offset) {
	static const tpbrt_string_t OFFSET_STR = TPBRT_STRING_INIT("temperatureoffset");
	static const tpbrt_string_t CUTOFF_STR = TPBRT_STRING_INIT("temperaturecutoff"); // an old name of the offset

	tpbrt_float_t cutoff;
	const tpbrt_result_t res = tpbrt_params_list_get_float(params, CUTOFF_STR, 0.0f, &cutoff);
		if (res != TPBRT_SUCCESS) { return res; }
	return tpbrt_params_list_get_float(params, OFFSET_STR, cutoff, out_offset);
}

/**
 * @brief Reads nano vdb parameters.
 * @param nano_vdb Nano vdb data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_nano_vdb(tpbrt_media_nano_vdb_params_t* const nano_vdb,
  const tpbrt_params_list_t* const params) {
		if (nano_vdb == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t G_STR						= TPBRT_STRING_INIT("g");
	static const tpbrt_string_t LE_SCALE_STR				= TPBRT_STRING_INIT("Lescale");
	static const tpbrt_string_t SIGMA_A_STR					= TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t SIGMA_S_STR					= TPBRT_STRING_INIT("sigma_s");
	static const tpbrt_string_t SCALE_STR					= TPBRT_STRING_INIT("scale");
	static const tpbrt_string_t FILE_NAME_STR				= TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t GRID_NAME_STR				= TPBRT_STRING_INIT("gridname");
	static const tpbrt_string_t TEMPERATURE_NAME_STR		= TPBRT_STRING_INIT("temperaturename");
	static const tpbrt_string_t TEMPERATURE_SCALE_STR		= TPBRT_STRING_INIT("temperaturescale");

	_TPBRT_CONSTANT tpbrt_float_t G_DEFAULT					= 0.0f;
	_TPBRT_CONSTANT tpbrt_float_t LE_SCALE_DEFAULT			= 1.0f;
	static const tpbrt_spectrum_t SIGMA_A_DEFAULT			= TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);
	static const tpbrt_spectrum_t SIGMA_S_DEFAULT			= TPBRT_SPECTRUM_CONSTANT_INIT(1.0f);
	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT				= 1.0f;
	static const tpbrt_string_t FILE_NAME_DEFAULT			= TPBRT_EMPTY_STRING_INIT;
	static const tpbrt_string_t GRID_NAME_DEFAULT			= TPBRT_STRING_INIT("density");
	static const tpbrt_string_t TEMPERATURE_NAME_DEFAULT	= TPBRT_STRING_INIT("temperature");
	_TPBRT_CONSTANT tpbrt_float_t TEMPERATURE_SCALE_DEFAULT = 1.0f;

	tpbrt_result_t res										= tpbrt_params_list_get_float(params, G_STR, G_DEFAULT, &nano_vdb->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, LE_SCALE_STR, LE_SCALE_DEFAULT, &nano_vdb->le_scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, SIGMA_A_STR, &SIGMA_A_DEFAULT, &nano_vdb->sigma_a);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, SIGMA_S_STR, &SIGMA_S_DEFAULT, &nano_vdb->sigma_s);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &nano_vdb->scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_string(params, FILE_NAME_STR, FILE_NAME_DEFAULT, &nano_vdb->file_name);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_string(params, GRID_NAME_STR, GRID_NAME_DEFAULT, &nano_vdb->grid_name);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_string(params, TEMPERATURE_NAME_STR, TEMPERATURE_NAME_DEFAULT, &nano_vdb->temperature_name);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_media_read_temperature_offset(params, &nano_vdb->temperature_offset);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, TEMPERATURE_SCALE_STR, TEMPERATURE_SCALE_DEFAULT, &nano_vdb->temperature_scale);
}

/**
 * @brief Reads rgb grid parameters.
 * @param rgb_grid Rgb grid data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_rgb_grid(tpbrt_media_rgb_grid_params_t* const rgb_grid,
  const tpbrt_params_list_t* const params) {
		if (rgb_grid == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t G_STR			   = TPBRT_STRING_INIT("g");
	static const tpbrt_string_t LE_STR			   = TPBRT_STRING_INIT("Le");
	static const tpbrt_string_t LE_SCALE_STR	   = TPBRT_STRING_INIT("Lescale");
	static const tpbrt_string_t P0_STR			   = TPBRT_STRING_INIT("p0");
	static const tpbrt_string_t P1_STR			   = TPBRT_STRING_INIT("p1");
	static const tpbrt_string_t SIGMA_A_STR		   = TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t SIGMA_S_STR		   = TPBRT_STRING_INIT("sigma_s");
	static const tpbrt_string_t SCALE_STR		   = TPBRT_STRING_INIT("scale");
	static const tpbrt_string_t NX_STR			   = TPBRT_STRING_INIT("nx");
	static const tpbrt_string_t NY_STR			   = TPBRT_STRING_INIT("ny");
	static const tpbrt_string_t NZ_STR			   = TPBRT_STRING_INIT("nz");

	_TPBRT_CONSTANT tpbrt_float_t G_DEFAULT		   = 0.0f;
	_TPBRT_CONSTANT tpbrt_float_t LE_SCALE_DEFAULT = 1.0f;
	static const tpbrt_vec3_t P0_DEFAULT		   = TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);
	static const tpbrt_vec3_t P1_DEFAULT		   = TPBRT_VEC3_INIT(1.0f, 1.0f, 1.0f);
	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT	   = 1.0f;
	_TPBRT_CONSTANT tpbrt_uint_t NX_DEFAULT		   = 1u;
	_TPBRT_CONSTANT tpbrt_uint_t NY_DEFAULT		   = 1u;
	_TPBRT_CONSTANT tpbrt_uint_t NZ_DEFAULT		   = 1u;

	tpbrt_result_t res							   = tpbrt_params_list_get_float(params, G_STR, G_DEFAULT, &rgb_grid->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_rgbs(params, LE_STR, &rgb_grid->le);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_params_list_get_float(params, LE_SCALE_STR, LE_SCALE_DEFAULT, &rgb_grid->le_scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3(params, P0_STR, P0_DEFAULT, &rgb_grid->p0);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3(params, P1_STR, P1_DEFAULT, &rgb_grid->p1);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_rgbs(params, SIGMA_A_STR, &rgb_grid->sigma_a);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_params_list_get_rgbs(params, SIGMA_S_STR, &rgb_grid->sigma_s);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &rgb_grid->scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NX_STR, NX_DEFAULT, &rgb_grid->nx);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NY_STR, NY_DEFAULT, &rgb_grid->ny);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NZ_STR, NZ_DEFAULT, &rgb_grid->nz);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t voxels = (tpbrt_size_t)rgb_grid->nx * rgb_grid->ny * rgb_grid->nz;
		if ((rgb_grid->le.count != 0u && rgb_grid->le.count != voxels) ||
			(rgb_grid->sigma_a.count != 0u && rgb_grid->sigma_a.count != voxels) ||
			(rgb_grid->sigma_s.count != 0u && rgb_grid->sigma_s.count != voxels)) {
			return TPBRT_ERROR_INDEX_OUT_OF_RANGE;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads uniform grid parameters.
 * @param uniform_grid Uniform grid data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup media-private
 */
static tpbrt_result_t tpbrt_media_read_uniform_grid(tpbrt_media_uniform_grid_params_t* const uniform_grid,
  const tpbrt_params_list_t* const params) {
		if (uniform_grid == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t DENSITY_STR					= TPBRT_STRING_INIT("density");
	static const tpbrt_string_t G_STR						= TPBRT_STRING_INIT("g");
	static const tpbrt_string_t LE_STR						= TPBRT_STRING_INIT("Le");
	static const tpbrt_string_t LE_SCALE_STR				= TPBRT_STRING_INIT("Lescale");
	static const tpbrt_string_t P0_STR						= TPBRT_STRING_INIT("p0");
	static const tpbrt_string_t P1_STR						= TPBRT_STRING_INIT("p1");
	static const tpbrt_string_t NX_STR						= TPBRT_STRING_INIT("nx");
	static const tpbrt_string_t NY_STR						= TPBRT_STRING_INIT("ny");
	static const tpbrt_string_t NZ_STR						= TPBRT_STRING_INIT("nz");
	static const tpbrt_string_t SCALE_STR					= TPBRT_STRING_INIT("scale");
	static const tpbrt_string_t TEMPERATURE_STR				= TPBRT_STRING_INIT("temperature");
	static const tpbrt_string_t TEMPERATURE_SCALE_STR		= TPBRT_STRING_INIT("temperaturescale");

	_TPBRT_CONSTANT tpbrt_float_t G_DEFAULT					= 0.0f;
	static const tpbrt_spectrum_t LE_DEFAULT				= TPBRT_SPECTRUM_CONSTANT_INIT(0.0f);
	static const tpbrt_vec3_t P0_DEFAULT					= TPBRT_VEC3_INIT(0.0f, 0.0f, 0.0f);
	static const tpbrt_vec3_t P1_DEFAULT					= TPBRT_VEC3_INIT(1.0f, 1.0f, 1.0f);
	_TPBRT_CONSTANT tpbrt_uint_t NX_DEFAULT					= 1u;
	_TPBRT_CONSTANT tpbrt_uint_t NY_DEFAULT					= 1u;
	_TPBRT_CONSTANT tpbrt_uint_t NZ_DEFAULT					= 1u;
	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT				= 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t TEMPERATURE_SCALE_DEFAULT = 1.0f;

	tpbrt_result_t res = tpbrt_params_list_get_floats(params, DENSITY_STR, &uniform_grid->density);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_params_list_get_float(params, G_STR, G_DEFAULT, &uniform_grid->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_spectrum(params, LE_STR, &LE_DEFAULT, &uniform_grid->le);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_floats(params, LE_SCALE_STR, &uniform_grid->le_scale);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_params_list_get_point3(params, P0_STR, P0_DEFAULT, &uniform_grid->p0);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3(params, P1_STR, P1_DEFAULT, &uniform_grid->p1);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NX_STR, NX_DEFAULT, &uniform_grid->nx);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NY_STR, NY_DEFAULT, &uniform_grid->ny);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, NZ_STR, NZ_DEFAULT, &uniform_grid->nz);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_media_read_scattering(&uniform_grid->scattering, params);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &uniform_grid->scale);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_floats(params, TEMPERATURE_STR, &uniform_grid->temperature);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

	res = tpbrt_media_read_temperature_offset(params, &uniform_grid->temperature_offset);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, TEMPERATURE_SCALE_STR, TEMPERATURE_SCALE_DEFAULT, &uniform_grid->temperature_scale);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t voxels = (tpbrt_size_t)uniform_grid->nx * uniform_grid->ny * uniform_grid->nz;
		if ((uniform_grid->density.count != 0u && uniform_grid->density.count != voxels) ||
			(uniform_grid->temperature.count != 0u && uniform_grid->temperature.count != voxels) ||
			(uniform_grid->le_scale.count > 1u && uniform_grid->le_scale.count != voxels)) {
			return TPBRT_ERROR_INDEX_OUT_OF_RANGE;
		}

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_media_init(const tpbrt_string_t name, const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_transform_handle_t transform, tpbrt_media_t* const media) {
		if (media == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (media == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(media, sizeof(tpbrt_media_t));

	media->transform   = transform;

	tpbrt_result_t res = tpbrt_string_copy(&media->name, name);
		if (res != TPBRT_SUCCESS) {
			tpbrt_media_free(media);
			return res;
		}

	tpbrt_string_t temp_string	  = type_str;
	tpbrt_bool_t owns_temp_string = TPBRT_FALSE;
		if (tpbrt_string_empty(temp_string) == TPBRT_TRUE) {
			static const tpbrt_string_t TYPE_STR = TPBRT_STRING_INIT("type");
			res									 = tpbrt_params_list_get_string_required(params, TYPE_STR, &temp_string);
				if (res != TPBRT_SUCCESS) {
					tpbrt_media_free(media);
					return res;
				}
			owns_temp_string = TPBRT_TRUE;
		}

	tpbrt_media_type_t type;
	res = tpbrt_media_type_from_string(temp_string, &type);
		if (owns_temp_string == TPBRT_TRUE) { tpbrt_string_free(&temp_string); }
		if (res != TPBRT_SUCCESS) {
			tpbrt_media_free(media);
			return res;
		}
	media->type = type;

		switch (media->type) {
		default:
			case TPBRT_MEDIA_TYPE_CLOUD: {
				res = tpbrt_media_read_cloud(&media->as.cloud, params);
				break;
			}
			case TPBRT_MEDIA_TYPE_HOMOGENEOUS: {
				res = tpbrt_media_read_homogeneous(&media->as.homogeneous, params);
				break;
			}
			case TPBRT_MEDIA_TYPE_NANO_VDB: {
				res = tpbrt_media_read_nano_vdb(&media->as.nano_vdb, params);
				break;
			}
			case TPBRT_MEDIA_TYPE_RGB_GRID: {
				res = tpbrt_media_read_rgb_grid(&media->as.rgb_grid, params);
				break;
			}
			case TPBRT_MEDIA_TYPE_UNIFORM_GRID: {
				res = tpbrt_media_read_uniform_grid(&media->as.uniform_grid, params);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_media_free(media);
			return res;
		}

	return TPBRT_SUCCESS;
}

void tpbrt_media_free(tpbrt_media_t* const media) {
		if (media == TPBRT_NULL) { return; }

	tpbrt_string_free(&media->name);

		switch (media->type) {
			case TPBRT_MEDIA_TYPE_CLOUD: {
				tpbrt_media_cloud_params_t* const params = &media->as.cloud;

				tpbrt_spectrum_free(&params->sigma_a);
				tpbrt_spectrum_free(&params->sigma_s);
				break;
			}
			case TPBRT_MEDIA_TYPE_HOMOGENEOUS: {
				tpbrt_media_homogeneous_params_t* const params = &media->as.homogeneous;

				tpbrt_spectrum_free(&params->le);
					if (params->scattering.type == TPBRT_MEDIA_SCATTERING_VALUE_SIGMA) {
						tpbrt_spectrum_free(&params->scattering.as.sigma.a);
						tpbrt_spectrum_free(&params->scattering.as.sigma.s);
					}
				break;
			}
			case TPBRT_MEDIA_TYPE_NANO_VDB: {
				tpbrt_media_nano_vdb_params_t* const params = &media->as.nano_vdb;

				tpbrt_spectrum_free(&params->sigma_a);
				tpbrt_spectrum_free(&params->sigma_s);

				tpbrt_string_free(&params->file_name);
				tpbrt_string_free(&params->grid_name);
				tpbrt_string_free(&params->temperature_name);
				break;
			}
			case TPBRT_MEDIA_TYPE_RGB_GRID: {
				tpbrt_media_rgb_grid_params_t* const params = &media->as.rgb_grid;

				tpbrt_rgb_array_free(&params->le);
				tpbrt_rgb_array_free(&params->sigma_a);
				tpbrt_rgb_array_free(&params->sigma_s);
				break;
			}
			case TPBRT_MEDIA_TYPE_UNIFORM_GRID: {
				tpbrt_media_uniform_grid_params_t* const params = &media->as.uniform_grid;

				tpbrt_float_array_free(&params->density);

				tpbrt_spectrum_free(&params->le);

					if (params->scattering.type == TPBRT_MEDIA_SCATTERING_VALUE_SIGMA) {
						tpbrt_spectrum_free(&params->scattering.as.sigma.a);
						tpbrt_spectrum_free(&params->scattering.as.sigma.s);
					}

				tpbrt_float_array_free(&params->temperature);
				tpbrt_float_array_free(&params->le_scale);
				break;
			}
		default: break;
		}
}

#pragma endregion

#pragma region MEDIAS_LIST
/**
 * @brief Initializes empty medias list with type conversion.
 * @ingroup media-private
 */
#define TPBRT_EMPTY_MEDIAS_LIST (tpbrt_medias_list_t) { .medias = TPBRT_NULL, .count = 0u }

tpbrt_result_t tpbrt_medias_list_init(tpbrt_medias_list_t* const medias_list) {
		if (medias_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*medias_list = TPBRT_EMPTY_MEDIAS_LIST;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_medias_list_append(tpbrt_medias_list_t* const medias_list, const tpbrt_media_t* const media) {
		if (media == TPBRT_NULL || medias_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_media_t* const new_list = tpbrt_array_reserve_append(medias_list->medias, medias_list->count, sizeof(tpbrt_media_t));
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	const tpbrt_size_t idx = medias_list->count;
	new_list[idx]		   = *media;
	new_list[idx].idx	   = (tpbrt_idx_t)idx;
	medias_list->medias	   = new_list;
	medias_list->count	   = idx + 1u;

	const tpbrt_result_t res =
	  tpbrt_name_index_insert(&medias_list->names, &(TPBRT_NAME_INDEX_VIEW(new_list, idx + 1u, tpbrt_media_t)), (tpbrt_idx_t)idx);
		// the list owns the element only when it is fully registered
		if (res != TPBRT_SUCCESS) { medias_list->count = idx; }
	return res;
}

tpbrt_result_t tpbrt_medias_list_get(const tpbrt_medias_list_t* const medias_list, const tpbrt_string_t media_name,
  const tpbrt_media_t** const media) {
		if (media == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_idx_t idx = tpbrt_name_index_find(&medias_list->names,
	  &(TPBRT_NAME_INDEX_VIEW(medias_list->medias, medias_list->count, tpbrt_media_t)), media_name, TPBRT_NULL, TPBRT_NULL);
		if (idx == TPBRT_IDX_INVALID) {
			*media = TPBRT_NULL;
			return TPBRT_ERROR_NOT_FOUND;
		}

	*media = &medias_list->medias[idx];
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_medias_list_shrink_to_fit(tpbrt_medias_list_t* const medias_list) {
		if (medias_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	medias_list->medias = tpbrt_array_shrink_to_fit(medias_list->medias, medias_list->count, sizeof(tpbrt_media_t));
	return tpbrt_name_index_shrink(&medias_list->names,
	  &(TPBRT_NAME_INDEX_VIEW(medias_list->medias, medias_list->count, tpbrt_media_t)));
}

tpbrt_result_t tpbrt_medias_list_get_handle(const tpbrt_medias_list_t* const medias_list, const tpbrt_string_t media_name,
  tpbrt_media_handle_t* const media_handle) {
		if (media_handle == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_media_t* object;
	const tpbrt_result_t res = tpbrt_medias_list_get(medias_list, media_name, &object);

		if (res != TPBRT_SUCCESS) {
			*media_handle = TPBRT_MEDIA_HANDLE_INVALID;
			return res;
		}

	media_handle->media_idx = object->idx;
	return TPBRT_SUCCESS;
}

void tpbrt_medias_list_free(tpbrt_medias_list_t* const medias_list) {
		if (medias_list == TPBRT_NULL) { return; }

	tpbrt_name_index_free(&medias_list->names);

		if (medias_list->medias == TPBRT_NULL) { return; }

		for (tpbrt_size_t i = 0u; i < medias_list->count; ++i) { tpbrt_media_free(medias_list->medias + i); }

	tpbrt_free(medias_list->medias);
	*medias_list = TPBRT_EMPTY_MEDIAS_LIST;
}

tpbrt_bool_t tpbrt_medias_list_empty(const tpbrt_medias_list_t* const medias_list) {
	return medias_list->medias == TPBRT_NULL || medias_list->count == 0u;
}

#pragma endregion

#pragma region API

tpbrt_result_t tpbrt_get_media_by_name(const tpbrt_medias_list_t* const medias, const tpbrt_string_t name,
  const tpbrt_media_t** const media) {
	return tpbrt_medias_list_get(medias, name, media);
}

tpbrt_result_t tpbrt_get_media_by_handle(const tpbrt_medias_list_t* const medias, const tpbrt_media_handle_t handle,
  const tpbrt_media_t** const media) {
		if (media == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (handle.media_idx == TPBRT_MEDIA_IDX_INVALID || handle.media_idx >= medias->count) {
			*media = TPBRT_NULL;
			return TPBRT_ERROR_INVALID_HANDLE;
		}

	*media = medias->medias + handle.media_idx;
	return TPBRT_SUCCESS;
}

#pragma endregion
