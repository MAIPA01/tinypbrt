#include <tinypbrt/pch.h>

#include <tinypbrt/detail/shape_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/math_internal.h>

// Conversions of shapes to triangle meshes requested by tpbrt_load_options_t. Every conversion builds the new mesh in a
// local structure first and replaces the shape parameters only on success, so on error the shape keeps its data.

#pragma region MESH

tpbrt_error_t tpbrt_triangle_mesh_alloc(tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_size_t vertices_count,
  const tpbrt_size_t triangles_count, const tpbrt_bool_t with_normals, const tpbrt_bool_t with_uvs) {
	memset(mesh, 0, sizeof(*mesh));

		// indices are tpbrt_uint_t, so every vertex has to be addressable by one
		if (vertices_count == 0u || triangles_count == 0u || vertices_count > (tpbrt_size_t)TPBRT_UINT_MAX ||
			triangles_count > SIZE_MAX / (3u * sizeof(tpbrt_uint_t)) || vertices_count > SIZE_MAX / sizeof(tpbrt_vec3_t)) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	mesh->indices.data = malloc(triangles_count * 3u * sizeof(tpbrt_uint_t));
	mesh->p.data	   = malloc(vertices_count * sizeof(tpbrt_vec3_t));
	mesh->n.data	   = with_normals == TPBRT_TRUE ? malloc(vertices_count * sizeof(tpbrt_vec3_t)) : TPBRT_NULL;
	mesh->uv.data	   = with_uvs == TPBRT_TRUE ? malloc(vertices_count * sizeof(tpbrt_vec2_t)) : TPBRT_NULL;

		if (mesh->indices.data == TPBRT_NULL || mesh->p.data == TPBRT_NULL ||
			(with_normals == TPBRT_TRUE && mesh->n.data == TPBRT_NULL) ||
			(with_uvs == TPBRT_TRUE && mesh->uv.data == TPBRT_NULL)) {
			free(mesh->indices.data);
			free(mesh->p.data);
			free(mesh->n.data);
			free(mesh->uv.data);
			memset(mesh, 0, sizeof(*mesh));
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	mesh->indices.count = triangles_count * 3u;
	mesh->p.count		= vertices_count;
	mesh->n.count		= with_normals == TPBRT_TRUE ? vertices_count : 0u;
	mesh->uv.count		= with_uvs == TPBRT_TRUE ? vertices_count : 0u;
	return TPBRT_ERROR_NONE;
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
}

void tpbrt_shape_replace_with_triangle_mesh(tpbrt_shape_t* const shape, const tpbrt_shape_triangle_mesh_params_t* const mesh) {
	tpbrt_shape_free_params(shape);
	memset(&shape->as, 0, sizeof(shape->as));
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
	return tpbrt_clamp_double((tpbrt_double_t)phi_max_degrees, 0.0, 360.0) * ((tpbrt_double_t)TPBRT_PI / 180.0);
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
static tpbrt_error_t tpbrt_quadric_tessellate(const tpbrt_quadric_t* const q, const tpbrt_uint_t nu, const tpbrt_uint_t nv,
  tpbrt_shape_triangle_mesh_params_t* const mesh) {
	const tpbrt_size_t row	= (tpbrt_size_t)nu + 1u;
	const tpbrt_size_t rows = (tpbrt_size_t)nv + 1u;
		if (rows > SIZE_MAX / row) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_size_t triangles = (tpbrt_size_t)nu * nv;
		if (triangles > SIZE_MAX / 2u) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	triangles *= 2u;
		if (q->collapsed_v0 == TPBRT_TRUE) { triangles -= nu; }
		if (q->collapsed_v1 == TPBRT_TRUE) { triangles -= nu; }

	const tpbrt_error_t err = tpbrt_triangle_mesh_alloc(mesh, row * rows, triangles, TPBRT_TRUE, TPBRT_TRUE);
		if (err != TPBRT_ERROR_NONE) { return err; }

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

	return TPBRT_ERROR_NONE;
}

/**
 * @brief Converts sphere, cylinder or disk to a triangle mesh.
 * @ingroup shape-private
 */
static tpbrt_error_t tpbrt_shape_convert_quadric(tpbrt_shape_t* const shape, const tpbrt_load_settings_t* const settings) {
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
	const tpbrt_error_t err = tpbrt_quadric_tessellate(&q, nu, nv, &mesh);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_ERROR_NONE;
}

#pragma endregion

#pragma region BILINEAR_MESH

/**
 * @brief Converts bilinear mesh to a triangle mesh. Patch (p00, p10, p01, p11) becomes triangles (p00, p10, p11) and
 * (p00, p11, p01), which keep the geometric normal of the patch. Without "uv" every patch gets its own 4 vertices with
 * uv (0,0), (1,0), (0,1), (1,1), which is the default parameterization of a bilinear patch in pbrt-v4.
 * @ingroup shape-private
 */
static tpbrt_error_t tpbrt_shape_convert_bilinear_mesh(tpbrt_shape_t* const shape) {
	const tpbrt_shape_bilinear_mesh_params_t* const src = &shape->as.bilinear_mesh;
	const tpbrt_size_t patches							= src->indices.count / 4u;
	const tpbrt_bool_t with_normals						= src->n.count > 0u ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_bool_t shared							= src->uv.count > 0u ? TPBRT_TRUE : TPBRT_FALSE;

		if (patches == 0u) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
		if (with_normals == TPBRT_TRUE && src->n.count != src->p.count) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
		if (shared == TPBRT_TRUE && src->uv.count != src->p.count) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }
		if (shared == TPBRT_FALSE && patches > SIZE_MAX / 4u) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_shape_triangle_mesh_params_t mesh;
	const tpbrt_size_t vertices = shared == TPBRT_TRUE ? src->p.count : patches * 4u;
	const tpbrt_error_t err		= tpbrt_triangle_mesh_alloc(&mesh, vertices, patches * 2u, with_normals, TPBRT_TRUE);
		if (err != TPBRT_ERROR_NONE) { return err; }

		if (shared == TPBRT_TRUE) {
			memcpy(mesh.p.data, src->p.data, vertices * sizeof(tpbrt_vec3_t));
			memcpy(mesh.uv.data, src->uv.data, vertices * sizeof(tpbrt_vec2_t));
				if (with_normals == TPBRT_TRUE) { memcpy(mesh.n.data, src->n.data, vertices * sizeof(tpbrt_vec3_t)); }
		}
		else {
			static const tpbrt_vec2_t CornerUVs[4] = { TPBRT_VEC2_INIT(0.0f, 0.0f), TPBRT_VEC2_INIT(1.0f, 0.0f),
				TPBRT_VEC2_INIT(0.0f, 1.0f), TPBRT_VEC2_INIT(1.0f, 1.0f) };
				for (tpbrt_size_t i = 0u; i < patches * 4u; ++i) {
					const tpbrt_uint_t v = src->indices.data[i];
					mesh.p.data[i]		 = src->p.data[v];
					mesh.uv.data[i]		 = CornerUVs[i % 4u];
						if (with_normals == TPBRT_TRUE) { mesh.n.data[i] = src->n.data[v]; }
				}
		}

		for (tpbrt_size_t q = 0u; q < patches; ++q) {
			const tpbrt_uint_t* const v = shared == TPBRT_TRUE ? &src->indices.data[q * 4u] : TPBRT_NULL;
			const tpbrt_uint_t base		= (tpbrt_uint_t)(q * 4u);
			const tpbrt_uint_t p00		= v != TPBRT_NULL ? v[0] : base;
			const tpbrt_uint_t p10		= v != TPBRT_NULL ? v[1] : base + 1u;
			const tpbrt_uint_t p01		= v != TPBRT_NULL ? v[2] : base + 2u;
			const tpbrt_uint_t p11		= v != TPBRT_NULL ? v[3] : base + 3u;
			tpbrt_uint_t* const out		= &mesh.indices.data[q * 6u];
			out[0]						= p00;
			out[1]						= p10;
			out[2]						= p11;
			out[3]						= p00;
			out[4]						= p11;
			out[5]						= p01;
		}

	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_ERROR_NONE;
}

#pragma endregion

#pragma region LOOP_SUBDIVISION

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
	/// @brief Number of edges of every vertex.
	tpbrt_uint_t* valence;
	/// @brief Neighbors on the boundary of every vertex (2 per vertex).
	tpbrt_uint_t* boundary_neighbors;
	/// @brief Number of boundary edges of every vertex (2 for a regular boundary vertex).
	tpbrt_uint_t* boundary_count;
} tpbrt_loop_topology_t;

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
	free(topology->edges);
	free(topology->slot_edges);
	free(topology->valence);
	free(topology->boundary_neighbors);
	free(topology->boundary_count);
	memset(topology, 0, sizeof(*topology));
}

