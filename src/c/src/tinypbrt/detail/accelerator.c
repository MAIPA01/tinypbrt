#include <tinypbrt/pch.h>

#include <tinypbrt/detail/accelerator_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/result.h>

tpbrt_result_t tpbrt_accelerator_type_from_string(const tpbrt_string_t type_str, tpbrt_accelerator_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_ACCELERATOR_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("bvh"),
		TPBRT_STRING_INIT("kdtree"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_ACCELERATOR_TYPE; }

		for (tpbrt_accelerator_type_t t = 0; t <= TPBRT_ACCELERATOR_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_ACCELERATOR_TYPE;
}

tpbrt_result_t tpbrt_accelerator_bvh_split_method_from_string(const tpbrt_string_t method_str,
  tpbrt_accelerator_bvh_split_method_t* const method) {
	static const tpbrt_string_t METHODS_STRS[TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("sah"),
		TPBRT_STRING_INIT("middle"),
		TPBRT_STRING_INIT("equal"),
		TPBRT_STRING_INIT("hlbvh"),
	};

		if (method == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(method_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_ACCELERATOR_BVH_SPLIT_METHOD; }

		for (tpbrt_accelerator_bvh_split_method_t m = 0; m <= TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MAX_NUM; ++m) {
				if (tpbrt_string_equals(method_str, METHODS_STRS[m]) == TPBRT_TRUE) {
					*method = m;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_ACCELERATOR_BVH_SPLIT_METHOD;
}

/**
 * @brief Reads BVH parameters.
 * @param bvh_params BVH data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup accelerator-private
 */
static tpbrt_result_t tpbrt_accelerator_read_bvh(tpbrt_accelerator_bvh_params_t* const bvh_params,
  const tpbrt_params_list_t* const params) {
		if (bvh_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t MAX_NODES_PRIMS_STR		 = TPBRT_STRING_INIT("maxnodeprims");
	static const tpbrt_string_t SPLIT_METHOD_STR		 = TPBRT_STRING_INIT("splitmethod");

	_TPBRT_CONSTANT tpbrt_uint_t MAX_NODES_PRIMS_DEFAULT = 4u;
	static const tpbrt_string_t SPLIT_METHOD_DEFAULT	 = TPBRT_EMPTY_STRING_INIT;

	tpbrt_result_t res =
	  tpbrt_params_list_get_uint(params, MAX_NODES_PRIMS_STR, MAX_NODES_PRIMS_DEFAULT, &bvh_params->max_node_prims);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t method_str;
	res = tpbrt_params_list_get_string(params, SPLIT_METHOD_STR, SPLIT_METHOD_DEFAULT, &method_str);
		if (res != TPBRT_SUCCESS) { return res; }

		if (tpbrt_string_empty(method_str) == TPBRT_TRUE) {
			bvh_params->split_method = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_SAH;
			return TPBRT_SUCCESS;
		}

	tpbrt_accelerator_bvh_split_method_t split_method = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MAX_NUM + 1;
	res												  = tpbrt_accelerator_bvh_split_method_from_string(method_str, &split_method);
	tpbrt_string_free(&method_str);
	bvh_params->split_method = split_method;

	return res;
}

/**
 * @brief Reads Kd-tree parameters.
 * @param kd_tree_params Kd-tree data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup accelerator-private
 */
static tpbrt_result_t tpbrt_accelerator_read_kd_tree(tpbrt_accelerator_kd_tree_params_t* const kd_tree_params,
  const tpbrt_params_list_t* const params) {
		if (kd_tree_params == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t INTERSECT_COST_STR		= TPBRT_STRING_INIT("intersectcost");
	static const tpbrt_string_t TRAVERSAL_COST_STR		= TPBRT_STRING_INIT("traversalcost");
	static const tpbrt_string_t EMPTY_BONUS_STR			= TPBRT_STRING_INIT("emptybonus");
	static const tpbrt_string_t MAX_PRIMS_STR			= TPBRT_STRING_INIT("maxprims");
	static const tpbrt_string_t MAX_DEPTH_STR			= TPBRT_STRING_INIT("maxdepth");

	_TPBRT_CONSTANT tpbrt_uint_t INTERSECT_COST_DEFAULT = 5u;
	_TPBRT_CONSTANT tpbrt_uint_t TRAVERSAL_COST_DEFAULT = 1u;
	_TPBRT_CONSTANT tpbrt_float_t EMPTY_BONUS_DEFAULT	= 0.5f;
	_TPBRT_CONSTANT tpbrt_uint_t MAX_PRIMS_DEFAULT		= 1u;
	_TPBRT_CONSTANT tpbrt_int_t MAX_DEPTH_DEFAULT		= -1;

	tpbrt_result_t res =
	  tpbrt_params_list_get_uint(params, INTERSECT_COST_STR, INTERSECT_COST_DEFAULT, &kd_tree_params->intersect_cost);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, TRAVERSAL_COST_STR, TRAVERSAL_COST_DEFAULT, &kd_tree_params->traversal_cost);
		if (res != TPBRT_SUCCESS) { return res; }


	res = tpbrt_params_list_get_float(params, EMPTY_BONUS_STR, EMPTY_BONUS_DEFAULT, &kd_tree_params->empty_bonus);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uint(params, MAX_PRIMS_STR, MAX_PRIMS_DEFAULT, &kd_tree_params->max_prims);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_int(params, MAX_DEPTH_STR, MAX_DEPTH_DEFAULT, &kd_tree_params->max_depth);
}

tpbrt_result_t tpbrt_accelerator_init_default(tpbrt_accelerator_t* const accelerator) {
		if (accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(accelerator, sizeof(tpbrt_accelerator_t));

	accelerator->type				   = TPBRT_ACCELERATOR_TYPE_BVH;
	accelerator->as.bvh.max_node_prims = 4u;
	accelerator->as.bvh.split_method   = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_SAH;

	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_accelerator_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  tpbrt_accelerator_t* const accelerator) {
		if (accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (accelerator == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(accelerator, sizeof(tpbrt_accelerator_t));

	tpbrt_accelerator_type_t type;
	tpbrt_result_t res = tpbrt_accelerator_type_from_string(type_str, &type);
		if (res != TPBRT_SUCCESS) { return res; }
	accelerator->type = type;

		switch (accelerator->type) {
		default:
			case TPBRT_ACCELERATOR_TYPE_BVH: {
				res = tpbrt_accelerator_read_bvh(&accelerator->as.bvh, params);
				break;
			}
			case TPBRT_ACCELERATOR_TYPE_KD_TREE: {
				res = tpbrt_accelerator_read_kd_tree(&accelerator->as.kd_tree, params);
				break;
			}
		}

	return res;
}
