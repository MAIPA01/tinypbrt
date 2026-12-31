#include <tinypbrt/pch.h>

#include <tinypbrt/detail/shape_internal.h>

#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/math_internal.h>

// TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH. pbrt-v4 turns every curve into cubic Bezier segments (degree 2
// is elevated, b-splines are converted, see tpbrt_shape_curve_get_bezier_segment()) with a width interpolated linearly
// from width0 to width1 along the whole curve. A "ribbon" has a fixed
// orientation given by the normals, so it becomes a strip. "flat" and "cylinder" curves always face the ray in pbrt-v4,
// which no mesh can do; a tube has the same silhouette from every direction, so they become tubes ("cylinder" curves also
// get the round shading normals pbrt-v4 fakes for them).

/**
 * @brief Default number of segments around a tube.
 * @ingroup shape-private
 */
#define TPBRT_CURVE_TUBE_SEGMENTS_DEFAULT 6u
/**
 * @brief Minimal number of segments around a tube.
 * @ingroup shape-private
 */
#define TPBRT_CURVE_TUBE_SEGMENTS_MIN 3u
/**
 * @brief Largest splitdepth used for the default number of segments along a curve (2^10 segments).
 * @ingroup shape-private
 */
#define TPBRT_CURVE_SPLIT_DEPTH_MAX 10u

/**
 * @brief Vector in double precision.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_vec_t {
	/// @brief Coordinates.
	tpbrt_double_t x, y, z;
} tpbrt_curve_vec_t;

/**
 * @brief Everything needed to tessellate a curve.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_desc_t {
	/// @brief Curve parameters.
	const tpbrt_shape_curve_params_t* curve;
	/// @brief Number of cubic Bezier segments.
	tpbrt_size_t count;
	/// @brief Width at the start and at the end of the curve.
	tpbrt_double_t width0, width1;
	/// @brief TPBRT_TRUE for a strip ("ribbon"), TPBRT_FALSE for a tube.
	tpbrt_bool_t ribbon;
	/// @brief Rows of vertices along every segment minus one.
	tpbrt_size_t along;
	/// @brief Columns of vertices across the width (around a tube) minus one.
	tpbrt_size_t across;
} tpbrt_curve_desc_t;

/**
 * @brief One segment ready to be evaluated.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_segment_t {
	/// @brief Cubic Bezier control points.
	tpbrt_curve_vec_t p[4];
	/// @brief Normalized ribbon normals at the start and at the end of the segment.
	tpbrt_curve_vec_t n0, n1;
	/// @brief Angle between n0 and n1 (0 when they are equal or opposite).
	tpbrt_double_t normal_angle;
} tpbrt_curve_segment_t;

#pragma region VECTORS

/**
 * @brief Creates a vector.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv(const tpbrt_double_t x, const tpbrt_double_t y, const tpbrt_double_t z) {
	const tpbrt_curve_vec_t v = { .x = x, .y = y, .z = z };
	return v;
}

/**
 * @brief Converts a vector of the scene to double precision.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_from(const tpbrt_vec3_t v) {
	return tpbrt_cv((tpbrt_double_t)v.x, (tpbrt_double_t)v.y, (tpbrt_double_t)v.z);
}

/**
 * @brief Converts a vector to the scene precision.
 * @ingroup shape-private
 */
static tpbrt_vec3_t tpbrt_cv_to(const tpbrt_curve_vec_t v) {
	return TPBRT_VEC3((tpbrt_float_t)v.x, (tpbrt_float_t)v.y, (tpbrt_float_t)v.z);
}

/**
 * @brief a + b * s.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_madd(const tpbrt_curve_vec_t a, const tpbrt_curve_vec_t b, const tpbrt_double_t s) {
	return tpbrt_cv(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s);
}

/**
 * @brief v * s.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_scale(const tpbrt_curve_vec_t v, const tpbrt_double_t s) {
	return tpbrt_cv(v.x * s, v.y * s, v.z * s);
}

/**
 * @brief a - b.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_sub(const tpbrt_curve_vec_t a, const tpbrt_curve_vec_t b) { return tpbrt_cv_madd(a, b, -1.0); }

/**
 * @brief Linear interpolation (1 - t) * a + t * b (pbrt-v4 Lerp(t, a, b)).
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_lerp(const tpbrt_double_t t, const tpbrt_curve_vec_t a, const tpbrt_curve_vec_t b) {
	return tpbrt_cv_madd(a, tpbrt_cv_sub(b, a), t);
}

/**
 * @brief Dot product.
 * @ingroup shape-private
 */