/**
 * @brief Finds the unique edges, valences and boundary neighbors of a triangle mesh.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_PARAM_VALUE for an edge shared by more
 * than two triangles, TPBRT_ERROR_NONE).
 * @ingroup shape-private
 */
static tpbrt_error_t tpbrt_loop_topology_build(const tpbrt_uint_t* const indices, const tpbrt_size_t triangles,
  const tpbrt_size_t vertices, tpbrt_loop_topology_t* const topology) {
	memset(topology, 0, sizeof(*topology));
		if (triangles > SIZE_MAX / (3u * sizeof(tpbrt_loop_half_edge_t)) || vertices > SIZE_MAX / (2u * sizeof(tpbrt_uint_t))) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	const tpbrt_size_t slots			 = triangles * 3u;

	tpbrt_loop_half_edge_t* const halves = malloc(slots * sizeof(tpbrt_loop_half_edge_t));
	topology->edges						 = malloc(slots * sizeof(tpbrt_loop_edge_t));
	topology->slot_edges				 = malloc(slots * sizeof(tpbrt_size_t));
	topology->valence					 = calloc(vertices, sizeof(tpbrt_uint_t));
	topology->boundary_neighbors		 = calloc(vertices * 2u, sizeof(tpbrt_uint_t));
	topology->boundary_count			 = calloc(vertices, sizeof(tpbrt_uint_t));
		if (halves == TPBRT_NULL || topology->edges == TPBRT_NULL || topology->slot_edges == TPBRT_NULL ||
			topology->valence == TPBRT_NULL || topology->boundary_neighbors == TPBRT_NULL ||
			topology->boundary_count == TPBRT_NULL) {
			free(halves);
			tpbrt_loop_topology_free(topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

		for (tpbrt_size_t t = 0u; t < triangles; ++t) {
				for (tpbrt_size_t e = 0u; e < 3u; ++e) {
					const tpbrt_uint_t v0			= indices[t * 3u + e];
					const tpbrt_uint_t v1			= indices[t * 3u + (e + 1u) % 3u];
					tpbrt_loop_half_edge_t* const h = &halves[t * 3u + e];
					h->a							= TPBRT_MIN(v0, v1);
					h->b							= v0 < v1 ? v1 : v0;
					h->opposite						= indices[t * 3u + (e + 2u) % 3u];
					h->slot							= t * 3u + e;
				}
		}
	qsort(halves, slots, sizeof(tpbrt_loop_half_edge_t), tpbrt_loop_half_edge_compare);

		for (tpbrt_size_t i = 0u; i < slots;) {
			tpbrt_size_t end = i + 1u;
				while (end < slots && halves[end].a == halves[i].a && halves[end].b == halves[i].b) { ++end; }

				// non-manifold edge: the Loop rules are not defined there
				if (end - i > 2u) {
					free(halves);
					tpbrt_loop_topology_free(topology);
					return TPBRT_ERROR_INVALID_PARAM_VALUE;
				}

			tpbrt_loop_edge_t* const edge = &topology->edges[topology->edges_count];
			edge->a						  = halves[i].a;
			edge->b						  = halves[i].b;
			edge->faces					  = (tpbrt_uint_t)(end - i);
			edge->opposite[0]			  = halves[i].opposite;
			edge->opposite[1]			  = edge->faces == 2u ? halves[i + 1u].opposite : halves[i].opposite;
				for (tpbrt_size_t k = i; k < end; ++k) { topology->slot_edges[halves[k].slot] = topology->edges_count; }

			++topology->valence[edge->a];
			++topology->valence[edge->b];
				if (edge->faces == 1u) {
					const tpbrt_uint_t ends[2] = { edge->a, edge->b };
						for (tpbrt_size_t k = 0u; k < 2u; ++k) {
							const tpbrt_uint_t v	 = ends[k];
							const tpbrt_uint_t other = ends[1u - k];
								if (topology->boundary_count[v] < 2u) {
									topology->boundary_neighbors[v * 2u + topology->boundary_count[v]] = other;
								}
							++topology->boundary_count[v];
						}
				}

			++topology->edges_count;
			i = end;
		}

	free(halves);
	return TPBRT_ERROR_NONE;
}

/**
 * @brief 3D vector in tpbrt_double_t precision used while subdividing.
 * @ingroup shape-private
 */
typedef struct tpbrt_loop_vec_t {
	/// @brief Coordinates.
	tpbrt_double_t x, y, z;
} tpbrt_loop_vec_t;

/**
 * @brief Weight of the neighbors of an interior vertex (beta of the Loop scheme).
 * @ingroup shape-private
 */
static tpbrt_double_t tpbrt_loop_beta(const tpbrt_uint_t valence) {
	// Loop's weights (as in pbrt-v4): 3/16 for valence 3, 3/(8n) otherwise
	static const tpbrt_double_t Valence3Beta	= 3.0 / 16.0;
	static const tpbrt_double_t BetaNumerator	= 3.0;
	static const tpbrt_double_t BetaDenominator = 8.0;
	return valence == 3u ? Valence3Beta : BetaNumerator / (BetaDenominator * (tpbrt_double_t)valence);
}

/**
 * @brief Moves every vertex with the Loop even-vertex rule (refine) or to the limit surface (limit).
 * @param positions Positions (read).
 * @param vertices Number of vertices.
 * @param topology Mesh connectivity.
 * @param limit TPBRT_TRUE for the limit surface rule, TPBRT_FALSE for the refinement rule.
 * @param out Output positions (vertices items).
 * @ingroup shape-private
 */
static void tpbrt_loop_even_vertices(const tpbrt_loop_vec_t* const positions, const tpbrt_size_t vertices,
  const tpbrt_loop_topology_t* const topology, const tpbrt_bool_t limit, tpbrt_loop_vec_t* const out) {
	// out is used as the sum of the neighbors first
		for (tpbrt_size_t v = 0u; v < vertices; ++v) { out[v] = (tpbrt_loop_vec_t) { .x = 0.0, .y = 0.0, .z = 0.0 }; }
		for (tpbrt_size_t e = 0u; e < topology->edges_count; ++e) {
			const tpbrt_loop_edge_t* const edge = &topology->edges[e];
			out[edge->a].x += positions[edge->b].x;
			out[edge->a].y += positions[edge->b].y;
			out[edge->a].z += positions[edge->b].z;
			out[edge->b].x += positions[edge->a].x;
			out[edge->b].y += positions[edge->a].y;
			out[edge->b].z += positions[edge->a].z;
		}

		for (tpbrt_size_t v = 0u; v < vertices; ++v) {
			const tpbrt_loop_vec_t p	= positions[v];
			const tpbrt_uint_t valence	= topology->valence[v];
			const tpbrt_uint_t boundary = topology->boundary_count[v];

				if (boundary == 2u) {
					// boundary curve is refined as a cubic B-spline: (1 - 2w) p + w (b0 + b1)
					const tpbrt_double_t w	  = limit == TPBRT_TRUE ? 1.0 / 5.0 : 1.0 / 8.0;
					const tpbrt_loop_vec_t b0 = positions[topology->boundary_neighbors[v * 2u]];
					const tpbrt_loop_vec_t b1 = positions[topology->boundary_neighbors[v * 2u + 1u]];
					out[v]					  = (tpbrt_loop_vec_t) {
						.x = (1.0 - 2.0 * w) * p.x + w * (b0.x + b1.x),
						.y = (1.0 - 2.0 * w) * p.y + w * (b0.y + b1.y),
						.z = (1.0 - 2.0 * w) * p.z + w * (b0.z + b1.z),
					};
				}
				else if (boundary == 0u && valence > 0u) {
					const tpbrt_double_t beta = tpbrt_loop_beta(valence);
					const tpbrt_double_t w	  = limit == TPBRT_TRUE ? 1.0 / ((tpbrt_double_t)valence + 3.0 / (8.0 * beta)) : beta;
					const tpbrt_double_t self = 1.0 - (tpbrt_double_t)valence * w;
					out[v]					  = (tpbrt_loop_vec_t) {
						.x = self * p.x + w * out[v].x,
						.y = self * p.y + w * out[v].y,
						.z = self * p.z + w * out[v].z,
					};
				}
				else {
					// unused vertex or a corner where more than two boundary edges meet: kept in place
					out[v] = p;
				}
		}
}

/**
 * @brief One step of Loop subdivision: every triangle becomes four.
 * @param positions Input positions (vertices items), replaced with the new array on success.
 * @param vertices Number of vertices, updated on success.
 * @param indices Input indices (triangles * 3 items), replaced with the new array on success.
 * @param triangles Number of triangles, updated on success.
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_PARAM_VALUE, TPBRT_ERROR_NONE).
 * @ingroup shape-private
 */
static tpbrt_error_t tpbrt_loop_subdivide_once(tpbrt_loop_vec_t** const positions, tpbrt_size_t* const vertices,
  tpbrt_uint_t** const indices, tpbrt_size_t* const triangles) {
	tpbrt_loop_topology_t topology;
	const tpbrt_error_t err = tpbrt_loop_topology_build(*indices, *triangles, *vertices, &topology);
		if (err != TPBRT_ERROR_NONE) { return err; }

	const tpbrt_size_t new_vertices	 = *vertices + topology.edges_count;
	const tpbrt_size_t new_triangles = *triangles * 4u;
		if (new_vertices > (tpbrt_size_t)TPBRT_UINT_MAX || *triangles > SIZE_MAX / (12u * sizeof(tpbrt_uint_t)) ||
			new_vertices > SIZE_MAX / sizeof(tpbrt_loop_vec_t)) {
			tpbrt_loop_topology_free(&topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	tpbrt_loop_vec_t* const new_positions = malloc(new_vertices * sizeof(tpbrt_loop_vec_t));
	tpbrt_uint_t* const new_indices		  = malloc(new_triangles * 3u * sizeof(tpbrt_uint_t));
		if (new_positions == TPBRT_NULL || new_indices == TPBRT_NULL) {
			free(new_positions);
			free(new_indices);
			tpbrt_loop_topology_free(&topology);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	const tpbrt_loop_vec_t* const p = *positions;
	tpbrt_loop_even_vertices(p, *vertices, &topology, TPBRT_FALSE, new_positions);

	// odd vertices (one per edge): 3/8 (a + b) + 1/8 (c + d) inside, the middle of the edge on the boundary
		for (tpbrt_size_t e = 0u; e < topology.edges_count; ++e) {
			const tpbrt_loop_edge_t* const edge = &topology.edges[e];
			const tpbrt_loop_vec_t a			= p[edge->a];
			const tpbrt_loop_vec_t b			= p[edge->b];
			tpbrt_loop_vec_t* const out			= &new_positions[*vertices + e];
				if (edge->faces == 2u) {
					const tpbrt_loop_vec_t c = p[edge->opposite[0]];
					const tpbrt_loop_vec_t d = p[edge->opposite[1]];
					*out					 = (tpbrt_loop_vec_t) {
						.x = 3.0 / 8.0 * (a.x + b.x) + 1.0 / 8.0 * (c.x + d.x),
						.y = 3.0 / 8.0 * (a.y + b.y) + 1.0 / 8.0 * (c.y + d.y),
						.z = 3.0 / 8.0 * (a.z + b.z) + 1.0 / 8.0 * (c.z + d.z),
					};
				}
				else {
					*out = (tpbrt_loop_vec_t) {
						.x = 0.5 * (a.x + b.x),
						.y = 0.5 * (a.y + b.y),
						.z = 0.5 * (a.z + b.z),
					};
				}
		}

	// (v0, v1, v2) with edge vertices m0 (v0 v1), m1 (v1 v2), m2 (v2 v0) -> four triangles with the same winding
		for (tpbrt_size_t t = 0u; t < *triangles; ++t) {
			const tpbrt_uint_t* const v = &(*indices)[t * 3u];
			const tpbrt_uint_t m0		= (tpbrt_uint_t)(*vertices + topology.slot_edges[t * 3u]);
			const tpbrt_uint_t m1		= (tpbrt_uint_t)(*vertices + topology.slot_edges[t * 3u + 1u]);
			const tpbrt_uint_t m2		= (tpbrt_uint_t)(*vertices + topology.slot_edges[t * 3u + 2u]);
			const tpbrt_uint_t tris[12] = { v[0], m0, m2, v[1], m1, m0, v[2], m2, m1, m0, m1, m2 };
			memcpy(&new_indices[t * 12u], tris, sizeof(tris));
		}

	tpbrt_loop_topology_free(&topology);
	free(*positions);
	free(*indices);
	*positions = new_positions;
	*indices   = new_indices;
	*vertices  = new_vertices;
	*triangles = new_triangles;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Subdivides loop subdivision surface "levels" times, moves the vertices to the limit surface and computes normals
 * (area weighted normals of the triangles, oriented like their winding).
 * @ingroup shape-private
 */
static tpbrt_error_t tpbrt_shape_apply_loop_subdivision(tpbrt_shape_t* const shape) {
	const tpbrt_shape_loop_subdiv_params_t* const src = &shape->as.loop_subdiv;

		if (src->indices.count == 0u || src->indices.count % 3u != 0u || src->p.count == 0u) {
			return TPBRT_ERROR_INVALID_PARAM_VALUE;
		}
		for (tpbrt_size_t i = 0u; i < src->indices.count; ++i) {
				if (src->indices.data[i] >= src->p.count) { return TPBRT_ERROR_INDEX_OUT_OF_RANGE; }
				// a triangle with a repeated vertex has no valid edges
				if (i % 3u == 2u &&
					(src->indices.data[i] == src->indices.data[i - 1u] || src->indices.data[i] == src->indices.data[i - 2u] ||
					  src->indices.data[i - 1u] == src->indices.data[i - 2u])) {
					return TPBRT_ERROR_INVALID_PARAM_VALUE;
				}
		}

	tpbrt_size_t vertices		= src->p.count;
	tpbrt_size_t triangles		= src->indices.count / 3u;
	tpbrt_loop_vec_t* positions = malloc(vertices * sizeof(tpbrt_loop_vec_t));
	tpbrt_uint_t* indices		= malloc(src->indices.count * sizeof(tpbrt_uint_t));
		if (positions == TPBRT_NULL || indices == TPBRT_NULL) {
			free(positions);
			free(indices);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
		for (tpbrt_size_t v = 0u; v < vertices; ++v) {
			positions[v] = (tpbrt_loop_vec_t) { .x = src->p.data[v].x, .y = src->p.data[v].y, .z = src->p.data[v].z };
		}
	memcpy(indices, src->indices.data, src->indices.count * sizeof(tpbrt_uint_t));

	tpbrt_error_t err = TPBRT_ERROR_NONE;
		for (tpbrt_uint_t level = 0u; level < src->levels && err == TPBRT_ERROR_NONE; ++level) {
			err = tpbrt_loop_subdivide_once(&positions, &vertices, &indices, &triangles);
		}

	tpbrt_loop_topology_t topology = { 0 };
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_loop_topology_build(indices, triangles, vertices, &topology); }

	tpbrt_loop_vec_t* const limit = err == TPBRT_ERROR_NONE ? malloc(vertices * sizeof(tpbrt_loop_vec_t)) : TPBRT_NULL;
		if (err == TPBRT_ERROR_NONE && limit == TPBRT_NULL) { err = TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_shape_triangle_mesh_params_t mesh = { 0 };
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_triangle_mesh_alloc(&mesh, vertices, triangles, TPBRT_TRUE, TPBRT_FALSE); }

		if (err == TPBRT_ERROR_NONE) {
			tpbrt_loop_even_vertices(positions, vertices, &topology, TPBRT_TRUE, limit);
			memcpy(mesh.indices.data, indices, triangles * 3u * sizeof(tpbrt_uint_t));

			// positions is reused for the sums of the triangle normals
				for (tpbrt_size_t v = 0u; v < vertices; ++v) {
					mesh.p.data[v] = TPBRT_VEC3((tpbrt_float_t)limit[v].x, (tpbrt_float_t)limit[v].y, (tpbrt_float_t)limit[v].z);
					positions[v]   = (tpbrt_loop_vec_t) { .x = 0.0, .y = 0.0, .z = 0.0 };
				}
				for (tpbrt_size_t t = 0u; t < triangles; ++t) {
					const tpbrt_uint_t* const v = &indices[t * 3u];
					const tpbrt_loop_vec_t e1	= {
						.x = limit[v[1]].x - limit[v[0]].x,
						.y = limit[v[1]].y - limit[v[0]].y,
						.z = limit[v[1]].z - limit[v[0]].z,
					};
					const tpbrt_loop_vec_t e2 = {
						.x = limit[v[2]].x - limit[v[0]].x,
						.y = limit[v[2]].y - limit[v[0]].y,
						.z = limit[v[2]].z - limit[v[0]].z,
					};
					const tpbrt_loop_vec_t n = {
						.x = e1.y * e2.z - e1.z * e2.y,
						.y = e1.z * e2.x - e1.x * e2.z,
						.z = e1.x * e2.y - e1.y * e2.x,
					};
						for (tpbrt_size_t k = 0u; k < 3u; ++k) {
							positions[v[k]].x += n.x;
							positions[v[k]].y += n.y;
							positions[v[k]].z += n.z;
						}
				}
				for (tpbrt_size_t v = 0u; v < vertices; ++v) {
					const tpbrt_loop_vec_t n	= positions[v];
					const tpbrt_double_t length = sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
					mesh.n.data[v] = length > 0.0 ? TPBRT_VEC3((tpbrt_float_t)(n.x / length), (tpbrt_float_t)(n.y / length),
													  (tpbrt_float_t)(n.z / length)) :
													TPBRT_VEC3(0.0f, 0.0f, 1.0f);
				}
		}

	free(limit);
	free(positions);
	free(indices);
	tpbrt_loop_topology_free(&topology);

		if (err != TPBRT_ERROR_NONE) {
			tpbrt_triangle_mesh_release(&mesh);
			return err;
		}

	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_ERROR_NONE;
}

#pragma endregion

#pragma region REVERSE_ORIENTATION

/**
 * @brief Reverses the winding and the normals of a triangle mesh created with ReverseOrientation and clears the flag. The
 * result is the same as pbrt-v4 gives for the original mesh: it negates the normals of such a mesh and flips the geometric
 * normal when there are no normals.
 * @ingroup shape-private
 */
void tpbrt_shape_apply_reverse_orientation(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL || shape->type != TPBRT_SHAPE_TYPE_TRIANGLE_MESH || shape->reverse_orientation == TPBRT_FALSE) {
			return;
		}

	const tpbrt_shape_triangle_mesh_params_t* const mesh = &shape->as.triangle_mesh;

		for (tpbrt_size_t i = 0u; i + 2u < mesh->indices.count; i += 3u) {
			const tpbrt_uint_t tmp	   = mesh->indices.data[i + 1u];
			mesh->indices.data[i + 1u] = mesh->indices.data[i + 2u];
			mesh->indices.data[i + 2u] = tmp;
		}
		for (tpbrt_size_t i = 0u; i < mesh->n.count; ++i) {
			mesh->n.data[i] = TPBRT_VEC3(-mesh->n.data[i].x, -mesh->n.data[i].y, -mesh->n.data[i].z);
		}

	shape->reverse_orientation = TPBRT_FALSE;
}

#pragma endregion

tpbrt_error_t tpbrt_shape_apply_load_settings(tpbrt_shape_t* const shape, const tpbrt_load_settings_t* const settings) {
		if (shape == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_error_t err = TPBRT_ERROR_NONE;
		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH) ==
						TPBRT_TRUE) {
						err = tpbrt_shape_convert_bilinear_mesh(shape);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						err = tpbrt_shape_convert_curve(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_CYLINDER: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH) ==
						TPBRT_TRUE) {
						err = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_DISK: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						err = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_SPHERE: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH) == TPBRT_TRUE) {
						err = tpbrt_shape_convert_quadric(shape, settings);
					}
				break;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
					if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION) == TPBRT_TRUE) {
						err = tpbrt_shape_apply_loop_subdivision(shape);
					}
				break;
			}
		default: break;
		}

	// reverse orientation is applied at the end of loading, after transforms are baked (they can toggle it)
	return err;
}

