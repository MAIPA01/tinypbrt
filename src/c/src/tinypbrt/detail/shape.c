#include <tinypbrt/pch.h>

#include <tinypbrt/detail/shape_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/name_index_internal.h>
#include <tinypbrt/detail/param_internal.h>
#include <tinypbrt/detail/texture_internal.h>

#pragma region SHAPE

tpbrt_result_t tpbrt_shape_type_from_string(const tpbrt_string_t type_str, tpbrt_shape_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_SHAPE_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("bilinearmesh"),
		TPBRT_STRING_INIT("curve"),
		TPBRT_STRING_INIT("cylinder"),
		TPBRT_STRING_INIT("disk"),
		TPBRT_STRING_INIT("sphere"),
		TPBRT_STRING_INIT("trianglemesh"),
		TPBRT_STRING_INIT("plymesh"),
		TPBRT_STRING_INIT("loopsubdiv"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SHAPE_TYPE; }

		for (tpbrt_shape_type_t t = 0; t <= TPBRT_SHAPE_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_SHAPE_TYPE;
}

tpbrt_result_t tpbrt_shape_curve_basis_from_string(const tpbrt_string_t basis_str, tpbrt_shape_curve_basis_t* const basis) {
	static const tpbrt_string_t BASIS_STRS[TPBRT_SHAPE_CURVE_BASIS_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("bezier"),
		TPBRT_STRING_INIT("bspline"),
	};

		if (basis == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(basis_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS; }

		for (tpbrt_shape_curve_basis_t b = 0; b <= TPBRT_SHAPE_CURVE_BASIS_MAX_NUM; ++b) {
				if (tpbrt_string_equals(basis_str, BASIS_STRS[b]) == TPBRT_TRUE) {
					*basis = b;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS;
}

tpbrt_result_t tpbrt_shape_curve_type_from_string(const tpbrt_string_t type_str, tpbrt_shape_curve_type_t* const type) {
	static const tpbrt_string_t TYPES_STRS[TPBRT_SHAPE_CURVE_TYPE_MAX_NUM + 1] = {
		TPBRT_STRING_INIT("flat"),
		TPBRT_STRING_INIT("cylinder"),
		TPBRT_STRING_INIT("ribbon"),
	};

		if (type == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(type_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE; }

		for (tpbrt_shape_curve_type_t t = 0; t <= TPBRT_SHAPE_CURVE_TYPE_MAX_NUM; ++t) {
				if (tpbrt_string_equals(type_str, TYPES_STRS[t]) == TPBRT_TRUE) {
					*type = t;
					return TPBRT_SUCCESS;
				}
		}

	return TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE;
}

/**
 * @brief Checks the indices of a mesh like pbrt-v4: the ones after the last whole face are discarded.
 * @param indices Indices of the mesh.
 * @param face_size Number of indices of a face.
 * @param vertices_count Number of vertices.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_PARAM_VALUE without a whole face, TPBRT_ERROR_INDEX_OUT_OF_RANGE).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_check_indices(tpbrt_uint_array_t* const indices, const tpbrt_size_t face_size,
  const tpbrt_size_t vertices_count) {
	indices->count -= indices->count % face_size;
		if (indices->count == 0u) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }

		for (tpbrt_size_t i = 0u; i < indices->count; ++i) {
				if (indices->data[i] >= vertices_count) { return TPBRT_ERROR_INDEX_OUT_OF_RANGE; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Discards the values of the vertices of a mesh when there is not one for every vertex, like pbrt-v4.
 * @ingroup shape-private
 */
static void tpbrt_shape_check_vertex_vec3s(tpbrt_vec3_array_t* const values, const tpbrt_size_t vertices_count) {
		if (values->count != vertices_count) { tpbrt_vec3_array_free(values); }
}

/**
 * @brief Discards the texture coordinates of a mesh when there is not one for every vertex, like pbrt-v4.
 * @ingroup shape-private
 */
static void tpbrt_shape_check_vertex_vec2s(tpbrt_vec2_array_t* const values, const tpbrt_size_t vertices_count) {
		if (values->count != vertices_count) { tpbrt_vec2_array_free(values); }
}

/**
 * @brief Reads the indices of the faces of a mesh, they are discarded when there is not one for every face, like in pbrt-v4.
 * @param params Parameters list.
 * @param faces_count Number of faces.
 * @param face_indices Output indices.
 * @return Result code (possible errors TPBRT_ERROR_PARSE_UINT, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_face_indices(const tpbrt_params_list_t* const params, const tpbrt_size_t faces_count,
  tpbrt_uint_array_t* const face_indices) {
	static const tpbrt_string_t FACE_INDICES_STR = TPBRT_STRING_INIT("faceIndices");
	const tpbrt_result_t res					 = tpbrt_params_list_get_uints(params, FACE_INDICES_STR, face_indices);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }

		if (face_indices->count != faces_count) { tpbrt_uint_array_free(face_indices); }
	return TPBRT_SUCCESS;
}

/**
 * @brief Reads bilinear mesh parameters.
 * @param bilinear_mesh Bilinear mesh data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_bilinear_mesh(tpbrt_shape_bilinear_mesh_params_t* const bilinear_mesh,
  const tpbrt_params_list_t* const params) {
		if (bilinear_mesh == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t INDICES_STR			   = TPBRT_STRING_INIT("indices");
	static const tpbrt_string_t P_STR				   = TPBRT_STRING_INIT("P");
	static const tpbrt_string_t N_STR				   = TPBRT_STRING_INIT("N");
	static const tpbrt_string_t UV_STR				   = TPBRT_STRING_INIT("uv");
	static const tpbrt_string_t EMISSION_FILE_NAME_STR = TPBRT_STRING_INIT("emissionfilename");

	tpbrt_result_t res								   = tpbrt_params_list_get_point3s(params, P_STR, &bilinear_mesh->p);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uints(params, INDICES_STR, &bilinear_mesh->indices);
		if (res == TPBRT_ERROR_NOT_FOUND) {
				if (bilinear_mesh->p.count != 4u) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }

			bilinear_mesh->indices.data = tpbrt_malloc(4u * sizeof(tpbrt_uint_t));
				if (bilinear_mesh->indices.data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

			bilinear_mesh->indices.data[0] = 0u;
			bilinear_mesh->indices.data[1] = 1u;
			bilinear_mesh->indices.data[2] = 2u;
			bilinear_mesh->indices.data[3] = 3u;
			bilinear_mesh->indices.count   = 4u;
		}
		else if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_shape_check_indices(&bilinear_mesh->indices, 4u, bilinear_mesh->p.count);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_normals(params, N_STR, &bilinear_mesh->n);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }
	tpbrt_shape_check_vertex_vec3s(&bilinear_mesh->n, bilinear_mesh->p.count);

	res = tpbrt_params_list_get_point2s(params, UV_STR, &bilinear_mesh->uv);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }
	tpbrt_shape_check_vertex_vec2s(&bilinear_mesh->uv, bilinear_mesh->p.count);

	res = tpbrt_shape_read_face_indices(params, bilinear_mesh->indices.count / 4u, &bilinear_mesh->face_indices);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_string(params, EMISSION_FILE_NAME_STR, TPBRT_EMPTY_STRING, &bilinear_mesh->emission_file_name);
}

/**
 * @brief Reads the basis, the degree and the type of a curve.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_curve_kind(tpbrt_shape_curve_params_t* const curve,
  const tpbrt_params_list_t* const params) {
	static const tpbrt_string_t BASIS_STR		= TPBRT_STRING_INIT("basis");
	static const tpbrt_string_t DEGREE_STR		= TPBRT_STRING_INIT("degree");
	static const tpbrt_string_t TYPE_STR		= TPBRT_STRING_INIT("type");
	static const tpbrt_string_t EMPTY_DEFAULT	= TPBRT_EMPTY_STRING_INIT;
	_TPBRT_CONSTANT tpbrt_uint_t DEGREE_DEFAULT = 3u;
	_TPBRT_CONSTANT tpbrt_uint_t DEGREE_MIN		= 2u;
	_TPBRT_CONSTANT tpbrt_uint_t DEGREE_MAX		= 3u;

	tpbrt_shape_curve_basis_t basis				= TPBRT_SHAPE_CURVE_BASIS_BEZIER;
	tpbrt_string_t text;
	tpbrt_result_t res = tpbrt_params_list_get_string(params, BASIS_STR, EMPTY_DEFAULT, &text);
		if (res == TPBRT_SUCCESS && tpbrt_string_empty(text) == TPBRT_FALSE) {
			res = tpbrt_shape_curve_basis_from_string(text, &basis);
			tpbrt_string_free(&text);
		}
		if (res != TPBRT_SUCCESS) { return res; }
	curve->basis = basis;

	tpbrt_uint_t degree;
	res = tpbrt_params_list_get_uint(params, DEGREE_STR, DEGREE_DEFAULT, &degree);
		if (res != TPBRT_SUCCESS) { return res; }
		if (degree < DEGREE_MIN || degree > DEGREE_MAX) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
	curve->degree				  = (tpbrt_shape_curve_degree_t)degree;

	tpbrt_shape_curve_type_t type = TPBRT_SHAPE_CURVE_TYPE_FLAT;
	res							  = tpbrt_params_list_get_string(params, TYPE_STR, EMPTY_DEFAULT, &text);
		if (res == TPBRT_SUCCESS && tpbrt_string_empty(text) == TPBRT_FALSE) {
			res = tpbrt_shape_curve_type_from_string(text, &type);
			tpbrt_string_free(&text);
		}
	curve->type = type;
	return res;
}

/**
 * @brief Reads curve parameters. The number of control points and of ribbon normals is checked like in pbrt-v4.
 * @param curve Curve data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_MISSING_REQUIRED_PARAMETER,
 * TPBRT_ERROR_INVALID_PARAM_VALUE).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_curve(tpbrt_shape_curve_params_t* const curve, const tpbrt_params_list_t* const params) {
		if (curve == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t P_STR				 = TPBRT_STRING_INIT("P");
	static const tpbrt_string_t N_STR				 = TPBRT_STRING_INIT("N");
	static const tpbrt_string_t WIDTH_STR			 = TPBRT_STRING_INIT("width");
	static const tpbrt_string_t WIDTH0_STR			 = TPBRT_STRING_INIT("width0");
	static const tpbrt_string_t WIDTH1_STR			 = TPBRT_STRING_INIT("width1");
	static const tpbrt_string_t SPLIT_DEPTH_STR		 = TPBRT_STRING_INIT("splitdepth");
	_TPBRT_CONSTANT tpbrt_float_t WIDTH_DEFAULT		 = 1.0f;
	_TPBRT_CONSTANT tpbrt_uint_t SPLIT_DEPTH_DEFAULT = 3u;

	tpbrt_result_t res								 = tpbrt_shape_read_curve_kind(curve, params);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_point3s(params, P_STR, &curve->p);
		if (res == TPBRT_ERROR_NOT_FOUND) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t segments = tpbrt_shape_curve_segments_count(curve);
		if (segments == 0u) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }

		// normals orient ribbons only (pbrt-v4 ignores them for other types), one per segment end point
		if (curve->type == TPBRT_SHAPE_CURVE_TYPE_RIBBON) {
			res = tpbrt_params_list_get_normals(params, N_STR, &curve->n);
				if (res == TPBRT_ERROR_NOT_FOUND) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }
				if (res != TPBRT_SUCCESS) { return res; }
				if (curve->n.count != segments + 1u) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
		}
		else { tpbrt_params_list_mark_used(params, N_STR); }

	res = tpbrt_params_list_get_float(params, WIDTH_STR, WIDTH_DEFAULT, &curve->width);
		if (res == TPBRT_SUCCESS) { res = tpbrt_params_list_get_opt_float(params, WIDTH0_STR, &curve->width0); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_params_list_get_opt_float(params, WIDTH1_STR, &curve->width1); }
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_uint(params, SPLIT_DEPTH_STR, SPLIT_DEPTH_DEFAULT, &curve->split_depth);
}

/**
 * @brief Reads cylinder parameters.
 * @param cylinder Cylinder data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_cylinder(tpbrt_shape_cylinder_params_t* const cylinder,
  const tpbrt_params_list_t* const params) {
		if (cylinder == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t RADIUS_STR		  = TPBRT_STRING_INIT("radius");
	static const tpbrt_string_t Z_MIN_STR		  = TPBRT_STRING_INIT("zmin");
	static const tpbrt_string_t Z_MAX_STR		  = TPBRT_STRING_INIT("zmax");
	static const tpbrt_string_t PHI_MAX_STR		  = TPBRT_STRING_INIT("phimax");

	_TPBRT_CONSTANT tpbrt_float_t RADIUS_DEFAULT  = 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t Z_MIN_DEFAULT	  = -1.0f;
	_TPBRT_CONSTANT tpbrt_float_t Z_MAX_DEFAULT	  = 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t PHI_MAX_DEFAULT = 360.0f;

	tpbrt_result_t res = tpbrt_params_list_get_float(params, RADIUS_STR, RADIUS_DEFAULT, &cylinder->radius);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, Z_MIN_STR, Z_MIN_DEFAULT, &cylinder->z_min);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, Z_MAX_STR, Z_MAX_DEFAULT, &cylinder->z_max);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, PHI_MAX_STR, PHI_MAX_DEFAULT, &cylinder->phi_max);
}

/**
 * @brief Reads disk parameters.
 * @param disk Disk data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_disk(tpbrt_shape_disk_params_t* const disk, const tpbrt_params_list_t* const params) {
		if (disk == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t HEIGHT_STR			   = TPBRT_STRING_INIT("height");
	static const tpbrt_string_t RADIUS_STR			   = TPBRT_STRING_INIT("radius");
	static const tpbrt_string_t INNER_RADIUS_STR	   = TPBRT_STRING_INIT("innerradius");
	static const tpbrt_string_t PHI_MAX_STR			   = TPBRT_STRING_INIT("phimax");

	_TPBRT_CONSTANT tpbrt_float_t HEIGHT_DEFAULT	   = 0.0f;
	_TPBRT_CONSTANT tpbrt_float_t RADIUS_DEFAULT	   = 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t INNER_RADIUS_DEFAULT = 0.0f;
	_TPBRT_CONSTANT tpbrt_float_t PHI_MAX_DEFAULT	   = 360.0f;

	tpbrt_result_t res = tpbrt_params_list_get_float(params, HEIGHT_STR, HEIGHT_DEFAULT, &disk->height);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, RADIUS_STR, RADIUS_DEFAULT, &disk->radius);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, INNER_RADIUS_STR, INNER_RADIUS_DEFAULT, &disk->inner_radius);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, PHI_MAX_STR, PHI_MAX_DEFAULT, &disk->phi_max);
}

/**
 * @brief Reads sphere parameters.
 * @param sphere Sphere data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_sphere(tpbrt_shape_sphere_params_t* const sphere,
  const tpbrt_params_list_t* const params) {
		if (sphere == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t RADIUS_STR		  = TPBRT_STRING_INIT("radius");
	static const tpbrt_string_t Z_MIN_STR		  = TPBRT_STRING_INIT("zmin");
	static const tpbrt_string_t Z_MAX_STR		  = TPBRT_STRING_INIT("zmax");
	static const tpbrt_string_t PHI_MAX_STR		  = TPBRT_STRING_INIT("phimax");

	_TPBRT_CONSTANT tpbrt_float_t RADIUS_DEFAULT  = 1.0f;
	_TPBRT_CONSTANT tpbrt_float_t PHI_MAX_DEFAULT = 360.0f;

	tpbrt_result_t res = tpbrt_params_list_get_float(params, RADIUS_STR, RADIUS_DEFAULT, &sphere->radius);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, Z_MIN_STR, -sphere->radius, &sphere->z_min);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_float(params, Z_MAX_STR, sphere->radius, &sphere->z_max);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, PHI_MAX_STR, PHI_MAX_DEFAULT, &sphere->phi_max);
}

/**
 * @brief Reads triangle mesh parameters.
 * @param triangle_mesh Triangle mesh data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_triangle_mesh(tpbrt_shape_triangle_mesh_params_t* const triangle_mesh,
  const tpbrt_params_list_t* const params) {
		if (triangle_mesh == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t INDICES_STR = TPBRT_STRING_INIT("indices");
	static const tpbrt_string_t P_STR		= TPBRT_STRING_INIT("P");
	static const tpbrt_string_t N_STR		= TPBRT_STRING_INIT("N");
	static const tpbrt_string_t S_STR		= TPBRT_STRING_INIT("S");
	static const tpbrt_string_t UV_STR		= TPBRT_STRING_INIT("uv");

	tpbrt_result_t res						= tpbrt_params_list_get_point3s(params, P_STR, &triangle_mesh->p);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uints(params, INDICES_STR, &triangle_mesh->indices);
		if (res == TPBRT_ERROR_NOT_FOUND) {
				if (triangle_mesh->p.count != 3u) { return TPBRT_ERROR_MISSING_REQUIRED_PARAMETER; }

			triangle_mesh->indices.data = tpbrt_malloc(3u * sizeof(tpbrt_uint_t));
				if (triangle_mesh->indices.data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

			triangle_mesh->indices.data[0] = 0u;
			triangle_mesh->indices.data[1] = 1u;
			triangle_mesh->indices.data[2] = 2u;
			triangle_mesh->indices.count   = 3u;
		}
		else if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_shape_check_indices(&triangle_mesh->indices, 3u, triangle_mesh->p.count);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_normals(params, N_STR, &triangle_mesh->n);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }
	tpbrt_shape_check_vertex_vec3s(&triangle_mesh->n, triangle_mesh->p.count);

	res = tpbrt_params_list_get_vec3s(params, S_STR, &triangle_mesh->s);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }
	tpbrt_shape_check_vertex_vec3s(&triangle_mesh->s, triangle_mesh->p.count);

	res = tpbrt_params_list_get_point2s(params, UV_STR, &triangle_mesh->uv);
		if (res != TPBRT_SUCCESS && res != TPBRT_ERROR_NOT_FOUND) { return res; }
	tpbrt_shape_check_vertex_vec2s(&triangle_mesh->uv, triangle_mesh->p.count);

	return tpbrt_shape_read_face_indices(params, triangle_mesh->indices.count / 3u, &triangle_mesh->face_indices);
}

/**
 * @brief Reads ply mesh parameters.
 * @param ply_mesh Ply mesh data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_ply_mesh(tpbrt_shape_ply_mesh_params_t* const ply_mesh,
  const tpbrt_params_list_t* const params) {
		if (ply_mesh == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t FILE_NAME_STR				 = TPBRT_STRING_INIT("filename");
	static const tpbrt_string_t DISPLACEMENT_STR			 = TPBRT_STRING_INIT("displacement");
	static const tpbrt_string_t EDGE_LENGTH_STR				 = TPBRT_STRING_INIT("edgelength");

	static const tpbrt_texture_handle_t DISPLACEMENT_DEFAULT = TPBRT_TEXTURE_HANDLE_INVALID_INIT;
	_TPBRT_CONSTANT tpbrt_float_t EDGE_LENGTH_DEFAULT		 = 1.0f;

	tpbrt_result_t res = tpbrt_params_list_get_string_required(params, FILE_NAME_STR, &ply_mesh->file_name);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_texture_of_type(params, DISPLACEMENT_STR, TPBRT_NULL, TPBRT_TEXTURE_TYPE_FLOAT,
	  &DISPLACEMENT_DEFAULT, &ply_mesh->displacement);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_float(params, EDGE_LENGTH_STR, EDGE_LENGTH_DEFAULT, &ply_mesh->edge_length);
}

/**
 * @brief Reads loop subdiv parameters.
 * @param loop_subdiv Loop subdiv data.
 * @param params Parameters list.
 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_read_loop_subdiv(tpbrt_shape_loop_subdiv_params_t* const loop_subdiv,
  const tpbrt_params_list_t* const params) {
		if (loop_subdiv == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	static const tpbrt_string_t LEVELS_STR		= TPBRT_STRING_INIT("levels");
	static const tpbrt_string_t INDICES_STR		= TPBRT_STRING_INIT("indices");
	static const tpbrt_string_t P_STR			= TPBRT_STRING_INIT("P");

	_TPBRT_CONSTANT tpbrt_uint_t LEVELS_DEFAULT = 3u;

	// read by pbrt-v4 (and not used), without a field in the C API
	static const tpbrt_string_t SCHEME_STR		= TPBRT_STRING_INIT("scheme");
	tpbrt_params_list_mark_used(params, SCHEME_STR);

	tpbrt_result_t res = tpbrt_params_list_get_uint(params, LEVELS_STR, LEVELS_DEFAULT, &loop_subdiv->levels);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_params_list_get_uints(params, INDICES_STR, &loop_subdiv->indices);
		if (res != TPBRT_SUCCESS) { return res; }

	return tpbrt_params_list_get_points(params, P_STR, &loop_subdiv->p);
}

tpbrt_result_t tpbrt_shape_init(const tpbrt_string_t type_str, const tpbrt_params_list_t* const params,
  const tpbrt_transform_animated_t transform, const tpbrt_material_handle_t material_handle,
  const tpbrt_area_light_handle_t area_light_handle, const tpbrt_media_handle_t interior_media_handle,
  const tpbrt_media_handle_t exterior_media_handle, const tpbrt_bool_t reverse_orientation, tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (shape == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	tpbrt_memory_zero(shape, sizeof(tpbrt_shape_t));

	shape->transform								  = transform;
	shape->material									  = material_handle;
	shape->area_light								  = area_light_handle;
	shape->interior_media_handle					  = interior_media_handle;
	shape->exterior_media_handle					  = exterior_media_handle;
	shape->reverse_orientation						  = reverse_orientation;

	static const tpbrt_string_t ALPHA_STR			  = TPBRT_STRING_INIT("alpha");

	static const tpbrt_texture_handle_t ALPHA_DEFAULT = TPBRT_TEXTURE_HANDLE_SPECTRUM_CONSTANT_INIT(1.0f);

	tpbrt_result_t res = tpbrt_params_list_get_texture_of_type(params, ALPHA_STR, TPBRT_NULL, TPBRT_TEXTURE_TYPE_FLOAT,
	  &ALPHA_DEFAULT, &shape->alpha);
		if (res != TPBRT_SUCCESS) {
			tpbrt_shape_free(shape);
			return res;
		}

	tpbrt_shape_type_t type;
	res = tpbrt_shape_type_from_string(type_str, &type);
		if (res != TPBRT_SUCCESS) {
			tpbrt_shape_free(shape);
			return res;
		}
	shape->type = type;

		switch (shape->type) {
		default:
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				res = tpbrt_shape_read_bilinear_mesh(&shape->as.bilinear_mesh, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
				res = tpbrt_shape_read_curve(&shape->as.curve, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_CYLINDER: {
				res = tpbrt_shape_read_cylinder(&shape->as.cylinder, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_DISK: {
				res = tpbrt_shape_read_disk(&shape->as.disk, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_SPHERE: {
				res = tpbrt_shape_read_sphere(&shape->as.sphere, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				res = tpbrt_shape_read_triangle_mesh(&shape->as.triangle_mesh, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_PLY_MESH: {
				res = tpbrt_shape_read_ply_mesh(&shape->as.ply_mesh, params);
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
				res = tpbrt_shape_read_loop_subdiv(&shape->as.loop_subdiv, params);
				break;
			}
		}

		if (res != TPBRT_SUCCESS) {
			tpbrt_shape_free(shape);
			return res;
		}

	return TPBRT_SUCCESS;
}

void tpbrt_shape_free(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return; }

	tpbrt_texture_handle_free(&shape->alpha);
	tpbrt_shape_free_params(shape);
}

/**
 * @brief Duplicates an array of trivially copyable items.
 * @param src Source data.
 * @param count Number of items.
 * @param item_size Size of one item.
 * @return Copy (TPBRT_NULL for an empty array or when out of memory).
 * @ingroup shape-private
 */
static void* tpbrt_shape_dup_items(const void* const src, const tpbrt_size_t count, const tpbrt_size_t item_size) {
		if (count == 0u || src == TPBRT_NULL) { return TPBRT_NULL; }

	void* const dst = tpbrt_malloc_array(count, item_size);
		if (dst != TPBRT_NULL) { tpbrt_memory_copy(dst, src, count * item_size); }
	return dst;
}

/**
 * @brief Copies the data of an array structure ({ data, count }) of trivially copyable items (count is set by the caller).
 * @ingroup shape-private
 */
#define TPBRT_SHAPE_COPY_ARRAY(dst_array, src_array)                                                                \
	((((dst_array).data = tpbrt_shape_dup_items((src_array).data, (src_array).count, sizeof(*(src_array).data))) == \
		 TPBRT_NULL &&                                                                                              \
	   (src_array).count > 0u) ?                                                                                    \
		TPBRT_ERROR_OUT_OF_MEMORY :                                                                                 \
		TPBRT_SUCCESS)

/**
 * @brief Copies a texture handle (a constant spectrum may own memory).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_texture_handle(tpbrt_texture_handle_t* const dst,
  const tpbrt_texture_handle_t* const src) {
	*dst = *src;
		if (src->value_type != TPBRT_TEXTURE_HANDLE_VALUE_TYPE_SPECTRUM) { return TPBRT_SUCCESS; }
	return tpbrt_spectrum_copy(&dst->as.spectrum, &src->as.spectrum);
}

/**
 * @brief Copies bilinear mesh arrays (dst arrays are empty on error, counts are set only on success).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_bilinear_mesh(tpbrt_shape_bilinear_mesh_params_t* const d,
  const tpbrt_shape_bilinear_mesh_params_t* const s) {
	tpbrt_memory_zero(d, sizeof(*d));
	tpbrt_result_t res = TPBRT_SHAPE_COPY_ARRAY(d->indices, s->indices);
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->p, s->p); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->n, s->n); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->uv, s->uv); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->face_indices, s->face_indices); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_string_copy(&d->emission_file_name, s->emission_file_name); }
		if (res != TPBRT_SUCCESS) { return res; }

	d->indices.count	  = s->indices.count;
	d->p.count			  = s->p.count;
	d->n.count			  = s->n.count;
	d->uv.count			  = s->uv.count;
	d->face_indices.count = s->face_indices.count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Copies triangle mesh arrays (dst arrays are empty on error, counts are set only on success).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_triangle_mesh(tpbrt_shape_triangle_mesh_params_t* const d,
  const tpbrt_shape_triangle_mesh_params_t* const s) {
	tpbrt_memory_zero(d, sizeof(*d));
	tpbrt_result_t res = TPBRT_SHAPE_COPY_ARRAY(d->indices, s->indices);
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->p, s->p); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->n, s->n); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->s, s->s); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->uv, s->uv); }
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->face_indices, s->face_indices); }
		if (res != TPBRT_SUCCESS) { return res; }

	d->indices.count	  = s->indices.count;
	d->p.count			  = s->p.count;
	d->n.count			  = s->n.count;
	d->s.count			  = s->s.count;
	d->uv.count			  = s->uv.count;
	d->face_indices.count = s->face_indices.count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Copies loop subdivision arrays (dst arrays are empty on error, counts are set only on success).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_loop_subdiv(tpbrt_shape_loop_subdiv_params_t* const d,
  const tpbrt_shape_loop_subdiv_params_t* const s) {
	*d				   = *s;
	d->indices		   = (tpbrt_uint_array_t) { .data = TPBRT_NULL, .count = 0u };
	d->p			   = (tpbrt_vec3_array_t) { .data = TPBRT_NULL, .count = 0u };
	tpbrt_result_t res = TPBRT_SHAPE_COPY_ARRAY(d->indices, s->indices);
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->p, s->p); }
		if (res != TPBRT_SUCCESS) { return res; }

	d->indices.count = s->indices.count;
	d->p.count		 = s->p.count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Copies curve arrays (dst arrays are empty on error, counts are set only on success).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_curve(tpbrt_shape_curve_params_t* const d, const tpbrt_shape_curve_params_t* const s) {
	*d				   = *s;
	d->p			   = (tpbrt_vec3_array_t) { .data = TPBRT_NULL, .count = 0u };
	d->n			   = (tpbrt_vec3_array_t) { .data = TPBRT_NULL, .count = 0u };
	tpbrt_result_t res = TPBRT_SHAPE_COPY_ARRAY(d->p, s->p);
		if (res == TPBRT_SUCCESS) { res = TPBRT_SHAPE_COPY_ARRAY(d->n, s->n); }
		if (res != TPBRT_SUCCESS) { return res; }

	d->p.count = s->p.count;
	d->n.count = s->n.count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Copies PLY mesh parameters.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_copy_ply_mesh(tpbrt_shape_ply_mesh_params_t* const d,
  const tpbrt_shape_ply_mesh_params_t* const s) {
	*d				   = *s;
	d->file_name	   = TPBRT_EMPTY_STRING;
	d->displacement	   = TPBRT_TEXTURE_HANDLE_INVALID;
	tpbrt_result_t res = tpbrt_string_copy(&d->file_name, s->file_name);
		if (res == TPBRT_SUCCESS) { res = tpbrt_shape_copy_texture_handle(&d->displacement, &s->displacement); }
	return res;
}

tpbrt_result_t tpbrt_shape_copy(tpbrt_shape_t* const dst, const tpbrt_shape_t* const src) {
		if (dst == TPBRT_NULL || src == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	// plain values first, then every owned array is replaced by a copy; on error everything copied so far is freed
	*dst			   = *src;
	dst->alpha		   = TPBRT_TEXTURE_HANDLE_INVALID;
	tpbrt_result_t res = TPBRT_SUCCESS;

		switch (src->type) {
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				res = tpbrt_shape_copy_bilinear_mesh(&dst->as.bilinear_mesh, &src->as.bilinear_mesh);
				break;
			}
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				res = tpbrt_shape_copy_triangle_mesh(&dst->as.triangle_mesh, &src->as.triangle_mesh);
				break;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
				res = tpbrt_shape_copy_curve(&dst->as.curve, &src->as.curve);
				break;
			}
			case TPBRT_SHAPE_TYPE_PLY_MESH: {
				res = tpbrt_shape_copy_ply_mesh(&dst->as.ply_mesh, &src->as.ply_mesh);
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
				res = tpbrt_shape_copy_loop_subdiv(&dst->as.loop_subdiv, &src->as.loop_subdiv);
				break;
			}
		// cylinder, disk and sphere own no memory
		default: break;
		}

		if (res == TPBRT_SUCCESS) { res = tpbrt_shape_copy_texture_handle(&dst->alpha, &src->alpha); }

		if (res != TPBRT_SUCCESS) {
			// counts of partially copied arrays are 0, so free only releases what was allocated
			tpbrt_shape_free(dst);
			tpbrt_memory_zero(dst, sizeof(*dst));
		}
	return res;
}

void tpbrt_shape_free_params(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return; }

		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				tpbrt_shape_bilinear_mesh_params_t* const params = &shape->as.bilinear_mesh;

				tpbrt_uint_array_free(&params->indices);
				tpbrt_vec3_array_free(&params->p);
				tpbrt_vec3_array_free(&params->n);
				tpbrt_vec2_array_free(&params->uv);
				tpbrt_uint_array_free(&params->face_indices);
				tpbrt_string_free(&params->emission_file_name);
				break;
			}
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				tpbrt_shape_triangle_mesh_params_t* const params = &shape->as.triangle_mesh;

				tpbrt_uint_array_free(&params->indices);
				tpbrt_vec3_array_free(&params->p);
				tpbrt_vec3_array_free(&params->n);
				tpbrt_vec3_array_free(&params->s);
				tpbrt_vec2_array_free(&params->uv);
				tpbrt_uint_array_free(&params->face_indices);
				break;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
				tpbrt_vec3_array_free(&shape->as.curve.p);
				tpbrt_vec3_array_free(&shape->as.curve.n);
				break;
			}
			case TPBRT_SHAPE_TYPE_PLY_MESH: {
				tpbrt_shape_ply_mesh_params_t* const params = &shape->as.ply_mesh;

				tpbrt_string_free(&params->file_name);
				tpbrt_texture_handle_free(&params->displacement);
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
				tpbrt_shape_loop_subdiv_params_t* const params = &shape->as.loop_subdiv;

				tpbrt_uint_array_free(&params->indices);
				tpbrt_vec3_array_free(&params->p);
				break;
			}
		default: break;
		}
}

#pragma endregion

#pragma region CURVE_SEGMENTS

tpbrt_size_t tpbrt_shape_curve_segments_count(const tpbrt_shape_curve_params_t* const curve) {
		if (curve == TPBRT_NULL) { return 0u; }

	const tpbrt_size_t degree = (tpbrt_size_t)curve->degree;
	const tpbrt_size_t count  = curve->p.count;
		if (count < degree + 1u) { return 0u; }

		// Bezier segments share their end points: degree + 1 points for the first one, degree more for every next one
		if (curve->basis == TPBRT_SHAPE_CURVE_BASIS_BEZIER) { return (count - 1u) % degree == 0u ? (count - 1u) / degree : 0u; }
	return count - degree;
}

/**
 * @brief Linear interpolation (1 - t) * a + t * b (pbrt-v4 Lerp(t, a, b)).
 * @ingroup shape-private
 */
static tpbrt_point3_t tpbrt_shape_curve_lerp(const tpbrt_float_t t, const tpbrt_point3_t a, const tpbrt_point3_t b) {
	return TPBRT_VEC3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
}

/**
 * @brief Quadratic Bezier elevated to a cubic one (pbrt-v4 ElevateQuadraticBezierToCubic()).
 * @ingroup shape-private
 */
static void tpbrt_shape_curve_elevate(const tpbrt_point3_t p0, const tpbrt_point3_t p1, const tpbrt_point3_t p2,
  tpbrt_point3_t out[4]) {
	_TPBRT_CONSTANT tpbrt_float_t ONE_THIRD	 = 1.0f / 3.0f;
	_TPBRT_CONSTANT tpbrt_float_t TWO_THIRDS = 2.0f / 3.0f;
	out[0]									 = p0;
	out[1]									 = tpbrt_shape_curve_lerp(TWO_THIRDS, p0, p1);
	out[2]									 = tpbrt_shape_curve_lerp(ONE_THIRD, p1, p2);
	out[3]									 = p2;
}

/**
 * @brief Cubic uniform b-spline segment as a cubic Bezier (pbrt-v4 CubicBSplineToBezier()).
 * @ingroup shape-private
 */
static void tpbrt_shape_curve_cubic_bspline(const tpbrt_point3_t* const cp, tpbrt_point3_t out[4]) {
	_TPBRT_CONSTANT tpbrt_float_t ONE_THIRD	 = 1.0f / 3.0f;
	_TPBRT_CONSTANT tpbrt_float_t TWO_THIRDS = 2.0f / 3.0f;
	_TPBRT_CONSTANT tpbrt_float_t HALF		 = 0.5f;
	const tpbrt_point3_t p122				 = tpbrt_shape_curve_lerp(TWO_THIRDS, cp[0], cp[1]);
	const tpbrt_point3_t p223				 = tpbrt_shape_curve_lerp(ONE_THIRD, cp[1], cp[2]);
	const tpbrt_point3_t p233				 = tpbrt_shape_curve_lerp(TWO_THIRDS, cp[1], cp[2]);
	const tpbrt_point3_t p334				 = tpbrt_shape_curve_lerp(ONE_THIRD, cp[2], cp[3]);
	out[0]									 = tpbrt_shape_curve_lerp(HALF, p122, p223);
	out[1]									 = p223;
	out[2]									 = p233;
	out[3]									 = tpbrt_shape_curve_lerp(HALF, p233, p334);
}

tpbrt_result_t tpbrt_shape_curve_get_bezier_segment(const tpbrt_shape_curve_params_t* const curve, const tpbrt_size_t segment,
  tpbrt_point3_t out_points[4]) {
	_TPBRT_CONSTANT tpbrt_float_t HALF = 0.5f;
		if (curve == TPBRT_NULL || out_points == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (segment >= tpbrt_shape_curve_segments_count(curve)) { return TPBRT_ERROR_INDEX_OUT_OF_RANGE; }

	const tpbrt_bool_t quadratic = curve->degree == TPBRT_SHAPE_CURVE_DEGREE_2 ? TPBRT_TRUE : TPBRT_FALSE;
		if (curve->basis == TPBRT_SHAPE_CURVE_BASIS_BEZIER) {
			const tpbrt_point3_t* const cp = curve->p.data + segment * (tpbrt_size_t)curve->degree;
				if (quadratic == TPBRT_TRUE) { tpbrt_shape_curve_elevate(cp[0], cp[1], cp[2], out_points); }
				else { tpbrt_memory_copy(out_points, cp, 4u * sizeof(tpbrt_point3_t)); }
			return TPBRT_SUCCESS;
		}

	// uniform b-spline: every segment starts one control point later
	const tpbrt_point3_t* const cp = curve->p.data + segment;
		if (quadratic == TPBRT_TRUE) {
			// pbrt-v4 QuadraticBSplineToBezier(), then elevated
			tpbrt_shape_curve_elevate(tpbrt_shape_curve_lerp(HALF, cp[0], cp[1]), cp[1],
			  tpbrt_shape_curve_lerp(HALF, cp[1], cp[2]), out_points);
		}
		else { tpbrt_shape_curve_cubic_bspline(cp, out_points); }
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region SHAPES_LIST
/**
 * @brief Initializes empty shapes list with type conversion.
 * @ingroup shape-private
 */
#define TPBRT_EMPTY_SHAPES_LIST (tpbrt_shapes_list_t) { .shapes = TPBRT_NULL, .count = 0 }

tpbrt_result_t tpbrt_shapes_list_init(tpbrt_shapes_list_t* const shapes_list) {
		if (shapes_list == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*shapes_list = TPBRT_EMPTY_SHAPES_LIST;
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_shapes_list_append(tpbrt_shapes_list_t* const shapes_list, const tpbrt_shape_t* const shape) {
		if (shapes_list == TPBRT_NULL || shape == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_shape_t* const new_list = tpbrt_array_reserve_append(shapes_list->shapes, shapes_list->count, sizeof(tpbrt_shape_t));
		if (new_list == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	new_list[shapes_list->count] = *shape;
	shapes_list->shapes			 = new_list;
	++shapes_list->count;
	return TPBRT_SUCCESS;
}

void tpbrt_shapes_list_shrink_to_fit(tpbrt_shapes_list_t* const shapes_list) {
		if (shapes_list == TPBRT_NULL) { return; }
	shapes_list->shapes = tpbrt_array_shrink_to_fit(shapes_list->shapes, shapes_list->count, sizeof(tpbrt_shape_t));
}

void tpbrt_shapes_list_free(tpbrt_shapes_list_t* const shapes_list) {
		if (shapes_list == TPBRT_NULL || shapes_list->shapes == TPBRT_NULL) { return; }

		for (tpbrt_size_t i = 0; i < shapes_list->count; ++i) { tpbrt_shape_free(shapes_list->shapes + i); }

	tpbrt_free(shapes_list->shapes);
	*shapes_list = TPBRT_EMPTY_SHAPES_LIST;
}

#pragma endregion
