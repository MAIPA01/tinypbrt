#pragma once
#ifndef _TINYPBRT_SHAPE_INTERNAL_H_
#define _TINYPBRT_SHAPE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/shape.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup shape-private Shape
	 * @ingroup tinypbrt-private
	 */

#pragma region SHAPE

	/**
	 * @brief Returns shape type based on string value.
	 * @param type_str String which is convertible to shape type.
	 * @param type Output shape type value.
	 * @return Result code (most possible TPBRT_ERROR_INVALID_SHAPE_TYPE).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_type_from_string(tpbrt_string_t type_str, tpbrt_shape_type_t* type);

	/**
	 * @brief Returns shape curve basis based on string value.
	 * @param basis_str String which is convertible to shape curve basis.
	 * @param basis Output shape curve basis value.
	 * @return Result code (most possible TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_curve_basis_from_string(tpbrt_string_t basis_str, tpbrt_shape_curve_basis_t* basis);

	/**
	 * @brief Returns shape curve type based on string value.
	 * @param type_str String which is convertible to shape curve type.
	 * @param type Output shape curve type value.
	 * @return Result code (most possible TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_curve_type_from_string(tpbrt_string_t type_str, tpbrt_shape_curve_type_t* type);

	/**
	 * @brief Initializes shape. Handles of named textures (alpha, displacement) are invalid: the scene finds the textures,
	 * because they can be defined after the shape.
	 * @param type_str Shape type string.
	 * @param params Parameters list.
	 * @param transform Animated transform.
	 * @param material_handle Handle to material.
	 * @param area_light_handle Handle to area light.
	 * @param interior_media_handle Interior media handle.
	 * @param exterior_media_handle Exterior media handle.
	 * @param reverse_orientation Reverse shape orientation.
	 * @param shape Output shape data.
	 * @return Result code (most possible TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_INVALID_SHAPE_TYPE, TPBRT_ERROR_INVALID_SHAPE_CURVE_BASIS, TPBRT_ERROR_INVALID_SHAPE_CURVE_TYPE).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_init(tpbrt_string_t type_str, const tpbrt_params_list_t* params,
	  tpbrt_transform_animated_t transform, tpbrt_material_handle_t material_handle, tpbrt_area_light_handle_t area_light_handle,
	  tpbrt_media_handle_t interior_media_handle, tpbrt_media_handle_t exterior_media_handle, tpbrt_bool_t reverse_orientation,
	  tpbrt_shape_t* shape);
	/**
	 * @brief Frees all shape resources.
	 * @param shape Shape data containing resources to free.
	 * @ingroup shape-private
	 */
	void tpbrt_shape_free(tpbrt_shape_t* shape);
	/**
	 * @brief Frees the type dependent parameters of the shape (everything in shape->as), other values stay untouched.
	 * @param shape Shape data containing parameters to free.
	 * @ingroup shape-private
	 */
	void tpbrt_shape_free_params(tpbrt_shape_t* shape);
	/**
	 * @brief Makes a deep copy of the shape (arrays, strings and constant spectra are duplicated).
	 * @param dst Output shape (zeroed on error).
	 * @param src Shape to copy.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_copy(tpbrt_shape_t* dst, const tpbrt_shape_t* src);
	/**
	 * @brief Checks if pbrt-v4 makes the normals of the shape before its transform (sphere, cylinder, disk and curve) and
	 * flips them when the transform swaps handedness. The normals of meshes come from the transformed vertices or from
	 * their own normals, so a transform which swaps handedness does not flip them.
	 * @param type Shape type.
	 * @return TPBRT_TRUE if the normals are made before the transform else TPBRT_FALSE.
	 * @ingroup shape-private
	 */
	tpbrt_bool_t tpbrt_shape_has_object_normals(tpbrt_shape_type_t type);
	/**
	 * @brief Toggles reverse_orientation.
	 * @param shape Shape to change.
	 * @ingroup shape-private
	 */
	void tpbrt_shape_toggle_reverse_orientation(tpbrt_shape_t* shape);
	/**
	 * @brief Reverses the winding and the normals of a triangle mesh created with ReverseOrientation and clears its
	 * reverse_orientation (nothing for other shapes). A mesh without "uv" gets the default ones of its former corners.
	 * @param shape Shape to change.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_apply_reverse_orientation(tpbrt_shape_t* shape);
	/**
	 * @brief Applies a static transform to the vertices of a mesh shape (triangle mesh, bilinear mesh, loop subdivision
	 * surface): positions, normals (inverse transpose, not normalized) and tangents. When the transform
	 * swaps handedness, reverse_orientation is toggled and the normals are negated, so the final normals stay the same.
	 * @param shape Shape to change (other types are left untouched).
	 * @param transform Transform to apply.
	 * @return TPBRT_TRUE if the shape was changed, TPBRT_FALSE for other types or a degenerate transform.
	 * @ingroup shape-private
	 */
	tpbrt_bool_t tpbrt_shape_bake_transform(tpbrt_shape_t* shape, const tpbrt_mat4_t* transform);
	/**
	 * @brief Gives the normals of the vertices of a mesh or a curve unit length (nothing for other shapes). Normals of length 0
	 * stay.
	 * @param shape Shape to change.
	 * @ingroup shape-private
	 */
	void tpbrt_shape_normalize_normals(tpbrt_shape_t* shape);
	/**
	 * @brief Applies load settings to a just created shape (conversions to triangle meshes, reverse orientation).
	 * @param shape Shape to convert in place. On error the shape is unchanged and still owns its data.
	 * @param transform Transform of the shape.
	 * @param settings Load settings.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY,
	 * TPBRT_ERROR_INVALID_PARAM_VALUE, TPBRT_ERROR_INDEX_OUT_OF_RANGE).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_apply_load_settings(tpbrt_shape_t* shape, const tpbrt_mat4_t* transform,
	  const tpbrt_load_settings_t* settings);
	/**
	 * @brief Allocates arrays of a triangle mesh.
	 * @param mesh Output mesh (all arrays empty on error).
	 * @param vertices_count Number of vertices.
	 * @param triangles_count Number of triangles.
	 * @param with_normals TPBRT_TRUE to allocate normals.
	 * @param with_uvs TPBRT_TRUE to allocate texture coordinates.
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_triangle_mesh_alloc(tpbrt_shape_triangle_mesh_params_t* mesh, tpbrt_size_t vertices_count,
	  tpbrt_size_t triangles_count, tpbrt_bool_t with_normals, tpbrt_bool_t with_uvs);
	/**
	 * @brief Replaces the parameters of the shape with the triangle mesh (the shape takes ownership of the mesh arrays).
	 * @param shape Shape to change.
	 * @param mesh New triangle mesh.
	 * @ingroup shape-private
	 */
	void tpbrt_shape_replace_with_triangle_mesh(tpbrt_shape_t* shape, const tpbrt_shape_triangle_mesh_params_t* mesh);
	/**
	 * @brief Converts a curve to a triangle mesh: a strip for "ribbon" curves, a tube for "flat" and "cylinder" curves.
	 * @param shape Curve shape to convert in place (unchanged on error).
	 * @param settings Load settings (curve_segments, curve_width_segments).
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_convert_curve(tpbrt_shape_t* shape, const tpbrt_load_settings_t* settings);
	/**
	 * @brief Mirrors the object space data of a triangle or bilinear mesh over the x axis (x -> -x). Positions, normals and
	 * tangents are mirrored and the winding is reversed, so the geometric normal is the mirrored one. A mesh without "uv"
	 * gets the default ones of its former corners.
	 * @param shape Shape to change.
	 * @param out_mirrored TPBRT_TRUE if the data was mirrored, TPBRT_FALSE for shapes which have to get the mirror in their
	 * transform: the ones defined by parameters or by a file and the ones whose texture coordinates depend on the data
	 * (v of curves on its handedness, the default uv of loop subdivision surfaces on the winding).
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shape_mirror_x(tpbrt_shape_t* shape, tpbrt_bool_t* out_mirrored);

#pragma endregion

#pragma region SHAPES_LIST
	/**
	 * @brief Initializes shapes list.
	 * @param shapes_list Shapes list data.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shapes_list_init(tpbrt_shapes_list_t* shapes_list);
	/**
	 * @brief Adds shape to list.
	 * @param shapes_list Shapes list data.
	 * @param shape Shape to add.
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup shape-private
	 */
	tpbrt_result_t tpbrt_shapes_list_append(tpbrt_shapes_list_t* shapes_list, const tpbrt_shape_t* shape);
	/**
	 * @brief Shrinks list to minimal size.
	 * @param shapes_list Shapes list data.
	 * @ingroup shape-private
	 */
	void tpbrt_shapes_list_shrink_to_fit(tpbrt_shapes_list_t* shapes_list);
	/**
	 * @brief Frees shapes list.
	 * @param shapes_list Shapes list to free.
	 * @ingroup shape-private
	 */
	void tpbrt_shapes_list_free(tpbrt_shapes_list_t* shapes_list);

#pragma endregion

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_SHAPE_INTERNAL_H_