#pragma region BAKE_TRANSFORM

/**
 * @brief Transforms a point (with the perspective divide when the transform is projective).
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_bake_point(const tpbrt_mat4_t* const m, const tpbrt_vec3_t p) {
	const double x = (double)m->m00 * p.x + (double)m->m01 * p.y + (double)m->m02 * p.z + (double)m->m03;
	const double y = (double)m->m10 * p.x + (double)m->m11 * p.y + (double)m->m12 * p.z + (double)m->m13;
	const double z = (double)m->m20 * p.x + (double)m->m21 * p.y + (double)m->m22 * p.z + (double)m->m23;
	const double w = (double)m->m30 * p.x + (double)m->m31 * p.y + (double)m->m32 * p.z + (double)m->m33;
		if (w != 1.0 && w != 0.0) { return TPBRT_VEC3((tpbrt_float_t)(x / w), (tpbrt_float_t)(y / w), (tpbrt_float_t)(z / w)); }
	return TPBRT_VEC3((tpbrt_float_t)x, (tpbrt_float_t)y, (tpbrt_float_t)z);
}

/**
 * @brief 3x3 matrix in double precision (upper left part of a transform).
 * @ingroup shape-private
 */
typedef struct tpbrt_bake_mat3_t {
	/// @brief Rows.
	double m[3][3];
} tpbrt_bake_mat3_t;

