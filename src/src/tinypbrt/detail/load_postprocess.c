#include <tinypbrt/pch.h>

#include <tinypbrt/detail/load_options_internal.h>

#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/object_instance_internal.h>
#include <tinypbrt/detail/object_internal.h>
#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/shape_internal.h>
#include <tinypbrt/detail/texture.h>

// Load options applied to the whole scene after the last directive (they need instances and the final transforms).

#pragma region CONVERT_TO_RHS

// pbrt-v4 is left-handed: its camera looks along +z with x to the right. Mirroring the whole world over the x-axis
// (S = diag(-1, 1, 1)) and the camera with it keeps every image the same, and the mirrored world viewed by a right-handed
// camera (x right, y up, looking along -z: F = diag(1, 1, -1) in camera space) is the right-handed version of the scene.
// world' = S * world, so a transform M becomes S * M. Triangle and bilinear meshes are mirrored in their own data as well,
// then S * M * S keeps the handedness of their transform (no negative determinant, winding gives outward normals).

/**
 * @brief How a transform changes.
 * @ingroup load-options-private
 */
typedef enum tpbrt_rhs_mode_t {
	/// @brief S * M: everything placed in the mirrored world (lights, media, textures, shapes other than meshes, PLY meshes).
	TPBRT_RHS_MODE_WORLD  = 0,
	/// @brief S * M * S: meshes whose data is mirrored too, object instances.
	TPBRT_RHS_MODE_MIRROR = 1,
	/// @brief S * M * F: camera to world of a camera looking along -z.
	TPBRT_RHS_MODE_CAMERA = 2,
} tpbrt_rhs_mode_t;

/**
 * @brief Negates a matrix element (without producing -0).
 * @ingroup load-options-private
 */
static tpbrt_float_t tpbrt_rhs_negate(const tpbrt_float_t value) { return value == 0.0f ? 0.0f : -value; }

/**
 * @brief Appends the changed version of a transform and replaces the handle with it (invalid handles are kept).
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_rhs_handle(tpbrt_transforms_list_builder_t* const builder, tpbrt_transform_handle_t* const handle,
  const tpbrt_rhs_mode_t mode) {
		if (handle->transform_idx == TPBRT_TRANSFORM_IDX_INVALID) { return TPBRT_SUCCESS; }

	const tpbrt_mat4_t* source = TPBRT_NULL;
	const tpbrt_result_t res   = tpbrt_transforms_list_get(builder->list, *handle, &source);
		if (res != TPBRT_SUCCESS) { return res; }

	// S * M negates the first row, M * S the first column, M * F the third column
	tpbrt_mat4_t m = *source;
		for (tpbrt_size_t c = 0u; c < 4u; ++c) { m.rows[0].v[c] = tpbrt_rhs_negate(m.rows[0].v[c]); }
		if (mode != TPBRT_RHS_MODE_WORLD) {
			const tpbrt_size_t column = mode == TPBRT_RHS_MODE_MIRROR ? 0u : 2u;
				for (tpbrt_size_t r = 0u; r < 4u; ++r) { m.rows[r].v[column] = tpbrt_rhs_negate(m.rows[r].v[column]); }
		}
	return tpbrt_transforms_list_builder_append(builder, &m, handle);
}

/**
 * @brief Changes both matrices of an animated transform.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_rhs_animated(tpbrt_transforms_list_builder_t* const builder,
  tpbrt_transform_animated_t* const transform, const tpbrt_rhs_mode_t mode) {
	const tpbrt_bool_t same =
	  transform->start_transform.transform_idx == transform->end_transform.transform_idx ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_result_t res = tpbrt_rhs_handle(builder, &transform->start_transform, mode);
		if (res != TPBRT_SUCCESS) { return res; }
		if (same == TPBRT_TRUE) {
			transform->end_transform = transform->start_transform;
			return TPBRT_SUCCESS;
		}
	return tpbrt_rhs_handle(builder, &transform->end_transform, mode);
}

/**
 * @brief Mirrors shapes: data and S * M * S when the data can be mirrored, otherwise S * M.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_rhs_shapes(tpbrt_transforms_list_builder_t* const builder, const tpbrt_shapes_list_t* const shapes) {
		for (tpbrt_size_t i = 0u; i < shapes->count; ++i) {
			tpbrt_shape_t* const shape = &shapes->shapes[i];
			tpbrt_bool_t mirrored	   = TPBRT_FALSE;
			tpbrt_result_t res		   = tpbrt_shape_mirror_x(shape, &mirrored);
				if (res != TPBRT_SUCCESS) { return res; }
			const tpbrt_rhs_mode_t mode = mirrored == TPBRT_TRUE ? TPBRT_RHS_MODE_MIRROR : TPBRT_RHS_MODE_WORLD;
				// S swaps the handedness of the transform, without the toggle the normals would be flipped
				if (mode == TPBRT_RHS_MODE_WORLD && tpbrt_shape_has_object_normals(shape->type) == TPBRT_TRUE) {
					tpbrt_shape_toggle_reverse_orientation(shape);
				}
			res = tpbrt_rhs_animated(builder, &shape->transform, mode);
				if (res != TPBRT_SUCCESS) { return res; }
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Returns the render from texture transform of a texture class (TPBRT_NULL when the class has none).
 * @ingroup load-options-private
 */
