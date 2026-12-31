#include <tinypbrt/pch.h>

#include <tinypbrt/detail/shape_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>

// Conversions of shapes to triangle meshes requested by tpbrt_load_options_t. Every conversion builds the new mesh in a
// local structure first and replaces the shape parameters only on success, so on error the shape keeps its data.

#pragma region MESH

tpbrt_result_t tpbrt_triangle_mesh_alloc(tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_size_t vertices_count,
  const tpbrt_size_t triangles_count, const tpbrt_bool_t with_normals, const tpbrt_bool_t with_uvs) {
	tpbrt_memory_zero(mesh, sizeof(*mesh));

		// indices are tpbrt_uint_t, so every vertex has to be addressable by one
		if (vertices_count == 0u || triangles_count == 0u || vertices_count > (tpbrt_size_t)TPBRT_UINT_MAX ||
			triangles_count > SIZE_MAX / (3u * sizeof(tpbrt_uint_t)) || vertices_count > SIZE_MAX / sizeof(tpbrt_vec3_t)) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	mesh->indices.data = tpbrt_malloc(triangles_count * 3u * sizeof(tpbrt_uint_t));
	mesh->p.data	   = tpbrt_malloc(vertices_count * sizeof(tpbrt_vec3_t));
	mesh->n.data	   = with_normals == TPBRT_TRUE ? tpbrt_malloc(vertices_count * sizeof(tpbrt_vec3_t)) : TPBRT_NULL;
	mesh->uv.data	   = with_uvs == TPBRT_TRUE ? tpbrt_malloc(vertices_count * sizeof(tpbrt_vec2_t)) : TPBRT_NULL;

		if (mesh->indices.data == TPBRT_NULL || mesh->p.data == TPBRT_NULL ||
			(with_normals == TPBRT_TRUE && mesh->n.data == TPBRT_NULL) ||
			(with_uvs == TPBRT_TRUE && mesh->uv.data == TPBRT_NULL)) {
			tpbrt_free(mesh->indices.data);
			tpbrt_free(mesh->p.data);
			tpbrt_free(mesh->n.data);
			tpbrt_free(mesh->uv.data);
			tpbrt_memory_zero(mesh, sizeof(*mesh));
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	mesh->indices.count = triangles_count * 3u;
	mesh->p.count		= vertices_count;
	mesh->n.count		= with_normals == TPBRT_TRUE ? vertices_count : 0u;
	mesh->uv.count		= with_uvs == TPBRT_TRUE ? vertices_count : 0u;
	return TPBRT_SUCCESS;
}

/**
 * @brief Frees arrays of a triangle mesh built by this file.
 * @param mesh Mesh to free.
 * @ingroup shape-private
 */
static void tpbrt_triangle_mesh_release(tpbrt_shape_triangle_mesh_params_t* const mesh) {
	tpbrt_uint_array_free(&mesh->indices);
	tpbrt_vec3_array_free(&mesh->p);
	tpbrt_vec3_array_free(&mesh->n);
	tpbrt_vec3_array_free(&mesh->s);
	tpbrt_vec2_array_free(&mesh->uv);
	tpbrt_uint_array_free(&mesh->face_indices);
}

void tpbrt_shape_replace_with_triangle_mesh(tpbrt_shape_t* const shape, const tpbrt_shape_triangle_mesh_params_t* const mesh) {
	tpbrt_shape_free_params(shape);
	tpbrt_memory_zero(&shape->as, sizeof(shape->as));
	shape->type				= TPBRT_SHAPE_TYPE_TRIANGLE_MESH;
	shape->as.triangle_mesh = *mesh;
}

#pragma endregion

#pragma region QUADRICS

/**
 * @brief Parametric quadric surface in the parameterization of pbrt-v4 (u along phi, v as described per shape).
 * @ingroup shape-private
 */
typedef struct tpbrt_quadric_t {
	/// @brief Shape type (cylinder, disk or sphere).
	tpbrt_shape_type_t type;
	/// @brief Radius (outer radius of a disk).
	tpbrt_double_t radius;
	/// @brief Maximum phi in radians.
	tpbrt_double_t phi_max;
	/// @brief Sphere: theta at v = 0 and at v = 1; cylinder: z at v = 0 and at v = 1; disk: radius at v = 0 and at v = 1.
	tpbrt_double_t v0, v1;
	/// @brief Height of a disk.
	tpbrt_double_t height;
	/// @brief TPBRT_TRUE if all vertices of the row v = 0 / v = 1 are the same point (pole of a sphere, center of a disk).
	tpbrt_bool_t collapsed_v0, collapsed_v1;
} tpbrt_quadric_t;

/**
 * @brief Clamps value to [min_value, max_value].
 * @ingroup shape-private
 */
static tpbrt_double_t tpbrt_clamp_double(const tpbrt_double_t value, const tpbrt_double_t min_value,
  const tpbrt_double_t max_value) {
		if (value < min_value) { return min_value; }
	return value > max_value ? max_value : value;
}

/**
 * @brief Converts phimax in degrees to radians the same way as pbrt-v4 (clamped to [0, 360]).
 * @ingroup shape-private
 */
static tpbrt_double_t tpbrt_quadric_phi_max(const tpbrt_float_t phi_max_degrees) {
	static const tpbrt_double_t FULL_TURN_DEGREES = 360.0;
	static const tpbrt_double_t HALF_TURN_DEGREES = 180.0;
	return tpbrt_clamp_double((tpbrt_double_t)phi_max_degrees, 0.0, FULL_TURN_DEGREES) *
		   ((tpbrt_double_t)TPBRT_PI / HALF_TURN_DEGREES);
}

/**
 * @brief Evaluates position and normal of the quadric at (u, v).
 * @ingroup shape-private
 */
static void tpbrt_quadric_eval(const tpbrt_quadric_t* const q, const tpbrt_double_t u, const tpbrt_double_t v,
  tpbrt_vec3_t* const p, tpbrt_vec3_t* const n) {
	const tpbrt_double_t phi	 = u * q->phi_max;
	const tpbrt_double_t cos_phi = cos(phi);
	const tpbrt_double_t sin_phi = sin(phi);
	const tpbrt_double_t t		 = q->v0 + v * (q->v1 - q->v0);

		switch (q->type) {
			case TPBRT_SHAPE_TYPE_SPHERE: {
				const tpbrt_double_t sin_theta = sin(t);
				const tpbrt_double_t cos_theta = cos(t);
				*p							   = TPBRT_VEC3((tpbrt_float_t)(q->radius * sin_theta * cos_phi),
				  (tpbrt_float_t)(q->radius * sin_theta * sin_phi), (tpbrt_float_t)(q->radius * cos_theta));
				*n = TPBRT_VEC3((tpbrt_float_t)(sin_theta * cos_phi), (tpbrt_float_t)(sin_theta * sin_phi),
				  (tpbrt_float_t)cos_theta);
				break;
			}
			case TPBRT_SHAPE_TYPE_CYLINDER: {
				*p = TPBRT_VEC3((tpbrt_float_t)(q->radius * cos_phi), (tpbrt_float_t)(q->radius * sin_phi), (tpbrt_float_t)t);
				*n = TPBRT_VEC3((tpbrt_float_t)cos_phi, (tpbrt_float_t)sin_phi, 0.0f);
				break;
			}
			default: { // disk
				*p = TPBRT_VEC3((tpbrt_float_t)(t * cos_phi), (tpbrt_float_t)(t * sin_phi), (tpbrt_float_t)q->height);
				*n = TPBRT_VEC3(0.0f, 0.0f, 1.0f);
				break;
			}
		}
}

/**
 * @brief Builds a triangle mesh of the quadric with nu x nv segments. Vertices of the seam (phimax = 360) and of the poles
 * are duplicated so every vertex keeps its own uv, triangles with two vertices on a collapsed row are skipped.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_quadric_tessellate(const tpbrt_quadric_t* const q, const tpbrt_uint_t nu, const tpbrt_uint_t nv,
  tpbrt_shape_triangle_mesh_params_t* const mesh) {
	const tpbrt_size_t row	= (tpbrt_size_t)nu + 1u;
	const tpbrt_size_t rows = (tpbrt_size_t)nv + 1u;
		if (rows > SIZE_MAX / row) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_size_t triangles = (tpbrt_size_t)nu * nv;
		if (triangles > SIZE_MAX / 2u) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	triangles *= 2u;
		if (q->collapsed_v0 == TPBRT_TRUE) { triangles -= nu; }
		if (q->collapsed_v1 == TPBRT_TRUE) { triangles -= nu; }

	const tpbrt_result_t res = tpbrt_triangle_mesh_alloc(mesh, row * rows, triangles, TPBRT_TRUE, TPBRT_TRUE);
		if (res != TPBRT_SUCCESS) { return res; }

		for (tpbrt_size_t j = 0u; j < rows; ++j) {
			const tpbrt_double_t v = (tpbrt_double_t)j / (tpbrt_double_t)nv;
				for (tpbrt_size_t i = 0u; i < row; ++i) {
					const tpbrt_double_t u = (tpbrt_double_t)i / (tpbrt_double_t)nu;
					const tpbrt_size_t k   = j * row + i;
					tpbrt_quadric_eval(q, u, v, &mesh->p.data[k], &mesh->n.data[k]);
					mesh->uv.data[k] = TPBRT_VEC2((tpbrt_float_t)u, (tpbrt_float_t)v);
				}
		}

	// cell (i, j): a = (i, j), b = (i + 1, j), c = (i + 1, j + 1), d = (i, j + 1); triangles (a, b, c) and (a, c, d) have
	// the geometric normal cross(dp/du, dp/dv), the same as the quadric in pbrt-v4
	tpbrt_uint_t* out = mesh->indices.data;
		for (tpbrt_size_t j = 0u; j < nv; ++j) {
				for (tpbrt_size_t i = 0u; i < nu; ++i) {
					const tpbrt_uint_t a = (tpbrt_uint_t)(j * row + i);
					const tpbrt_uint_t b = a + 1u;
					const tpbrt_uint_t d = (tpbrt_uint_t)((j + 1u) * row + i);
					const tpbrt_uint_t c = d + 1u;
						if (j != 0u || q->collapsed_v0 == TPBRT_FALSE) {
							*out++ = a;
							*out++ = b;
							*out++ = c;
						}
						if (j + 1u != nv || q->collapsed_v1 == TPBRT_FALSE) {
							*out++ = a;
							*out++ = c;
							*out++ = d;
						}
				}
		}

	return TPBRT_SUCCESS;
}

/**
 * @brief Converts sphere, cylinder or disk to a triangle mesh.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_convert_quadric(tpbrt_shape_t* const shape, const tpbrt_load_settings_t* const settings) {
	tpbrt_quadric_t q = { 0 };
	q.type			  = shape->type;
	tpbrt_uint_t nu;
	tpbrt_uint_t nv;

		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_SPHERE: {
				// same clamping as the Sphere constructor of pbrt-v4
				const tpbrt_shape_sphere_params_t* const s = &shape->as.sphere;
				const tpbrt_double_t r					   = (tpbrt_double_t)s->radius;
				const tpbrt_double_t z_min = tpbrt_clamp_double((tpbrt_double_t)TPBRT_MIN(s->z_min, s->z_max), -fabs(r), fabs(r));
				const tpbrt_double_t z_max =
				  tpbrt_clamp_double((tpbrt_double_t)(s->z_min > s->z_max ? s->z_min : s->z_max), -fabs(r), fabs(r));
				q.radius	   = r;
				q.phi_max	   = tpbrt_quadric_phi_max(s->phi_max);
				q.v0		   = r != 0.0 ? acos(tpbrt_clamp_double(z_min / r, -1.0, 1.0)) : (tpbrt_double_t)TPBRT_PI;
				q.v1		   = r != 0.0 ? acos(tpbrt_clamp_double(z_max / r, -1.0, 1.0)) : 0.0;
				q.collapsed_v0 = z_min <= -fabs(r) ? TPBRT_TRUE : TPBRT_FALSE;
				q.collapsed_v1 = z_max >= fabs(r) ? TPBRT_TRUE : TPBRT_FALSE;
				nu			   = settings->sphere_u_segments;
				nv			   = settings->sphere_v_segments;
				break;
			}
			case TPBRT_SHAPE_TYPE_CYLINDER: {
				const tpbrt_shape_cylinder_params_t* const c = &shape->as.cylinder;
				q.radius									 = (tpbrt_double_t)c->radius;
				q.phi_max									 = tpbrt_quadric_phi_max(c->phi_max);
				q.v0										 = (tpbrt_double_t)TPBRT_MIN(c->z_min, c->z_max);
				q.v1										 = (tpbrt_double_t)(c->z_min > c->z_max ? c->z_min : c->z_max);
				nu											 = settings->cylinder_u_segments;
				nv											 = settings->cylinder_v_segments;
				break;
			}
			default: { // disk: v goes from the outer radius (v = 0) to the inner radius (v = 1)
				const tpbrt_shape_disk_params_t* const d = &shape->as.disk;
				q.radius								 = (tpbrt_double_t)d->radius;
				q.phi_max								 = tpbrt_quadric_phi_max(d->phi_max);
				q.v0									 = (tpbrt_double_t)d->radius;
				q.v1									 = (tpbrt_double_t)d->inner_radius;
				q.height								 = (tpbrt_double_t)d->height;
				q.collapsed_v0							 = d->radius == 0.0f ? TPBRT_TRUE : TPBRT_FALSE;
				q.collapsed_v1							 = d->inner_radius == 0.0f ? TPBRT_TRUE : TPBRT_FALSE;
				nu										 = settings->disk_u_segments;
				nv										 = settings->disk_v_segments;
				break;
			}
		}

		// with one row of segments a fully collapsed shape (disk with radius 0) would have no triangles, keep the degenerate
		// ones instead, so the scene still loads like in pbrt-v4
		if (nv == 1u && q.collapsed_v0 == TPBRT_TRUE && q.collapsed_v1 == TPBRT_TRUE) {
			q.collapsed_v0 = TPBRT_FALSE;
			q.collapsed_v1 = TPBRT_FALSE;
		}

	tpbrt_shape_triangle_mesh_params_t mesh;
	const tpbrt_result_t res = tpbrt_quadric_tessellate(&q, nu, nv, &mesh);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region BILINEAR_MESH

/**
 * @brief Number of corners of a bilinear patch.
 * @ingroup shape-private
 */
#define TPBRT_BILINEAR_PATCH_CORNERS 4u
/**
 * @brief Number of triangles made from a bilinear patch.
 * @ingroup shape-private
 */
#define TPBRT_BILINEAR_PATCH_TRIANGLES 2u
/**
 * @brief Texture coordinates of the corners of a bilinear patch without "uv" in pbrt-v4.
 * @ingroup shape-private
 */
static const tpbrt_vec2_t TPBRT_BILINEAR_CORNERS_UV[TPBRT_BILINEAR_PATCH_CORNERS] = { TPBRT_VEC2_INIT(0.0f, 0.0f),
	TPBRT_VEC2_INIT(1.0f, 0.0f), TPBRT_VEC2_INIT(0.0f, 1.0f), TPBRT_VEC2_INIT(1.0f, 1.0f) };

/**
 * @brief Copies or unshares the vertices of a bilinear mesh. Shared vertices (the mesh has "uv") are copied as they are,
 * otherwise every patch gets its own 4 vertices with the uvs of the patch corners.
 * @ingroup shape-private
 */
static void tpbrt_bilinear_write_vertices(const tpbrt_shape_bilinear_mesh_params_t* const src,
  const tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_bool_t shared) {
	const tpbrt_bool_t with_normals = mesh->n.count > 0u ? TPBRT_TRUE : TPBRT_FALSE;

		if (shared == TPBRT_TRUE) {
			tpbrt_memory_copy(mesh->p.data, src->p.data, mesh->p.count * sizeof(tpbrt_vec3_t));
			tpbrt_memory_copy(mesh->uv.data, src->uv.data, mesh->p.count * sizeof(tpbrt_vec2_t));
				if (with_normals == TPBRT_TRUE) {
					tpbrt_memory_copy(mesh->n.data, src->n.data, mesh->p.count * sizeof(tpbrt_vec3_t));
				}
			return;
		}

		for (tpbrt_size_t i = 0u; i < mesh->p.count; ++i) {
			const tpbrt_uint_t v = src->indices.data[i];
			mesh->p.data[i]		 = src->p.data[v];
			mesh->uv.data[i]	 = TPBRT_BILINEAR_CORNERS_UV[i % TPBRT_BILINEAR_PATCH_CORNERS];
				if (with_normals == TPBRT_TRUE) { mesh->n.data[i] = src->n.data[v]; }
		}
}

/**
 * @brief Writes two triangles per patch: (p00, p10, p11) and (p00, p11, p01).
 * @ingroup shape-private
 */
static void tpbrt_bilinear_write_indices(const tpbrt_shape_bilinear_mesh_params_t* const src,
  const tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_bool_t shared) {
	// corners are p00, p10, p01, p11
	static const tpbrt_uint_t TRIANGLE_CORNERS[] = { 0u, 1u, 3u, 0u, 3u, 2u };
	static const tpbrt_size_t PATCH_INDICES		 = sizeof(TRIANGLE_CORNERS) / sizeof(TRIANGLE_CORNERS[0]);
	const tpbrt_size_t patches					 = src->indices.count / TPBRT_BILINEAR_PATCH_CORNERS;

		for (tpbrt_size_t q = 0u; q < patches; ++q) {
			const tpbrt_size_t first = q * TPBRT_BILINEAR_PATCH_CORNERS;
			tpbrt_uint_t* const out	 = &mesh->indices.data[q * PATCH_INDICES];
				for (tpbrt_size_t k = 0u; k < PATCH_INDICES; ++k) {
					const tpbrt_size_t corner = first + TRIANGLE_CORNERS[k];
					out[k]					  = shared == TPBRT_TRUE ? src->indices.data[corner] : (tpbrt_uint_t)corner;
				}
		}
}

/**
 * @brief Converts bilinear mesh to a triangle mesh. Patch (p00, p10, p01, p11) becomes triangles (p00, p10, p11) and
 * (p00, p11, p01), which keep the geometric normal of the patch and its face index. Without "uv" every patch gets its own 4 vertices with
 * uv (0,0), (1,0), (0,1), (1,1), which is the default parameterization of a bilinear patch in pbrt-v4.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_convert_bilinear_mesh(tpbrt_shape_t* const shape) {
	const tpbrt_shape_bilinear_mesh_params_t* const src = &shape->as.bilinear_mesh;
	const tpbrt_size_t patches							= src->indices.count / TPBRT_BILINEAR_PATCH_CORNERS;
	const tpbrt_bool_t with_normals						= src->n.count > 0u ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_bool_t shared							= src->uv.count > 0u ? TPBRT_TRUE : TPBRT_FALSE;

		if (patches == 0u || (with_normals == TPBRT_TRUE && src->n.count != src->p.count) ||
			(shared == TPBRT_TRUE && src->uv.count != src->p.count)) {
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}
		if (shared == TPBRT_FALSE && patches > SIZE_MAX / TPBRT_BILINEAR_PATCH_CORNERS) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_shape_triangle_mesh_params_t mesh;
	const tpbrt_size_t vertices = shared == TPBRT_TRUE ? src->p.count : patches * TPBRT_BILINEAR_PATCH_CORNERS;
	const tpbrt_result_t res =
	  tpbrt_triangle_mesh_alloc(&mesh, vertices, patches * TPBRT_BILINEAR_PATCH_TRIANGLES, with_normals, TPBRT_TRUE);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_bilinear_write_vertices(src, &mesh, shared);
	tpbrt_bilinear_write_indices(src, &mesh, shared);
		if (src->face_indices.count == patches) {
			mesh.face_indices.data = tpbrt_malloc(patches * TPBRT_BILINEAR_PATCH_TRIANGLES * sizeof(tpbrt_uint_t));
				if (mesh.face_indices.data == TPBRT_NULL) {
					tpbrt_triangle_mesh_release(&mesh);
					return TPBRT_ERROR_OUT_OF_MEMORY;
				}
			mesh.face_indices.count = patches * TPBRT_BILINEAR_PATCH_TRIANGLES;
				for (tpbrt_size_t i = 0u; i < mesh.face_indices.count; ++i) {
					mesh.face_indices.data[i] = src->face_indices.data[i / TPBRT_BILINEAR_PATCH_TRIANGLES];
				}
		}
	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region LOOP_SUBDIVISION

/**
 * @brief Number of vertices (and edges) of a triangle.
 * @ingroup shape-private
 */
#define TPBRT_LOOP_TRIANGLE_SIZE 3u
/**
 * @brief Number of triangles one triangle is split into.
 * @ingroup shape-private
 */
#define TPBRT_LOOP_SPLIT_TRIANGLES 4u
/**
 * @brief Pi in double precision.
 * @ingroup shape-private
 */
#define TPBRT_LOOP_PI 3.14159265358979323846

/**
 * @brief Half edge used to find the unique edges of a triangle mesh (sorted by the vertex pair).
 * @ingroup shape-private
 */
typedef struct tpbrt_loop_half_edge_t {
	/// @brief Smaller vertex index.
	tpbrt_uint_t a;
	/// @brief Bigger vertex index.
	tpbrt_uint_t b;
	/// @brief Vertex of the triangle opposite to the edge.
	tpbrt_uint_t opposite;
	/// @brief Triangle index * 3 + local edge index (edge i goes from vertex i to vertex (i + 1) % 3).
	tpbrt_size_t slot;
} tpbrt_loop_half_edge_t;

/**
 * @brief Unique edge of a triangle mesh.
 * @ingroup shape-private
 */
typedef struct tpbrt_loop_edge_t {
	/// @brief Vertices of the edge.
	tpbrt_uint_t a, b;
	/// @brief Opposite vertices of the (up to two) adjacent triangles.
	tpbrt_uint_t opposite[2];
	/// @brief Adjacent triangles.
	tpbrt_size_t triangles[2];
	/// @brief Number of adjacent triangles (1 = boundary edge).
	tpbrt_uint_t faces;
} tpbrt_loop_edge_t;

/**
 * @brief Connectivity of a triangle mesh needed by the Loop rules.
 * @ingroup shape-private
 */
typedef struct tpbrt_loop_topology_t {
	/// @brief Unique edges.
	tpbrt_loop_edge_t* edges;
	/// @brief Number of unique edges.
	tpbrt_size_t edges_count;
	/// @brief Edge index for every triangle slot (triangle * 3 + local edge).
	tpbrt_size_t* slot_edges;
	/// @brief The last triangle slot of every vertex + 1 (0 = unused vertex): its ring starts there like in pbrt-v4.
	tpbrt_size_t* start_slots;
	/// @brief Scratch memory for the ring of one vertex.
	tpbrt_uint_t* ring;
} tpbrt_loop_topology_t;

/**
 * @brief 3D vector in tpbrt_double_t precision used while subdividing.
 * @ingroup shape-private
 */
typedef struct tpbrt_loop_vec_t {
	/// @brief Coordinates.
	tpbrt_double_t x, y, z;
} tpbrt_loop_vec_t;

/**
 * @brief Weighted sum wa * a + wb * b.
 * @ingroup shape-private
 */
static tpbrt_loop_vec_t tpbrt_loop_combine(const tpbrt_loop_vec_t a, const tpbrt_double_t wa, const tpbrt_loop_vec_t b,
  const tpbrt_double_t wb) {
	return (tpbrt_loop_vec_t) { .x = wa * a.x + wb * b.x, .y = wa * a.y + wb * b.y, .z = wa * a.z + wb * b.z };
}

/**
 * @brief a + b.
 * @ingroup shape-private
 */
static tpbrt_loop_vec_t tpbrt_loop_add(const tpbrt_loop_vec_t a, const tpbrt_loop_vec_t b) {
	return tpbrt_loop_combine(a, 1.0, b, 1.0);
}

/**
 * @brief Compares half edges by their vertex pair.
 * @ingroup shape-private
 */
static int tpbrt_loop_half_edge_compare(const void* const lhs, const void* const rhs) {
	const tpbrt_loop_half_edge_t* const l = lhs;
	const tpbrt_loop_half_edge_t* const r = rhs;
		if (l->a != r->a) { return l->a < r->a ? -1 : 1; }
		if (l->b != r->b) { return l->b < r->b ? -1 : 1; }
	return 0;
}

/**
 * @brief Frees the topology.
 * @ingroup shape-private
 */
static void tpbrt_loop_topology_free(tpbrt_loop_topology_t* const topology) {
	tpbrt_free(topology->edges);
	tpbrt_free(topology->slot_edges);
	tpbrt_free(topology->start_slots);
	tpbrt_free(topology->ring);
	tpbrt_memory_zero(topology, sizeof(*topology));
}

/**
 * @brief Allocates the arrays of the topology (zeroed start slots).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_loop_topology_alloc(const tpbrt_size_t slots, const tpbrt_size_t vertices,
  tpbrt_loop_topology_t* const topology) {
	tpbrt_memory_zero(topology, sizeof(*topology));
		if (slots > SIZE_MAX / sizeof(tpbrt_loop_half_edge_t) || vertices > SIZE_MAX / sizeof(tpbrt_size_t)) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	topology->edges		  = tpbrt_malloc(slots * sizeof(tpbrt_loop_edge_t));
	topology->slot_edges  = tpbrt_malloc(slots * sizeof(tpbrt_size_t));
	topology->start_slots = tpbrt_calloc(vertices, sizeof(tpbrt_size_t));
	// a ring has no vertex twice
	topology->ring		  = tpbrt_malloc(vertices * sizeof(tpbrt_uint_t));
		if (topology->edges == TPBRT_NULL || topology->slot_edges == TPBRT_NULL || topology->start_slots == TPBRT_NULL ||
			topology->ring == TPBRT_NULL) {
			tpbrt_loop_topology_free(topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Fills one half edge per triangle side and sorts them by their vertex pair.
 * @ingroup shape-private
 */
static void tpbrt_loop_collect_half_edges(const tpbrt_uint_t* const indices, const tpbrt_size_t slots,
  tpbrt_loop_half_edge_t* const halves) {
		for (tpbrt_size_t slot = 0u; slot < slots; ++slot) {
			const tpbrt_size_t first = slot - slot % TPBRT_LOOP_TRIANGLE_SIZE;
			const tpbrt_size_t e	 = slot % TPBRT_LOOP_TRIANGLE_SIZE;
			const tpbrt_uint_t v0	 = indices[slot];
			const tpbrt_uint_t v1	 = indices[first + (e + 1u) % TPBRT_LOOP_TRIANGLE_SIZE];
			halves[slot]			 = (tpbrt_loop_half_edge_t) {
				.a		  = TPBRT_MIN(v0, v1),
				.b		  = v0 < v1 ? v1 : v0,
				.opposite = indices[first + (e + 2u) % TPBRT_LOOP_TRIANGLE_SIZE],
				.slot	  = slot,
			};
		}
	qsort(halves, slots, sizeof(tpbrt_loop_half_edge_t), tpbrt_loop_half_edge_compare);
}

/**
 * @brief Adds the unique edge made of the equal half edges [first, end).
 * @ingroup shape-private
 */
static void tpbrt_loop_add_edge(tpbrt_loop_topology_t* const topology, const tpbrt_loop_half_edge_t* const halves,
  const tpbrt_size_t first, const tpbrt_size_t end) {
	tpbrt_loop_edge_t* const edge = &topology->edges[topology->edges_count];
	edge->a						  = halves[first].a;
	edge->b						  = halves[first].b;
	edge->faces					  = (tpbrt_uint_t)(end - first);
	edge->opposite[0]			  = halves[first].opposite;
	edge->opposite[1]			  = edge->faces == 2u ? halves[first + 1u].opposite : halves[first].opposite;
		for (tpbrt_size_t k = first; k < end; ++k) {
			edge->triangles[k - first]			 = halves[k].slot / TPBRT_LOOP_TRIANGLE_SIZE;
			topology->slot_edges[halves[k].slot] = topology->edges_count;
		}
	++topology->edges_count;
}

/**
 * @brief Finds the unique edges of a triangle mesh and where the rings of its vertices start.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_PARAM_VALUE for an edge shared by more
 * than two triangles).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_loop_topology_build(const tpbrt_uint_t* const indices, const tpbrt_size_t triangles,
  const tpbrt_size_t vertices, tpbrt_loop_topology_t* const topology) {
		if (triangles > SIZE_MAX / (TPBRT_LOOP_TRIANGLE_SIZE * sizeof(tpbrt_loop_half_edge_t))) {
			tpbrt_memory_zero(topology, sizeof(*topology));
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	const tpbrt_size_t slots = triangles * TPBRT_LOOP_TRIANGLE_SIZE;
	tpbrt_result_t res		 = tpbrt_loop_topology_alloc(slots, vertices, topology);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_loop_half_edge_t* const halves = tpbrt_malloc(slots * sizeof(tpbrt_loop_half_edge_t));
		if (halves == TPBRT_NULL) {
			tpbrt_loop_topology_free(topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	tpbrt_loop_collect_half_edges(indices, slots, halves);

		for (tpbrt_size_t i = 0u; i < slots && res == TPBRT_SUCCESS;) {
			tpbrt_size_t end = i + 1u;
				while (end < slots && halves[end].a == halves[i].a && halves[end].b == halves[i].b) { ++end; }
				// non-manifold edge: the Loop rules are not defined there
				if (end - i > 2u) { res = TPBRT_ERROR_INVALID_PARAM_VALUE; }
				else { tpbrt_loop_add_edge(topology, halves, i, end); }
			i = end;
		}

		for (tpbrt_size_t slot = 0u; slot < slots; ++slot) { topology->start_slots[indices[slot]] = slot + 1u; }

	tpbrt_free(halves);
		if (res != TPBRT_SUCCESS) { tpbrt_loop_topology_free(topology); }
	return res;
}

/**
 * @brief Walks around a vertex from triangle to triangle over their common edges and writes the other ends of the edges.
 * @param indices Indices of the mesh.
 * @param topology Mesh connectivity.
 * @param v Vertex.
 * @param slot Slot of the vertex in the first triangle.
 * @param backwards TPBRT_FALSE starts with the edge to the next vertex of the triangle, TPBRT_TRUE to the previous one.
 * @param out_ring Output neighbors.
 * @param out_count Number of the neighbors.
 * @return TPBRT_TRUE when the walk came back to the first triangle, TPBRT_FALSE when it ended on the boundary.
 * @ingroup shape-private
 */
static tpbrt_bool_t tpbrt_loop_walk(const tpbrt_uint_t* const indices, const tpbrt_loop_topology_t* const topology,
  const tpbrt_uint_t v, const tpbrt_size_t slot, const tpbrt_bool_t backwards, tpbrt_uint_t* const out_ring,
  tpbrt_size_t* const out_count) {
	const tpbrt_size_t start = slot / TPBRT_LOOP_TRIANGLE_SIZE;
	tpbrt_size_t triangle	 = start;
	// local edge i goes from vertex i to the next one
	tpbrt_size_t local		 = slot % TPBRT_LOOP_TRIANGLE_SIZE;
		if (backwards == TPBRT_TRUE) { local = (local + 2u) % TPBRT_LOOP_TRIANGLE_SIZE; }

	*out_count = 0u;
		while (TPBRT_TRUE) {
			const tpbrt_size_t edge_idx			= topology->slot_edges[triangle * TPBRT_LOOP_TRIANGLE_SIZE + local];
			const tpbrt_loop_edge_t* const edge = &topology->edges[edge_idx];
			out_ring[(*out_count)++]			= edge->a == v ? edge->b : edge->a;
				if (edge->faces == 1u) { return TPBRT_FALSE; }
			triangle = edge->triangles[0] == triangle ? edge->triangles[1] : edge->triangles[0];
				if (triangle == start) { return TPBRT_TRUE; }

			// the other edge of this triangle at the vertex
			const tpbrt_uint_t* const corners = &indices[triangle * TPBRT_LOOP_TRIANGLE_SIZE];
			const tpbrt_size_t corner		  = corners[0] == v ? 0u : (corners[1] == v ? 1u : 2u);
			const tpbrt_size_t previous		  = (corner + 2u) % TPBRT_LOOP_TRIANGLE_SIZE;
			local = topology->slot_edges[triangle * TPBRT_LOOP_TRIANGLE_SIZE + corner] == edge_idx ? previous : corner;
		}
}

/**
 * @brief Neighbors of a vertex in the order of pbrt-v4 (written to the ring of the topology): around an interior vertex, from
 * one end of the boundary to the other for a boundary vertex. When separate fans of triangles meet at the vertex, the fan of
 * its last triangle is used.
 * @param indices Indices of the mesh.
 * @param topology Mesh connectivity.
 * @param v Vertex.
 * @param out_boundary TPBRT_TRUE for a boundary vertex.
 * @return Number of the neighbors (0 for an unused vertex).
 * @ingroup shape-private
 */
static tpbrt_size_t tpbrt_loop_ring(const tpbrt_uint_t* const indices, const tpbrt_loop_topology_t* const topology,
  const tpbrt_size_t v, tpbrt_bool_t* const out_boundary) {
	*out_boundary = TPBRT_FALSE;
		if (topology->start_slots[v] == 0u) { return 0u; }
	const tpbrt_size_t slot = topology->start_slots[v] - 1u;

	tpbrt_size_t count;
		if (tpbrt_loop_walk(indices, topology, (tpbrt_uint_t)v, slot, TPBRT_FALSE, topology->ring, &count) == TPBRT_TRUE) {
			return count;
		}

	*out_boundary = TPBRT_TRUE;
		for (tpbrt_size_t i = 0u; i < count / 2u; ++i) {
			const tpbrt_uint_t tmp		   = topology->ring[i];
			topology->ring[i]			   = topology->ring[count - 1u - i];
			topology->ring[count - 1u - i] = tmp;
		}
	tpbrt_size_t others;
	tpbrt_loop_walk(indices, topology, (tpbrt_uint_t)v, slot, TPBRT_TRUE, topology->ring + count, &others);
	return count + others;
}

/**
 * @brief Weight of the neighbors of an interior vertex (beta of the Loop scheme).
 * @ingroup shape-private
 */
static tpbrt_double_t tpbrt_loop_beta(const tpbrt_size_t valence) {
	// Loop's weights (as in pbrt-v4): 3/16 for valence 3, 3/(8n) otherwise
	static const tpbrt_double_t VALENCE3_BETA	 = 3.0 / 16.0;
	static const tpbrt_double_t BETA_NUMERATOR	 = 3.0;
	static const tpbrt_double_t BETA_DENOMINATOR = 8.0;
	return valence == 3u ? VALENCE3_BETA : BETA_NUMERATOR / (BETA_DENOMINATOR * (tpbrt_double_t)valence);
}

/**
 * @brief New position of one vertex: the Loop even-vertex rule (refine) or the limit surface (limit).
 * @param positions Positions.
 * @param indices Indices of the mesh.
 * @param topology Mesh connectivity.
 * @param v Vertex.
 * @param limit TPBRT_TRUE for the limit surface rule, TPBRT_FALSE for the refinement rule.
 * @ingroup shape-private
 */
static tpbrt_loop_vec_t tpbrt_loop_even_vertex(const tpbrt_loop_vec_t* const positions, const tpbrt_uint_t* const indices,
  const tpbrt_loop_topology_t* const topology, const tpbrt_size_t v, const tpbrt_bool_t limit) {
	// boundary curve as a cubic B-spline: (1 - 2w) p + w (b0 + b1)
	static const tpbrt_double_t BOUNDARY_REFINE	   = 1.0 / 8.0;
	static const tpbrt_double_t BOUNDARY_LIMIT	   = 1.0 / 5.0;
	// interior limit: w = 1 / (n + 3 / (8 beta))
	static const tpbrt_double_t LIMIT_NUMERATOR	   = 3.0;
	static const tpbrt_double_t LIMIT_DENOMINATOR  = 8.0;
	// the two boundary neighbors
	static const tpbrt_double_t BOUNDARY_NEIGHBORS = 2.0;

	const tpbrt_uint_t* const ring				   = topology->ring;
	const tpbrt_loop_vec_t p					   = positions[v];
	tpbrt_bool_t boundary;
	const tpbrt_size_t valence = tpbrt_loop_ring(indices, topology, v, &boundary);
		// unused vertex
		if (valence == 0u) { return p; }
		if (boundary == TPBRT_TRUE) {
			const tpbrt_double_t w = limit == TPBRT_TRUE ? BOUNDARY_LIMIT : BOUNDARY_REFINE;
			return tpbrt_loop_combine(p, 1.0 - BOUNDARY_NEIGHBORS * w,
			  tpbrt_loop_add(positions[ring[0]], positions[ring[valence - 1u]]), w);
		}

	tpbrt_loop_vec_t neighbors = { .x = 0.0, .y = 0.0, .z = 0.0 };
		for (tpbrt_size_t i = 0u; i < valence; ++i) { neighbors = tpbrt_loop_add(neighbors, positions[ring[i]]); }
	const tpbrt_double_t beta = tpbrt_loop_beta(valence);
	const tpbrt_double_t w =
	  limit == TPBRT_TRUE ? 1.0 / ((tpbrt_double_t)valence + LIMIT_NUMERATOR / (LIMIT_DENOMINATOR * beta)) : beta;
	return tpbrt_loop_combine(p, 1.0 - (tpbrt_double_t)valence * w, neighbors, w);
}

/**
 * @brief Tangents of the limit surface at a boundary vertex.
 * @param limit Positions on the limit surface.
 * @param ring Neighbors of the vertex from one end of the boundary to the other.
 * @param valence Number of the neighbors (at least 2).
 * @param p Position of the vertex.
 * @param out_s Tangent along the boundary.
 * @param out_t Tangent across the boundary.
 * @ingroup shape-private
 */
static void tpbrt_loop_boundary_tangents(const tpbrt_loop_vec_t* const limit, const tpbrt_uint_t* const ring,
  const tpbrt_size_t valence, const tpbrt_loop_vec_t p, tpbrt_loop_vec_t* const out_s, tpbrt_loop_vec_t* const out_t) {
	const tpbrt_loop_vec_t first = limit[ring[0]];
	const tpbrt_loop_vec_t last	 = limit[ring[valence - 1u]];
	*out_s						 = tpbrt_loop_combine(last, 1.0, first, -1.0);
		switch (valence) {
			case 2u: {
				*out_t = tpbrt_loop_combine(tpbrt_loop_add(first, last), 1.0, p, -2.0);
				return;
			}
			case 3u: {
				*out_t = tpbrt_loop_combine(limit[ring[1]], 1.0, p, -1.0);
				return;
			}
			case 4u: {
				const tpbrt_loop_vec_t inner = tpbrt_loop_add(limit[ring[1]], limit[ring[2]]);
				*out_t = tpbrt_loop_combine(tpbrt_loop_combine(inner, 2.0, tpbrt_loop_add(first, last), -1.0), 1.0, p, -2.0);
				return;
			}
			default: {
				const tpbrt_double_t theta = TPBRT_LOOP_PI / (tpbrt_double_t)(valence - 1u);
				*out_t					   = tpbrt_loop_combine(tpbrt_loop_add(first, last), -sin(theta), p, 0.0);
					for (tpbrt_size_t k = 1u; k < valence - 1u; ++k) {
						const tpbrt_double_t weight = (2.0 * cos(theta) - 2.0) * sin((tpbrt_double_t)k * theta);
						*out_t						= tpbrt_loop_combine(*out_t, 1.0, limit[ring[k]], -weight);
					}
				return;
			}
		}
}

/**
 * @brief Normal of the limit surface at a vertex: the cross product of the tangents of pbrt-v4, turned around to the side of
 * the winding. Its length is the one of pbrt-v4, which interpolates such normals without normalizing them.
 * @param limit Positions on the limit surface.
 * @param indices Indices of the mesh.
 * @param topology Mesh connectivity.
 * @param v Vertex.
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_loop_vertex_normal(const tpbrt_loop_vec_t* const limit, const tpbrt_uint_t* const indices,
  const tpbrt_loop_topology_t* const topology, const tpbrt_size_t v) {
	const tpbrt_uint_t* const ring = topology->ring;
	tpbrt_loop_vec_t s			   = { .x = 0.0, .y = 0.0, .z = 0.0 };
	tpbrt_loop_vec_t t			   = { .x = 0.0, .y = 0.0, .z = 0.0 };
	tpbrt_bool_t boundary;
	const tpbrt_size_t valence = tpbrt_loop_ring(indices, topology, v, &boundary);
		if (boundary == TPBRT_TRUE) { tpbrt_loop_boundary_tangents(limit, ring, valence, limit[v], &s, &t); }
		else {
				for (tpbrt_size_t i = 0u; i < valence; ++i) {
					const tpbrt_double_t angle = 2.0 * TPBRT_LOOP_PI * (tpbrt_double_t)i / (tpbrt_double_t)valence;
					s						   = tpbrt_loop_combine(s, 1.0, limit[ring[i]], cos(angle));
					t						   = tpbrt_loop_combine(t, 1.0, limit[ring[i]], sin(angle));
				}
		}
	return TPBRT_VEC3((tpbrt_float_t)(t.y * s.z - t.z * s.y), (tpbrt_float_t)(t.z * s.x - t.x * s.z),
	  (tpbrt_float_t)(t.x * s.y - t.y * s.x));
}

/**
 * @brief Writes the odd vertices (one per edge): 3/8 (a + b) + 1/8 (c + d) inside, the middle of the edge on the boundary.
 * @ingroup shape-private
 */
static void tpbrt_loop_odd_vertices(const tpbrt_loop_vec_t* const p, const tpbrt_loop_topology_t* const topology,
  tpbrt_loop_vec_t* const out) {
	static const tpbrt_double_t EDGE_WEIGHT		= 3.0 / 8.0;
	static const tpbrt_double_t OPPOSITE_WEIGHT = 1.0 / 8.0;
	static const tpbrt_double_t BOUNDARY_WEIGHT = 0.5;
		for (tpbrt_size_t e = 0u; e < topology->edges_count; ++e) {
			const tpbrt_loop_edge_t* const edge = &topology->edges[e];
			const tpbrt_loop_vec_t ends			= tpbrt_loop_add(p[edge->a], p[edge->b]);
				if (edge->faces == 2u) {
					out[e] = tpbrt_loop_combine(ends, EDGE_WEIGHT, tpbrt_loop_add(p[edge->opposite[0]], p[edge->opposite[1]]),
					  OPPOSITE_WEIGHT);
				}
				else { out[e] = tpbrt_loop_combine(ends, BOUNDARY_WEIGHT, ends, 0.0); }
		}
}

/**
 * @brief Splits every triangle (v0, v1, v2) with the edge vertices m0 (v0 v1), m1 (v1 v2), m2 (v2 v0) into four triangles
 * with the same winding. The corners have the order of pbrt-v4, which gives them their default texture coordinates.
 * @ingroup shape-private
 */
static void tpbrt_loop_split_triangles(const tpbrt_uint_t* const indices, const tpbrt_size_t triangles,
  const tpbrt_size_t vertices, const tpbrt_loop_topology_t* const topology, tpbrt_uint_t* const out) {
	static const tpbrt_size_t SPLIT_INDICES = TPBRT_LOOP_SPLIT_TRIANGLES * TPBRT_LOOP_TRIANGLE_SIZE;
		for (tpbrt_size_t t = 0u; t < triangles; ++t) {
			const tpbrt_uint_t* const v = &indices[t * TPBRT_LOOP_TRIANGLE_SIZE];
			const tpbrt_size_t* const e = &topology->slot_edges[t * TPBRT_LOOP_TRIANGLE_SIZE];
			const tpbrt_uint_t m0		= (tpbrt_uint_t)(vertices + e[0]);
			const tpbrt_uint_t m1		= (tpbrt_uint_t)(vertices + e[1]);
			const tpbrt_uint_t m2		= (tpbrt_uint_t)(vertices + e[2]);
			const tpbrt_uint_t tris[TPBRT_LOOP_SPLIT_TRIANGLES * TPBRT_LOOP_TRIANGLE_SIZE] = { v[0], m0, m2, m0, v[1], m1, m2, m1,
				v[2], m0, m1, m2 };
			tpbrt_memory_copy(&out[t * SPLIT_INDICES], tris, sizeof(tris));
		}
}

/**
 * @brief One step of Loop subdivision: every triangle becomes four.
 * @param positions Input positions (vertices items), replaced with the new array on success.
 * @param vertices Number of vertices, updated on success.
 * @param indices Input indices (triangles * 3 items), replaced with the new array on success.
 * @param triangles Number of triangles, updated on success.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_PARAM_VALUE).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_loop_subdivide_once(tpbrt_loop_vec_t** const positions, tpbrt_size_t* const vertices,
  tpbrt_uint_t** const indices, tpbrt_size_t* const triangles) {
	static const tpbrt_size_t SPLIT_INDICES = TPBRT_LOOP_SPLIT_TRIANGLES * TPBRT_LOOP_TRIANGLE_SIZE;
	tpbrt_loop_topology_t topology;
	const tpbrt_result_t res = tpbrt_loop_topology_build(*indices, *triangles, *vertices, &topology);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_size_t new_vertices = *vertices + topology.edges_count;
		if (new_vertices > (tpbrt_size_t)TPBRT_UINT_MAX || *triangles > SIZE_MAX / (SPLIT_INDICES * sizeof(tpbrt_uint_t)) ||
			new_vertices > SIZE_MAX / sizeof(tpbrt_loop_vec_t)) {
			tpbrt_loop_topology_free(&topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	tpbrt_loop_vec_t* const new_positions = tpbrt_malloc(new_vertices * sizeof(tpbrt_loop_vec_t));
	tpbrt_uint_t* const new_indices		  = tpbrt_malloc(*triangles * SPLIT_INDICES * sizeof(tpbrt_uint_t));
		if (new_positions == TPBRT_NULL || new_indices == TPBRT_NULL) {
			tpbrt_free(new_positions);
			tpbrt_free(new_indices);
			tpbrt_loop_topology_free(&topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

		for (tpbrt_size_t v = 0u; v < *vertices; ++v) {
			new_positions[v] = tpbrt_loop_even_vertex(*positions, *indices, &topology, v, TPBRT_FALSE);
		}
	tpbrt_loop_odd_vertices(*positions, &topology, new_positions + *vertices);
	tpbrt_loop_split_triangles(*indices, *triangles, *vertices, &topology, new_indices);

	tpbrt_loop_topology_free(&topology);
	tpbrt_free(*positions);
	tpbrt_free(*indices);
	*positions = new_positions;
	*indices   = new_indices;
	*vertices  = new_vertices;
	*triangles *= TPBRT_LOOP_SPLIT_TRIANGLES;
	return TPBRT_SUCCESS;
}

/**
 * @brief Checks the control cage: complete triangles, valid indices and no triangle with a repeated vertex.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_loop_validate(const tpbrt_shape_loop_subdiv_params_t* const src) {
		if (src->indices.count == 0u || src->indices.count % TPBRT_LOOP_TRIANGLE_SIZE != 0u || src->p.count == 0u) {
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}
		for (tpbrt_size_t i = 0u; i < src->indices.count; ++i) {
				if (src->indices.data[i] >= src->p.count) { return TPBRT_ERROR_INDEX_OUT_OF_RANGE; }
		}
		for (tpbrt_size_t i = 0u; i < src->indices.count; i += TPBRT_LOOP_TRIANGLE_SIZE) {
			const tpbrt_uint_t* const v = &src->indices.data[i];
				// a triangle with a repeated vertex has no valid edges
				if (v[0] == v[1] || v[1] == v[2] || v[0] == v[2]) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Builds the output mesh: vertices moved to the limit surface and their normals.
 * @param positions Subdivided positions.
 * @param indices Subdivided indices.
 * @param vertices Number of vertices.
 * @param triangles Number of triangles.
 * @param mesh Output mesh.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_PARAM_VALUE).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_loop_build_limit_mesh(const tpbrt_loop_vec_t* const positions, const tpbrt_uint_t* const indices,
  const tpbrt_size_t vertices, const tpbrt_size_t triangles, tpbrt_shape_triangle_mesh_params_t* const mesh) {
	tpbrt_loop_topology_t topology;
	tpbrt_result_t res = tpbrt_loop_topology_build(indices, triangles, vertices, &topology);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_loop_vec_t* const limit = tpbrt_malloc(vertices * sizeof(tpbrt_loop_vec_t));
	res = limit != TPBRT_NULL ? tpbrt_triangle_mesh_alloc(mesh, vertices, triangles, TPBRT_TRUE, TPBRT_FALSE) :
								TPBRT_ERROR_OUT_OF_MEMORY;
		if (res == TPBRT_SUCCESS) {
				for (tpbrt_size_t v = 0u; v < vertices; ++v) {
					limit[v]		= tpbrt_loop_even_vertex(positions, indices, &topology, v, TPBRT_TRUE);
					mesh->p.data[v] = TPBRT_VEC3((tpbrt_float_t)limit[v].x, (tpbrt_float_t)limit[v].y, (tpbrt_float_t)limit[v].z);
				}
				for (tpbrt_size_t v = 0u; v < vertices; ++v) {
					mesh->n.data[v] = tpbrt_loop_vertex_normal(limit, indices, &topology, v);
				}
			tpbrt_memory_copy(mesh->indices.data, indices, triangles * TPBRT_LOOP_TRIANGLE_SIZE * sizeof(tpbrt_uint_t));
		}

	tpbrt_free(limit);
	tpbrt_loop_topology_free(&topology);
	return res;
}

/**
 * @brief Subdivides loop subdivision surface "levels" times, moves the vertices to the limit surface and computes normals
 * of pbrt-v4 (oriented like the winding).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_shape_apply_loop_subdivision(tpbrt_shape_t* const shape) {
	const tpbrt_shape_loop_subdiv_params_t* const src = &shape->as.loop_subdiv;
	tpbrt_result_t res								  = tpbrt_loop_validate(src);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_size_t vertices		= src->p.count;
	tpbrt_size_t triangles		= src->indices.count / TPBRT_LOOP_TRIANGLE_SIZE;
	tpbrt_loop_vec_t* positions = tpbrt_malloc(vertices * sizeof(tpbrt_loop_vec_t));
	tpbrt_uint_t* indices		= tpbrt_malloc(src->indices.count * sizeof(tpbrt_uint_t));
		if (positions == TPBRT_NULL || indices == TPBRT_NULL) {
			tpbrt_free(positions);
			tpbrt_free(indices);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
		for (tpbrt_size_t v = 0u; v < vertices; ++v) {
			positions[v] = (tpbrt_loop_vec_t) { .x = src->p.data[v].x, .y = src->p.data[v].y, .z = src->p.data[v].z };
		}
	tpbrt_memory_copy(indices, src->indices.data, src->indices.count * sizeof(tpbrt_uint_t));

		for (tpbrt_uint_t level = 0u; level < src->levels && res == TPBRT_SUCCESS; ++level) {
			res = tpbrt_loop_subdivide_once(&positions, &vertices, &indices, &triangles);
		}

	tpbrt_shape_triangle_mesh_params_t mesh = { 0 };
		if (res == TPBRT_SUCCESS) { res = tpbrt_loop_build_limit_mesh(positions, indices, vertices, triangles, &mesh); }

	tpbrt_free(positions);
	tpbrt_free(indices);
		if (res != TPBRT_SUCCESS) {
			tpbrt_triangle_mesh_release(&mesh);
			return res;
		}

	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region REVERSE_ORIENTATION

tpbrt_bool_t tpbrt_shape_has_object_normals(const tpbrt_shape_type_t type) {
	return type == TPBRT_SHAPE_TYPE_SPHERE || type == TPBRT_SHAPE_TYPE_CYLINDER || type == TPBRT_SHAPE_TYPE_DISK ||
			   type == TPBRT_SHAPE_TYPE_CURVE ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

void tpbrt_shape_toggle_reverse_orientation(tpbrt_shape_t* const shape) {
	shape->reverse_orientation = shape->reverse_orientation == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
}

/**
 * @brief Vertex data of a mesh.
 * @ingroup shape-private
 */
typedef struct tpbrt_mesh_vertices_t {
	/// @brief Indices of the faces.
	tpbrt_uint_array_t* indices;
	/// @brief Positions, normals and tangents (TPBRT_NULL when the mesh has no such data).
	tpbrt_vec3_array_t* vectors[3];
	/// @brief Texture coordinates.
	tpbrt_vec2_array_t* uv;
} tpbrt_mesh_vertices_t;

/**
 * @brief Replaces the values of vertices with the values of the source vertices.
 * @param values Values to replace.
 * @param sources Index of the source of every new vertex.
 * @param count Number of new vertices.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_mesh_pick_vec3s(tpbrt_vec3_array_t* const values, const tpbrt_uint_t* const sources,
  const tpbrt_size_t count) {
	tpbrt_vec3_t* const data = tpbrt_malloc(count * sizeof(tpbrt_vec3_t));
		if (data == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
		for (tpbrt_size_t i = 0u; i < count; ++i) { data[i] = values->data[sources[i]]; }
	tpbrt_vec3_array_free(values);
	values->data  = data;
	values->count = count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Gives a mesh without "uv" the texture coordinates which pbrt-v4 uses for the corners of its faces. A vertex which is
 * a different corner in different faces is repeated.
 * @param mesh Mesh with valid indices.
 * @param corners Texture coordinates of the corners of a face.
 * @param face_size Number of the corners.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_mesh_write_default_uv(const tpbrt_mesh_vertices_t* const mesh, const tpbrt_vec2_t* const corners,
  const tpbrt_size_t face_size) {
	const tpbrt_size_t indices_count = mesh->indices->count;
	const tpbrt_size_t slots		 = mesh->vectors[0]->count * face_size;
	const tpbrt_size_t max_vertices	 = slots < indices_count ? slots : indices_count;

	// new vertex + 1 of every pair (vertex, corner), 0 when it is not used yet
	tpbrt_uint_t* const new_vertices = tpbrt_calloc(slots, sizeof(tpbrt_uint_t));
	tpbrt_uint_t* const sources		 = tpbrt_malloc(max_vertices * sizeof(tpbrt_uint_t));
	tpbrt_vec2_t* const uv			 = tpbrt_malloc(max_vertices * sizeof(tpbrt_vec2_t));
	tpbrt_result_t res =
	  new_vertices == TPBRT_NULL || sources == TPBRT_NULL || uv == TPBRT_NULL || max_vertices >= (tpbrt_size_t)TPBRT_UINT_MAX ?
		TPBRT_ERROR_OUT_OF_MEMORY :
		TPBRT_SUCCESS;

	tpbrt_size_t count = 0u;
		for (tpbrt_size_t i = 0u; i < indices_count && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_uint_t vertex	   = mesh->indices->data[i];
			const tpbrt_size_t corner	   = i % face_size;
			tpbrt_uint_t* const new_vertex = &new_vertices[(tpbrt_size_t)vertex * face_size + corner];
				if (*new_vertex == 0u) {
					sources[count] = vertex;
					uv[count]	   = corners[corner];
					*new_vertex	   = (tpbrt_uint_t)(++count);
				}
			mesh->indices->data[i] = *new_vertex - 1u;
		}
		for (tpbrt_size_t v = 0u; v < sizeof(mesh->vectors) / sizeof(mesh->vectors[0]) && res == TPBRT_SUCCESS; ++v) {
				if (mesh->vectors[v] != TPBRT_NULL && mesh->vectors[v]->count > 0u) {
					res = tpbrt_mesh_pick_vec3s(mesh->vectors[v], sources, count);
				}
		}

	tpbrt_free(new_vertices);
	tpbrt_free(sources);
		if (res != TPBRT_SUCCESS) {
			tpbrt_free(uv);
			return res;
		}
	mesh->uv->data	= uv;
	mesh->uv->count = count;
	return TPBRT_SUCCESS;
}

/**
 * @brief Reverses the winding of every triangle, the texture coordinates of the corners stay.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_triangle_mesh_reverse_winding(tpbrt_shape_triangle_mesh_params_t* const mesh) {
	static const tpbrt_vec2_t CORNERS_UV[] = { TPBRT_VEC2_INIT(0.0f, 0.0f), TPBRT_VEC2_INIT(1.0f, 0.0f),
		TPBRT_VEC2_INIT(1.0f, 1.0f) };
		if (mesh->uv.count == 0u) {
			const tpbrt_mesh_vertices_t vertices = {
				.indices = &mesh->indices,
				.vectors = { &mesh->p, &mesh->n, &mesh->s },
				.uv		 = &mesh->uv
			};
			const tpbrt_result_t res =
			  tpbrt_mesh_write_default_uv(&vertices, CORNERS_UV, sizeof(CORNERS_UV) / sizeof(CORNERS_UV[0]));
				if (res != TPBRT_SUCCESS) { return res; }
		}
		for (tpbrt_size_t i = 0u; i + 2u < mesh->indices.count; i += 3u) {
			const tpbrt_uint_t tmp	   = mesh->indices.data[i + 1u];
			mesh->indices.data[i + 1u] = mesh->indices.data[i + 2u];
			mesh->indices.data[i + 2u] = tmp;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Negates vectors.
 * @ingroup shape-private
 */
static void tpbrt_negate_vec3s(tpbrt_vec3_t* const data, const tpbrt_size_t count) {
		for (tpbrt_size_t i = 0u; i < count; ++i) { data[i] = TPBRT_VEC3(-data[i].x, -data[i].y, -data[i].z); }
}

/**
 * @brief Reverses the winding and the normals of a triangle mesh created with ReverseOrientation and clears the flag. The
 * result is the same as pbrt-v4 gives for the original mesh: it negates the normals of such a mesh and flips the geometric
 * normal when there are no normals.
 * @ingroup shape-private
 */
tpbrt_result_t tpbrt_shape_apply_reverse_orientation(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (shape->type != TPBRT_SHAPE_TYPE_TRIANGLE_MESH || shape->reverse_orientation == TPBRT_FALSE) { return TPBRT_SUCCESS; }

	tpbrt_shape_triangle_mesh_params_t* const mesh = &shape->as.triangle_mesh;
	const tpbrt_result_t res					   = tpbrt_triangle_mesh_reverse_winding(mesh);
		if (res != TPBRT_SUCCESS) { return res; }
	tpbrt_negate_vec3s(mesh->n.data, mesh->n.count);

	shape->reverse_orientation = TPBRT_FALSE;
	return TPBRT_SUCCESS;
}

#pragma endregion

tpbrt_result_t tpbrt_shape_apply_load_settings(tpbrt_shape_t* const shape, const tpbrt_mat4_t* const transform,
  const tpbrt_load_settings_t* const settings) {
		if (shape == TPBRT_NULL || transform == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_bool_t has_object_normals = tpbrt_shape_has_object_normals(shape->type);

	tpbrt_result_t res					  = TPBRT_SUCCESS;
		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH) ==
						TPBRT_TRUE) {
						res = tpbrt_shape_convert_bilinear_mesh(shape);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						res = tpbrt_shape_convert_curve(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_CYLINDER: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH) ==
						TPBRT_TRUE) {
						res = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_DISK: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						res = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_SPHERE: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						res = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION) == TPBRT_TRUE) {
						res = tpbrt_shape_apply_loop_subdivision(shape);
							// pbrt-v4 orients the normals of the limit surface against the winding
							if (res == TPBRT_SUCCESS) { tpbrt_shape_toggle_reverse_orientation(shape); }
					}
				break;
			}
		default: break;
		}

		if (res == TPBRT_SUCCESS && shape->type == TPBRT_SHAPE_TYPE_TRIANGLE_MESH && has_object_normals == TPBRT_TRUE &&
			tpbrt_mat4_swaps_handedness(transform) == TPBRT_TRUE) {
			// the normal of the mesh is not flipped by the transform any more
			tpbrt_shape_toggle_reverse_orientation(shape);
		}

	// reverse orientation is applied at the end of loading, after transforms are baked (they can toggle it)
	return res;
}