/**
 * @brief Multiplies a vector by a 3x3 matrix.
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_bake_vector(const tpbrt_bake_mat3_t* const a, const tpbrt_vec3_t v, const tpbrt_bool_t normalize) {
	double x = a->m[0][0] * v.x + a->m[0][1] * v.y + a->m[0][2] * v.z;
	double y = a->m[1][0] * v.x + a->m[1][1] * v.y + a->m[1][2] * v.z;
	double z = a->m[2][0] * v.x + a->m[2][1] * v.y + a->m[2][2] * v.z;
		if (normalize == TPBRT_TRUE) {
			const double length = sqrt(x * x + y * y + z * z);
				if (length > 0.0) {
					x /= length;
					y /= length;
					z /= length;
				}
		}
	return TPBRT_VEC3((tpbrt_float_t)x, (tpbrt_float_t)y, (tpbrt_float_t)z);
}

tpbrt_bool_t tpbrt_shape_bake_transform(tpbrt_shape_t* const shape, const tpbrt_mat4_t* const transform) {
		if (shape == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_FALSE; }

	tpbrt_vec3_array_t* positions = TPBRT_NULL;
	tpbrt_vec3_array_t* normals	  = TPBRT_NULL;
	tpbrt_vec3_array_t* tangents  = TPBRT_NULL;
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
				for (tpbrt_size_t c = 0u; c < 3u; ++c) { a.m[r][c] = (double)transform->rows[r].v[c]; }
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
	const double det = a.m[0][0] * cof.m[0][0] + a.m[0][1] * cof.m[0][1] + a.m[0][2] * cof.m[0][2];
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
				for (tpbrt_size_t i = 0u; i < normals->count; ++i) {
					normals->data[i] = tpbrt_bake_vector(&normal_matrix, normals->data[i], TPBRT_TRUE);
				}
		}
		if (tangents != TPBRT_NULL) {
				for (tpbrt_size_t i = 0u; i < tangents->count; ++i) {
					tangents->data[i] = tpbrt_bake_vector(&a, tangents->data[i], TPBRT_FALSE);
				}
		}

		// pbrt-v4 flips the geometric normal of a mesh without normals when its transform swaps handedness (XOR with
		// ReverseOrientation); the baked mesh has no such transform any more, so the flip moves to reverse_orientation.
		// Meshes with normals follow their normals, which were transformed above. Loop subdivision computes its normals
		// from the winding, so it behaves like a mesh without normals.
		if (det < 0.0 && (normals == TPBRT_NULL || normals->count == 0u)) {
			shape->reverse_orientation = shape->reverse_orientation == TPBRT_TRUE ? TPBRT_FALSE : TPBRT_TRUE;
		}
	return TPBRT_TRUE;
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
 * @brief Reverses the winding of every triangle.
 * @ingroup shape-private
 */
