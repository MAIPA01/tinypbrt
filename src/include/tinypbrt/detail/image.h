#pragma once
#ifndef _TINYPBRT_IMAGE_H_
#define _TINYPBRT_IMAGE_H_

#include <tinypbrt/detail/fwd.h>

#include <tinypbrt/detail/color.h>
#include <tinypbrt/detail/common.h>
#include <tinypbrt/detail/extension.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_image Image
	 * @ingroup tinypbrt_c
	 * @brief Images read with TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES (library built with TINYPBRT_ENABLE_LOAD_IMAGES).
	 */

	/**
	 * @brief Type of the channel values of an image.
	 * @ingroup tinypbrt_c_image
	 */
	typedef enum tpbrt_image_format_t {
		/// @brief 8-bit unsigned integers (0 - 255), e.g. PNG, JPEG, TGA, BMP.
		TPBRT_IMAGE_FORMAT_U8	   = 0,
		/// @brief 16-bit unsigned integers (0 - 65535), 16 bit PNG and PNM.
		TPBRT_IMAGE_FORMAT_U16	   = 1,
		/// @brief 32-bit floats: EXR, PFM, HDR, and every image converted with
		/// TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS.
		TPBRT_IMAGE_FORMAT_F32	   = 2,
		/// @brief Lowest value.
		TPBRT_IMAGE_FORMAT_MIN_NUM = TPBRT_IMAGE_FORMAT_U8,
		/// @brief Highest value.
		TPBRT_IMAGE_FORMAT_MAX_NUM = TPBRT_IMAGE_FORMAT_F32,
	} tpbrt_image_format_t;

	/**
	 * @brief Channels of image pixel.
	 * @ingroup tinypbrt_c_image
	 */
	typedef enum tpbrt_image_channels_t {
		/// @brief No channels (this is an invalid value).
		TPBRT_IMAGE_CHANNELS_NONE		= 0,
		/// @brief Only gray channel.
		TPBRT_IMAGE_CHANNELS_GRAY		= 1,
		/// @brief Gray and alpha channel.
		TPBRT_IMAGE_CHANNELS_GRAY_ALPHA = 2,
		/// @brief RGB channels.
		TPBRT_IMAGE_CHANNELS_RGB		= 3,
		/// @brief RGB and alpha channels.
		TPBRT_IMAGE_CHANNELS_RGB_ALPHA	= 4,
		/// @brief Lowest value.
		TPBRT_IMAGE_CHANNELS_MIN_NUM	= TPBRT_IMAGE_CHANNELS_NONE,
		/// @brief Highest value.
		TPBRT_IMAGE_CHANNELS_MAX_NUM	= TPBRT_IMAGE_CHANNELS_RGB_ALPHA,
	} tpbrt_image_channels_t;

	/**
	 * @brief Decoded image.
	 * @ingroup tinypbrt_c_image
	 */
	typedef struct tpbrt_image_t {
		/// @brief File name as it is written in the scene parameter.
		tpbrt_string_t file_name;

		/// @brief Pixels: rows from the top to the bottom, channels of a pixel next to each other (width * height *
		/// channels values of format). Read the member that matches format.
		union {
			/// @brief Pixels of TPBRT_IMAGE_FORMAT_U8.
			tpbrt_uchar_t* u8_pixels;
			/// @brief Pixels of TPBRT_IMAGE_FORMAT_U16.
			tpbrt_ushort_t* u16_pixels;
			/// @brief Pixels of TPBRT_IMAGE_FORMAT_F32.
			tpbrt_float_t* f32_pixels;
		};

		/// @brief Width in pixels.
		tpbrt_uint_t width;
		/// @brief Height in pixels.
		tpbrt_uint_t height;
		/// @brief Channels of a pixel: 1 (gray), 2 (gray, alpha), 3 (RGB) or 4 (RGBA).
		tpbrt_image_channels_t channels;
		/// @brief Type of the values.
		tpbrt_image_format_t format;
		/// @brief TPBRT_TRUE when the values are linear (floats from TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR,
		/// texture images, EXR, PFM and HDR), TPBRT_FALSE when they are the values stored in the file.
		tpbrt_bool_t linear;
		/// @brief Color space of RGB pixels: sRGB, the one of the "chromaticities" of an EXR file, or the one of the texture
		/// for a texture image.
		tpbrt_color_space_t color_space;
	} tpbrt_image_t;

	/**
	 * @brief Image handle.
	 * @ingroup tinypbrt_c_image
	 */
	typedef struct tpbrt_image_handle_t {
		/// @brief Image index.
		tpbrt_image_idx_t image_idx;
	} tpbrt_image_handle_t;

	/**
	 * @brief TPBRT_SCENE_EXTENSION_TYPE_IMAGES extension: every image of the scene and which object uses it.
	 * @details The index arrays have one item per object of the scene, in the order of its list. An object without an
	 * image has TPBRT_IMAGE_IDX_INVALID.
	 * @ingroup tinypbrt_c_image
	 */
	typedef struct tpbrt_scene_images_t {
		/// @brief Extension header (type TPBRT_SCENE_EXTENSION_TYPE_IMAGES).
		tpbrt_scene_extension_t header;
		/// @brief Images.
		tpbrt_image_t* images;
		/// @brief Number of images.
		tpbrt_size_t images_count;
		/// @brief Image of every texture (image map) of tpbrt_scene_t::textures.
		tpbrt_image_handle_t* textures;
		/// @brief Normal map of every material of tpbrt_scene_t::materials.
		tpbrt_image_handle_t* materials;
		/// @brief Image of every light source (goniometric, infinite, projection) of tpbrt_lights_list_t::lights_sources.
		tpbrt_image_handle_t* light_sources;
		/// @brief Image of every area light of tpbrt_lights_list_t::area_lights.
		tpbrt_image_handle_t* area_lights;
	} tpbrt_scene_images_t;

	/**
	 * @brief Texture image handle.
	 * @ingroup tinypbrt_c_image
	 */
	typedef struct tpbrt_texture_image_handle_t {
		/// @brief Image index.
		tpbrt_image_idx_t image_idx;
	} tpbrt_texture_image_handle_t;

	/**
	 * @brief TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES extension: the values of textures as images.
	 * @details Every image holds what pbrt-v4 evaluates for the texture at the (u, v) of a surface, in linear floats
	 * (TPBRT_IMAGE_FORMAT_F32): 1 channel for float textures, 3 (RGB in the color space of the texture,
	 * tpbrt_texture_t::color_space) for spectrum textures. The image covers u and v from 0 to 1 with the texture
	 * mapping ("uscale", "vscale", "udelta", "vdelta") already applied, row 0 is v = 1 and pixel (x, y) is the value at
	 * u = (x + 0.5) / width, v = 1 - (y + 0.5) / height, the same layout as an image file of an image map. Sample it with
	 * the plain (u, v) of the surface; outside [0, 1] repeating the image matches pbrt-v4 only for periodic patterns
	 * (e.g. a checkerboard with an even "uscale"). Spectrum values are not clamped to [0, 1] (pbrt-v4 clamps albedo
	 * where the texture is used). Image map textures keep the file name in tpbrt_image_t::file_name, generated images
	 * have an empty one.
	 * @ingroup tinypbrt_c_image
	 */
	typedef struct tpbrt_scene_texture_images_t {
		/// @brief Extension header (type TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES).
		tpbrt_scene_extension_t header;
		/// @brief Images.
		tpbrt_image_t* images;
		/// @brief Number of images.
		tpbrt_size_t images_count;
		/// @brief Image of every texture of tpbrt_scene_t::textures, TPBRT_IMAGE_IDX_INVALID when it has none.
		tpbrt_texture_image_handle_t* textures;
	} tpbrt_scene_texture_images_t;

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_IMAGE_H_