#pragma region BAKE_TRANSFORM

/**
 * @brief Transforms a point (with the perspective divide when the transform is projective).
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_bake_point(const tpbrt_mat4_t* const m, const tpbrt_vec3_t p) {
	const tpbrt_double_t x =
	  (tpbrt_double_t)m->m00 * p.x + (tpbrt_double_t)m->m01 * p.y + (tpbrt_double_t)m->m02 * p.z + (tpbrt_double_t)m->m03;
	const tpbrt_double_t y =
	  (tpbrt_double_t)m->m10 * p.x + (tpbrt_double_t)m->m11 * p.y + (tpbrt_double_t)m->m12 * p.z + (tpbrt_double_t)m->m13;
	const tpbrt_double_t z =
	  (tpbrt_double_t)m->m20 * p.x + (tpbrt_double_t)m->m21 * p.y + (tpbrt_double_t)m->m22 * p.z + (tpbrt_double_t)m->m23;
	const tpbrt_double_t w =
	  (tpbrt_double_t)m->m30 * p.x + (tpbrt_double_t)m->m31 * p.y + (tpbrt_double_t)m->m32 * p.z + (tpbrt_double_t)m->m33;
		if (w != 1.0 && w != 0.0) { return TPBRT_VEC3((tpbrt_float_t)(x / w), (tpbrt_float_t)(y / w), (tpbrt_float_t)(z / w)); }
	return TPBRT_VEC3((tpbrt_float_t)x, (tpbrt_float_t)y, (tpbrt_float_t)z);
}

/**
 * @brief 3x3 matrix in double precision (upper left part of a transform).
 * @ingroup shape-private
 */
