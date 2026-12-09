// tinyexr glue (TINYPBRT_ENABLE_LOAD_IMAGES). tinyexr v3 is pure C11 and takes an allocator, so every byte it
// allocates comes from the allocator of the scene, like the rest of the loading.

#if defined(TINYPBRT_ENABLE_LOAD_IMAGES)

#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/memory_internal.h>

#include <exr.h>

/**
 * @brief Channels of an image: gray, RGB or RGBA.
 * @ingroup image-private
 */
enum { TPBRT_IMAGE_EXR_MAX_CHANNELS = 4 };

/**
 * @brief Channels of the part in the order of the output image.
 * @ingroup image-private
 */
typedef struct tpbrt_image_exr_channels_t {
	/// @brief Index of the channel in the part.
	tpbrt_int_t index[TPBRT_IMAGE_EXR_MAX_CHANNELS];
	/// @brief Count of channels.
	tpbrt_uint_t count;
} tpbrt_image_exr_channels_t;

/**
 * @brief alloc of tinyexr.
 * @ingroup image-private
 */
static void* tpbrt_image_exr_alloc(void* const user, const size_t size) {
	(void)user;
	return tpbrt_malloc((tpbrt_size_t)size);
}

/**
 * @brief free of tinyexr.
 * @ingroup image-private
 */
static void tpbrt_image_exr_free(void* const user, void* const ptr) {
	(void)user;
	tpbrt_free(ptr);
}

/**
 * @brief Error code of a result of tinyexr.
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_exr_error(const exr_result result) {
		if (result == EXR_SUCCESS) { return TPBRT_ERROR_NONE; }
	return result == EXR_ERROR_OUT_OF_MEMORY ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_INVALID_IMAGE;
}

/**
 * @brief Index of the full resolution channel with a name (-1 when there is none).
 * @ingroup image-private
 */
static tpbrt_int_t tpbrt_image_exr_find_channel(const exr_header* const header, const tpbrt_char_t* const name) {
		for (tpbrt_int_t c = 0; c < header->num_channels; ++c) {
			const exr_channel* const channel = &header->channels[c];
				if (strcmp(channel->name, name) == 0) { return channel->x_sampling == 1 && channel->y_sampling == 1 ? c : -1; }
		}
	return -1;
}

/**
 * @brief One channel is gray, otherwise R, G, B and the optional A are taken.
 * @return TPBRT_FALSE when the part has none of these.
 * @ingroup image-private
 */
