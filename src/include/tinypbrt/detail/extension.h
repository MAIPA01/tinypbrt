#pragma once
#ifndef _TINYPBRT_EXTENSION_H_
#define _TINYPBRT_EXTENSION_H_

#include <tinypbrt/detail/fwd.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_extension Extension
	 * @ingroup tinypbrt_c
	 * @brief Additional scene data, kept in a chain like pNext in Vulkan, so new data never changes tpbrt_scene_t.
	 * @details Every extension starts with tpbrt_scene_extension_t. A program looks for the extensions it knows with
	 * tpbrt_scene_find_extension() and casts the result to the structure of the type, e.g. tpbrt_scene_images_t for
	 * TPBRT_SCENE_EXTENSION_TYPE_IMAGES. A program built against an older header does not look for newer types; a newer
	 * program gets TPBRT_NULL from an older library. When an extension structure grows, fields are only appended and
	 * TPBRT_SCENE_EXTENSION_HAS() tells if the library that wrote it knows a field. Extensions are owned by the scene and
	 * freed by tpbrt_scene_free().
	 */

	/**
	 * @brief Type of scene extension.
	 * @ingroup tinypbrt_c_extension
	 */
	typedef enum tpbrt_scene_extension_type_t {
		/// @brief Not an extension (never in the chain).
		TPBRT_SCENE_EXTENSION_TYPE_NONE			  = 0,
		/// @brief Images read with TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES (tpbrt_scene_images_t).
		TPBRT_SCENE_EXTENSION_TYPE_IMAGES		  = 1,
		/// @brief Images of textures made with TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS and
		/// TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES (tpbrt_scene_texture_images_t).
		TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES = 2,
		/// @brief Lowest value.
		TPBRT_SCENE_EXTENSION_TYPE_MIN_NUM		  = TPBRT_SCENE_EXTENSION_TYPE_NONE,
		/// @brief Highest value.
		TPBRT_SCENE_EXTENSION_TYPE_MAX_NUM		  = TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES,
		/// @brief Keeps the enumeration a signed 32-bit integer: every int value is a value of the enumeration in C++ too
		/// (a newer library can add extensions).
		TPBRT_SCENE_EXTENSION_TYPE_MIN_ENUM		  = -0x7FFFFFFF - 1,
		/// @brief Keeps the enumeration 32 bits wide.
		TPBRT_SCENE_EXTENSION_TYPE_MAX_ENUM		  = 0x7FFFFFFF,
	} tpbrt_scene_extension_type_t;

	/**
	 * @brief Header every scene extension starts with.
	 * @ingroup tinypbrt_c_extension
	 */
	typedef struct tpbrt_scene_extension_t {
		/// @brief tpbrt_scene_extension_type_t value.
		tpbrt_scene_extension_type_t type;
		/// @brief Size in bytes of the whole extension structure written by the library (header included).
		tpbrt_uint_t size;
		/// @brief Next extension of the scene, TPBRT_NULL at the end.
		const struct tpbrt_scene_extension_t* next;
	} tpbrt_scene_extension_t;

/**
 * @brief Checks if the extension written by the library has the field (fields are only ever appended).
 * @param extension Pointer to an extension structure (it starts with a tpbrt_scene_extension_t named header).
 * @param type Type of the extension structure.
 * @param field Name of the field.
 * @ingroup tinypbrt_c_extension
 */
#define TPBRT_SCENE_EXTENSION_HAS(extension, type, field)                                         \
	((tpbrt_size_t)(extension)->header.size >= offsetof(type, field) + sizeof(((type*)0)->field))

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_EXTENSION_H_