static tpbrt_transform_handle_t* tpbrt_rhs_texture_class_transform(tpbrt_texture_t* const texture) {
		switch (texture->tex_class) {
		case TPBRT_TEXTURE_CLASS_CHECKERBOARD:	return &texture->as.checkerboard.transform;
		case TPBRT_TEXTURE_CLASS_DIRECTION_MIX: return &texture->as.direction_mix.transform;
		case TPBRT_TEXTURE_CLASS_FBM:			return &texture->as.fbm.transform;
		case TPBRT_TEXTURE_CLASS_MARBLE:		return &texture->as.marble.transform;
		case TPBRT_TEXTURE_CLASS_WINDY:			return &texture->as.windy.transform;
		case TPBRT_TEXTURE_CLASS_WRINKLED:		return &texture->as.wrinkled.transform;
		default:								return TPBRT_NULL;
		}
}

/**
 * @brief Returns the render from texture transform of a texture mapping (TPBRT_NULL for the uv mapping).
 * @ingroup load-options-private
 */
static tpbrt_transform_handle_t* tpbrt_rhs_texture_mapping_transform(tpbrt_texture_t* const texture) {
		switch (texture->mapping) {
		case TPBRT_TEXTURE_MAPPING_SPHERICAL:	return &texture->mapping_as.spherical.transform;
		case TPBRT_TEXTURE_MAPPING_CYLINDRICAL: return &texture->mapping_as.cylindrical.transform;
		case TPBRT_TEXTURE_MAPPING_PLANAR:		return &texture->mapping_as.planar.transform;
		default:								return TPBRT_NULL;
		}
}

