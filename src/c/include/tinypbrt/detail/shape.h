#pragma once
#ifndef _TINYPBRT_SHAPE_H_
#define _TINYPBRT_SHAPE_H_

#include <tinypbrt/detail/fwd.h>

#include <tinypbrt/detail/export.h>
#include <tinypbrt/detail/light.h>
#include <tinypbrt/detail/material.h>
#include <tinypbrt/detail/math.h>
#include <tinypbrt/detail/media.h>
#include <tinypbrt/detail/result.h>
#include <tinypbrt/detail/texture.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_shape Shape
	 * @brief Shape of the C API (<tinypbrt/detail/shape.h>).
	 * @ingroup tinypbrt_c
	 */

	/**
	 * @brief Shape types.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef enum tpbrt_shape_type_t {
		/// @brief Bilinear mesh.
		TPBRT_SHAPE_TYPE_BILINEAR_MESH = 0,
		/// @brief Curve.
		TPBRT_SHAPE_TYPE_CURVE		   = 1,
		/// @brief Cylinder.
		TPBRT_SHAPE_TYPE_CYLINDER	   = 2,
		/// @brief Disk.
		TPBRT_SHAPE_TYPE_DISK		   = 3,
		/// @brief Sphere.
		TPBRT_SHAPE_TYPE_SPHERE		   = 4,
		/// @brief Triangle mesh.
		TPBRT_SHAPE_TYPE_TRIANGLE_MESH = 5,
		/// @brief Ply file mesh.
		TPBRT_SHAPE_TYPE_PLY_MESH	   = 6,
		/// @brief Loop subdivision.
		TPBRT_SHAPE_TYPE_LOOP_SUBDIV   = 7,
		/// @brief Lowest value.
		TPBRT_SHAPE_TYPE_MIN_NUM	   = TPBRT_SHAPE_TYPE_BILINEAR_MESH,
		/// @brief Highest value.
		TPBRT_SHAPE_TYPE_MAX_NUM	   = TPBRT_SHAPE_TYPE_LOOP_SUBDIV,
	} tpbrt_shape_type_t;

	/**
	 * @brief Curve shape basis.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef enum tpbrt_shape_curve_basis_t {
		/// @brief Bezier curve.
		TPBRT_SHAPE_CURVE_BASIS_BEZIER	= 0,
		/// @brief BSpline curve.
		TPBRT_SHAPE_CURVE_BASIS_BSPLINE = 1,
		/// @brief Lowest value.
		TPBRT_SHAPE_CURVE_BASIS_MIN_NUM = TPBRT_SHAPE_CURVE_BASIS_BEZIER,
		/// @brief Highest value.
		TPBRT_SHAPE_CURVE_BASIS_MAX_NUM = TPBRT_SHAPE_CURVE_BASIS_BSPLINE,
	} tpbrt_shape_curve_basis_t;

	/**
	 * @brief Curve shape degree.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef enum tpbrt_shape_curve_degree_t {
		/// @brief 2 Degree.
		TPBRT_SHAPE_CURVE_DEGREE_2		 = 2,
		/// @brief 3 Degree.
		TPBRT_SHAPE_CURVE_DEGREE_3		 = 3,
		/// @brief Lowest value.
		TPBRT_SHAPE_CURVE_DEGREE_MIN_NUM = TPBRT_SHAPE_CURVE_DEGREE_2,
		/// @brief Highest value.
		TPBRT_SHAPE_CURVE_DEGREE_MAX_NUM = TPBRT_SHAPE_CURVE_DEGREE_3,
	} tpbrt_shape_curve_degree_t;

	/**
	 * @brief Curve shape type.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef enum tpbrt_shape_curve_type_t {
		/// @brief Curve is always oriented to face the incident ray.
		TPBRT_SHAPE_CURVE_TYPE_FLAT		= 0,
		/// @brief Alternative includes a shading normal that causes the curve to appear to have a cylindrical cross section.
		TPBRT_SHAPE_CURVE_TYPE_CYLINDER = 1,
		/// @brief Curve has a fixed orientation.
		TPBRT_SHAPE_CURVE_TYPE_RIBBON	= 2,
		/// @brief Lowest value.
		TPBRT_SHAPE_CURVE_TYPE_MIN_NUM	= TPBRT_SHAPE_CURVE_TYPE_FLAT,
		/// @brief Highest value.
		TPBRT_SHAPE_CURVE_TYPE_MAX_NUM	= TPBRT_SHAPE_CURVE_TYPE_RIBBON,
	} tpbrt_shape_curve_type_t;

	/**
	 * @brief Bilinear mesh parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_bilinear_mesh_params_t {
		/// @brief The array of integer offsets into the per-vertex data arrays (P, and any of N, S, or uv that are present.) Required, unless exactly four vertices are specified.
		tpbrt_uint_array_t indices;
		/// @brief The vertex positions of the bilinear mesh.
		tpbrt_point3_array_t p;
		/// @brief Per-vertex normals. If present, shading normals will be computed from these values.
		tpbrt_normal_array_t n;
		/// @brief Per-vertex texture coordinates.
		tpbrt_point2_array_t uv;
		/// @brief One index per face, for textures which store data per face (Ptex). Empty when not specified.
		tpbrt_uint_array_t face_indices;
		/// @brief Image which scales the emission of a patch with an area light. pbrt-v4 ignores it when "uv" is specified.
		tpbrt_string_t emission_file_name;
	} tpbrt_shape_bilinear_mesh_params_t;

	/**
	 * @brief Curve shape parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_curve_params_t {
		/// @brief Control points of the spline along the center of the curve: degree + 1 + k * degree points for the
		/// "bezier" basis (k + 1 segments sharing their end points), at least degree + 1 for "bspline" (one segment per
		/// point after the first degree points). See tpbrt_shape_curve_segments_count().
		tpbrt_point3_array_t p;
		/// @brief For "ribbon" curves one normal per segment end point (segments count + 1), used to orient the surface
		/// there; intermediate normals are interpolated using spherical linear interpolation. Empty for other types.
		tpbrt_normal_array_t n;
		/// @brief Width of the curve.
		tpbrt_float_t width;
		/// @brief Width of the curve at the start point. If specified, these override the "width" parameter.
		tpbrt_opt_float_t width0;
		/// @brief Width of the curve at the end point. If specified, these override the "width" parameter.
		tpbrt_opt_float_t width1;
		/// @brief Number of times the curve is split in half into sub-curves at startup time. Splitting curves increases memory use but can improve ray intersection performance, as the sub-curves generally have tighter bounding boxes than the entire curve extent.
		tpbrt_uint_t split_depth;
		/// @brief Curve spline basis.
		tpbrt_shape_curve_basis_t basis	  : 3;
		/// @brief Degree of the curve's spline.
		tpbrt_shape_curve_degree_t degree : 3;
		/// @brief Which curve variant is used.
		tpbrt_shape_curve_type_t type	  : 3;
	} tpbrt_shape_curve_params_t;

	/**
	 * @brief Cylinder shape parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_cylinder_params_t {
		/// @brief The cylinder's radius.
		tpbrt_float_t radius;
		/// @brief The height of the cylinder's bottom along the z axis.
		tpbrt_float_t z_min;
		/// @brief The height of the cylinder's top along the z axis.
		tpbrt_float_t z_max;
		/// @brief The maximum extent of the cylinder in phi (in spherical coordinates).
		tpbrt_float_t phi_max;
	} tpbrt_shape_cylinder_params_t;

	/**
	 * @brief Disk shape parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_disk_params_t {
		/// @brief The position of the disk along the z axis.
		tpbrt_float_t height;
		/// @brief The outer radius of the disk.
		tpbrt_float_t radius;
		/// @brief The inner radius of the disk (if nonzero, the disk is an annulus).
		tpbrt_float_t inner_radius;
		/// @brief The maximum extent of the disk in phi (in spherical coordinates).
		tpbrt_float_t phi_max;
	} tpbrt_shape_disk_params_t;

	/**
	 * @brief Sphere shape parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_sphere_params_t {
		/// @brief The sphere's radius.
		tpbrt_float_t radius;
		/// @brief The height of the lower clipping plane along the z axis.
		tpbrt_float_t z_min;
		/// @brief The height of the upper clipping plane along the z axis.
		tpbrt_float_t z_max;
		/// @brief The maximum extent of the sphere in phi (in spherical coordinates).
		tpbrt_float_t phi_max;
	} tpbrt_shape_sphere_params_t;

	/**
	 * @brief Triangle mesh parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_triangle_mesh_params_t {
		/// @brief The array of integer offsets into the per-vertex data arrays (P, and any of N, S, or uv that are present.) Required, unless exactly three vertices are specified.
		tpbrt_uint_array_t indices;
		/// @brief The vertex positions of the triangle mesh.
		tpbrt_point3_array_t p;
		/// @brief Per-vertex normals. If present, shading normals will be computed from these values.
		tpbrt_normal_array_t n;
		/// @brief Per-vertex tangents.
		tpbrt_vec3_array_t s;
		/// @brief Per-vertex texture coordinates.
		tpbrt_point2_array_t uv;
		/// @brief One index per face, for textures which store data per face (Ptex). Empty when not specified.
		tpbrt_uint_array_t face_indices;
	} tpbrt_shape_triangle_mesh_params_t;

	/**
	 * @brief Ply file mesh parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_ply_mesh_params_t {
		/// @brief File from which the PLY-format mesh is loaded. If the file name's extension is ".gz", the file will be decompressed from gzip format as it is read.
		tpbrt_string_t file_name;
		/// @brief Specifies a texture used to displace the vertices of the mesh. The mesh will be adaptively tessellated so that all edges are below a specified length.
		tpbrt_texture_handle_t displacement;
		/// @brief Maximum length (in world space) of an edge of a triangle mesh that is being displaced. Edges are recursively split until shorter than this length.
		tpbrt_float_t edge_length;
	} tpbrt_shape_ply_mesh_params_t;

	/**
	 * @brief Loop subdiv parameters.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_loop_subdiv_params_t {
		/// @brief Indices for the base mesh. Indexing is the same as for the triangle mesh primitive.
		tpbrt_uint_array_t indices;
		/// @brief Vertex positions for the base mesh. This is the same as for the triangle mesh primitive.
		tpbrt_point_array_t p;
		/// @brief The number of levels of refinement to compute in the subdivision algorithm.
		tpbrt_uint_t levels;
	} tpbrt_shape_loop_subdiv_params_t;

	/**
	 * @brief PBRT shape representation.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shape_t {
		/// @brief Handle to texture.
		tpbrt_texture_handle_t alpha;
		/// @brief Animated transform.
		tpbrt_transform_animated_t transform;
		/// @brief Material handle.
		tpbrt_material_handle_t material;
		/// @brief Area light handle, invalid for a shape which is not a light. pbrt-v4 ignores the area lights of shapes in
		/// objects and of shapes with the interface material, here they are kept.
		tpbrt_area_light_handle_t area_light;
		/// @brief Interior media handle.
		tpbrt_media_handle_t interior_media_handle;
		/// @brief Exterior media handle.
		tpbrt_media_handle_t exterior_media_handle;
		/// @brief Shape value type.
		tpbrt_shape_type_t type			 : 5;
		/// @brief If true, shape orientation is reversed (inside becomes outside).
		tpbrt_bool_t reverse_orientation : 1;

		/// @brief Value dependent on type value.
		union {
			/// @brief Bilinear mesh parameters.
			tpbrt_shape_bilinear_mesh_params_t bilinear_mesh;
			/// @brief Curve shape parameters.
			tpbrt_shape_curve_params_t curve;
			/// @brief Cylinder shape parameters.
			tpbrt_shape_cylinder_params_t cylinder;
			/// @brief Disk shape parameters.
			tpbrt_shape_disk_params_t disk;
			/// @brief Sphere shape parameters.
			tpbrt_shape_sphere_params_t sphere;
			/// @brief Triangle mesh parameters.
			tpbrt_shape_triangle_mesh_params_t triangle_mesh;
			/// @brief Ply mesh file parameters.
			tpbrt_shape_ply_mesh_params_t ply_mesh;
			/// @brief Loop subdiv parameters.
			tpbrt_shape_loop_subdiv_params_t loop_subdiv;
		} as;
	} tpbrt_shape_t;

	/**
	 * @brief List of shapes.
	 * @ingroup tinypbrt_c_shape
	 */
	typedef struct tpbrt_shapes_list_t {
		/// @brief Shapes list data.
		tpbrt_shape_t* shapes;
		/// @brief Number of shapes in list.
		tpbrt_size_t count;
	} tpbrt_shapes_list_t;

	/**
	 * @brief Returns the number of cubic Bezier segments of a curve, split the same way as pbrt-v4 does it.
	 * @param curve Curve parameters.
	 * @return (count - 1) / degree for the "bezier" basis, count - degree for "bspline", 0 for TPBRT_NULL or a number of
	 * control points the basis does not accept.
	 * @ingroup tinypbrt_c_shape
	 */
	TPBRT_API tpbrt_size_t tpbrt_shape_curve_segments_count(const tpbrt_shape_curve_params_t* curve);
	/**
	 * @brief Returns the control points of one segment of a curve as a cubic Bezier, the form pbrt-v4 renders: degree 2
	 * segments are elevated to degree 3 and uniform b-spline segments are converted to the Bezier basis. pbrt-v4 gives the
	 * segment the width lerp(segment / count, width0, width1) at its start and lerp((segment + 1) / count, ...) at its end
	 * and, for a ribbon, the normals n[segment] and n[segment + 1].
	 * @param curve Curve parameters.
	 * @param segment Index of the segment (less than tpbrt_shape_curve_segments_count()).
	 * @param out_points Output control points of the cubic Bezier.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INDEX_OUT_OF_RANGE).
	 * @ingroup tinypbrt_c_shape
	 */
	TPBRT_API tpbrt_result_t tpbrt_shape_curve_get_bezier_segment(const tpbrt_shape_curve_params_t* curve, tpbrt_size_t segment,
	  tpbrt_point3_t out_points[4]);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SHAPE_H_