typedef struct tpbrt_bake_mat3_t {
	/// @brief Rows.
	tpbrt_double_t m[3][3];
} tpbrt_bake_mat3_t;

/**
 * @brief Multiplies a vector by a 3x3 matrix.
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_bake_vector(const tpbrt_bake_mat3_t* const a, const tpbrt_vec3_t v) {
	return TPBRT_VEC3((tpbrt_float_t)(a->m[0][0] * v.x + a->m[0][1] * v.y + a->m[0][2] * v.z),
	  (tpbrt_float_t)(a->m[1][0] * v.x + a->m[1][1] * v.y + a->m[1][2] * v.z),
	  (tpbrt_float_t)(a->m[2][0] * v.x + a->m[2][1] * v.y + a->m[2][2] * v.z));
}

tpbrt_bool_t tpbrt_shape_bake_transform(tpbrt_shape_t* const shape, const tpbrt_mat4_t* const transform) {
		if (shape == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_FALSE; }

	tpbrt_vec3_array_t* positions;
	const tpbrt_vec3_array_t* normals  = TPBRT_NULL;
	const tpbrt_vec3_array_t* tangents = TPBRT_NULL;
		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				positions = &shape->as.triangle_mesh.p;
				normals	  = &shape->as.triangle_mesh.n;
				tangents  = &shape->as.triangle_mesh.s;
				break;
			}
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				positions = &shape->as.bilinear_mesh.p;
				normals	  = &shape->as.bilinear_mesh.n;
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
				// Loop subdivision is affine invariant, so the control cage can be transformed before subdividing
				positions = &shape->as.loop_subdiv.p;
				break;
			}
		default: return TPBRT_FALSE;
		}

	// upper 3x3 part (vectors) and its cofactors: inverse transpose = cofactors / det (for normals)
	tpbrt_bake_mat3_t a;
	tpbrt_bake_mat3_t cof;
		for (tpbrt_size_t r = 0u; r < 3u; ++r) {
				for (tpbrt_size_t c = 0u; c < 3u; ++c) { a.m[r][c] = (tpbrt_double_t)transform->rows[r].v[c]; }
		}
		for (tpbrt_size_t r = 0u; r < 3u; ++r) {
				for (tpbrt_size_t c = 0u; c < 3u; ++c) {
					// cofactor (r, c): determinant of the 2x2 minor, the cyclic order gives the sign
					const tpbrt_size_t r1 = (r + 1u) % 3u;
					const tpbrt_size_t r2 = (r + 2u) % 3u;
					const tpbrt_size_t c1 = (c + 1u) % 3u;
					const tpbrt_size_t c2 = (c + 2u) % 3u;
					cof.m[r][c]			  = a.m[r1][c1] * a.m[r2][c2] - a.m[r1][c2] * a.m[r2][c1];
				}
		}
	const tpbrt_double_t det = a.m[0][0] * cof.m[0][0] + a.m[0][1] * cof.m[0][1] + a.m[0][2] * cof.m[0][2];
		// a degenerate transform (e.g. scale 0) has no inverse for normals: the shape keeps its transform
		if (det == 0.0) { return TPBRT_FALSE; }

	tpbrt_bake_mat3_t normal_matrix;
		for (tpbrt_size_t r = 0u; r < 3u; ++r) {
				for (tpbrt_size_t c = 0u; c < 3u; ++c) { normal_matrix.m[r][c] = cof.m[r][c] / det; }
		}

		for (tpbrt_size_t i = 0u; i < positions->count; ++i) {
			positions->data[i] = tpbrt_bake_point(transform, positions->data[i]);
		}
		if (normals != TPBRT_NULL) {
				// not normalized like in pbrt-v4: the lengths are the weights of the normals when they are interpolated
				for (tpbrt_size_t i = 0u; i < normals->count; ++i) {
					normals->data[i] = tpbrt_bake_vector(&normal_matrix, normals->data[i]);
				}
		}
		if (tangents != TPBRT_NULL) {
				for (tpbrt_size_t i = 0u; i < tangents->count; ++i) {
					tangents->data[i] = tpbrt_bake_vector(&a, tangents->data[i]);
				}
		}

		// pbrt-v4 flips the geometric normal of a mesh when its transform swaps handedness (XOR with ReverseOrientation); the
		// baked mesh has no such transform any more, so the flip moves to reverse_orientation, which negates the normals too.
		// Loop subdivision computes its normals from the winding, so it behaves like a mesh.
		if (det < 0.0) {
				if (normals != TPBRT_NULL) { tpbrt_negate_vec3s(normals->data, normals->count); }
			tpbrt_shape_toggle_reverse_orientation(shape);
		}
	return TPBRT_TRUE;
}

#pragma endregion

#pragma region NORMALIZE_NORMALS

void tpbrt_shape_normalize_normals(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return; }

	tpbrt_normal_array_t* normals;
		switch (shape->type) {
		case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: normals = &shape->as.triangle_mesh.n; break;
		case TPBRT_SHAPE_TYPE_BILINEAR_MESH: normals = &shape->as.bilinear_mesh.n; break;
		case TPBRT_SHAPE_TYPE_CURVE:		 normals = &shape->as.curve.n; break;
		default:							 return;
		}
		for (tpbrt_size_t i = 0u; i < normals->count; ++i) {
			const tpbrt_vec3_t n		= normals->data[i];
			const tpbrt_double_t length = sqrt((tpbrt_double_t)n.x * n.x + (tpbrt_double_t)n.y * n.y + (tpbrt_double_t)n.z * n.z);
				if (length > 0.0) {
					normals->data[i] =
					  TPBRT_VEC3((tpbrt_float_t)(n.x / length), (tpbrt_float_t)(n.y / length), (tpbrt_float_t)(n.z / length));
				}
		}
}

#pragma endregion

#pragma region MIRROR

/**
 * @brief Mirrors an array of points or vectors over the x axis.
 * @ingroup shape-private
 */
