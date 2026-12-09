#pragma once
#ifndef _TINYPBRT_IMAGE_INTERNAL_H_
#define _TINYPBRT_IMAGE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/error.h>
#include <tinypbrt/detail/image.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/texture.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup image-private Image
	 * @ingroup tinypbrt-private
	 * @brief TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES and TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR. Decoders: PFM
	 * (always built in), EXR (tinyexr) and everything else (stb_image) when built with TINYPBRT_ENABLE_LOAD_IMAGES.
	 */

	/**
	 * @brief Reads every image of the scene into a new TPBRT_SCENE_EXTENSION_TYPE_IMAGES extension. Runs after all other
	 * options, so the index arrays match the final lists of the scene.
	 * @param settings Load settings (base_directory resolves relative paths).
	 * @param scene Scene (the extension is appended to it, also when an error happens, so tpbrt_scene_free frees it).
	 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_INVALID_IMAGE,
	 * TPBRT_ERROR_FEATURE_DISABLED, TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_scene_load_images(const tpbrt_load_settings_t* settings, tpbrt_scene_t* scene);

	/**
	 * @brief Frees the data of an images extension (not the extension structure itself).
	 * @param images Images extension.
	 * @ingroup image-private
	 */
	void tpbrt_scene_images_free(tpbrt_scene_images_t* images);

	/**
	 * @brief Gamma exponent of an image map ("gamma" or 1).
	 * @param map Image map parameters.
	 * @return Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
	 * @ingroup image-private
	 */
	tpbrt_float_t tpbrt_image_map_gamma(const tpbrt_texture_image_map_params_t* map);

	/**
	 * @brief Makes a linear float copy of an image: color channels of integer images are decoded with the encoding (like
	 * pbrt-v4 reads them), alpha channels are normalized, float images are copied.
	 * @param raw Image.
	 * @param encoding Encoding of integer values.
	 * @param gamma Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
	 * @param out_image Output image (pixels and description, the file name is not set).
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_image_convert_to_linear(const tpbrt_image_t* raw, tpbrt_texture_encoding_t encoding, tpbrt_float_t gamma,
												tpbrt_image_t* out_image);

	/**
	 * @brief Frees the file name and the pixels of an image.
	 * @param image Image.
	 * @ingroup image-private
	 */
	void tpbrt_image_free(tpbrt_image_t* image);

	/**
	 * @brief Decodes an image file: EXR and PFM by their magic numbers, everything else with stb_image. Sets pixels,
	 * width, height, channels, format and linear (file_name is left as it is).
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image (pixels allocated with tpbrt_malloc()).
	 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE, TPBRT_ERROR_FEATURE_DISABLED,
	 * TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_image_decode(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);

	/**
	 * @brief Decodes a PFM (portable float map) file, rows are flipped to go from the top to the bottom.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image.
	 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE, TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_image_decode_pfm(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);

#if defined(TINYPBRT_LOAD_IMAGES)
	/**
	 * @brief Decodes PNG, JPEG, TGA, BMP, PSD, GIF, HDR, PIC and PNM with stb_image (src/images/image_stb.c), keeping the
	 * channels and the bit depth of the file.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image.
	 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE, TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_image_decode_stb(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);

	/**
	 * @brief Decodes the first flat part of an OpenEXR file with tinyexr (src/images/image_exr.c) into floats: one
	 * channel (gray), R, G, B and the optional A, or luminance and Chroma (Y, RY, BY) converted to RGBA.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image.
	 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE, TPBRT_ERROR_NONE).
	 * @ingroup image-private
	 */
	tpbrt_error_t tpbrt_image_decode_exr(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);
#endif

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_IMAGE_INTERNAL_H_