/**
 * @brief Mirrors the render from texture transforms of a texture (texture space itself stays as it is).
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_rhs_texture(tpbrt_transforms_list_builder_t* const builder, tpbrt_texture_t* const texture) {
	tpbrt_transform_handle_t* const mapping = tpbrt_rhs_texture_mapping_transform(texture);
	tpbrt_transform_handle_t* const klass	= tpbrt_rhs_texture_class_transform(texture);
	tpbrt_result_t res						= TPBRT_SUCCESS;
		if (mapping != TPBRT_NULL) { res = tpbrt_rhs_handle(builder, mapping, TPBRT_RHS_MODE_WORLD); }
		if (res == TPBRT_SUCCESS && klass != TPBRT_NULL) { res = tpbrt_rhs_handle(builder, klass, TPBRT_RHS_MODE_WORLD); }
	return res;
}

/**
 * @brief Converts the whole scene to a right-handed coordinate system.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_convert_to_rhs(tpbrt_transforms_list_builder_t* const builder,
  tpbrt_scene_t* const scene) {
	tpbrt_result_t res = tpbrt_rhs_handle(builder, &scene->camera.transform.start_transform, TPBRT_RHS_MODE_CAMERA);
		if (res == TPBRT_SUCCESS) {
			res = tpbrt_rhs_handle(builder, &scene->camera.transform.end_transform, TPBRT_RHS_MODE_CAMERA);
		}
		if (res == TPBRT_SUCCESS) { res = tpbrt_rhs_shapes(builder, &scene->shapes); }
		for (tpbrt_size_t i = 0u; i < scene->objects.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_rhs_shapes(builder, &scene->objects.objects[i].children);
		}
		// instance * object shape: S * I * S * S * M * S = S * I * M * S (the same for shapes with S * M)
		for (tpbrt_size_t i = 0u; i < scene->instances.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_rhs_animated(builder, &scene->instances.instances[i].transform, TPBRT_RHS_MODE_MIRROR);
		}
		for (tpbrt_size_t i = 0u; i < scene->lights.lights_sources.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_rhs_handle(builder, &scene->lights.lights_sources.lights[i].transform, TPBRT_RHS_MODE_WORLD);
		}
		for (tpbrt_size_t i = 0u; i < scene->medias.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_rhs_handle(builder, &scene->medias.medias[i].transform, TPBRT_RHS_MODE_WORLD);
		}
		for (tpbrt_size_t i = 0u; i < scene->textures.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_rhs_texture(builder, &scene->textures.textures[i]);
		}
	return res;
}

#pragma endregion

#pragma region FLATTEN_INSTANCES

/**
 * @brief Reads an animated transform (copies, the list can grow while new matrices are appended).
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_get_animated(const tpbrt_transforms_list_t* const list,
  const tpbrt_transform_animated_t transform, tpbrt_mat4_animated_t* const out) {
	const tpbrt_mat4_t* start = TPBRT_NULL;
	const tpbrt_mat4_t* end	  = TPBRT_NULL;
	tpbrt_result_t res		  = tpbrt_transforms_list_get(list, transform.start_transform, &start);
		if (res == TPBRT_SUCCESS) { res = tpbrt_transforms_list_get(list, transform.end_transform, &end); }
		if (res != TPBRT_SUCCESS) { return res; }
	out->start = *start;
	out->end   = *end;
	return TPBRT_SUCCESS;
}

/**
 * @brief Transform of a shape of an instance: instance transform * shape transform, separately for the start and the end
 * time (exact at both ends of the shutter interval).
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_compose(tpbrt_transforms_list_builder_t* const builder,
  const tpbrt_transform_animated_t instance, const tpbrt_transform_animated_t shape, tpbrt_transform_animated_t* const out) {
	tpbrt_mat4_animated_t a;
	tpbrt_mat4_animated_t b;
	tpbrt_result_t res = tpbrt_postprocess_get_animated(builder->list, instance, &a);
		if (res == TPBRT_SUCCESS) { res = tpbrt_postprocess_get_animated(builder->list, shape, &b); }
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_mat4_animated_t product;
	tpbrt_mat4_multiply(&product.start, &a.start, &b.start);
	tpbrt_mat4_multiply(&product.end, &a.end, &b.end);
	return tpbrt_transforms_list_builder_append_animated(builder, &product, out);
}

/**
 * @brief Moves or copies one shape of an object to the scene shapes with the instance transform applied.
 * @param builder Transforms list builder.
 * @param instance_transform Transform of the instance.
 * @param mirrored TPBRT_TRUE if the transform of the instance swaps handedness.
 * @param child Shape of the object.
 * @param move TPBRT_TRUE for the last instance of the object: the shape is moved, otherwise copied.
 * @param shapes Scene shapes list.
 * @return Result code.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_flatten_child(tpbrt_transforms_list_builder_t* const builder,
  const tpbrt_transform_animated_t instance_transform, const tpbrt_bool_t mirrored, tpbrt_shape_t* const child,
  const tpbrt_bool_t move, tpbrt_shapes_list_t* const shapes) {
	tpbrt_transform_animated_t transform;
	tpbrt_result_t res = tpbrt_postprocess_compose(builder, instance_transform, child->transform, &transform);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_shape_t shape;
		if (move == TPBRT_TRUE) {
			shape = *child;
			// the child gives its data away and is left as a shape without memory
			tpbrt_memory_zero(child, sizeof(*child));
			child->type = TPBRT_SHAPE_TYPE_SPHERE;
		}
		else {
			res = tpbrt_shape_copy(&shape, child);
				if (res != TPBRT_SUCCESS) { return res; }
		}

		// the transform of an instance does not flip the normals of its shapes
		if (mirrored == TPBRT_TRUE && tpbrt_shape_has_object_normals(shape.type) == TPBRT_TRUE) {
			tpbrt_shape_toggle_reverse_orientation(&shape);
		}
	shape.transform = transform;
	res				= tpbrt_shapes_list_append(shapes, &shape);
		if (res != TPBRT_SUCCESS) { tpbrt_shape_free(&shape); }
	return res;
}

/**
 * @brief Replaces object instances with copies of the object shapes in the scene shapes list. The last instance of every
 * object takes the shapes of the object instead of copying them, so an object used once costs no copy.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_flatten_instances(tpbrt_transforms_list_builder_t* const builder,
  tpbrt_scene_t* const scene) {
	tpbrt_objects_list_t* const objects		   = &scene->objects;
	tpbrt_objects_instances_list_t* const list = &scene->instances;

	tpbrt_size_t* const remaining = objects->count > 0u ? tpbrt_calloc(objects->count, sizeof(tpbrt_size_t)) : TPBRT_NULL;
		if (objects->count > 0u && remaining == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
		for (tpbrt_size_t i = 0u; i < list->count; ++i) {
			const tpbrt_object_idx_t idx = list->instances[i].object.object_idx;
				if (idx < objects->count) { ++remaining[idx]; }
		}

	tpbrt_result_t res = TPBRT_SUCCESS;
		for (tpbrt_size_t i = 0u; i < list->count && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_object_instance_t* const instance = &list->instances[i];
				if (instance->object.object_idx >= objects->count) { continue; }

			const tpbrt_object_t* const object = &objects->objects[instance->object.object_idx];
			const tpbrt_bool_t last			   = --remaining[instance->object.object_idx] == 0u ? TPBRT_TRUE : TPBRT_FALSE;

			const tpbrt_mat4_t* transform	   = TPBRT_NULL;
			res = tpbrt_transforms_list_get(builder->list, instance->transform.start_transform, &transform);
				if (res != TPBRT_SUCCESS) { break; }
			const tpbrt_bool_t mirrored = tpbrt_mat4_swaps_handedness(transform);

				for (tpbrt_size_t c = 0u; c < object->children.count && res == TPBRT_SUCCESS; ++c) {
					res = tpbrt_postprocess_flatten_child(builder, instance->transform, mirrored, &object->children.shapes[c],
					  last, &scene->shapes);
				}
		}

	tpbrt_free(remaining);
		if (res != TPBRT_SUCCESS) { return res; }

	// everything is in the shapes list now
	tpbrt_objects_instances_list_free(list);
	tpbrt_objects_list_free(objects);
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region BAKE_TRANSFORMS

/**
 * @brief Bakes the transform of a mesh shape into its vertices when it is not animated and replaces it with identity.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_bake(const tpbrt_transforms_list_builder_t* const builder,
  const tpbrt_transform_animated_t identity, tpbrt_shape_t* const shape) {
		// animated: the shape would need a different position for every time
		if (shape->transform.start_transform.transform_idx != shape->transform.end_transform.transform_idx) {
			return TPBRT_SUCCESS;
		}
		if (shape->transform.start_transform.transform_idx == identity.start_transform.transform_idx) { return TPBRT_SUCCESS; }

	const tpbrt_mat4_t* matrix = TPBRT_NULL;
	const tpbrt_result_t res   = tpbrt_transforms_list_get(builder->list, shape->transform.start_transform, &matrix);
		if (res != TPBRT_SUCCESS) { return res; }

	const tpbrt_mat4_t transform = *matrix;
		if (tpbrt_shape_bake_transform(shape, &transform) == TPBRT_TRUE) { shape->transform = identity; }
	return TPBRT_SUCCESS;
}

#pragma endregion

/**
 * @brief Applies baking, reverse orientation and the normalization of normals to every shape of the list.
 * @ingroup load-options-private
 */
