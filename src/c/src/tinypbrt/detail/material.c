#include <tinypbrt/pch.h>

#include <tinypbrt/detail/material_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/scattering_internal.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>
#include <tinypbrt/detail/texture_internal.h>

#pragma region MATERIAL

tpbrt_result_t tpbrt_material_type_from_string(const tpbrt_string_t type_str, tpbrt_material_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_MATERIAL_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("coateddiffuse"),
		TPBRT_STRING_INIT("coatedconductor"),
		TPBRT_STRING_INIT("conductor"),
		TPBRT_STRING_INIT("dielectric"),
		TPBRT_STRING_INIT("diffuse"),
		TPBRT_STRING_INIT("diffusetransmission"),
		TPBRT_STRING_INIT("hair"),
		TPBRT_STRING_INIT("interface"),
		TPBRT_STRING_INIT("measured"),
		TPBRT_STRING_INIT("mix"),
		TPBRT_STRING_INIT("subsurface"),
		TPBRT_STRING_INIT("thindielectric"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_MATERIAL_TYPE; }

	// an old name of the interface material, pbrt-v4 still reads it
	static const tpbrt_string_t NONE_STR = TPBRT_STRING_INIT("none");
		if (tpbrt_string_equals(type_str, NONE_STR) == TPBRT_TRUE) {
			*type = TPBRT_MATERIAL_TYPE_INTERFACE;
			return TPBRT_SUCCESS;
		}

		for (tpbrt_material_type_t t = 0; t <= TPBRT_MATERIAL_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_MATERIAL_TYPE;
}

/**
 * @brief Reads bump map parameters.
 * @param bump_map Bump map data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_bump_map(tpbrt_material_bump_map_params_t* const bump_map,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (bump_map == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t DISPLACEMENT_STR			 = TPBRT_STRING_INIT("displacement");
	static const tpbrt_string_t NORMAL_MAP_STR				 = TPBRT_STRING_INIT("normalmap");

	static const tpbrt_texture_handle_t DISPLACEMENT_DEFAULT = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_string_t NORMAL_MAP_DEFAULT			 = TPBRT_EMPTY_STRING_INIT;

	// pbrt-v4 reads both and uses the normal map
	tpbrt_string_t normal_map;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, NORMAL_MAP_STR, NORMAL_MAP_DEFAULT, &normal_map);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(normal_map) == TPBRT_FALSE) {
			tpbrt_params_list_mark_used(params, DISPLACEMENT_STR);
			bump_map->as.normal_map = normal_map;
			bump_map->type			= TPBRT_MATERIAL_BUMP_MAP_TYPE_NORMAL_MAP;
			return TPBRT_SUCCESS;
		}
	tpbrt_string_free(&normal_map);

	res = tpbrt_params_list_get_texture_of_type(params, DISPLACEMENT_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT,
	  &DISPLACEMENT_DEFAULT, &bump_map->as.displacement);
		if (res != TPBRT_SUCCESS) { return res; }

		if (bump_map->as.displacement.value_type != TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX ||
			bump_map->as.displacement.as.texture_idx != TPBRT_TEXTURE_IDX_INVALID) {
			bump_map->type = TPBRT_MATERIAL_BUMP_MAP_TYPE_DISPLACEMENT;
			return TPBRT_SUCCESS;
		}

	bump_map->type = TPBRT_MATERIAL_BUMP_MAP_TYPE_NONE;
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads roughness named parameters.
 * @param roughness_params Roughness data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @param roughness_str Roughness parameter name.
 * @param u_str U parameter name.
 * @param v_str V parameter name.
 * @param remap_str Remap parameter name.
 * @param remap_default Default value of the remap parameter.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_roughness_named(tpbrt_material_roughness_params_t* const roughness_params,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures, const tpbrt_string_t roughness_str,
  const tpbrt_string_t u_str, const tpbrt_string_t v_str, const tpbrt_string_t remap_str, const tpbrt_bool_t remap_default) {
		if (roughness_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_texture_handle_t ROUGHNESS_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);

	tpbrt_result_t res = tpbrt_params_list_get_texture_of_type(params, roughness_str, textures, TPBRT_TEXTURE_TYPE_FLOAT,
	  &ROUGHNESS_DEFAULT, &roughness_params->roughness);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, u_str, textures, TPBRT_TEXTURE_TYPE_FLOAT, &roughness_params->roughness,
	  &roughness_params->u_roughness);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, v_str, textures, TPBRT_TEXTURE_TYPE_FLOAT, &roughness_params->roughness,
	  &roughness_params->v_roughness);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bool_t remap_roughness;
	res = tpbrt_params_list_get_bool(params, remap_str, remap_default, &remap_roughness);
		if (res != TPBRT_SUCCESS) { return res; }
	roughness_params->remap_roughness = remap_roughness;

	return TPBRT_SUCCESS;
}

/**
 * @brief Reads roughness parameters.
 * @param roughness_params Roughness data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_roughness(tpbrt_material_roughness_params_t* const roughness_params,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (roughness_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ROUGHNESS_STR		= TPBRT_STRING_INIT("roughness");
	static const tpbrt_string_t U_ROUGHNESS_STR		= TPBRT_STRING_INIT("uroughness");
	static const tpbrt_string_t V_ROUGHNESS_STR		= TPBRT_STRING_INIT("vroughness");
	static const tpbrt_string_t REMAP_ROUGHNESS_STR = TPBRT_STRING_INIT("remaproughness");

	return tpbrt_material_read_roughness_named(roughness_params, params, textures, ROUGHNESS_STR, U_ROUGHNESS_STR,
	  V_ROUGHNESS_STR, REMAP_ROUGHNESS_STR, TPBRT_TRUE);
}

/**
 * @brief Reads coated diffuse parameters.
 * @param coated_diffuse Coated diffuse data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_coated_diffuse(tpbrt_material_coated_diffuse_params_t* const coated_diffuse,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (coated_diffuse == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ALBEDO_STR					= TPBRT_STRING_INIT("albedo");
	static const tpbrt_string_t G_STR						= TPBRT_STRING_INIT("g");
	static const tpbrt_string_t ETA_STR						= TPBRT_STRING_INIT("eta");
	static const tpbrt_string_t MAX_DEPTH_STR				= TPBRT_STRING_INIT("maxdepth");
	static const tpbrt_string_t N_SAMPLES_STR				= TPBRT_STRING_INIT("nsamples");
	static const tpbrt_string_t THICKNESS_STR				= TPBRT_STRING_INIT("thickness");
	static const tpbrt_string_t REFLECTANCE_STR				= TPBRT_STRING_INIT("reflectance");

	static const tpbrt_texture_handle_t ALBEDO_DEFAULT		= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);
	static const tpbrt_texture_handle_t G_DEFAULT			= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);
	static const tpbrt_texture_handle_t ETA_DEFAULT			= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.5f);
	_TPBRT_CONSTANT tpbrt_uint_t MAX_DEPTH_DEFAULT			= 10u;
	_TPBRT_CONSTANT tpbrt_uint_t N_SAMPLES_DEFAULT			= 1u;
	static const tpbrt_texture_handle_t THICKNESS_DEFAULT	= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.01f);
	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.5f);

	tpbrt_result_t res = tpbrt_material_read_bump_map(&coated_diffuse->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, ALBEDO_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &ALBEDO_DEFAULT,
	  &coated_diffuse->albedo);
		if (res != TPBRT_SUCCESS) { return res; }

	res =
	  tpbrt_params_list_get_texture_of_type(params, G_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &G_DEFAULT, &coated_diffuse->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture(params, ETA_STR, textures, &ETA_DEFAULT, &coated_diffuse->eta);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, MAX_DEPTH_STR, MAX_DEPTH_DEFAULT, &coated_diffuse->max_depth);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, N_SAMPLES_STR, N_SAMPLES_DEFAULT, &coated_diffuse->n_samples);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, THICKNESS_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &THICKNESS_DEFAULT,
	  &coated_diffuse->thickness);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture(params, REFLECTANCE_STR, textures, &REFLECTANCE_DEFAULT, &coated_diffuse->reflectance);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_material_read_roughness(&coated_diffuse->roughness_params, params, textures);
}

/**
 * @brief Checks if the scene gives the parameter (its value can be a skipped texture).
 * @param params Parameters list.
 * @param name Name of the parameter.
 * @return TPBRT_TRUE if there is such a parameter else TPBRT_FALSE.
 * @ingroup material-private
 */
static tpbrt_bool_t tpbrt_material_has_param(const tpbrt_params_list_t* const params, const tpbrt_string_t name) {
	const tpbrt_param_t* param;
	return tpbrt_params_list_get_const(params, name, &param) == TPBRT_SUCCESS ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Tells how a conductor is described: by its reflectance, if there is one, or by eta and k.
 * @param params Parameters list.
 * @return Used field of the conductor.
 * @ingroup material-private
 */
static tpbrt_material_conductor_value_type_t tpbrt_material_conductor_value_type(const tpbrt_params_list_t* const params) {
	static const tpbrt_string_t REFLECTANCE_STR = TPBRT_STRING_INIT("reflectance");

	return tpbrt_material_has_param(params, REFLECTANCE_STR) == TPBRT_TRUE ? TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE :
																			 TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_ETA_K;
}

/**
 * @brief Reads coated conductor parameters.
 * @param coated_conductor Coated conductor data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_coated_conductor(tpbrt_material_coated_conductor_params_t* const coated_conductor,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (coated_conductor == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ALBEDO_STR					  = TPBRT_STRING_INIT("albedo");
	static const tpbrt_string_t G_STR						  = TPBRT_STRING_INIT("g");
	static const tpbrt_string_t MAX_DEPTH_STR				  = TPBRT_STRING_INIT("maxdepth");
	static const tpbrt_string_t N_SAMPLES_STR				  = TPBRT_STRING_INIT("nsamples");
	static const tpbrt_string_t THICKNESS_STR				  = TPBRT_STRING_INIT("thickness");
	static const tpbrt_string_t REFLECTANCE_STR				  = TPBRT_STRING_INIT("reflectance");

	static const tpbrt_string_t CONDUCTOR_ETA_STR			  = TPBRT_STRING_INIT("conductor.eta");
	static const tpbrt_string_t CONDUCTOR_K_STR				  = TPBRT_STRING_INIT("conductor.k");
	static const tpbrt_string_t CONDUCTOR_ROUGHNESS_STR		  = TPBRT_STRING_INIT("conductor.roughness");
	static const tpbrt_string_t CONDUCTOR_U_ROUGHNESS_STR	  = TPBRT_STRING_INIT("conductor.uroughness");
	static const tpbrt_string_t CONDUCTOR_V_ROUGHNESS_STR	  = TPBRT_STRING_INIT("conductor.vroughness");
	static const tpbrt_string_t CONDUCTOR_REMAP_ROUGHNESS_STR = TPBRT_STRING_INIT("conductor.remaproughness");

	static const tpbrt_string_t INTERFACE_ROUGHNESS_STR		  = TPBRT_STRING_INIT("interface.roughness");
	static const tpbrt_string_t INTERFACE_U_ROUGHNESS_STR	  = TPBRT_STRING_INIT("interface.uroughness");
	static const tpbrt_string_t INTERFACE_V_ROUGHNESS_STR	  = TPBRT_STRING_INIT("interface.vroughness");
	static const tpbrt_string_t INTERFACE_REMAP_ROUGHNESS_STR = TPBRT_STRING_INIT("interface.remaproughness");

	static const tpbrt_string_t INTERFACE_ETA_STR			  = TPBRT_STRING_INIT("interface.eta");
	static const tpbrt_string_t REMAP_ROUGHNESS_STR			  = TPBRT_STRING_INIT("remaproughness");

	static const tpbrt_texture_handle_t ALBEDO_DEFAULT		  = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);
	static const tpbrt_texture_handle_t G_DEFAULT			  = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);
	_TPBRT_CONSTANT tpbrt_uint_t MAX_DEPTH_DEFAULT			  = 10u;
	_TPBRT_CONSTANT tpbrt_uint_t N_SAMPLES_DEFAULT			  = 1u;
	static const tpbrt_texture_handle_t THICKNESS_DEFAULT	  = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.01f);

	static const tpbrt_texture_handle_t INTERFACE_ETA_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.5f);
	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT	  = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_texture_handle_t CONDUCTOR_ETA_DEFAULT =
	  TPBRT_TEXTURE_HANDLE_SPECTRUM_BUILTIN_INIT(TPBRT_SPECTRUM_BUILTIN_METAL_CU_ETA);
	static const tpbrt_texture_handle_t CONDUCTOR_K_DEFAULT =
	  TPBRT_TEXTURE_HANDLE_SPECTRUM_BUILTIN_INIT(TPBRT_SPECTRUM_BUILTIN_METAL_CU_K);

	tpbrt_result_t res = tpbrt_material_read_bump_map(&coated_conductor->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, ALBEDO_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &ALBEDO_DEFAULT,
	  &coated_conductor->albedo);
		if (res != TPBRT_SUCCESS) { return res; }

	res =
	  tpbrt_params_list_get_texture_of_type(params, G_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &G_DEFAULT, &coated_conductor->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, MAX_DEPTH_STR, MAX_DEPTH_DEFAULT, &coated_conductor->max_depth);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, N_SAMPLES_STR, N_SAMPLES_DEFAULT, &coated_conductor->n_samples);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, THICKNESS_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &THICKNESS_DEFAULT,
	  &coated_conductor->thickness);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture(params, INTERFACE_ETA_STR, textures, &INTERFACE_ETA_DEFAULT,
	  &coated_conductor->interface_eta);
		if (res != TPBRT_SUCCESS) { return res; }

	coated_conductor->value_type = tpbrt_material_conductor_value_type(params);
		if (coated_conductor->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE) {
			res = tpbrt_params_list_get_texture_of_type(params, REFLECTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
			  &REFLECTANCE_DEFAULT, &coated_conductor->as.reflectance);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		else {
			res = tpbrt_params_list_get_texture_of_type(params, CONDUCTOR_ETA_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
			  &CONDUCTOR_ETA_DEFAULT, &coated_conductor->as.conductor.eta);
				if (res != TPBRT_SUCCESS) { return res; }

			res = tpbrt_params_list_get_texture_of_type(params, CONDUCTOR_K_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
			  &CONDUCTOR_K_DEFAULT, &coated_conductor->as.conductor.k);
				if (res != TPBRT_SUCCESS) { return res; }
		}

	// pbrt-v4 reads one value for both layers, its documentation has the names with the prefixes of the layers
	tpbrt_bool_t remap_roughness;
	res = tpbrt_params_list_get_bool(params, REMAP_ROUGHNESS_STR, TPBRT_TRUE, &remap_roughness);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_material_read_roughness_named(&coated_conductor->conductor_roughness_params, params, textures,
	  CONDUCTOR_ROUGHNESS_STR, CONDUCTOR_U_ROUGHNESS_STR, CONDUCTOR_V_ROUGHNESS_STR, CONDUCTOR_REMAP_ROUGHNESS_STR,
	  remap_roughness);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_material_read_roughness_named(&coated_conductor->interface_roughness_params, params, textures,
	  INTERFACE_ROUGHNESS_STR, INTERFACE_U_ROUGHNESS_STR, INTERFACE_V_ROUGHNESS_STR, INTERFACE_REMAP_ROUGHNESS_STR,
	  remap_roughness);
}

/**
 * @brief Reads conductor parameters.
 * @param conductor Conductor data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_conductor(tpbrt_material_conductor_params_t* const conductor,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (conductor == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t REFLECTANCE_STR				= TPBRT_STRING_INIT("reflectance");
	static const tpbrt_string_t ETA_STR						= TPBRT_STRING_INIT("eta");
	static const tpbrt_string_t K_STR						= TPBRT_STRING_INIT("k");

	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_texture_handle_t ETA_DEFAULT =
	  TPBRT_TEXTURE_HANDLE_SPECTRUM_BUILTIN_INIT(TPBRT_SPECTRUM_BUILTIN_METAL_CU_ETA);
	static const tpbrt_texture_handle_t K_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_BUILTIN_INIT(TPBRT_SPECTRUM_BUILTIN_METAL_CU_K);

	tpbrt_result_t res							  = tpbrt_material_read_bump_map(&conductor->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	conductor->value_type = tpbrt_material_conductor_value_type(params);
		if (conductor->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_REFLECTANCE) {
			res = tpbrt_params_list_get_texture_of_type(params, REFLECTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
			  &REFLECTANCE_DEFAULT, &conductor->as.reflectance);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		else {
			res = tpbrt_params_list_get_texture_of_type(params, ETA_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &ETA_DEFAULT,
			  &conductor->as.conductor.eta);
				if (res != TPBRT_SUCCESS) { return res; }

			res = tpbrt_params_list_get_texture_of_type(params, K_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &K_DEFAULT,
			  &conductor->as.conductor.k);
				if (res != TPBRT_SUCCESS) { return res; }
		}

	return tpbrt_material_read_roughness(&conductor->roughness_params, params, textures);
}

/**
 * @brief Reads dielectric parameters.
 * @param dielectric Dielectric data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_dielectric(tpbrt_material_dielectric_params_t* const dielectric,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (dielectric == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ETA_STR				= TPBRT_STRING_INIT("eta");

	static const tpbrt_texture_handle_t ETA_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.5f);

	tpbrt_result_t res								= tpbrt_material_read_bump_map(&dielectric->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture(params, ETA_STR, textures, &ETA_DEFAULT, &dielectric->eta);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_material_read_roughness(&dielectric->roughness_params, params, textures);
}

/**
 * @brief Reads diffuse parameters.
 * @param diffuse Diffuse data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_diffuse(tpbrt_material_diffuse_params_t* const diffuse,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (diffuse == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t REFLECTANCE_STR				= TPBRT_STRING_INIT("reflectance");

	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.5f);

	tpbrt_result_t res										= tpbrt_material_read_bump_map(&diffuse->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, REFLECTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  &REFLECTANCE_DEFAULT, &diffuse->reflectance);
		if (res != TPBRT_SUCCESS) { return res; }

	return TPBRT_SUCCESS;
}

/**
 * @brief Reads diffuse transmission parameters.
 * @param diffuse_transmission Diffuse transmission data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_diffuse_transmission(
  tpbrt_material_diffuse_transmission_params_t* const diffuse_transmission, const tpbrt_params_list_t* const params,
  const tpbrt_textures_list_t* const textures
) {
		if (diffuse_transmission == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t REFLECTANCE_STR				  = TPBRT_STRING_INIT("reflectance");
	static const tpbrt_string_t TRANSMITTANCE_STR			  = TPBRT_STRING_INIT("transmittance");
	static const tpbrt_string_t SCALE_STR					  = TPBRT_STRING_INIT("scale");

	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT	  = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.25f);
	static const tpbrt_texture_handle_t TRANSMITTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.25f);
	static const tpbrt_texture_handle_t SCALE_DEFAULT		  = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.0f);

	tpbrt_result_t res = tpbrt_material_read_bump_map(&diffuse_transmission->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, REFLECTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  &REFLECTANCE_DEFAULT, &diffuse_transmission->reflectance);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, TRANSMITTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  &TRANSMITTANCE_DEFAULT, &diffuse_transmission->transmittance);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_texture_of_type(params, SCALE_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &SCALE_DEFAULT,
	  &diffuse_transmission->scale);
}

/**
 * @brief Reads hair parameters.
 * @param hair Hair data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_hair(tpbrt_material_hair_params_t* const hair, const tpbrt_params_list_t* const params,
  const tpbrt_textures_list_t* const textures) {
		if (hair == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t SIGMA_A_STR					= TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t REFLECTANCE_STR				= TPBRT_STRING_INIT("reflectance");
	static const tpbrt_string_t COLOR_STR					= TPBRT_STRING_INIT("color");
	static const tpbrt_string_t EUMELANIN_STR				= TPBRT_STRING_INIT("eumelanin");
	static const tpbrt_string_t PHEOMELANIN_STR				= TPBRT_STRING_INIT("pheomelanin");
	static const tpbrt_string_t ETA_STR						= TPBRT_STRING_INIT("eta");
	static const tpbrt_string_t BETA_M_STR					= TPBRT_STRING_INIT("beta_m");
	static const tpbrt_string_t BETA_N_STR					= TPBRT_STRING_INIT("beta_n");
	static const tpbrt_string_t ALPHA_STR					= TPBRT_STRING_INIT("alpha");

	static const tpbrt_texture_handle_t SIGMA_A_DEFAULT		= TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_texture_handle_t EUMELANIN_DEFAULT	= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.3f);
	static const tpbrt_texture_handle_t NO_PIGMENT			= TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	static const tpbrt_texture_handle_t ETA_DEFAULT			= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.55f);
	static const tpbrt_texture_handle_t BETA_M_DEFAULT		= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.3f);
	static const tpbrt_texture_handle_t BETA_N_DEFAULT		= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.3f);
	static const tpbrt_texture_handle_t ALPHA_DEFAULT		= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(2.0f);

	tpbrt_result_t res										= tpbrt_material_read_bump_map(&hair->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, SIGMA_A_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &SIGMA_A_DEFAULT,
	  &hair->sigma_a);
		if (res != TPBRT_SUCCESS) { return res; }

	// color is an old name of reflectance, read when there is no reflectance
	const tpbrt_string_t reflectance_str =
	  tpbrt_material_has_param(params, REFLECTANCE_STR) == TPBRT_TRUE ? REFLECTANCE_STR : COLOR_STR;
	res = tpbrt_params_list_get_texture_of_type(params, reflectance_str, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  &REFLECTANCE_DEFAULT, &hair->reflectance);
		if (res != TPBRT_SUCCESS) { return res; }

	// the hair is brown only when the scene gives no color
	const tpbrt_string_t color_params[] = { SIGMA_A_STR, REFLECTANCE_STR, COLOR_STR, EUMELANIN_STR, PHEOMELANIN_STR };
	tpbrt_bool_t has_color				= TPBRT_FALSE;
		for (tpbrt_size_t i = 0u; i < sizeof(color_params) / sizeof(color_params[0]); ++i) {
				if (tpbrt_material_has_param(params, color_params[i]) == TPBRT_TRUE) { has_color = TPBRT_TRUE; }
		}
	res = tpbrt_params_list_get_texture_of_type(params, EUMELANIN_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT,
	  has_color == TPBRT_TRUE ? &NO_PIGMENT : &EUMELANIN_DEFAULT, &hair->eumelanin);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, PHEOMELANIN_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &NO_PIGMENT,
	  &hair->pheomelanin);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, ETA_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &ETA_DEFAULT, &hair->eta);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, BETA_M_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &BETA_M_DEFAULT,
	  &hair->beta_m);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, BETA_N_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &BETA_N_DEFAULT,
	  &hair->beta_n);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_texture_of_type(params, ALPHA_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &ALPHA_DEFAULT,
	  &hair->alpha);
}

/**
 * @brief Reads measured parameters.
 * @param measured Measured data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_measured(tpbrt_material_measured_params_t* const measured,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (measured == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FILE_NAME_STR = TPBRT_STRING_INIT("filename");

	const tpbrt_result_t res				  = tpbrt_material_read_bump_map(&measured->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_string_required(params, FILE_NAME_STR, &measured->file_name);
}

/**
 * @brief Reads mix parameters.
 * @param mix Mix data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @param materials Materials list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_mix(tpbrt_material_mix_params_t* const mix, const tpbrt_params_list_t* const params,
  const tpbrt_textures_list_t* const textures, const tpbrt_materials_list_t* const materials) {
		if (mix == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t MATERIALS_STR		   = TPBRT_STRING_INIT("materials");
	static const tpbrt_string_t AMOUNT_STR			   = TPBRT_STRING_INIT("amount");

	static const tpbrt_texture_handle_t AMOUNT_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.5f);

	tpbrt_string_array_t temp_strings;
	tpbrt_result_t res = tpbrt_params_list_get_strings_of_size(params, MATERIALS_STR, 2u, &temp_strings);
		if (res != TPBRT_SUCCESS) { return res; }

		for (tpbrt_size_t i = 0; i < temp_strings.count; ++i) {
			res = tpbrt_materials_list_get_handle(materials, temp_strings.data[i], &mix->materials[i]);
				if (res != TPBRT_SUCCESS) {
					tpbrt_string_array_free(&temp_strings);
					return res;
				}
		}
	tpbrt_string_array_free(&temp_strings);

	return tpbrt_params_list_get_texture_of_type(params, AMOUNT_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &AMOUNT_DEFAULT,
	  &mix->amount);
}

/**
 * @brief Reads subsurface scattering parameters: a name, sigma_a and sigma_s, reflectance with mfp or the default sigma_a
 * and sigma_s, the first one which is given.
 * @param subsurface Subsurface data.
 * @param params Parameters list.
 * @param color_space Active color space.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_subsurface_scattering(tpbrt_material_subsurface_params_t* const subsurface,
  const tpbrt_params_list_t* const params, const tpbrt_color_space_t color_space, const tpbrt_textures_list_t* const textures) {
		if (subsurface == TPBRT_NULL || params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t NAME_STR					 = TPBRT_STRING_INIT("name");
	static const tpbrt_string_t SIGMA_A_STR					 = TPBRT_STRING_INIT("sigma_a");
	static const tpbrt_string_t SIGMA_S_STR					 = TPBRT_STRING_INIT("sigma_s");
	static const tpbrt_string_t REFLECTANCE_STR				 = TPBRT_STRING_INIT("reflectance");
	static const tpbrt_string_t MFP_STR						 = TPBRT_STRING_INIT("mfp");

	static const tpbrt_string_t NAME_DEFAULT				 = TPBRT_EMPTY_STRING_INIT;
	static const tpbrt_texture_handle_t MFP_DEFAULT			 = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.0f);
	static const tpbrt_texture_handle_t NO_VALUE			 = TPBRT_TEXTURE_HANDLE_INVALID_INIT;

	tpbrt_material_subsurface_scattering_t* const scattering = &subsurface->scattering;

	// get_string returns the default ("") with TPBRT_SUCCESS when "name" is missing - like pbrt-v4,
	// an empty name means "no builtin", so sigma_a / sigma_s are read instead
	tpbrt_string_t name_str;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, NAME_STR, NAME_DEFAULT, &name_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(name_str) == TPBRT_FALSE) {
			scattering->type = TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_BUILTIN;

			res				 = tpbrt_scattering_builtin_from_string(name_str, &scattering->as.builtin);
			tpbrt_string_free(&name_str);
				if (res != TPBRT_SUCCESS) { return res; }

			return tpbrt_params_list_get_texture_of_type(params, MFP_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM, &NO_VALUE,
			  &subsurface->mfp);
		}
	tpbrt_string_free(&name_str);

	scattering->type					   = TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA;

	// the default sigma_a and sigma_s of pbrt-v4 are always sRGB
	tpbrt_texture_handle_t sigma_a_default = TPBRT_TEXTURE_HANDLE_SPECTRUM_RGB_INIT(0.0011f, 0.0024f, 0.014f);
	tpbrt_texture_handle_t sigma_s_default = TPBRT_TEXTURE_HANDLE_SPECTRUM_RGB_INIT(2.55f, 3.21f, 3.77f);
	tpbrt_color_conversion_t from_srgb;
	tpbrt_color_conversion_init(TPBRT_COLOR_SPACE_SRGB, color_space, TPBRT_TRUE, &from_srgb);
	sigma_a_default.as.spectrum.as.rgb	= tpbrt_color_conversion_apply(&from_srgb, sigma_a_default.as.spectrum.as.rgb);
	sigma_s_default.as.spectrum.as.rgb	= tpbrt_color_conversion_apply(&from_srgb, sigma_s_default.as.spectrum.as.rgb);

	const tpbrt_bool_t from_reflectance = tpbrt_material_has_param(params, REFLECTANCE_STR) == TPBRT_TRUE &&
											  tpbrt_material_has_param(params, SIGMA_A_STR) == TPBRT_FALSE &&
											  tpbrt_material_has_param(params, SIGMA_S_STR) == TPBRT_FALSE ?
											TPBRT_TRUE :
											TPBRT_FALSE;

	res = tpbrt_params_list_get_texture_of_type(params, MFP_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  from_reflectance == TPBRT_TRUE ? &MFP_DEFAULT : &NO_VALUE, &subsurface->mfp);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, SIGMA_A_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  from_reflectance == TPBRT_TRUE ? &NO_VALUE : &sigma_a_default, &scattering->as.sigma.a);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_texture_of_type(params, SIGMA_S_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  from_reflectance == TPBRT_TRUE ? &NO_VALUE : &sigma_s_default, &scattering->as.sigma.s);
}

/**
 * @brief Reads subsurface parameters.
 * @param subsurface Subsurface data.
 * @param params Parameters list.
 * @param color_space Active color space.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_subsurface(tpbrt_material_subsurface_params_t* const subsurface,
  const tpbrt_params_list_t* const params, const tpbrt_color_space_t color_space, const tpbrt_textures_list_t* const textures) {
		if (subsurface == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ETA_STR						= TPBRT_STRING_INIT("eta");
	static const tpbrt_string_t G_STR						= TPBRT_STRING_INIT("g");
	static const tpbrt_string_t REFLECTANCE_STR				= TPBRT_STRING_INIT("reflectance");
	static const tpbrt_string_t SCALE_STR					= TPBRT_STRING_INIT("scale");

	static const tpbrt_texture_handle_t ETA_DEFAULT			= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.33f);
	static const tpbrt_texture_handle_t G_DEFAULT			= TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(0.0f);
	static const tpbrt_texture_handle_t REFLECTANCE_DEFAULT = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	_TPBRT_CONSTANT tpbrt_float_t SCALE_DEFAULT				= 1.0f;

	tpbrt_result_t res = tpbrt_material_read_bump_map(&subsurface->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res =
	  tpbrt_params_list_get_texture_of_type(params, ETA_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &ETA_DEFAULT, &subsurface->eta);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, G_STR, textures, TPBRT_TEXTURE_TYPE_FLOAT, &G_DEFAULT, &subsurface->g);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, REFLECTANCE_STR, textures, TPBRT_TEXTURE_TYPE_SPECTRUM,
	  &REFLECTANCE_DEFAULT, &subsurface->reflectance);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_material_read_subsurface_scattering(subsurface, params, color_space, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, SCALE_STR, SCALE_DEFAULT, &subsurface->scale);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_material_read_roughness(&subsurface->roughness_params, params, textures);
}

/**
 * @brief Reads thin dielectric parameters.
 * @param thin_dielectric Thin dielectric data.
 * @param params Parameters list.
 * @param textures Textures list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup material-private
 */
static tpbrt_result_t tpbrt_material_read_thin_dielectric(tpbrt_material_thin_dielectric_params_t* const thin_dielectric,
  const tpbrt_params_list_t* const params, const tpbrt_textures_list_t* const textures) {
		if (thin_dielectric == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t ETA_STR				= TPBRT_STRING_INIT("eta");

	static const tpbrt_texture_handle_t ETA_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.5f);

	const tpbrt_result_t res						= tpbrt_material_read_bump_map(&thin_dielectric->bump_map, params, textures);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_texture(params, ETA_STR, textures, &ETA_DEFAULT, &thin_dielectric->eta);
}

tpbrt_result_t tpbrt_material_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_color_space_t color_space, const tpbrt_textures_list_t* const textures,
  const tpbrt_materials_list_t* const materials, tpbrt_material_t* const material) {
		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(material, sizeof(tpbrt_material_t));

	material->idx		  = TPBRT_MATERIAL_IDX_INVALID;
	material->color_space = color_space;

	tpbrt_material_type_t type;
	tpbrt_result_t res = tpbrt_material_type_from_string(type_str, &type);
		if (res != TPBRT_SUCCESS) {
			tpbrt_material_free(material);
			return res;
		}
	material->type = type;

		switch (material->type) {
		default:
			case TPBRT_MATERIAL_TYPE_COATED_DIFFUSE: {
				res = tpbrt_material_read_coated_diffuse(&material->as.coated_diffuse, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_COATED_CONDUCTOR: {
				res = tpbrt_material_read_coated_conductor(&material->as.coated_conductor, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_CONDUCTOR: {
				res = tpbrt_material_read_conductor(&material->as.conductor, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIELECTRIC: {
				res = tpbrt_material_read_dielectric(&material->as.dielectric, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIFFUSE: {
				res = tpbrt_material_read_diffuse(&material->as.diffuse, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIFFUSE_TRANSMISSION: {
				res = tpbrt_material_read_diffuse_transmission(&material->as.diffuse_transmission, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_HAIR: {
				res = tpbrt_material_read_hair(&material->as.hair, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_INTERFACE: {
					// pbrt-v4 does not check the parameters of a material which is not created
					for (tpbrt_size_t i = 0u; i < params->count; ++i) { params->params[i].used = TPBRT_TRUE; }
				res = TPBRT_SUCCESS;
				break;
			}
			case TPBRT_MATERIAL_TYPE_MEASURED: {
				res = tpbrt_material_read_measured(&material->as.measured, params, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_MIX: {
				res = tpbrt_material_read_mix(&material->as.mix, params, textures, materials);
				break;
			}
			case TPBRT_MATERIAL_TYPE_SUBSURFACE: {
				res = tpbrt_material_read_subsurface(&material->as.subsurface, params, color_space, textures);
				break;
			}
			case TPBRT_MATERIAL_TYPE_THIN_DIELECTRIC: {
				res = tpbrt_material_read_thin_dielectric(&material->as.thin_dielectric, params, textures);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_material_free(material);
			return res;
		}

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_material_init_named(const tpbrt_string_t name, const tpbrt_params_list_t* const params,
  const tpbrt_color_space_t color_space, const tpbrt_textures_list_t* const textures,
  const tpbrt_materials_list_t* const materials, tpbrt_material_t* const material) {
		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(name)) { return TPBRT_ERROR_INVALID_STRING; }

		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(material, sizeof(tpbrt_material_t));

	static const tpbrt_string_t TYPE_STR = TPBRT_STRING_INIT("type");

	tpbrt_string_t type_str;
	tpbrt_result_t res = tpbrt_params_list_get_string_required(params, TYPE_STR, &type_str);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_material_init(type_str, params, color_space, textures, materials, material);
	tpbrt_string_free(&type_str);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_string_copy(&material->name, name);
		if (res != TPBRT_SUCCESS) {
			tpbrt_material_free(material);
			return res;
		}

	return TPBRT_SUCCESS;
}

/**
 * @brief Frees bump map data.
 * @param bump_map Bump map data to free.
 * @ingroup material-private
 */
static void tpbrt_material_free_bump_map(tpbrt_material_bump_map_params_t* const bump_map) {
		if (bump_map->type == TPBRT_MATERIAL_BUMP_MAP_TYPE_NORMAL_MAP) { tpbrt_string_free(&bump_map->as.normal_map); }
}

void tpbrt_material_free(tpbrt_material_t* const material) {
		if (material == TPBRT_NULL) { return; }

	tpbrt_string_free(&material->name);

		switch (material->type) {
			case TPBRT_MATERIAL_TYPE_COATED_DIFFUSE: {
				tpbrt_material_coated_diffuse_params_t* const params = &material->as.coated_diffuse;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->reflectance);
				tpbrt_texture_handle_free(&params->albedo);
				tpbrt_texture_handle_free(&params->eta);
				break;
			}
			case TPBRT_MATERIAL_TYPE_COATED_CONDUCTOR: {
				tpbrt_material_coated_conductor_params_t* const params = &material->as.coated_conductor;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->albedo);
				tpbrt_texture_handle_free(&params->interface_eta);
					if (params->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_ETA_K) {
						tpbrt_texture_handle_free(&params->as.conductor.eta);
						tpbrt_texture_handle_free(&params->as.conductor.k);
					}
					else { tpbrt_texture_handle_free(&params->as.reflectance); }
				break;
			}
			case TPBRT_MATERIAL_TYPE_CONDUCTOR: {
				tpbrt_material_conductor_params_t* const params = &material->as.conductor;
				tpbrt_material_free_bump_map(&params->bump_map);
					if (params->value_type == TPBRT_MATERIAL_CONDUCTOR_VALUE_TYPE_ETA_K) {
						tpbrt_texture_handle_free(&params->as.conductor.eta);
						tpbrt_texture_handle_free(&params->as.conductor.k);
					}
					else { tpbrt_texture_handle_free(&params->as.reflectance); }
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIELECTRIC: {
				tpbrt_material_dielectric_params_t* const params = &material->as.dielectric;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->eta);
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIFFUSE: {
				tpbrt_material_diffuse_params_t* const params = &material->as.diffuse;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->reflectance);
				break;
			}
			case TPBRT_MATERIAL_TYPE_DIFFUSE_TRANSMISSION: {
				tpbrt_material_diffuse_transmission_params_t* const params = &material->as.diffuse_transmission;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->reflectance);
				tpbrt_texture_handle_free(&params->transmittance);
				break;
			}
			case TPBRT_MATERIAL_TYPE_HAIR: {
				tpbrt_material_hair_params_t* const params = &material->as.hair;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->sigma_a);
				tpbrt_texture_handle_free(&params->reflectance);
				tpbrt_texture_handle_free(&params->eta);
				break;
			}
			case TPBRT_MATERIAL_TYPE_MEASURED: {
				tpbrt_material_measured_params_t* const params = &material->as.measured;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_string_free(&params->file_name);
				break;
			}
			case TPBRT_MATERIAL_TYPE_SUBSURFACE: {
				tpbrt_material_subsurface_params_t* const params = &material->as.subsurface;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->mfp);
				tpbrt_texture_handle_free(&params->reflectance);
				tpbrt_texture_handle_free(&params->eta);

					if (params->scattering.type == TPBRT_MATERIAL_SUBSURFACE_SCATTERING_VALUE_SIGMA) {
						tpbrt_texture_handle_free(&params->scattering.as.sigma.a);
						tpbrt_texture_handle_free(&params->scattering.as.sigma.s);
					}
				break;
			}
			case TPBRT_MATERIAL_TYPE_THIN_DIELECTRIC: {
				tpbrt_material_thin_dielectric_params_t* const params = &material->as.thin_dielectric;
				tpbrt_material_free_bump_map(&params->bump_map);
				tpbrt_texture_handle_free(&params->eta);
				break;
			}
			default: {
				break;
			}
		}
}

#pragma endregion

#pragma region MATERIALS_LIST
/**
 * @brief Initializes empty materials list with type conversion.
 * @ingroup material-private
 */
#define TPBRT_EMPTY_MATERIALS_LIST (tpbrt_materials_list_t) { .materials = TPBRT_NULL, .count = 0 }

tpbrt_result_t tpbrt_materials_list_init(tpbrt_materials_list_t* const materials_list) {
		if (materials_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*materials_list = TPBRT_EMPTY_MATERIALS_LIST;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_materials_list_append(tpbrt_materials_list_t* const materials_list, const tpbrt_material_t* const material,
  tpbrt_material_handle_t* const handle) {
		if (material == TPBRT_NULL || materials_list == TPBRT_NULL || handle == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	*handle = TPBRT_MATERIAL_HANDLE_INVALID;
	tpbrt_material_t* const new_list =
	  tpbrt_array_reserve_append(materials_list->materials, materials_list->count, sizeof(tpbrt_material_t));
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	const tpbrt_size_t idx	  = materials_list->count;
	new_list[idx]			  = *material;
	new_list[idx].idx		  = (tpbrt_idx_t)idx;
	materials_list->materials = new_list;
	materials_list->count	  = idx + 1u;

	const tpbrt_result_t res  = tpbrt_name_index_insert(&materials_list->names,
	  &(TPBRT_NAME_INDEX_VIEW(new_list, idx + 1u, tpbrt_material_t)), (tpbrt_idx_t)idx);
		// the list owns the element only when it is fully registered
		if (res != TPBRT_SUCCESS) {
			materials_list->count = idx;
			return res;
		}

	handle->material_idx = (tpbrt_material_idx_t)idx;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_materials_list_get(const tpbrt_materials_list_t* const materials_list, const tpbrt_string_t material_name,
  const tpbrt_material_t** const material) {
		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_idx_t idx = tpbrt_name_index_find(&materials_list->names,
	  &(TPBRT_NAME_INDEX_VIEW(materials_list->materials, materials_list->count, tpbrt_material_t)), material_name, TPBRT_NULL,
	  TPBRT_NULL);
		if (idx == TPBRT_IDX_INVALID) {
			*material = TPBRT_NULL;
			return TPBRT_ERROR_NOT_FOUND;
		}

	*material = &materials_list->materials[idx];
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_materials_list_shrink_to_fit(tpbrt_materials_list_t* const materials_list) {
		if (materials_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	materials_list->materials =
	  tpbrt_array_shrink_to_fit(materials_list->materials, materials_list->count, sizeof(tpbrt_material_t));
	return tpbrt_name_index_shrink(&materials_list->names,
	  &(TPBRT_NAME_INDEX_VIEW(materials_list->materials, materials_list->count, tpbrt_material_t)));
}

tpbrt_result_t tpbrt_materials_list_get_handle(const tpbrt_materials_list_t* const materials_list,
  const tpbrt_string_t material_name, tpbrt_material_handle_t* const material_handle) {
		if (material_handle == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_material_t* material;
	const tpbrt_result_t res = tpbrt_materials_list_get(materials_list, material_name, &material);

		if (res != TPBRT_SUCCESS) { return res; }

	material_handle->material_idx = material->idx;
	return TPBRT_SUCCESS;
}

void tpbrt_materials_list_free(tpbrt_materials_list_t* const materials_list) {
		if (materials_list == TPBRT_NULL) { return; }

	tpbrt_name_index_free(&materials_list->names);

		if (materials_list->materials == TPBRT_NULL) { return; }

		for (tpbrt_size_t i = 0; i < materials_list->count; ++i) { tpbrt_material_free(materials_list->materials + i); }

	tpbrt_free(materials_list->materials);
	*materials_list = TPBRT_EMPTY_MATERIALS_LIST;
}

tpbrt_bool_t tpbrt_materials_list_empty(const tpbrt_materials_list_t* const materials_list) {
	return materials_list->materials == TPBRT_NULL || materials_list->count == 0;
}

#pragma endregion

#pragma region API

tpbrt_result_t tpbrt_get_material_by_name(const tpbrt_materials_list_t* const materials, const tpbrt_string_t name,
  const tpbrt_material_t** const material) {
	return tpbrt_materials_list_get(materials, name, material);
}

tpbrt_result_t tpbrt_get_material_by_handle(const tpbrt_materials_list_t* const materials, const tpbrt_material_handle_t handle,
  const tpbrt_material_t** const material) {
		if (material == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (handle.material_idx == TPBRT_MATERIAL_IDX_INVALID || handle.material_idx >= materials->count) {
			*material = TPBRT_NULL;
			return TPBRT_ERROR_INVALID_HANDLE;
		}

	*material = materials->materials + handle.material_idx;
	return TPBRT_SUCCESS;
}

#pragma endregion
