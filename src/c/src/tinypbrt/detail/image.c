#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>
#include <tinypbrt/detail/memory_internal.h>

// Images of the extensions: conversion to linear floats (also used by texture images) and freeing. Reading files is in
// image_load.c and image_decode*.c, which are built only with TINYPBRT_ENABLE_LOAD_IMAGES.

#pragma region CONVERSION

/**
 * @brief Number of 8 bit values.
 * @ingroup image-private
 */
#define TPBRT_IMAGE_U8_VALUES 256u

/**
 * @brief Largest 8 bit value as float.
 * @ingroup image-private
 */
#define TPBRT_IMAGE_U8_MAX 255.0f

/**
 * @brief Largest 16 bit value as float.
 * @ingroup image-private
 */
#define TPBRT_IMAGE_U16_MAX 65535.0f

/**
 * @brief Decodes a normalized integer value with the encoding (pbrt-v4 ColorEncoding::ToLinear).
 * @ingroup image-private
 */
static tpbrt_float_t tpbrt_image_to_linear(const tpbrt_float_t value, const tpbrt_texture_encoding_t encoding,
  const tpbrt_float_t gamma) {
	// sRGB transfer function (IEC 61966-2-1)
	static const tpbrt_float_t SRGB_THRESHOLD = 0.04045f;
	static const tpbrt_float_t SRGB_SLOPE	  = 12.92f;
	static const tpbrt_float_t SRGB_OFFSET	  = 0.055f;
	static const tpbrt_float_t SRGB_EXPONENT  = 2.4f;
		switch (encoding) {
			case TPBRT_TEXTURE_ENCODING_SRGB: {
				return value <= SRGB_THRESHOLD ? value / SRGB_SLOPE :
												 powf((value + SRGB_OFFSET) / (1.0f + SRGB_OFFSET), SRGB_EXPONENT);
			}
		case TPBRT_TEXTURE_ENCODING_GAMMA: return powf(value, gamma);
		default:						   return value;
		}
}

/**
 * @brief Value of a channel as a float: integers are normalized to [0, 1] and decoded (the alpha too, like in pbrt-v4),
 * floats are kept.
 * @param raw Image.
 * @param i Index of the value.
 * @param encoding Decoding of integer values.
 * @param gamma Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
 * @param lut Decoded values of the 256 8 bit values.
 * @ingroup image-private
 */
static tpbrt_float_t tpbrt_image_fetch(const tpbrt_image_t* const raw, const tpbrt_size_t i,
  const tpbrt_texture_encoding_t encoding, const tpbrt_float_t gamma, const tpbrt_float_t* const lut) {
		switch (raw->format) {
		case TPBRT_IMAGE_FORMAT_U8: return lut[raw->u8_pixels[i]];
		case TPBRT_IMAGE_FORMAT_U16:
			return tpbrt_image_to_linear((tpbrt_float_t)raw->u16_pixels[i] / TPBRT_IMAGE_U16_MAX, encoding, gamma);
		default: return raw->f32_pixels[i];
		}
}

tpbrt_result_t tpbrt_image_convert_to_linear(const tpbrt_image_t* const raw, const tpbrt_texture_encoding_t encoding,
  const tpbrt_float_t gamma, tpbrt_image_t* const out_image) {
		if (raw == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_size_t values = (tpbrt_size_t)raw->width * raw->height * raw->channels;
		if (values > TPBRT_SIZE_MAX / sizeof(tpbrt_float_t)) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	tpbrt_float_t* const pixels = tpbrt_malloc(values * sizeof(tpbrt_float_t));
		if (pixels == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_float_t lut[TPBRT_IMAGE_U8_VALUES];
		for (tpbrt_size_t v = 0u; v < TPBRT_IMAGE_U8_VALUES; ++v) {
			lut[v] = tpbrt_image_to_linear((tpbrt_float_t)v / TPBRT_IMAGE_U8_MAX, encoding, gamma);
		}

		for (tpbrt_size_t i = 0u; i < values; ++i) { pixels[i] = tpbrt_image_fetch(raw, i, encoding, gamma, lut); }

	*out_image = (tpbrt_image_t) {
		.file_name	 = TPBRT_EMPTY_STRING,
		.f32_pixels	 = pixels,
		.width		 = raw->width,
		.height		 = raw->height,
		.channels	 = raw->channels,
		.format		 = TPBRT_IMAGE_FORMAT_F32,
		.linear		 = TPBRT_TRUE,
		.color_space = raw->color_space,
	};
	return TPBRT_SUCCESS;
}

tpbrt_float_t tpbrt_image_map_gamma(const tpbrt_texture_image_map_params_t* const map) {
	return map->gamma.has_value ? map->gamma.value : 1.0f;
}

#pragma endregion

void* tpbrt_image_pixels(const tpbrt_image_t* const image) {
		switch (image->format) {
		case TPBRT_IMAGE_FORMAT_U8:	 return image->u8_pixels;
		case TPBRT_IMAGE_FORMAT_U16: return image->u16_pixels;
		default:					 return image->f32_pixels;
		}
}

void tpbrt_image_free(tpbrt_image_t* const image) {
		if (image == TPBRT_NULL) { return; }
	tpbrt_string_free(&image->file_name);
	tpbrt_free(tpbrt_image_pixels(image));
	image->f32_pixels = TPBRT_NULL;
}

void tpbrt_scene_images_free(tpbrt_scene_images_t* const images) {
		if (images == TPBRT_NULL) { return; }
		for (tpbrt_size_t i = 0u; i < images->images_count; ++i) { tpbrt_image_free(&images->images[i]); }
	tpbrt_free(images->images);
	tpbrt_free(images->textures);
	tpbrt_free(images->materials);
	tpbrt_free(images->light_sources);
	tpbrt_free(images->area_lights);
	images->images		 = TPBRT_NULL;
	images->images_count = 0u;
}
