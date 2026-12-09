#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/scene_internal.h>

// TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES: every object with an image asks for it with a request (file name and conversion).
// Equal requests share one image, every file is read and decoded once and the images of all requests of that file are
// made from it.

/**
 * @brief How an image is converted (TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR).
 * @ingroup image-private
 */
typedef struct tpbrt_image_conversion_t {
	/// @brief TPBRT_FALSE keeps the pixels of the file, the other fields are 0 then.
	tpbrt_bool_t convert;
	/// @brief Decoding of integer values.
	tpbrt_texture_encoding_t encoding;
	/// @brief Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
	tpbrt_float_t gamma;
} tpbrt_image_conversion_t;

/**
 * @brief Image asked for by an object.
 * @ingroup image-private
 */
typedef struct tpbrt_image_request_t {
	/// @brief File name as written in the scene (a view into the scene).
	tpbrt_string_t file_name;
	/// @brief Conversion.
	tpbrt_image_conversion_t conversion;
} tpbrt_image_request_t;

/**
 * @brief Unique requests of the scene, the index of a request is the index of its image.
 * @ingroup image-private
 */
typedef struct tpbrt_image_requests_t {
	/// @brief Requests.
	tpbrt_image_request_t* data;
	/// @brief Number of requests.
	tpbrt_size_t count;
	/// @brief Allocated requests.
	tpbrt_size_t capacity;
} tpbrt_image_requests_t;

#pragma region REQUESTS

/**
 * @brief Compares two requests.
 * @ingroup image-private
 */