static void tpbrt_reverse_triangles(const tpbrt_uint_array_t* const indices) {
		for (tpbrt_size_t i = 0u; i + 2u < indices->count; i += 3u) {
			const tpbrt_uint_t tmp = indices->data[i + 1u];
			indices->data[i + 1u]  = indices->data[i + 2u];
			indices->data[i + 2u]  = tmp;
		}
}

tpbrt_bool_t tpbrt_shape_mirror_x(tpbrt_shape_t* const shape) {
		if (shape == TPBRT_NULL) { return TPBRT_FALSE; }

		switch (shape->type) {
			case TPBRT_SHAPE_TYPE_TRIANGLE_MESH: {
				tpbrt_shape_triangle_mesh_params_t* const m = &shape->as.triangle_mesh;
				tpbrt_mirror_x_vec3s(m->p.data, m->p.count);
				tpbrt_mirror_x_vec3s(m->n.data, m->n.count);
				tpbrt_mirror_x_vec3s(m->s.data, m->s.count);
				tpbrt_reverse_triangles(&m->indices);
				return TPBRT_TRUE;
			}
			case TPBRT_SHAPE_TYPE_BILINEAR_MESH: {
				tpbrt_shape_bilinear_mesh_params_t* const m = &shape->as.bilinear_mesh;
				tpbrt_mirror_x_vec3s(m->p.data, m->p.count);
				tpbrt_mirror_x_vec3s(m->n.data, m->n.count);
					// patch (p00, p10, p01, p11): swapping p10 and p01 swaps u and v, which flips the normal back
					for (tpbrt_size_t i = 0u; i + 3u < m->indices.count; i += 4u) {
						const tpbrt_uint_t tmp	= m->indices.data[i + 1u];
						m->indices.data[i + 1u] = m->indices.data[i + 2u];
						m->indices.data[i + 2u] = tmp;
					}
				return TPBRT_TRUE;
			}
			case TPBRT_SHAPE_TYPE_LOOP_SUBDIV: {
				tpbrt_mirror_x_vec3s(shape->as.loop_subdiv.p.data, shape->as.loop_subdiv.p.count);
				tpbrt_reverse_triangles(&shape->as.loop_subdiv.indices);
				return TPBRT_TRUE;
			}
			case TPBRT_SHAPE_TYPE_CURVE: {
				// the orientation of a curve comes from the ribbon normals, not from the order of points
				tpbrt_mirror_x_vec3s(shape->as.curve.p, sizeof(shape->as.curve.p) / sizeof(shape->as.curve.p[0]));
				tpbrt_mirror_x_vec3s(shape->as.curve.n, sizeof(shape->as.curve.n) / sizeof(shape->as.curve.n[0]));
				return TPBRT_TRUE;
			}
		default: return TPBRT_FALSE;
		}
}

#pragma endregion
