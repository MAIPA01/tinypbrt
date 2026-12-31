#pragma once
#ifndef _TINYPBRT_IMAGE_INTERNAL_H_
#define _TINYPBRT_IMAGE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/image.h>
#include <tinypbrt/detail/load_options_internal.h>
#include <tinypbrt/detail/result.h>
#include <tinypbrt/detail/scene.h>
#include <tinypbrt/detail/texture.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup image-private Image
	 * @ingroup tinypbrt-private
	 * @brief Images of the extensions. Reading files (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES) with the decoders of PFM, EXR
	 * (tinyexr) and everything else (stb_image) is built only with TINYPBRT_ENABLE_LOAD_IMAGES (TPBRT_LOAD_IMAGES).
	 */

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
	 * @brief Makes a linear float copy of an image: channels of integer images (the alpha too) are decoded with the encoding
	 * like pbrt-v4 reads them, float images are copied.
	 * @param raw Image.
	 * @param encoding Encoding of integer values.
	 * @param gamma Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
	 * @param out_image Output image (pixels and description, the file name is not set).
	 * @return Result code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_image_convert_to_linear(const tpbrt_image_t* raw, tpbrt_texture_encoding_t encoding, tpbrt_float_t gamma,
	  tpbrt_image_t* out_image);

	/**
	 * @brief Pixels of an image, the member of the union that matches the format.
	 * @param image Image.
	 * @return Pixels (TPBRT_NULL when the image has none).
	 * @ingroup image-private
	 */
	void* tpbrt_image_pixels(const tpbrt_image_t* image);

	/**
	 * @brief Frees the file name and the pixels of an image.
	 * @param image Image.
	 * @ingroup image-private
	 */
	void tpbrt_image_free(tpbrt_image_t* image);

#if defined(TPBRT_LOAD_IMAGES)
	/**
	 * @brief Reads every image of the scene into a new TPBRT_SCENE_EXTENSION_TYPE_IMAGES extension. Runs after all other
	 * options, so the index arrays match the final lists of the scene.
	 * @param settings Load settings (base_directory resolves relative paths).
	 * @param scene Scene (the extension is appended to it, also when an error happens, so tpbrt_scene_free frees it).
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_INVALID_IMAGE).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_scene_load_images(const tpbrt_load_settings_t* settings, tpbrt_scene_t* scene);

	/**
	 * @brief Decodes an image file: EXR and PFM by their magic numbers, everything else with stb_image. Sets pixels,
	 * width, height, channels, format, linear and color_space (file_name is left as it is).
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param settings Load settings (warning callback).
	 * @param out_image Output image (pixels allocated with tpbrt_malloc()).
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_image_decode(const tpbrt_byte_t* data, tpbrt_size_t size, const tpbrt_load_settings_t* settings,
	  tpbrt_image_t* out_image);

	/**
	 * @brief Decodes a PFM (portable float map) file, rows are flipped to go from the top to the bottom.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image.
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_image_decode_pfm(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);

	/**
	 * @brief Decodes PNG, JPEG, TGA, BMP, PSD, GIF, HDR, PIC and PNM with stb_image (image_decode_stb.c), keeping the
	 * channels and the bit depth of the file.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param out_image Output image.
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_image_decode_stb(const tpbrt_byte_t* data, tpbrt_size_t size, tpbrt_image_t* out_image);

	/**
	 * @brief Decodes the first flat part of an OpenEXR file with tinyexr (image_decode_exr.c) into floats: one
	 * channel (gray), R, G, B and the optional A, or luminance and Chroma (Y, RY, BY) converted to RGBA. color_space
	 * is the one of the "chromaticities" of the file, it stays without them.
	 * @param data File contents.
	 * @param size File size in bytes.
	 * @param settings Load settings (warning callback).
	 * @param out_image Output image.
	 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE).
	 * @ingroup image-private
	 */
	tpbrt_result_t tpbrt_image_decode_exr(const tpbrt_byte_t* data, tpbrt_size_t size, const tpbrt_load_settings_t* settings,
	  tpbrt_image_t* out_image);
#endif

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_IMAGE_INTERNAL_H_