static tpbrt_bool_t tpbrt_image_request_equals(const tpbrt_image_request_t* const a, const tpbrt_image_request_t* const b) {
	const tpbrt_image_conversion_t* const ca = &a->conversion;
	const tpbrt_image_conversion_t* const cb = &b->conversion;
	return tpbrt_string_equals(a->file_name, b->file_name) == TPBRT_TRUE && ca->convert == cb->convert &&
			   ca->encoding == cb->encoding && ca->gamma == cb->gamma ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

/**
 * @brief Finds an equal request or appends a new one.
 * @param requests Requests.
 * @param request Request.
 * @param out_handle Handle of the image (TPBRT_IMAGE_IDX_INVALID for an empty file name).
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_request_add(tpbrt_image_requests_t* const requests, const tpbrt_image_request_t request,
											 tpbrt_image_handle_t* const out_handle) {
	static const tpbrt_size_t InitialCapacity = 8u;
	out_handle->image_idx					  = TPBRT_IMAGE_IDX_INVALID;
		if (tpbrt_string_empty(request.file_name) == TPBRT_TRUE) { return TPBRT_ERROR_NONE; }

		for (tpbrt_size_t i = 0u; i < requests->count; ++i) {
				if (tpbrt_image_request_equals(&requests->data[i], &request) == TPBRT_TRUE) {
					out_handle->image_idx = (tpbrt_idx_t)i;
					return TPBRT_ERROR_NONE;
				}
		}

		if (requests->count == requests->capacity) {
			const tpbrt_size_t capacity		   = requests->capacity == 0u ? InitialCapacity : requests->capacity * 2u;
			tpbrt_image_request_t* const grown = tpbrt_realloc(requests->data, capacity * sizeof(tpbrt_image_request_t));
				if (grown == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
			requests->data	   = grown;
			requests->capacity = capacity;
		}
	out_handle->image_idx			  = (tpbrt_image_idx_t)requests->count;
	requests->data[requests->count++] = request;
	return TPBRT_ERROR_NONE;
}

/**
 * @brief Request of an image used as it is by pbrt-v4 lights (sRGB) or normal maps (linear).
 * @ingroup image-private
 */
static tpbrt_image_request_t tpbrt_image_plain_request(const tpbrt_string_t file_name, const tpbrt_bool_t convert,
													   const tpbrt_texture_encoding_t encoding) {
	tpbrt_image_request_t request = { 0 };
	request.file_name			  = file_name;
		if (convert == TPBRT_TRUE) {
			request.conversion.convert	= TPBRT_TRUE;
			request.conversion.encoding = encoding;
			request.conversion.gamma	= 1.0f;
		}
	return request;
}

tpbrt_float_t tpbrt_image_map_gamma(const tpbrt_texture_image_map_params_t* const map) {
	return map->gamma.has_value ? map->gamma.value : 1.0f;
}

/**
 * @brief Request of the image of a texture (image maps only, an empty file name otherwise).
 * @ingroup image-private
 */
static tpbrt_image_request_t tpbrt_image_texture_request(const tpbrt_texture_t* const texture, const tpbrt_bool_t convert) {
	tpbrt_image_request_t request = { 0 };
		if (texture->tex_class != TPBRT_TEXTURE_CLASS_IMAGE_MAP) { return request; }

	const tpbrt_texture_image_map_params_t* const map = &texture->as.image_map;
	request.file_name								  = map->file_name;
		if (convert == TPBRT_TRUE) {
			request.conversion.convert	= TPBRT_TRUE;
			request.conversion.encoding = map->encoding;
			request.conversion.gamma	= tpbrt_image_map_gamma(map);
		}
	return request;
}

/**
 * @brief File name of the normal map of a material (empty when it has none).
 * @ingroup image-private
 */
static tpbrt_string_t tpbrt_image_material_normal_map(const tpbrt_material_t* const material) {
	const tpbrt_material_bump_map_params_t* bump_map;
		switch (material->type) {
		case TPBRT_MATERIAL_TYPE_COATED_DIFFUSE:	   bump_map = &material->as.coated_diffuse.bump_map; break;
		case TPBRT_MATERIAL_TYPE_COATED_CONDUCTOR:	   bump_map = &material->as.coated_conductor.bump_map; break;
		case TPBRT_MATERIAL_TYPE_CONDUCTOR:			   bump_map = &material->as.conductor.bump_map; break;
		case TPBRT_MATERIAL_TYPE_DIELECTRIC:		   bump_map = &material->as.dielectric.bump_map; break;
		case TPBRT_MATERIAL_TYPE_DIFFUSE:			   bump_map = &material->as.diffuse.bump_map; break;
		case TPBRT_MATERIAL_TYPE_DIFFUSE_TRANSMISSION: bump_map = &material->as.diffuse_transmission.bump_map; break;
		case TPBRT_MATERIAL_TYPE_HAIR:				   bump_map = &material->as.hair.bump_map; break;
		case TPBRT_MATERIAL_TYPE_MEASURED:			   bump_map = &material->as.measured.bump_map; break;
		case TPBRT_MATERIAL_TYPE_SUBSURFACE:		   bump_map = &material->as.subsurface.bump_map; break;
		case TPBRT_MATERIAL_TYPE_THIN_DIELECTRIC:	   bump_map = &material->as.thin_dielectric.bump_map; break;
		default:									   return TPBRT_EMPTY_STRING;
		}
	return bump_map->type == TPBRT_MATERIAL_BUMP_MAP_TYPE_NORMAL_MAP ? bump_map->as.normal_map : TPBRT_EMPTY_STRING;
}

/**
 * @brief File name of the image of a light source (empty when it has none).
 * @ingroup image-private
 */
static tpbrt_string_t tpbrt_image_light_source_file(const tpbrt_light_source_t* const light) {
		switch (light->type) {
		case TPBRT_LIGHT_SOURCE_TYPE_GONIOMETRIC: return light->as.goniometric.file_name;
		case TPBRT_LIGHT_SOURCE_TYPE_INFINITE:	  return light->as.infinite.file_name;
		case TPBRT_LIGHT_SOURCE_TYPE_PROJECTION:  return light->as.projection.file_name;
		default:								  return TPBRT_EMPTY_STRING;
		}
}

/**
 * @brief Allocates the handle array of a list (TPBRT_NULL for an empty list).
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_alloc_image_handles(const tpbrt_size_t count, tpbrt_image_handle_t** const out_handles) {
	*out_handles = TPBRT_NULL;
		if (count == 0u) { return TPBRT_ERROR_NONE; }
	*out_handles = tpbrt_malloc(count * sizeof(tpbrt_image_handle_t));
	return *out_handles == TPBRT_NULL ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_NONE;
}

/**
 * @brief Collects the requests of every object and fills the handle arrays of the extension.
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_collect(const tpbrt_scene_t* const scene, const tpbrt_bool_t convert,
										 tpbrt_scene_images_t* const images, tpbrt_image_requests_t* const requests) {
	const tpbrt_size_t textures	 = scene->textures.count;
	const tpbrt_size_t materials = scene->materials.count;
	const tpbrt_size_t sources	 = scene->lights.lights_sources.count;
	const tpbrt_size_t areas	 = scene->lights.area_lights.count;

	tpbrt_error_t err			 = tpbrt_image_alloc_image_handles(textures, &images->textures);
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_image_alloc_image_handles(materials, &images->materials); }
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_image_alloc_image_handles(sources, &images->light_sources); }
		if (err == TPBRT_ERROR_NONE) { err = tpbrt_image_alloc_image_handles(areas, &images->area_lights); }

		for (tpbrt_size_t i = 0u; i < textures && err == TPBRT_ERROR_NONE; ++i) {
			err = tpbrt_image_request_add(requests, tpbrt_image_texture_request(&scene->textures.textures[i], convert),
										  &images->textures[i]);
		}
		for (tpbrt_size_t i = 0u; i < materials && err == TPBRT_ERROR_NONE; ++i) {
			const tpbrt_string_t file = tpbrt_image_material_normal_map(&scene->materials.materials[i]);
			err = tpbrt_image_request_add(requests, tpbrt_image_plain_request(file, convert, TPBRT_TEXTURE_ENCODING_LINEAR),
										  &images->materials[i]);
		}
		for (tpbrt_size_t i = 0u; i < sources && err == TPBRT_ERROR_NONE; ++i) {
			const tpbrt_string_t file = tpbrt_image_light_source_file(&scene->lights.lights_sources.lights[i]);
			err = tpbrt_image_request_add(requests, tpbrt_image_plain_request(file, convert, TPBRT_TEXTURE_ENCODING_SRGB),
										  &images->light_sources[i]);
		}
		for (tpbrt_size_t i = 0u; i < areas && err == TPBRT_ERROR_NONE; ++i) {
			const tpbrt_area_light_t* const light = &scene->lights.area_lights.lights[i];
			const tpbrt_string_t file =
			  light->type == TPBRT_AREA_LIGHT_TYPE_DIFFUSE ? light->as.diffuse.file_name : TPBRT_EMPTY_STRING;
			err = tpbrt_image_request_add(requests, tpbrt_image_plain_request(file, convert, TPBRT_TEXTURE_ENCODING_SRGB),
										  &images->area_lights[i]);
		}
	return err;
}

#pragma endregion

#pragma region CONVERSION

/**
 * @brief Number of 8 bit values.
 * @ingroup image-private
 */
#define TPBRT_IMAGE_U8_VALUES 256u

/**
 * @brief Decodes a normalized integer value with the encoding (pbrt-v4 ColorEncoding::ToLinear).
 * @ingroup image-private
 */
static tpbrt_float_t tpbrt_image_to_linear(const tpbrt_float_t value, const tpbrt_image_conversion_t* const conversion) {
	// sRGB transfer function (IEC 61966-2-1)
	static const tpbrt_float_t SrgbThreshold = 0.04045f;
	static const tpbrt_float_t SrgbSlope	 = 12.92f;
	static const tpbrt_float_t SrgbOffset	 = 0.055f;
	static const tpbrt_float_t SrgbExponent	 = 2.4f;
		switch (conversion->encoding) {
			case TPBRT_TEXTURE_ENCODING_SRGB: {
				return value <= SrgbThreshold ? value / SrgbSlope :
												powf((value + SrgbOffset) / (1.0f + SrgbOffset), SrgbExponent);
			}
		case TPBRT_TEXTURE_ENCODING_GAMMA: return powf(value, conversion->gamma);
		default:						   return value;
		}
}

/**
 * @brief Number of color channels (the alpha channel of 2 and 4 channel images is not a color).
 * @ingroup image-private
 */
static tpbrt_uint_t tpbrt_image_color_channels(const tpbrt_image_channels_t channels) {
		if (channels == TPBRT_IMAGE_CHANNELS_RGB_ALPHA) { return TPBRT_IMAGE_CHANNELS_RGB; }
	return channels == TPBRT_IMAGE_CHANNELS_GRAY_ALPHA ? TPBRT_IMAGE_CHANNELS_GRAY : channels;
}

/**
 * @brief Value of a channel as a float: integers are normalized to [0, 1] and decoded, floats are kept.
 * @param raw Image.
 * @param i Index of the value.
 * @param color TPBRT_TRUE for a color channel (decoded with the encoding).
 * @param conversion Conversion.
 * @param lut Decoded values of the 256 8 bit values.
 * @ingroup image-private
 */
static tpbrt_float_t tpbrt_image_fetch(const tpbrt_image_t* const raw, const tpbrt_size_t i, const tpbrt_bool_t color,
									   const tpbrt_image_conversion_t* const conversion, const tpbrt_float_t* const lut) {
	static const tpbrt_float_t U8Max  = 255.0f;
	static const tpbrt_float_t U16Max = 65535.0f;
		switch (raw->format) {
			case TPBRT_IMAGE_FORMAT_U8: {
				const uint8_t value = raw->u8_pixels[i];
				return color == TPBRT_TRUE ? lut[value] : (tpbrt_float_t)value / U8Max;
			}
			case TPBRT_IMAGE_FORMAT_U16: {
				const tpbrt_float_t value = (tpbrt_float_t)raw->u16_pixels[i] / U16Max;
				return color == TPBRT_TRUE ? tpbrt_image_to_linear(value, conversion) : value;
			}
		default: return raw->f32_pixels[i];
		}
}

/**
 * @brief Makes a linear float image like pbrt-v4 reads it: color channels of integer images are decoded with the
 * encoding, alpha channels are normalized, floats are kept.
 * @param raw Decoded file.
 * @param conversion Conversion.
 * @param out_image Output image (pixels and the image description).
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_convert(const tpbrt_image_t* const raw, const tpbrt_image_conversion_t* const conversion,
										 tpbrt_image_t* const out_image) {
	static const tpbrt_float_t U8Max = 255.0f;
	const tpbrt_size_t values		 = (tpbrt_size_t)raw->width * raw->height * raw->channels;
		if (values > SIZE_MAX / sizeof(tpbrt_float_t)) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	tpbrt_float_t* const pixels = tpbrt_malloc(values * sizeof(tpbrt_float_t));
		if (pixels == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_float_t lut[TPBRT_IMAGE_U8_VALUES];
		for (tpbrt_size_t v = 0u; v < TPBRT_IMAGE_U8_VALUES; ++v) {
			lut[v] = tpbrt_image_to_linear((tpbrt_float_t)v / U8Max, conversion);
		}

	const tpbrt_uint_t color_channels = tpbrt_image_color_channels(raw->channels);
		for (tpbrt_size_t i = 0u; i < values; ++i) {
			const tpbrt_bool_t color = i % raw->channels < color_channels ? TPBRT_TRUE : TPBRT_FALSE;
			pixels[i]				 = tpbrt_image_fetch(raw, i, color, conversion, lut);
		}

	out_image->f32_pixels = pixels;
	out_image->width	  = raw->width;
	out_image->height	  = raw->height;
	out_image->channels	  = raw->channels;
	out_image->format	  = TPBRT_IMAGE_FORMAT_F32;
	out_image->linear	  = TPBRT_TRUE;
	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_image_convert_to_linear(const tpbrt_image_t* const raw, const tpbrt_texture_encoding_t encoding,
											const tpbrt_float_t gamma, tpbrt_image_t* const out_image) {
		if (raw == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
	const tpbrt_image_conversion_t conversion = {
		.convert  = TPBRT_TRUE,
		.encoding = encoding,
		.gamma	  = gamma,
	};
	return tpbrt_image_convert(raw, &conversion, out_image);
}

#pragma endregion

#pragma region READING

/**
 * @brief Reads and decodes a file.
 * @param file_name File name from the scene.
 * @param base_directory Directory of relative paths.
 * @param out_raw Decoded file.
 * @return Error code.
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_read(const tpbrt_string_t file_name, const tpbrt_string_t base_directory,
									  tpbrt_image_t* const out_raw) {
	tpbrt_string_t path;
	tpbrt_error_t err = tpbrt_path_resolve(base_directory, file_name, &path);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_string_t data;
	err = tpbrt_file_read(path.data, &data);
	tpbrt_string_free(&path);
		if (err != TPBRT_ERROR_NONE) { return err; }

	memset(out_raw, 0, sizeof(*out_raw));
	err = tpbrt_image_decode((const tpbrt_byte_t*)data.data, data.size, out_raw);
	tpbrt_string_free(&data);
	return err;
}

/**
 * @brief Makes the images of every request of the file of request first from one decoded file.
 * @param requests Requests.
 * @param first First request of the file without an image.
 * @param settings Load settings.
 * @param images Images of the requests.
 * @return Error code.
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_make_file(const tpbrt_image_requests_t* const requests, const tpbrt_size_t first,
										   const tpbrt_load_settings_t* const settings, tpbrt_image_t* const images) {
	tpbrt_image_t raw;
	tpbrt_error_t err = tpbrt_image_read(requests->data[first].file_name, settings->base_directory, &raw);
		if (err != TPBRT_ERROR_NONE) { return err; }

	tpbrt_bool_t raw_taken = TPBRT_FALSE;
		for (tpbrt_size_t i = first; i < requests->count && err == TPBRT_ERROR_NONE; ++i) {
			const tpbrt_image_request_t* const request = &requests->data[i];
				if ((images[i].format == TPBRT_IMAGE_FORMAT_U8 && images[i].u8_pixels != TPBRT_NULL) ||
					(images[i].format == TPBRT_IMAGE_FORMAT_U8 && images[i].u8_pixels != TPBRT_NULL) ||
					(images[i].format == TPBRT_IMAGE_FORMAT_U8 && images[i].u8_pixels != TPBRT_NULL) ||
					tpbrt_string_equals(request->file_name, requests->data[first].file_name) == TPBRT_FALSE) {
					continue;
				}

			err = tpbrt_string_copy(&images[i].file_name, request->file_name);
				if (err != TPBRT_ERROR_NONE) { break; }
				// requests are unique, so at most one keeps the file as it is and gets the decoded pixels
				if (request->conversion.convert == TPBRT_FALSE) {
					const tpbrt_string_t name = images[i].file_name;
					images[i]				  = raw;
					images[i].file_name		  = name;
					raw_taken				  = TPBRT_TRUE;
				}
				else { err = tpbrt_image_convert(&raw, &request->conversion, &images[i]); }
		}

		if (raw_taken == TPBRT_FALSE) {
				switch (raw.format) {
				case TPBRT_IMAGE_FORMAT_U8:	 tpbrt_free(raw.u8_pixels); break;
				case TPBRT_IMAGE_FORMAT_U16: tpbrt_free(raw.u16_pixels); break;
				case TPBRT_IMAGE_FORMAT_F32: tpbrt_free(raw.f32_pixels); break;
				default:					 break;
				}
		}
	return err;
}

#pragma endregion

tpbrt_error_t tpbrt_scene_load_images(const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const scene) {
		if (settings == TPBRT_NULL || scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_scene_images_t* const images = tpbrt_calloc(1u, sizeof(tpbrt_scene_images_t));
		if (images == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	images->header.type = TPBRT_SCENE_EXTENSION_TYPE_IMAGES;
	images->header.size = (tpbrt_uint_t)sizeof(tpbrt_scene_images_t);
	// owned by the scene from now on, so every error below leaves it to tpbrt_scene_free
	tpbrt_scene_append_extension(scene, &images->header);

	const tpbrt_bool_t convert		= tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR);
	tpbrt_image_requests_t requests = {
		.data	  = TPBRT_NULL,
		.count	  = 0u,
		.capacity = 0u,
	};
	tpbrt_error_t err = tpbrt_image_collect(scene, convert, images, &requests);

		if (err == TPBRT_ERROR_NONE && requests.count > 0u) {
			images->images = tpbrt_calloc(requests.count, sizeof(tpbrt_image_t));
			err			   = images->images == TPBRT_NULL ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_NONE;
				if (err == TPBRT_ERROR_NONE) { images->images_count = requests.count; }
		}
		for (tpbrt_size_t i = 0u; i < requests.count && err == TPBRT_ERROR_NONE; ++i) {
				if ((images->images[i].format == TPBRT_IMAGE_FORMAT_U8 && images->images[i].u8_pixels == TPBRT_NULL) ||
					(images->images[i].format == TPBRT_IMAGE_FORMAT_U16 && images->images[i].u16_pixels == TPBRT_NULL) ||
					(images->images[i].format == TPBRT_IMAGE_FORMAT_F32 && images->images[i].f32_pixels == TPBRT_NULL)) {
					err = tpbrt_image_make_file(&requests, i, settings, images->images);
				}
		}

	tpbrt_free(requests.data);
	return err;
}

void tpbrt_image_free(tpbrt_image_t* const image) {
		if (image == TPBRT_NULL) { return; }
	tpbrt_string_free(&image->file_name);
		switch (image->format) {
		case TPBRT_IMAGE_FORMAT_U8:
			tpbrt_free(image->u8_pixels);
			image->u8_pixels = TPBRT_NULL;
			break;
		case TPBRT_IMAGE_FORMAT_U16:
			tpbrt_free(image->u16_pixels);
			image->u16_pixels = TPBRT_NULL;
			break;
		case TPBRT_IMAGE_FORMAT_F32:
			tpbrt_free(image->f32_pixels);
			image->f32_pixels = TPBRT_NULL;
			break;
		default: break;
		}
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
