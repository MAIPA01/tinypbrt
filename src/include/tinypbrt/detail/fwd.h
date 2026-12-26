#pragma once
#ifndef _TINYPBRT_FWD_H_
#define _TINYPBRT_FWD_H_

#include <tinypbrt/detail/export.h>
#include <tinypbrt/detail/version.h>

#include <stddef.h>
#include <stdint.h>

/**
 *	@brief Declares array of type.
 *	@ingroup tinypbrt_c_common
 */
#define TPBRT_DECLARE_ARRAY(type)           \
	typedef struct tpbrt_##type##_array_t { \
		tpbrt_##type##_t* data;             \
		tpbrt_size_t count;                 \
	} tpbrt_##type##_array_t

#ifdef __cplusplus
extern "C" {
#endif

#pragma region COMMON_DEFINES
/**
 * @brief NULL value.
 * @ingroup tinypbrt_c
 */
#define TPBRT_NULL NULL

/**
 * @brief False value.
 * @ingroup tinypbrt_c
 */
#define TPBRT_FALSE 0
/**
 * @brief True value.
 * @ingroup tinypbrt_c
 */
#define TPBRT_TRUE 1

/**
 * @brief Anonymous union holding anonymous structs (`TPBRT_ANONYMOUS_UNION { struct { float x, y; }; float v[2]; }`).
 * Standard in C11, but anonymous structs are an extension in ISO C++: `__extension__` silences -Wpedantic
 * for GCC/Clang when the headers are included from C++ (the C++ wrapper or user code built with -Wpedantic).
 * @ingroup tinypbrt_c
 */
#if defined(__GNUC__) || defined(__clang__)
#define TPBRT_ANONYMOUS_UNION __extension__ union
#else
#define TPBRT_ANONYMOUS_UNION union
#endif

#pragma endregion

#pragma region COMMON
	/**
	 * @brief Char type.
	 * @ingroup tinypbrt_c_common
	 */
	typedef char tpbrt_char_t;
	/**
	 * @brief Unsigned char type.
	 * @ingroup tinypbrt_c_common
	 */
	typedef unsigned char tpbrt_uchar_t;

	/**
	 * @brief Bool type.
	 * @ingroup tinypbrt_c_common
	 */
	typedef uint8_t tpbrt_bool_t;

	/**
	 * @brief Byte type.
	 * @ingroup tinypbrt_c_common
	 */
	typedef uint8_t tpbrt_byte_t;

	typedef struct tpbrt_string_t tpbrt_string_t;

	typedef struct tpbrt_string_array_t tpbrt_string_array_t;
#pragma endregion

#pragma region MATH
	/**
	 * @brief Short type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef int16_t tpbrt_short_t;
	/**
	 * @brief Unsigned short type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef uint16_t tpbrt_ushort_t;
	/**
	 * @brief Int type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef int32_t tpbrt_int_t;
	/**
	 * @brief Unsigned int type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef uint32_t tpbrt_uint_t;
	/**
	 * @brief Float type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef float tpbrt_float_t;
	/**
	 * @brief Double type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef double tpbrt_double_t;
	/**
	 * @brief Size type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef size_t tpbrt_size_t;
	/**
	 * @brief Long type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef long tpbrt_long_t;
	/**
	 * @brief Unsigned long type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef unsigned long tpbrt_ulong_t;
	/**
	 * @brief Long long type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef int64_t tpbrt_longlong_t;
	/**
	 * @brief Unsigned long long type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef uint64_t tpbrt_ulonglong_t;

	/**
	 * @brief Index type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_uint_t tpbrt_idx_t;
/**
 * @brief Invalid index.
 * @ingroup tinypbrt_c_math
 */
#define TPBRT_IDX_INVALID (~(tpbrt_idx_t)0)

	typedef struct tpbrt_opt_float_t tpbrt_opt_float_t;


	typedef struct tpbrt_bool_array_t tpbrt_bool_array_t;

	typedef struct tpbrt_int_array_t tpbrt_int_array_t;

	typedef struct tpbrt_uint_array_t tpbrt_uint_array_t;

	typedef struct tpbrt_float_array_t tpbrt_float_array_t;


	typedef struct tpbrt_vec2_t tpbrt_vec2_t;
	/**
	 * @brief 2 component point.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec2_t tpbrt_point2_t;


	typedef struct tpbrt_vec3_t tpbrt_vec3_t;
	/**
	 * @brief Vector.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_t tpbrt_vec_t;
	/**
	 * @brief 3 component point.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_t tpbrt_point3_t;
	/**
	 * @brief Point.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_point3_t tpbrt_point_t;
	/**
	 * @brief 3 component normal.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_t tpbrt_normal3_t;
	/**
	 * @brief Normal.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_normal3_t tpbrt_normal_t;


	typedef struct tpbrt_vec4_t tpbrt_vec4_t;


	typedef struct tpbrt_vec2_array_t tpbrt_vec2_array_t;
	/**
	 * @brief Array of 2 component points.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec2_array_t tpbrt_point2_array_t;


	typedef struct tpbrt_vec3_array_t tpbrt_vec3_array_t;
	/**
	 * @brief Array of vectors.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_array_t tpbrt_vec_array_t;
	/**
	 * @brief Array of 3 component points.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_array_t tpbrt_point3_array_t;
	/**
	 * @brief Array of points.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_point3_array_t tpbrt_point_array_t;
	/**
	 * @brief Array of 3 component normals.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec3_array_t tpbrt_normal3_array_t;
	/**
	 * @brief Array of normals.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_normal3_array_t tpbrt_normal_array_t;

	/**
	 * @brief 4 by 4 matrix row type.
	 * @ingroup tinypbrt_c_math
	 */
	typedef tpbrt_vec4_t tpbrt_mat4_row_t;

	typedef struct tpbrt_mat4_t tpbrt_mat4_t;

	typedef struct tpbrt_mat4_animated_t tpbrt_mat4_animated_t;
#pragma endregion

#pragma region TRANSFORM
	/**
	 * @brief Transform index.
	 * @ingroup tinypbrt_c_transform
	 */
	typedef tpbrt_idx_t tpbrt_transform_idx_t;
/**
 * @brief Invalid transform index.
 * @ingroup tinypbrt_c_transform
 */
#define TPBRT_TRANSFORM_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_transform_handle_t tpbrt_transform_handle_t;

	typedef struct tpbrt_transform_animated_t tpbrt_transform_animated_t;

	typedef struct tpbrt_transforms_list_t tpbrt_transforms_list_t;
#pragma endregion

#pragma region TEXTURE
	/**
	 * @brief Texture index type.
	 * @ingroup tinypbrt_c_texture
	 */
	typedef tpbrt_idx_t tpbrt_texture_idx_t;
/**
 * @brief Invalid texture index.
 * @ingroup tinypbrt_c_texture
 */
#define TPBRT_TEXTURE_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_texture_handle_t tpbrt_texture_handle_t;

	typedef struct tpbrt_texture_t tpbrt_texture_t;

	typedef struct tpbrt_textures_list_t tpbrt_textures_list_t;
#pragma endregion

#pragma region SHAPE
	typedef struct tpbrt_shape_t tpbrt_shape_t;

	typedef struct tpbrt_shapes_list_t tpbrt_shapes_list_t;
#pragma endregion

#pragma region SCENE
	typedef struct tpbrt_scene_t tpbrt_scene_t;

	/**
	 * @brief Private data of a scene (defined only inside the library).
	 * @ingroup tinypbrt_c_scene
	 */
	typedef struct tpbrt_scene_internal_t tpbrt_scene_internal_t;
#pragma endregion

#pragma region LOAD_OPTIONS
	typedef struct tpbrt_load_options_t tpbrt_load_options_t;
#pragma endregion

#pragma region SAMPLER
	typedef struct tpbrt_sampler_t tpbrt_sampler_t;
#pragma endregion

#pragma region OPTIONS
	typedef struct tpbrt_options_t tpbrt_options_t;
#pragma endregion

#pragma region OBJECT
	/**
	 * @brief Object index type.
	 * @ingroup tinypbrt_c_object
	 */
	typedef tpbrt_idx_t tpbrt_object_idx_t;
/**
 * @brief Invalid object index.
 * @ingroup tinypbrt_c_object
 */
#define TPBRT_OBJECT_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_object_handle_t tpbrt_object_handle_t;

	typedef struct tpbrt_object_t tpbrt_object_t;

	typedef struct tpbrt_objects_list_t tpbrt_objects_list_t;
#pragma endregion

#pragma region OBJECT_INSTANCE
	typedef struct tpbrt_object_instance_t tpbrt_object_instance_t;

	typedef struct tpbrt_objects_instances_list_t tpbrt_objects_instances_list_t;
#pragma endregion

#pragma region MEDIA
	/**
	 * @brief Media index type.
	 * @ingroup tinypbrt_c_media
	 */
	typedef tpbrt_idx_t tpbrt_media_idx_t;
/**
 * @brief Invalid media index.
 * @ingroup tinypbrt_c_media
 */
#define TPBRT_MEDIA_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_media_handle_t tpbrt_media_handle_t;

	typedef struct tpbrt_media_t tpbrt_media_t;

	typedef struct tpbrt_medias_list_t tpbrt_medias_list_t;
#pragma endregion

#pragma region MATERIAL
	/**
	 * @brief Material index type.
	 * @ingroup tinypbrt_c_material
	 */
	typedef tpbrt_idx_t tpbrt_material_idx_t;
/**
 * @brief Invalid material index.
 * @ingroup tinypbrt_c_material
 */
#define TPBRT_MATERIAL_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_material_handle_t tpbrt_material_handle_t;

	typedef struct tpbrt_material_t tpbrt_material_t;

	typedef struct tpbrt_materials_list_t tpbrt_materials_list_t;
#pragma endregion

#pragma region LIGHT
	typedef struct tpbrt_light_source_t tpbrt_light_source_t;

	typedef struct tpbrt_lights_sources_list_t tpbrt_lights_sources_list_t;

	/**
	 * @brief Area light index type.
	 * @ingroup tinypbrt_c_light
	 */
	typedef tpbrt_idx_t tpbrt_area_light_idx_t;
/**
 * @brief Invalid area light index.
 * @ingroup tinypbrt_c_light
 */
#define TPBRT_AREA_LIGHT_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_area_light_handle_t tpbrt_area_light_handle_t;

	typedef struct tpbrt_area_light_t tpbrt_area_light_t;

	typedef struct tpbrt_area_lights_list_t tpbrt_area_lights_list_t;

	typedef struct tpbrt_lights_list_t tpbrt_lights_list_t;
#pragma endregion

#pragma region INTEGRATOR
	typedef struct tpbrt_integrator_t tpbrt_integrator_t;
#pragma endregion

#pragma region FILTER
	typedef struct tpbrt_filter_t tpbrt_filter_t;
#pragma endregion

#pragma region FILM
	typedef struct tpbrt_film_t tpbrt_film_t;
#pragma endregion

#pragma region COLOR
	typedef struct tpbrt_wavelength_t tpbrt_wavelength_t;

	typedef struct tpbrt_wavelength_array_t tpbrt_wavelength_array_t;

	/**
	 * @brief Blackbody temperature type.
	 * @ingroup tinypbrt_c_color
	 */
	typedef tpbrt_float_t tpbrt_blackbody_t;

	/**
	 * @brief RGB type.
	 * @ingroup tinypbrt_c_color
	 */
	typedef tpbrt_vec3_t tpbrt_rgb_t;
	/**
	 * @brief Array of rgb type.
	 * @ingroup tinypbrt_c_color
	 */
	typedef tpbrt_vec3_array_t tpbrt_rgb_array_t;

	typedef struct tpbrt_spectrum_t tpbrt_spectrum_t;
#pragma endregion

#pragma region CAMERA
	typedef struct tpbrt_camera_t tpbrt_camera_t;
#pragma endregion

#pragma region ACCELERATOR
	typedef struct tpbrt_accelerator_t tpbrt_accelerator_t;
#pragma endregion

#pragma region EXTENSION
	typedef struct tpbrt_scene_extension_t tpbrt_scene_extension_t;
#pragma endregion

#pragma region IMAGE
	/**
	 * @brief Image index type.
	 * @ingroup tinypbrt_c_image
	 */
	typedef tpbrt_idx_t tpbrt_image_idx_t;
/**
 * @brief Image index of an object without an image.
 * @ingroup tinypbrt_c_image
 */
#define TPBRT_IMAGE_IDX_INVALID TPBRT_IDX_INVALID

	typedef struct tpbrt_image_handle_t tpbrt_image_handle_t;

	typedef struct tpbrt_image_t tpbrt_image_t;

	typedef struct tpbrt_scene_images_t tpbrt_scene_images_t;

	typedef struct tpbrt_texture_image_handle_t tpbrt_texture_image_handle_t;

	typedef struct tpbrt_scene_texture_images_t tpbrt_scene_texture_images_t;
#pragma endregion

#pragma region LOAD_OPTIONS
	/**
	 * @brief Combination of tpbrt_load_option_flag_t values.
	 * @ingroup tinypbrt_c_load_options
	 */
	typedef tpbrt_uint_t tpbrt_load_option_flags_t;

	typedef struct tpbrt_allocator_t tpbrt_allocator_t;

	typedef struct tpbrt_load_options_t tpbrt_load_options_t;
#pragma endregion

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_FWD_H_
