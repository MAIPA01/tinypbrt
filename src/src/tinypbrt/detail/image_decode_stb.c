// stb_image decoder (built only with TINYPBRT_ENABLE_LOAD_IMAGES).
#include <tinypbrt/pch.h>

#include <tinypbrt/detail/image_internal.h>

#include <tinypbrt/detail/stb_image_internal.h>

tpbrt_result_t tpbrt_image_decode_stb(const tpbrt_byte_t* const data, const tpbrt_size_t size, tpbrt_image_t* const out_image) {
		if (data == TPBRT_NULL || out_image == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }
		if (size > (tpbrt_size_t)INT_MAX) { return TPBRT_ERROR_INVALID_IMAGE; }

	// stb_image takes and writes int
	const int length			  = (int)size;
	int width					  = 0;
	int height					  = 0;
	int channels				  = 0;
	void* pixels				  = TPBRT_NULL;
	TPBRT_STB_IMAGE_OUT_OF_MEMORY = TPBRT_FALSE;
		// the bit depth of the file is kept: floats for HDR, 16 bit for 16 bit PNG and PNM, 8 bit for the rest
		if (stbi_is_hdr_from_memory(data, length) != 0) {
			pixels			  = stbi_loadf_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_F32;
			out_image->linear = TPBRT_TRUE;
		}
		else if (stbi_is_16_bit_from_memory(data, length) != 0) {
			pixels			  = stbi_load_16_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_U16;
			out_image->linear = TPBRT_FALSE;
		}
		else {
			pixels			  = stbi_load_from_memory(data, length, &width, &height, &channels, 0);
			out_image->format = TPBRT_IMAGE_FORMAT_U8;
			out_image->linear = TPBRT_FALSE;
		}
		if (pixels == TPBRT_NULL) {
			return TPBRT_STB_IMAGE_OUT_OF_MEMORY == TPBRT_TRUE ? TPBRT_ERROR_OUT_OF_MEMORY : TPBRT_ERROR_INVALID_IMAGE;
		}

		switch (out_image->format) {
		case TPBRT_IMAGE_FORMAT_U8:	 out_image->u8_pixels = (tpbrt_uchar_t*)pixels; break;
		case TPBRT_IMAGE_FORMAT_U16: out_image->u16_pixels = (tpbrt_ushort_t*)pixels; break;
		default:					 out_image->f32_pixels = (tpbrt_float_t*)pixels; break;
		}
	out_image->width	= (tpbrt_uint_t)width;
	out_image->height	= (tpbrt_uint_t)height;
	out_image->channels = (tpbrt_image_channels_t)channels;
	return TPBRT_SUCCESS;
}
