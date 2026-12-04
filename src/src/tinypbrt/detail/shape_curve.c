#include <tinypbrt/pch.h>

#include <tinypbrt/detail/shape_internal.h>

#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/math_internal.h>

// TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH. pbrt-v4 turns every curve into cubic Bezier segments (degree 2
// is elevated, b-splines are converted) with a width interpolated linearly from width0 to width1. A "ribbon" has a fixed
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
 * @brief Maximal number of cubic Bezier segments of a curve with 4 control points (quadratic b-spline).
 * @ingroup shape-private
 */
#define TPBRT_CURVE_SEGMENTS_MAX 2u

/**
 * @brief Vector in double precision.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_vec_t {
	/// @brief Coordinates.
	tpbrt_double_t x, y, z;
} tpbrt_curve_vec_t;

/**
 * @brief Cubic Bezier segment.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_bezier_t {
	/// @brief Control points.
	tpbrt_curve_vec_t p[4];
} tpbrt_curve_bezier_t;

/**
 * @brief Everything needed to tessellate a curve.
 * @ingroup shape-private
 */
typedef struct tpbrt_curve_desc_t {
	/// @brief Cubic Bezier segments.
	tpbrt_curve_bezier_t segments[TPBRT_CURVE_SEGMENTS_MAX];
	/// @brief Number of segments.
	tpbrt_size_t count;
	/// @brief Width at the start and at the end of the curve.
	tpbrt_double_t width0, width1;
	/// @brief Normalized ribbon normals at the start and at the end of the curve.
	tpbrt_curve_vec_t n0, n1;
	/// @brief Angle between n0 and n1.
	tpbrt_double_t normal_angle;
	/// @brief TPBRT_TRUE for a strip ("ribbon"), TPBRT_FALSE for a tube.
	tpbrt_bool_t ribbon;
	/// @brief Rows of vertices along every segment minus one.
	tpbrt_size_t along;
	/// @brief Columns of vertices across the width (around a tube) minus one.
	tpbrt_size_t across;
} tpbrt_curve_desc_t;

#pragma region VECTORS

/**
 * @brief Creates a vector.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_cv(const tpbrt_double_t x, const tpbrt_double_t y, const tpbrt_double_t z) {
	const tpbrt_curve_vec_t v = { x, y, z };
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
 * @brief Quadratic Bezier elevated to a cubic one (pbrt-v4 ElevateQuadraticBezierToCubic()).
 * @ingroup shape-private
 */
static tpbrt_curve_bezier_t tpbrt_curve_elevate(const tpbrt_curve_vec_t p0, const tpbrt_curve_vec_t p1,
  const tpbrt_curve_vec_t p2) {
	const tpbrt_double_t one_third	= 1.0 / 3.0;
	const tpbrt_double_t two_thirds = 2.0 / 3.0;
	tpbrt_curve_bezier_t b;
	b.p[0] = p0;
	b.p[1] = tpbrt_cv_lerp(two_thirds, p0, p1);
	b.p[2] = tpbrt_cv_lerp(one_third, p1, p2);
	b.p[3] = p2;
	return b;
}

/**
 * @brief Cubic uniform b-spline segment as a cubic Bezier (pbrt-v4 CubicBSplineToBezier()).
 * @ingroup shape-private
 */
static tpbrt_curve_bezier_t tpbrt_curve_cubic_bspline(const tpbrt_curve_vec_t* const cp) {
	const tpbrt_double_t one_third	= 1.0 / 3.0;
	const tpbrt_double_t two_thirds = 2.0 / 3.0;
	const tpbrt_curve_vec_t p122	= tpbrt_cv_lerp(two_thirds, cp[0], cp[1]);
	const tpbrt_curve_vec_t p223	= tpbrt_cv_lerp(one_third, cp[1], cp[2]);
	const tpbrt_curve_vec_t p233	= tpbrt_cv_lerp(two_thirds, cp[1], cp[2]);
	const tpbrt_curve_vec_t p334	= tpbrt_cv_lerp(one_third, cp[2], cp[3]);
	tpbrt_curve_bezier_t b;
	const tpbrt_double_t half = 0.5;
	b.p[0]					  = tpbrt_cv_lerp(half, p122, p223);
	b.p[1]					  = p223;
	b.p[2]					  = p233;
	b.p[3]					  = tpbrt_cv_lerp(half, p233, p334);
	return b;
}

/**
 * @brief Splits the control points into cubic Bezier segments the same way as pbrt-v4 CreateCurves(): a cubic Bezier is
 * one segment, a quadratic Bezier uses the first 3 points, a cubic b-spline gives 1 and a quadratic b-spline 2 segments.
 * @ingroup shape-private
 */