static tpbrt_bool_t tpbrt_image_exr_select_channels(const exr_header* const header,
													tpbrt_image_exr_channels_t* const out_channels) {
		if (header->num_channels == 1) {
			out_channels->index[0] = 0;
			out_channels->count	   = 1u;
			return header->channels[0].x_sampling == 1 && header->channels[0].y_sampling == 1 ? TPBRT_TRUE : TPBRT_FALSE;
		}

	static const tpbrt_char_t* const Names[TPBRT_IMAGE_EXR_MAX_CHANNELS] = { "R", "G", "B", "A" };
	static const tpbrt_uint_t Rgb										 = 3u;
		for (tpbrt_uint_t c = 0u; c < TPBRT_IMAGE_EXR_MAX_CHANNELS; ++c) {
			out_channels->index[c] = tpbrt_image_exr_find_channel(header, Names[c]);
		}
	out_channels->count = out_channels->index[TPBRT_IMAGE_EXR_MAX_CHANNELS - 1u] < 0 ? Rgb : TPBRT_IMAGE_EXR_MAX_CHANNELS;
	return out_channels->index[0] >= 0 && out_channels->index[1] >= 0 && out_channels->index[2] >= 0 ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Interleaves the selected planes of the part as floats (HALF and UINT are converted).
 * @param part Part.
 * @param channels Selected channels.
 * @param out_pixels Output pixels (width * height * channels->count floats).
 * @return Error code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_INVALID_IMAGE, TPBRT_ERROR_NONE).
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_exr_interleave(const exr_part* const part, const tpbrt_image_exr_channels_t* const channels,
												tpbrt_float_t* const out_pixels) {
	const tpbrt_size_t count   = (tpbrt_size_t)part->width * (tpbrt_size_t)part->height;
	tpbrt_float_t* const plane = tpbrt_malloc(count * sizeof(tpbrt_float_t));
		if (plane == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	tpbrt_error_t err = TPBRT_ERROR_NONE;
		for (tpbrt_uint_t c = 0u; c < channels->count && err == TPBRT_ERROR_NONE; ++c) {
			const int32_t index = channels->index[c];
			err = tpbrt_image_exr_error(exr_convert_pixels(plane, EXR_PIXEL_FLOAT, part->images[index],
														   part->header.channels[index].pixel_type, count, EXR_CONVERT_RAW));
				for (tpbrt_size_t i = 0u; i < count && err == TPBRT_ERROR_NONE; ++i) {
					out_pixels[(i * channels->count) + c] = plane[i];
				}
		}
	tpbrt_free(plane);
	return err;
}

/**
 * @brief Decodes the pixels of a flat part.
 * @ingroup image-private
 */
static tpbrt_error_t tpbrt_image_exr_decode_part(const exr_allocator* const allocator, const exr_part* const part,
												 tpbrt_image_t* const out_image) {
		if (part->width <= 0 || part->height <= 0 || part->images == TPBRT_NULL) { return TPBRT_ERROR_INVALID_IMAGE; }

	static const tpbrt_uint_t Rgba = TPBRT_IMAGE_EXR_MAX_CHANNELS;
	tpbrt_float_t* pixels		   = TPBRT_NULL;
	tpbrt_uint_t channels_count	   = 0u;
		if (exr_part_is_luminance_chroma(part) != 0) {
			// subsampled chroma, tinyexr reconstructs the colors
			tpbrt_int_t width  = 0;
			tpbrt_int_t height = 0;
			tpbrt_error_t err  = tpbrt_image_exr_error(exr_part_yc_to_rgba_float(allocator, part, &pixels, &width, &height));
				if (err != TPBRT_ERROR_NONE) { return err; }
			channels_count = Rgba;
		}
		else {
			tpbrt_image_exr_channels_t channels;
				if (tpbrt_image_exr_select_channels(&part->header, &channels) == TPBRT_FALSE) {
					return TPBRT_ERROR_INVALID_IMAGE;
				}

			const tpbrt_size_t values = (tpbrt_size_t)part->width * (tpbrt_size_t)part->height * channels.count;
			pixels					  = tpbrt_malloc(values * sizeof(tpbrt_float_t));
				if (pixels == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

			const tpbrt_error_t err = tpbrt_image_exr_interleave(part, &channels, pixels);
				if (err != TPBRT_ERROR_NONE) {
					tpbrt_free(pixels);
					return err;
				}
			channels_count = channels.count;
		}

	out_image->f32_pixels = pixels;
	out_image->width	  = (tpbrt_uint_t)part->width;
	out_image->height	  = (tpbrt_uint_t)part->height;
	out_image->channels	  = channels_count;
	out_image->format	  = TPBRT_IMAGE_FORMAT_F32;
	out_image->linear	  = TPBRT_TRUE;
	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_image_decode_exr(const tpbrt_byte_t* const data, const tpbrt_size_t size, tpbrt_image_t* const out_image) {
		if (data == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const exr_allocator allocator = { TPBRT_NULL, tpbrt_image_exr_alloc, tpbrt_image_exr_free };
	exr_image file;
	memset(&file, 0, sizeof(file));
	tpbrt_error_t err	 = tpbrt_image_exr_error(exr_load_from_memory(data, size, &allocator, &file));

	// the first part with flat pixels (deep parts hold samples, not an image)
	const exr_part* part = TPBRT_NULL;
		for (tpbrt_int_t p = 0; err == TPBRT_ERROR_NONE && part == TPBRT_NULL && p < file.num_parts; ++p) {
				if (file.parts[p].is_deep == 0) { part = &file.parts[p]; }
		}
		if (err == TPBRT_ERROR_NONE) {
			err = part != TPBRT_NULL ? tpbrt_image_exr_decode_part(&allocator, part, out_image) : TPBRT_ERROR_INVALID_IMAGE;
		}
	exr_image_free(&file);
	return err;
}
#endif
