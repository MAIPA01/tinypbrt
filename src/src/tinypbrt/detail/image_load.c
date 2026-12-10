#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/path_internal.h>
#include <tinypbrt/detail/scene_internal.h>

// TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES (built only with TINYPBRT_ENABLE_LOAD_IMAGES): every object with an image asks for
// it with a request (file name and conversion). Equal requests share one image, every file is read and decoded once and
// the images of all requests of that file are made from it.

/**
 * @brief Image asked for by an object.
 * @ingroup image-private
 */
typedef struct tpbrt_image_request_t {
	/// @brief File name as written in the scene (a view into the scene).
	tpbrt_string_t file_name;
	/// @brief TPBRT_FALSE keeps the pixels of the file (TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR), encoding and
	/// gamma are 0 then.
	tpbrt_bool_t convert;
	/// @brief Decoding of integer values.
	tpbrt_texture_encoding_t encoding;
	/// @brief Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
	tpbrt_float_t gamma;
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
	return tpbrt_string_equals(a->file_name, b->file_name) == TPBRT_TRUE && a->convert == b->convert &&
			   a->encoding == b->encoding && a->gamma == b->gamma ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

/**
 * @brief Finds an equal request or appends a new one.
 * @param requests Requests.
 * @param request Request.
 * @param out_handle Handle of the image (TPBRT_IMAGE_IDX_INVALID for an empty file name).
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_image_request_add(tpbrt_image_requests_t* const requests, const tpbrt_image_request_t request,
  tpbrt_image_handle_t* const out_handle) {
	static const tpbrt_size_t INITIAL_CAPACITY = 8u;
	out_handle->image_idx					   = TPBRT_IMAGE_IDX_INVALID;
		if (tpbrt_string_empty(request.file_name) == TPBRT_TRUE) { return TPBRT_SUCCESS; }

		for (tpbrt_size_t i = 0u; i < requests->count; ++i) {
				if (tpbrt_image_request_equals(&requests->data[i], &request) == TPBRT_TRUE) {
					out_handle->image_idx = (tpbrt_image_idx_t)i;
					return TPBRT_SUCCESS;
				}
		}

		if (requests->count == requests->capacity) {
			const tpbrt_size_t capacity		   = requests->capacity == 0u ? INITIAL_CAPACITY : requests->capacity * 2u;
			tpbrt_image_request_t* const grown = tpbrt_realloc(requests->data, capacity * sizeof(tpbrt_image_request_t));
				if (grown == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
			requests->data	   = grown;
			requests->capacity = capacity;
		}
	out_handle->image_idx			  = (tpbrt_image_idx_t)requests->count;
	requests->data[requests->count++] = request;
	return TPBRT_SUCCESS;
}

/**
 * @brief Request of an image of a file name (an empty name asks for nothing).
 * @param file_name File name.
 * @param convert TPBRT_TRUE to convert the image to linear floats.
 * @param encoding Decoding of integer values.
 * @param gamma Exponent of TPBRT_TEXTURE_ENCODING_GAMMA.
 * @ingroup image-private
 */
static tpbrt_image_request_t tpbrt_image_request(const tpbrt_string_t file_name, const tpbrt_bool_t convert,
  const tpbrt_texture_encoding_t encoding, const tpbrt_float_t gamma) {
		if (convert == TPBRT_FALSE) {
			return (tpbrt_image_request_t) { .file_name = file_name, .convert = TPBRT_FALSE, .encoding = 0, .gamma = 0.0f };
		}
	return (tpbrt_image_request_t) { .file_name = file_name, .convert = TPBRT_TRUE, .encoding = encoding, .gamma = gamma };
}

/**
 * @brief Request of the image of a texture (image maps only, an empty file name otherwise).
 * @ingroup image-private
 */
static tpbrt_image_request_t tpbrt_image_texture_request(const tpbrt_texture_t* const texture, const tpbrt_bool_t convert) {
		if (texture->tex_class != TPBRT_TEXTURE_CLASS_IMAGE_MAP) {
			return tpbrt_image_request(TPBRT_EMPTY_STRING, TPBRT_FALSE, 0, 0.0f);
		}
	const tpbrt_texture_image_map_params_t* const map = &texture->as.image_map;
	return tpbrt_image_request(map->file_name, convert, map->encoding, tpbrt_image_map_gamma(map));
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
 * @brief File name of the image of an area light (empty when it has none).
 * @ingroup image-private
 */
static tpbrt_string_t tpbrt_image_area_light_file(const tpbrt_area_light_t* const light) {
	return light->type == TPBRT_AREA_LIGHT_TYPE_DIFFUSE ? light->as.diffuse.file_name : TPBRT_EMPTY_STRING;
}

/**
 * @brief Allocates the handle array of a list (TPBRT_NULL for an empty list).
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_image_alloc_handles(const tpbrt_size_t count, tpbrt_image_handle_t** const out_handles) {
	*out_handles = TPBRT_NULL;
		if (count == 0u) { return TPBRT_SUCCESS; }
	*out_handles = tpbrt_malloc(count * sizeof(tpbrt_image_handle_t));
	return *out_handles == TPBRT_NULL ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_SUCCESS;
}

/**
 * @brief Collects the requests of every object and fills the handle arrays of the extension. Images of lights are sRGB
 * and normal maps linear in pbrt-v4.
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_image_collect(const tpbrt_scene_t* const scene, const tpbrt_bool_t convert,
  tpbrt_scene_images_t* const images, tpbrt_image_requests_t* const requests) {
	const tpbrt_size_t textures	 = scene->textures.count;
	const tpbrt_size_t materials = scene->materials.count;
	const tpbrt_size_t sources	 = scene->lights.lights_sources.count;
	const tpbrt_size_t areas	 = scene->lights.area_lights.count;

	tpbrt_result_t res			 = tpbrt_image_alloc_handles(textures, &images->textures);
		if (res == TPBRT_SUCCESS) { res = tpbrt_image_alloc_handles(materials, &images->materials); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_image_alloc_handles(sources, &images->light_sources); }
		if (res == TPBRT_SUCCESS) { res = tpbrt_image_alloc_handles(areas, &images->area_lights); }

		for (tpbrt_size_t i = 0u; i < textures && res == TPBRT_SUCCESS; ++i) {
			res = tpbrt_image_request_add(requests, tpbrt_image_texture_request(&scene->textures.textures[i], convert),
			  &images->textures[i]);
		}
		for (tpbrt_size_t i = 0u; i < materials && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_string_t file = tpbrt_image_material_normal_map(&scene->materials.materials[i]);
			res = tpbrt_image_request_add(requests, tpbrt_image_request(file, convert, TPBRT_TEXTURE_ENCODING_LINEAR, 1.0f),
			  &images->materials[i]);
		}
		for (tpbrt_size_t i = 0u; i < sources && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_string_t file = tpbrt_image_light_source_file(&scene->lights.lights_sources.lights[i]);
			res = tpbrt_image_request_add(requests, tpbrt_image_request(file, convert, TPBRT_TEXTURE_ENCODING_SRGB, 1.0f),
			  &images->light_sources[i]);
		}
		for (tpbrt_size_t i = 0u; i < areas && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_string_t file = tpbrt_image_area_light_file(&scene->lights.area_lights.lights[i]);
			res = tpbrt_image_request_add(requests, tpbrt_image_request(file, convert, TPBRT_TEXTURE_ENCODING_SRGB, 1.0f),
			  &images->area_lights[i]);
		}
	return res;
}

#pragma endregion

#pragma region READING

/**
 * @brief Reads and decodes a file.
 * @param file_name File name from the scene.
 * @param base_directory Directory of relative paths.
 * @param out_raw Decoded file.
 * @return Result code.
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_image_read(const tpbrt_string_t file_name, const tpbrt_string_t base_directory,
  tpbrt_image_t* const out_raw) {
	tpbrt_string_t path;
	tpbrt_result_t res = tpbrt_path_resolve(base_directory, file_name, &path);
		if (res != TPBRT_SUCCESS) { return res; }

	tpbrt_string_t data;
	res = tpbrt_file_read(path.data, &data);
	tpbrt_string_free(&path);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_image_decode((const tpbrt_byte_t*)data.data, data.size, out_raw);
	tpbrt_string_free(&data);
	return res;
}

/**
 * @brief Makes the images of every request of the file of request first from one decoded file. An image is made when
 * its file name is set (requests never have an empty file name).
 * @param requests Requests.
 * @param first First request of the file without an image.
 * @param settings Load settings.
 * @param images Images of the requests.
 * @return Result code.
 * @ingroup image-private
 */
static tpbrt_result_t tpbrt_image_make_file(const tpbrt_image_requests_t* const requests, const tpbrt_size_t first,
  const tpbrt_load_settings_t* const settings, tpbrt_image_t* const images) {
	const tpbrt_string_t file_name = requests->data[first].file_name;
	tpbrt_image_t raw			   = { .file_name = TPBRT_EMPTY_STRING, .f32_pixels = TPBRT_NULL };
	tpbrt_result_t res			   = tpbrt_image_read(file_name, settings->base_directory, &raw);

		for (tpbrt_size_t i = first; i < requests->count && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_image_request_t* const request = &requests->data[i];
				if (tpbrt_string_equals(request->file_name, file_name) == TPBRT_FALSE) { continue; }

				// requests are unique, so at most one keeps the file as it is and takes the decoded pixels
				if (request->convert == TPBRT_FALSE) {
					images[i]	  = raw;
					raw.u8_pixels = TPBRT_NULL;
				}
				else { res = tpbrt_image_convert_to_linear(&raw, request->encoding, request->gamma, &images[i]); }
				if (res == TPBRT_SUCCESS) { res = tpbrt_string_copy(&images[i].file_name, file_name); }
		}
	tpbrt_image_free(&raw);
	return res;
}

#pragma endregion

tpbrt_result_t tpbrt_scene_load_images(const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const scene) {
		if (settings == TPBRT_NULL || scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_scene_images_t* const images = tpbrt_calloc(1u, sizeof(tpbrt_scene_images_t));
		if (images == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	images->header.type = TPBRT_SCENE_EXTENSION_TYPE_IMAGES;
	images->header.size = (tpbrt_uint_t)sizeof(tpbrt_scene_images_t);
	// owned by the scene from now on, so every error below leaves it to tpbrt_scene_free
	tpbrt_scene_append_extension(scene, &images->header);

	const tpbrt_bool_t convert		= tpbrt_load_settings_has(settings, TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR);
	tpbrt_image_requests_t requests = { .data = TPBRT_NULL, .count = 0u, .capacity = 0u };
	tpbrt_result_t res				= tpbrt_image_collect(scene, convert, images, &requests);

		if (res == TPBRT_SUCCESS && requests.count > 0u) {
			images->images = tpbrt_calloc(requests.count, sizeof(tpbrt_image_t));
			res			   = images->images == TPBRT_NULL ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_SUCCESS;
				if (res == TPBRT_SUCCESS) { images->images_count = requests.count; }
		}
		for (tpbrt_size_t i = 0u; i < requests.count && res == TPBRT_SUCCESS; ++i) {
				if (images->images[i].file_name.data == TPBRT_NULL) {
					res = tpbrt_image_make_file(&requests, i, settings, images->images);
				}
		}

	tpbrt_free(requests.data);
	return res;
}