static void tpbrt_curve_split(const tpbrt_shape_curve_params_t* const curve, tpbrt_curve_desc_t* const desc) {
	tpbrt_curve_vec_t cp[4];
		for (tpbrt_size_t i = 0u; i < 4u; ++i) { cp[i] = tpbrt_cv_from(curve->p[i]); }

		if (curve->basis == TPBRT_SHAPE_CURVE_BASIS_BEZIER) {
			desc->count = 1u;
				if (curve->degree == TPBRT_SHAPE_CURVE_DEGREE_2) { desc->segments[0] = tpbrt_curve_elevate(cp[0], cp[1], cp[2]); }
				else {
						for (tpbrt_size_t i = 0u; i < 4u; ++i) { desc->segments[0].p[i] = cp[i]; }
				}
			return;
		}

		if (curve->degree == TPBRT_SHAPE_CURVE_DEGREE_3) {
			desc->count		  = 1u;
			desc->segments[0] = tpbrt_curve_cubic_bspline(cp);
			return;
		}

	// quadratic b-spline: pbrt-v4 QuadraticBSplineToBezier() for every 3 consecutive points, then elevated
	const tpbrt_double_t half = 0.5;
	desc->count				  = TPBRT_CURVE_SEGMENTS_MAX;
		for (tpbrt_size_t s = 0u; s < TPBRT_CURVE_SEGMENTS_MAX; ++s) {
			desc->segments[s] = tpbrt_curve_elevate(tpbrt_cv_lerp(half, cp[s], cp[s + 1u]), cp[s + 1u],
			  tpbrt_cv_lerp(half, cp[s + 1u], cp[s + 2u]));
		}
}

/**
 * @brief Evaluates a cubic Bezier segment and its derivative.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_eval(const tpbrt_curve_bezier_t* const b, const tpbrt_double_t u,
  tpbrt_curve_vec_t* const derivative) {
	const tpbrt_curve_vec_t a0	= tpbrt_cv_lerp(u, b->p[0], b->p[1]);
	const tpbrt_curve_vec_t a1	= tpbrt_cv_lerp(u, b->p[1], b->p[2]);
	const tpbrt_curve_vec_t a2	= tpbrt_cv_lerp(u, b->p[2], b->p[3]);
	const tpbrt_curve_vec_t c0	= tpbrt_cv_lerp(u, a0, a1);
	const tpbrt_curve_vec_t c1	= tpbrt_cv_lerp(u, a1, a2);
	const tpbrt_double_t degree = 3.0;
	*derivative					= tpbrt_cv_madd(tpbrt_cv(0.0, 0.0, 0.0), tpbrt_cv_sub(c1, c0), degree);
	return tpbrt_cv_lerp(u, c0, c1);
}

/**
 * @brief Ribbon normal at t in [0, 1] along the whole curve: spherical interpolation like pbrt-v4 Curve.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_ribbon_normal(const tpbrt_curve_desc_t* const desc, const tpbrt_double_t t) {
		if (desc->normal_angle == 0.0) { return desc->n0; }
	const tpbrt_double_t inv_sin = 1.0 / sin(desc->normal_angle);
	return tpbrt_cv_madd(tpbrt_cv_madd(tpbrt_cv(0.0, 0.0, 0.0), desc->n0, sin((1.0 - t) * desc->normal_angle) * inv_sin),
	  desc->n1, sin(t * desc->normal_angle) * inv_sin);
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
	const tpbrt_double_t two   = 2.0;
	const tpbrt_curve_vec_t v1 = tpbrt_cv_sub(p1, p0);
	const tpbrt_double_t c1	   = tpbrt_cv_dot(v1, v1);
	tpbrt_curve_vec_t r_l	   = *r;
	tpbrt_curve_vec_t t_l	   = t0;
		if (c1 > 0.0) {
			r_l = tpbrt_cv_madd(*r, v1, -two / c1 * tpbrt_cv_dot(v1, *r));
			t_l = tpbrt_cv_madd(t0, v1, -two / c1 * tpbrt_cv_dot(v1, t0));
		}
	const tpbrt_curve_vec_t v2 = tpbrt_cv_sub(t1, t_l);
	const tpbrt_double_t c2	   = tpbrt_cv_dot(v2, v2);
		if (c2 > 0.0) { r_l = tpbrt_cv_madd(r_l, v2, -two / c2 * tpbrt_cv_dot(v2, r_l)); }

	// keep the frame orthonormal against rounding
	tpbrt_curve_vec_t fixed = r_l;
		if (tpbrt_cv_normalize(tpbrt_cv_madd(r_l, t1, -tpbrt_cv_dot(r_l, t1)), &fixed) == TPBRT_FALSE) {
			fixed = tpbrt_cv_perpendicular(t1);
		}
	*r = fixed;
}

/**
 * @brief Writes one row of vertices (a cross section of the curve).
 * @param desc Curve description.
 * @param p Point on the curve.
 * @param t Unit tangent.
 * @param r Normal of the rotation minimizing frame.
 * @param global_t Parameter along the whole curve (width and ribbon normal).
 * @param u Parameter along the segment (texture coordinate u).
 * @param mesh Output mesh.
 * @param first Index of the first vertex of the row.
 * @ingroup shape-private
 */