static tpbrt_result_t tpbrt_postprocess_shapes(const tpbrt_load_settings_t* const settings,
  const tpbrt_transforms_list_builder_t* const builder, const tpbrt_transform_animated_t identity,
  const tpbrt_shapes_list_t* const shapes) {
	const tpbrt_bool_t bake		 = tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS);
	const tpbrt_bool_t reverse	 = tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION);
	const tpbrt_bool_t normalize = tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS);

		for (tpbrt_size_t i = 0u; i < shapes->count; ++i) {
				if (bake == TPBRT_TRUE) {
					const tpbrt_result_t res = tpbrt_postprocess_bake(builder, identity, &shapes->shapes[i]);
						if (res != TPBRT_SUCCESS) { return res; }
				}
				if (reverse == TPBRT_TRUE) {
					const tpbrt_result_t res = tpbrt_shape_apply_reverse_orientation(&shapes->shapes[i]);
						if (res != TPBRT_SUCCESS) { return res; }
				}
				if (normalize == TPBRT_TRUE) { tpbrt_shape_normalize_normals(&shapes->shapes[i]); }
		}
	return TPBRT_SUCCESS;
}

tpbrt_result_t tpbrt_load_settings_apply_to_scene(const tpbrt_load_settings_t* const settings,
  tpbrt_transforms_list_builder_t* const transforms_list_builder, tpbrt_scene_t* const scene) {
		if (settings == TPBRT_NULL || transforms_list_builder == TPBRT_NULL || scene == TPBRT_NULL) {
			return TPBRT_ERROR_INVALID_POINTER;
		}

	tpbrt_result_t res;
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS) == TPBRT_TRUE) {
			res = tpbrt_postprocess_convert_to_rhs(transforms_list_builder, scene);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES) == TPBRT_TRUE) {
			res = tpbrt_postprocess_flatten_instances(transforms_list_builder, scene);
				if (res != TPBRT_SUCCESS) { return res; }
		}

		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS) == TPBRT_FALSE &&
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION) == TPBRT_FALSE &&
			tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS) == TPBRT_FALSE) {
			return TPBRT_SUCCESS;
		}

	// baked shapes share one identity matrix (deduplicated by the builder)
	tpbrt_mat4_animated_t identity_matrix;
	tpbrt_mat4_identity(&identity_matrix.start);
	tpbrt_mat4_identity(&identity_matrix.end);
	tpbrt_transform_animated_t identity;
		if (tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS) == TPBRT_TRUE) {
			res = tpbrt_transforms_list_builder_append_animated(transforms_list_builder, &identity_matrix, &identity);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		else {
			identity = (tpbrt_transform_animated_t) { .start_transform = TPBRT_TRANSFORM_HANDLE_INVALID_INIT,
				.end_transform										   = TPBRT_TRANSFORM_HANDLE_INVALID_INIT };
		}

	res = tpbrt_postprocess_shapes(settings, transforms_list_builder, identity, &scene->shapes);
		// shapes of objects (not flattened): only the transform inside the object is baked, instances keep theirs
		for (tpbrt_size_t i = 0u; i < scene->objects.count && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_postprocess_shapes(settings, transforms_list_builder, identity, &scene->objects.objects[i].children);
		}
	return res;
}