static tpbrt_double_t tpbrt_cv_dot(const tpbrt_curve_vec_t a, const tpbrt_curve_vec_t b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

/**
 * @brief Cross product.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_cross(const tpbrt_curve_vec_t a, const tpbrt_curve_vec_t b) {
	return tpbrt_cv(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

/**
 * @brief Normalizes the vector.
 * @param v Vector.
 * @param out Normalized vector (unchanged when v has no length).
 * @return TPBRT_FALSE when v has no length.
 * @ingroup shape-private
 */
static tpbrt_bool_t tpbrt_cv_normalize(const tpbrt_curve_vec_t v, tpbrt_curve_vec_t* const out) {
	const tpbrt_double_t length = sqrt(tpbrt_cv_dot(v, v));
		// relative to the coordinates, so tiny but valid curves still work
		if (!(length > 0.0) || length <= (fabs(v.x) + fabs(v.y) + fabs(v.z)) * DBL_EPSILON) { return TPBRT_FALSE; }
	*out = tpbrt_cv(v.x / length, v.y / length, v.z / length);
	return TPBRT_TRUE;
}

/**
 * @brief Any unit vector perpendicular to the unit vector t.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv_perpendicular(const tpbrt_curve_vec_t t) {
	// cross with the axis t is least aligned with
	const tpbrt_double_t ax = fabs(t.x);
	const tpbrt_double_t ay = fabs(t.y);
	const tpbrt_double_t az = fabs(t.z);
	tpbrt_curve_vec_t axis	= tpbrt_cv(0.0, 0.0, 1.0);
		if (ax <= ay && ax <= az) { axis = tpbrt_cv(1.0, 0.0, 0.0); }
		else if (ay <= az) { axis = tpbrt_cv(0.0, 1.0, 0.0); }
	tpbrt_curve_vec_t out = tpbrt_cv(0.0, 0.0, 1.0);
	(void)tpbrt_cv_normalize(tpbrt_cv_cross(t, axis), &out);
	return out;
}

#pragma endregion

#pragma region SEGMENTS

/**
 * @brief Prepares segment index of the curve: its cubic Bezier control points (tpbrt_shape_curve_get_bezier_segment())
 * and for a ribbon the normals n[index] and n[index + 1], like pbrt-v4 CreateCurves().
 * @ingroup shape-private
 */
static void tpbrt_curve_segment_init(const tpbrt_curve_desc_t* const desc, const tpbrt_size_t index,
  tpbrt_curve_segment_t* const segment) {
	tpbrt_point3_t points[4];
	(void)tpbrt_shape_curve_get_bezier_segment(desc->curve, index, points);
		for (tpbrt_size_t i = 0u; i < 4u; ++i) { segment->p[i] = tpbrt_cv_from(points[i]); }

	segment->n0			  = tpbrt_cv(0.0, 0.0, 1.0);
	segment->n1			  = segment->n0;
	segment->normal_angle = 0.0;
		if (desc->ribbon == TPBRT_FALSE) { return; }

	(void)tpbrt_cv_normalize(tpbrt_cv_from(desc->curve->n.data[index]), &segment->n0);
	(void)tpbrt_cv_normalize(tpbrt_cv_from(desc->curve->n.data[index + 1u]), &segment->n1);
	segment->normal_angle = acos(fmax(-1.0, fmin(1.0, tpbrt_cv_dot(segment->n0, segment->n1))));
		// opposite normals have no unique interpolation, keep the first one like for equal normals
		if (sin(segment->normal_angle) <= DBL_EPSILON) { segment->normal_angle = 0.0; }
}

/**
 * @brief Evaluates a cubic Bezier segment and its derivative.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_eval(const tpbrt_curve_segment_t* const segment, const tpbrt_double_t u,
  tpbrt_curve_vec_t* const derivative) {
	_TPBRT_CONSTANT tpbrt_double_t DEGREE = 3.0;
	const tpbrt_curve_vec_t a0			  = tpbrt_cv_lerp(u, segment->p[0], segment->p[1]);
	const tpbrt_curve_vec_t a1			  = tpbrt_cv_lerp(u, segment->p[1], segment->p[2]);
	const tpbrt_curve_vec_t a2			  = tpbrt_cv_lerp(u, segment->p[2], segment->p[3]);
	const tpbrt_curve_vec_t c0			  = tpbrt_cv_lerp(u, a0, a1);
	const tpbrt_curve_vec_t c1			  = tpbrt_cv_lerp(u, a1, a2);
	*derivative							  = tpbrt_cv_scale(tpbrt_cv_sub(c1, c0), DEGREE);
	return tpbrt_cv_lerp(u, c0, c1);
}

/**
 * @brief Ribbon normal at u of the segment: spherical interpolation like pbrt-v4 Curve.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_ribbon_normal(const tpbrt_curve_segment_t* const segment, const tpbrt_double_t u) {
		if (segment->normal_angle == 0.0) { return segment->n0; }
	const tpbrt_double_t inv_sin = 1.0 / sin(segment->normal_angle);
	return tpbrt_cv_madd(tpbrt_cv_scale(segment->n0, sin((1.0 - u) * segment->normal_angle) * inv_sin), segment->n1,
	  sin(u * segment->normal_angle) * inv_sin);
}

#pragma endregion

#pragma region TESSELLATION

/**
 * @brief Moves a rotation minimizing frame from (p0, t0) to (p1, t1) by double reflection (Wang et al. 2008).
 * @param p0 Previous point.
 * @param t0 Previous unit tangent.
 * @param p1 Next point.
 * @param t1 Next unit tangent.
 * @param r Normal of the frame, moved to the next point.
 * @ingroup shape-private
 */
static void tpbrt_curve_frame_step(const tpbrt_curve_vec_t p0, const tpbrt_curve_vec_t t0, const tpbrt_curve_vec_t p1,
  const tpbrt_curve_vec_t t1, tpbrt_curve_vec_t* const r) {
	// reflection: x - 2 (v . x) / (v . v) v
	_TPBRT_CONSTANT tpbrt_double_t TWO = 2.0;
	const tpbrt_curve_vec_t v1		   = tpbrt_cv_sub(p1, p0);
	const tpbrt_double_t c1			   = tpbrt_cv_dot(v1, v1);
	tpbrt_curve_vec_t r_l			   = *r;
	tpbrt_curve_vec_t t_l			   = t0;
		if (c1 > 0.0) {
			r_l = tpbrt_cv_madd(*r, v1, -TWO / c1 * tpbrt_cv_dot(v1, *r));
			t_l = tpbrt_cv_madd(t0, v1, -TWO / c1 * tpbrt_cv_dot(v1, t0));
		}
	const tpbrt_curve_vec_t v2 = tpbrt_cv_sub(t1, t_l);
	const tpbrt_double_t c2	   = tpbrt_cv_dot(v2, v2);
		if (c2 > 0.0) { r_l = tpbrt_cv_madd(r_l, v2, -TWO / c2 * tpbrt_cv_dot(v2, r_l)); }

	// keep the frame orthonormal against rounding
	tpbrt_curve_vec_t fixed = r_l;
		if (tpbrt_cv_normalize(tpbrt_cv_madd(r_l, t1, -tpbrt_cv_dot(r_l, t1)), &fixed) == TPBRT_FALSE) {
			fixed = tpbrt_cv_perpendicular(t1);
		}
	*r = fixed;
}

/**
 * @brief Point of the curve with its frame.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_point_t {
	/// @brief Position.
	tpbrt_curve_vec_t p;
	/// @brief Unit tangent.
	tpbrt_curve_vec_t t;
	/// @brief Normal of the rotation minimizing frame.
	tpbrt_curve_vec_t r;
	/// @brief Parameter along the segment.
	tpbrt_double_t u;
	/// @brief Parameter along the whole curve.
	tpbrt_double_t global_t;
} tpbrt_curve_point_t;

/**
 * @brief Writes one row of vertices (a cross section of the curve).
 * @param desc Curve description.
 * @param segment Segment of the point.
 * @param point Point on the curve.
 * @param mesh Output mesh.
 * @param first Index of the first vertex of the row.
 * @ingroup shape-private
 */
static void tpbrt_curve_write_row(const tpbrt_curve_desc_t* const desc, const tpbrt_curve_segment_t* const segment,
  const tpbrt_curve_point_t* const point, const tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_size_t first) {
	_TPBRT_CONSTANT tpbrt_double_t HALF		 = 0.5;
	_TPBRT_CONSTANT tpbrt_double_t FULL_TURN = 2.0 * (tpbrt_double_t)TPBRT_PI;
	const tpbrt_double_t width				 = desc->width0 + (desc->width1 - desc->width0) * point->global_t;

	tpbrt_curve_vec_t normal				 = point->r;
	tpbrt_curve_vec_t side					 = tpbrt_cv_cross(point->t, point->r);
		if (desc->ribbon == TPBRT_TRUE) {
			// surface spanned by the tangent and cross(n, tangent), its normal is n made perpendicular to the tangent
			const tpbrt_curve_vec_t n = tpbrt_curve_ribbon_normal(segment, point->u);
				if (tpbrt_cv_normalize(tpbrt_cv_cross(n, point->t), &side) == TPBRT_TRUE) {
					normal = tpbrt_cv_cross(point->t, side);
				}
				else { side = tpbrt_cv_cross(point->r, point->t); }
		}

		for (tpbrt_size_t j = 0u; j <= desc->across; ++j) {
			const tpbrt_double_t v = (tpbrt_double_t)j / (tpbrt_double_t)desc->across;
			tpbrt_curve_vec_t n	   = normal;
			tpbrt_curve_vec_t offset;
				if (desc->ribbon == TPBRT_TRUE) { offset = tpbrt_cv_scale(side, (v - HALF) * width); }
				else {
					const tpbrt_double_t angle = FULL_TURN * v;
					n						   = tpbrt_cv_madd(tpbrt_cv_scale(point->r, cos(angle)), side, sin(angle));
					offset					   = tpbrt_cv_scale(n, HALF * width);
				}
			mesh->p.data[first + j]	 = tpbrt_cv_to(tpbrt_cv_madd(point->p, offset, 1.0));
			mesh->n.data[first + j]	 = tpbrt_cv_to(n);
			mesh->uv.data[first + j] = TPBRT_VEC2((tpbrt_float_t)point->u, (tpbrt_float_t)v);
		}
}

/**
 * @brief Unit tangent of a segment at u, falls back to the chord and to the previous tangent for degenerate derivatives.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_tangent(const tpbrt_curve_segment_t* const segment, const tpbrt_curve_vec_t derivative,
  const tpbrt_curve_vec_t previous) {
	tpbrt_curve_vec_t t = previous;
		if (tpbrt_cv_normalize(derivative, &t) == TPBRT_TRUE) { return t; }
		if (tpbrt_cv_normalize(tpbrt_cv_sub(segment->p[3], segment->p[0]), &t) == TPBRT_TRUE) { return t; }
	return previous;
}

/**
 * @brief Writes the vertices of every segment, the frame continues from one segment to the next.
 * @ingroup shape-private
 */
static void tpbrt_curve_write_vertices(const tpbrt_curve_desc_t* const desc,
  const tpbrt_shape_triangle_mesh_params_t* const mesh) {
	const tpbrt_size_t row	  = desc->across + 1u;
	tpbrt_curve_point_t point = { .t = tpbrt_cv(0.0, 0.0, 1.0), .r = tpbrt_cv(1.0, 0.0, 0.0) };
	tpbrt_size_t vertex		  = 0u;

		for (tpbrt_size_t s = 0u; s < desc->count; ++s) {
			tpbrt_curve_segment_t segment;
			tpbrt_curve_segment_init(desc, s, &segment);
				for (tpbrt_size_t k = 0u; k <= desc->along; ++k) {
					const tpbrt_curve_point_t previous = point;
					tpbrt_curve_vec_t derivative;
					point.u		   = (tpbrt_double_t)k / (tpbrt_double_t)desc->along;
					point.global_t = ((tpbrt_double_t)s + point.u) / (tpbrt_double_t)desc->count;
					point.p		   = tpbrt_curve_eval(&segment, point.u, &derivative);
					point.t		   = tpbrt_curve_tangent(&segment, derivative, previous.t);
						if (vertex == 0u) { point.r = tpbrt_cv_perpendicular(point.t); }
						else { tpbrt_curve_frame_step(previous.p, previous.t, point.p, point.t, &point.r); }

					tpbrt_curve_write_row(desc, &segment, &point, mesh, vertex);
					vertex += row;
				}
		}
}

/**
 * @brief Writes the triangles: cell (k, j) of a segment has corners a = (k, j), b = (k + 1, j), c = (k + 1, j + 1),
 * d = (k, j + 1). A strip uses (a, b, c), (a, c, d), whose normal is cross(tangent, side) = the ribbon normal; around a
 * tube v turns the other way, so (a, c, b), (a, d, c) face outwards.
 * @ingroup shape-private
 */
static void tpbrt_curve_write_indices(const tpbrt_curve_desc_t* const desc,
  const tpbrt_shape_triangle_mesh_params_t* const mesh) {
	const tpbrt_size_t row	   = desc->across + 1u;
	const tpbrt_size_t segment = (desc->along + 1u) * row;
	tpbrt_uint_t* out		   = mesh->indices.data;
		for (tpbrt_size_t s = 0u; s < desc->count; ++s) {
				for (tpbrt_size_t k = 0u; k < desc->along; ++k) {
						for (tpbrt_size_t j = 0u; j < desc->across; ++j) {
							const tpbrt_uint_t a			   = (tpbrt_uint_t)(s * segment + k * row + j);
							const tpbrt_uint_t b			   = (tpbrt_uint_t)(a + row);
							const tpbrt_uint_t c			   = b + 1u;
							const tpbrt_uint_t d			   = a + 1u;
							const tpbrt_uint_t triangles[2][3] = {
								{ a, b, c },
								{ a, c, d }
							};
								for (tpbrt_size_t i = 0u; i < 2u; ++i) {
									*out++ = triangles[i][0];
									*out++ = desc->ribbon == TPBRT_TRUE ? triangles[i][1] : triangles[i][2];
									*out++ = desc->ribbon == TPBRT_TRUE ? triangles[i][2] : triangles[i][1];
								}
						}
				}
		}
}

#pragma endregion

/**
 * @brief Fills the description: number of segments, widths and the numbers of vertices.
 * @ingroup shape-private
 */
static void tpbrt_curve_describe(const tpbrt_shape_curve_params_t* const curve, const tpbrt_load_settings_t* const settings,
  tpbrt_curve_desc_t* const desc) {
	desc->curve	 = curve;
	desc->count	 = tpbrt_shape_curve_segments_count(curve);
	desc->width0 = (tpbrt_double_t)(curve->width0.has_value ? curve->width0.value : curve->width);
	desc->width1 = (tpbrt_double_t)(curve->width1.has_value ? curve->width1.value : curve->width);
	desc->ribbon = curve->type == TPBRT_SHAPE_CURVE_TYPE_RIBBON && curve->n.count == desc->count + 1u ? TPBRT_TRUE : TPBRT_FALSE;

	// along: the option, otherwise as many pieces as pbrt-v4 splits every segment into (2^splitdepth)
	const tpbrt_uint_t depth =
	  curve->split_depth < TPBRT_CURVE_SPLIT_DEPTH_MAX ? curve->split_depth : TPBRT_CURVE_SPLIT_DEPTH_MAX;
	desc->along = settings->curve_segments != 0u ? (tpbrt_size_t)settings->curve_segments : ((tpbrt_size_t)1u << depth);

	const tpbrt_size_t default_across = desc->ribbon == TPBRT_TRUE ? 1u : TPBRT_CURVE_TUBE_SEGMENTS_DEFAULT;
	desc->across = settings->curve_width_segments != 0u ? (tpbrt_size_t)settings->curve_width_segments : default_across;
		if (desc->ribbon == TPBRT_FALSE && desc->across < TPBRT_CURVE_TUBE_SEGMENTS_MIN) {
			desc->across = TPBRT_CURVE_TUBE_SEGMENTS_MIN;
		}
}

tpbrt_result_t tpbrt_shape_convert_curve(tpbrt_shape_t* const shape, const tpbrt_load_settings_t* const settings) {
		if (shape == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (shape->type != TPBRT_SHAPE_TYPE_CURVE) { return TPBRT_SUCCESS; }

	tpbrt_curve_desc_t desc;
	tpbrt_curve_describe(&shape->as.curve, settings, &desc);
		// the parser accepts only valid control points, this protects curves built by hand
		if (desc.count == 0u) { return TPBRT_ERROR_INVALID_PARAM_VALUE; }

	const tpbrt_size_t row = desc.across + 1u;
	tpbrt_size_t rows	   = 0u;
	tpbrt_size_t vertices  = 0u;
	tpbrt_size_t triangles = 0u;
		// there are more vertices than segments, so the number of segments fits too
		if (tpbrt_size_mul(desc.count, desc.along + 1u, &rows) == TPBRT_FALSE ||
			tpbrt_size_mul(rows, row, &vertices) == TPBRT_FALSE ||
			tpbrt_size_mul(desc.count * desc.along * desc.across, 2u, &triangles) == TPBRT_FALSE) {
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}

	tpbrt_shape_triangle_mesh_params_t mesh;
	const tpbrt_result_t res = tpbrt_triangle_mesh_alloc(&mesh, vertices, triangles, TPBRT_TRUE, TPBRT_TRUE);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_curve_write_vertices(&desc, &mesh);
	tpbrt_curve_write_indices(&desc, &mesh);
	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_SUCCESS;
}
