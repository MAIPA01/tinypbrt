#pragma once
#ifndef _TINYPBRT_TEXTURE_IMAGE_INTERNAL_H_
#define _TINYPBRT_TEXTURE_IMAGE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/error.h>
#include <tinypbrt/detail/image.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/scene.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup texture-image-private Texture images
	 * @ingroup tinypbrt-private
	 * @brief TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS and TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES: textures
	 * evaluated like pbrt-v4 does at the (u, v) of every pixel of an image.
	 */

	/**
	 * @brief Checks if the scene gets a TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension.
	 * @param settings Load settings.
	 * @return TPBRT_TRUE when image map textures or procedural textures become images.
	 * @ingroup texture-image-private
	 */
	static inline tpbrt_bool_t tpbrt_load_settings_wants_texture_images(const tpbrt_load_settings_t* const settings) {
		const tpbrt_uint_t mask =
		  (tpbrt_uint_t)(TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS | TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES);
		return (settings->flags & mask) != 0u ? TPBRT_TRUE : TPBRT_FALSE;
	}

	/**
	 * @brief Makes the images of the textures of the scene into a new TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension.
	 * Runs after tpbrt_scene_load_images() (image maps are sampled from the images extension).
	 * @param settings Load settings.
	 * @param scene Scene, owns the extension even when an error is returned.
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY, errors of reading
	 * spectrum files, TPBRT_ERROR_NONE).
	 * @ingroup texture-image-private
	 */
	tpbrt_error_t tpbrt_scene_make_texture_images(const tpbrt_load_settings_t* settings, tpbrt_scene_t* scene);

	/**
	 * @brief Frees the data of a texture images extension (not the extension structure itself).
	 * @param images Texture images extension.
	 * @ingroup texture-image-private
	 */
	void tpbrt_scene_texture_images_free(tpbrt_scene_texture_images_t* images);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_TEXTURE_IMAGE_INTERNAL_H_