static void tpbrt_curve_write_row(const tpbrt_curve_desc_t* const desc, const tpbrt_curve_vec_t p, const tpbrt_curve_vec_t t,
  const tpbrt_curve_vec_t r, const tpbrt_double_t global_t, const tpbrt_double_t u,
  const tpbrt_shape_triangle_mesh_params_t* const mesh, const tpbrt_size_t first) {
	const tpbrt_double_t half  = 0.5;
	const tpbrt_double_t width = desc->width0 + (desc->width1 - desc->width0) * global_t;

	tpbrt_curve_vec_t normal   = r;
	tpbrt_curve_vec_t side	   = tpbrt_cv_cross(t, r);
		if (desc->ribbon == TPBRT_TRUE) {
			// surface spanned by the tangent and cross(n, tangent), its normal is n made perpendicular to the tangent
			const tpbrt_curve_vec_t n = tpbrt_curve_ribbon_normal(desc, global_t);
				if (tpbrt_cv_normalize(tpbrt_cv_cross(n, t), &side) == TPBRT_TRUE) { normal = tpbrt_cv_cross(t, side); }
				else { side = tpbrt_cv_cross(r, t); }
		}

		for (tpbrt_size_t j = 0u; j <= desc->across; ++j) {
			const tpbrt_double_t v = (tpbrt_double_t)j / (tpbrt_double_t)desc->across;
			tpbrt_curve_vec_t offset;
			tpbrt_curve_vec_t n;
				if (desc->ribbon == TPBRT_TRUE) {
					offset = tpbrt_cv_madd(tpbrt_cv(0.0, 0.0, 0.0), side, (v - half) * width);
					n	   = normal;
				}
				else {
					const tpbrt_double_t angle = 2.0 * (tpbrt_double_t)TPBRT_PI * v;
					n	   = tpbrt_cv_madd(tpbrt_cv_madd(tpbrt_cv(0.0, 0.0, 0.0), r, cos(angle)), side, sin(angle));
					offset = tpbrt_cv_madd(tpbrt_cv(0.0, 0.0, 0.0), n, half * width);
				}
			mesh->p.data[first + j]	 = tpbrt_cv_to(tpbrt_cv_madd(p, offset, 1.0));
			mesh->n.data[first + j]	 = tpbrt_cv_to(n);
			mesh->uv.data[first + j] = TPBRT_VEC2((tpbrt_float_t)u, (tpbrt_float_t)v);
		}
}

/**
 * @brief Unit tangent of a segment at u, falls back to the chord and to the previous tangent for degenerate derivatives.
 * @ingroup shape-private
 */
static tpbrt_curve_vec_t tpbrt_curve_tangent(const tpbrt_curve_bezier_t* const b, const tpbrt_curve_vec_t derivative,
  const tpbrt_curve_vec_t previous) {
	tpbrt_curve_vec_t t = previous;
		if (tpbrt_cv_normalize(derivative, &t) == TPBRT_TRUE) { return t; }
		if (tpbrt_cv_normalize(tpbrt_cv_sub(b->p[3], b->p[0]), &t) == TPBRT_TRUE) { return t; }
	return previous;
}

/**
 * @brief Writes the vertices of every segment, the frame continues from one segment to the next.
 * @ingroup shape-private
 */