static void tpbrt_mirror_x_vec3s(tpbrt_vec3_t* const data, const tpbrt_size_t count) {
		for (tpbrt_size_t i = 0u; i < count; ++i) { data[i].x = -data[i].x; }
}

/**
 * @brief Swaps p10 and p01 of every patch (p00, p10, p01, p11), which reverses its normal. The texture coordinates of the
 * corners stay.
 * @ingroup shape-private
 */
static tpbrt_result_t tpbrt_bilinear_mesh_reverse_winding(tpbrt_shape_bilinear_mesh_params_t* const mesh) {
		if (mesh->uv.count == 0u) {
			const tpbrt_mesh_vertices_t vertices = {
				.indices = &mesh->indices,
				.vectors = { &mesh->p, &mesh->n, TPBRT_NULL },
				.uv		 = &mesh->uv
			};
			const tpbrt_result_t res =
			  tpbrt_mesh_write_default_uv(&vertices, TPBRT_BILINEAR_CORNERS_UV, TPBRT_BILINEAR_PATCH_CORNERS);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		for (tpbrt_size_t i = 0u; i + 3u < mesh->indices.count; i += TPBRT_BILINEAR_PATCH_CORNERS) {
			const tpbrt_uint_t tmp	   = mesh->indices.data[i + 1u];
			mesh->indices.data[i + 1u] = mesh->indices.data[i + 2u];
			mesh->indices.data[i + 2u] = tmp;
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_shape_mirror_x(tpbrt_shape_t* const shape, tpbrt_bool_t* const out_mirrored) {
		if (shape == TPBRT_NULL || out_mirrored == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*out_mirrored = TPBRT_TRUE;
		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				tpbrt_shape_triangle_mesh_params_t* const m = &shape->as.triangle_mesh;
				tpbrt_mirror_x_vec3s(m->p.data, m->p.count);
				tpbrt_mirror_x_vec3s(m->n.data, m->n.count);
				tpbrt_mirror_x_vec3s(m->s.data, m->s.count);
				return tpbrt_triangle_mesh_reverse_winding(m);
			}
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				tpbrt_shape_bilinear_mesh_params_t* const m = &shape->as.bilinear_mesh;
				tpbrt_mirror_x_vec3s(m->p.data, m->p.count);
				tpbrt_mirror_x_vec3s(m->n.data, m->n.count);
					if (m->uv.count > 0u || m->emission_file_name.size == 0u) { return tpbrt_bilinear_mesh_reverse_winding(m); }
				// pbrt-v4 ignores the emission image of a mesh with "uv": the corners stay and reverse_orientation keeps the
				// normal (it negates the normals of the vertices too)
				tpbrt_negate_vec3s(m->n.data, m->n.count);
				tpbrt_shape_toggle_reverse_orientation(shape);
				return TPBRT_SUCCESS;
			}
			default: {
				*out_mirrored = TPBRT_FALSE;
				return TPBRT_SUCCESS;
			}
		}
}

#pragma endregion