static void tpbrt_curve_write_vertices(const tpbrt_curve_desc_t* const desc,
  const tpbrt_shape_triangle_mesh_params_t* const mesh) {
	const tpbrt_size_t row = desc->across + 1u;
	tpbrt_curve_vec_t prev_p;
	tpbrt_curve_vec_t prev_t = tpbrt_cv(0.0, 0.0, 1.0);
	tpbrt_curve_vec_t r		 = tpbrt_cv(1.0, 0.0, 0.0);
	tpbrt_size_t vertex		 = 0u;

		for (tpbrt_size_t s = 0u; s < desc->count; ++s) {
				for (tpbrt_size_t k = 0u; k <= desc->along; ++k) {
					const tpbrt_double_t u = (tpbrt_double_t)k / (tpbrt_double_t)desc->along;
					tpbrt_curve_vec_t derivative;
					const tpbrt_curve_vec_t p = tpbrt_curve_eval(&desc->segments[s], u, &derivative);
					const tpbrt_curve_vec_t t = tpbrt_curve_tangent(&desc->segments[s], derivative, prev_t);
						if (s == 0u && k == 0u) { r = tpbrt_cv_perpendicular(t); }
						else { tpbrt_curve_frame_step(prev_p, prev_t, p, t, &r); }

					const tpbrt_double_t global_t = ((tpbrt_double_t)s + u) / (tpbrt_double_t)desc->count;
					tpbrt_curve_write_row(desc, p, t, r, global_t, u, mesh, vertex);
					vertex += row;
					prev_p = p;
					prev_t = t;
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
 * @brief Fills widths, ribbon normals and the number of segments of the description.
 * @ingroup shape-private
 */
static void tpbrt_curve_describe(const tpbrt_shape_curve_params_t* const curve, const tpbrt_load_settings_t* const settings,
  tpbrt_curve_desc_t* const desc) {
	tpbrt_curve_split(curve, desc);
	desc->width0	   = (tpbrt_double_t)(curve->width0.has_value ? curve->width0.value : curve->width);
	desc->width1	   = (tpbrt_double_t)(curve->width1.has_value ? curve->width1.value : curve->width);
	desc->ribbon	   = curve->type == TPBRT_SHAPE_CURVE_TYPE_RIBBON ? TPBRT_TRUE : TPBRT_FALSE;

	desc->n0		   = tpbrt_cv(0.0, 0.0, 1.0);
	desc->n1		   = desc->n0;
	desc->normal_angle = 0.0;
		if (desc->ribbon == TPBRT_TRUE) {
			(void)tpbrt_cv_normalize(tpbrt_cv_from(curve->n[0]), &desc->n0);
			(void)tpbrt_cv_normalize(tpbrt_cv_from(curve->n[1]), &desc->n1);
			const tpbrt_double_t d = tpbrt_cv_dot(desc->n0, desc->n1);
			desc->normal_angle	   = acos(fmax(-1.0, fmin(1.0, d)));
				// opposite normals have no unique interpolation, keep the first one like for equal normals
				if (sin(desc->normal_angle) <= DBL_EPSILON) { desc->normal_angle = 0.0; }
		}

	// along: the option, otherwise as many pieces as pbrt-v4 splits the curve into (2^splitdepth)
	const tpbrt_uint_t depth =
	  curve->split_depth < TPBRT_CURVE_SPLIT_DEPTH_MAX ? curve->split_depth : TPBRT_CURVE_SPLIT_DEPTH_MAX;
	desc->along = settings->curve_segments != 0u ? (tpbrt_size_t)settings->curve_segments : ((tpbrt_size_t)1u << depth);

		if (desc->ribbon == TPBRT_TRUE) {
			desc->across = settings->curve_width_segments != 0u ? (tpbrt_size_t)settings->curve_width_segments : 1u;
		}
		else {
			desc->across = settings->curve_width_segments != 0u ? (tpbrt_size_t)settings->curve_width_segments :
																  TPBRT_CURVE_TUBE_SEGMENTS_DEFAULT;
				if (desc->across < TPBRT_CURVE_TUBE_SEGMENTS_MIN) { desc->across = TPBRT_CURVE_TUBE_SEGMENTS_MIN; }
		}
}

tpbrt_error_t tpbrt_shape_convert_curve(tpbrt_shape_t* const shape, const tpbrt_load_settings_t* const settings) {
		if (shape == TPBRT_NULL || settings == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (shape->type != TPBRT_SHAPE_TYPE_CURVE) { return TPBRT_ERROR_NONE; }

	tpbrt_curve_desc_t desc;
	tpbrt_curve_describe(&shape->as.curve, settings, &desc);

	const tpbrt_size_t rows = desc.count * (desc.along + 1u);
	const tpbrt_size_t row	= desc.across + 1u;
		if (rows > SIZE_MAX / row || desc.along > SIZE_MAX / desc.across / desc.count / 2u) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_shape_triangle_mesh_params_t mesh;
	const tpbrt_error_t err =
	  tpbrt_triangle_mesh_alloc(&mesh, rows * row, desc.count * desc.along * desc.across * 2u, TPBRT_TRUE, TPBRT_TRUE);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_curve_write_vertices(&desc, &mesh);
	tpbrt_curve_write_indices(&desc, &mesh);
	tpbrt_shape_replace_with_triangle_mesh(shape, &mesh);
	return TPBRT_ERROR_NONE;
}
