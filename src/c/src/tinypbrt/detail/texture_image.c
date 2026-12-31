#include <tinypbrt/pch.h>

#include <tinypbrt/detail/texture_image_internal.h>

#include <tinypbrt/detail/color_internal.h>
#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/image_internal.h>
#include <tinypbrt/detail/memory_internal.h>
#include <tinypbrt/detail/noise_internal.h>
#include <tinypbrt/detail/scene_internal.h>
#include <tinypbrt/detail/spectrum_convert_internal.h>

// Every texture of the scene becomes a node: its inputs resolved once (constant spectra converted to rgb, references to
// other textures kept as indices), whether pbrt-v4 could evaluate it from (u, v) alone and the resolution its image would
// get. Textures only refer to textures defined before them, so nodes are prepared in the order of the list and an
// image is evaluated recursively from its inputs, pixel by pixel.

/**
 * @brief Most inputs of a texture (bilerp has four).
 * @ingroup texture-image-private
 */
#define TPBRT_TEXGEN_MAX_INPUTS 4u

/**
 * @brief Values of a texture: 1 used for float textures, 3 (rgb) for spectrum textures.
 * @ingroup texture-image-private
 */
#define TPBRT_TEXGEN_CHANNELS 3u

/**
 * @brief Deepest chain of textures evaluated (the recursion of the evaluation is bounded by it).
 * @ingroup texture-image-private
 */
#define TPBRT_TEXGEN_MAX_DEPTH 64u

/**
 * @brief Value of a texture at a point.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_value_t {
	/// @brief Values, a float texture has the same value in all three.
	tpbrt_float_t c[TPBRT_TEXGEN_CHANNELS];
} tpbrt_texgen_value_t;

/**
 * @brief Input of a texture: another texture or a constant.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_input_t {
	/// @brief Index of the input texture, TPBRT_TEXTURE_IDX_INVALID for a constant.
	tpbrt_texture_idx_t texture;
	/// @brief Constant value (rgb in the color space of the texture).
	tpbrt_texgen_value_t value;
	/// @brief Conversion of the input texture to the color space of the texture.
	tpbrt_color_conversion_t conversion;
} tpbrt_texgen_input_t;

/**
 * @brief Image an image map texture is sampled from.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_source_t {
	/// @brief Linear float image (pixels TPBRT_NULL until the source is needed).
	tpbrt_image_t linear;
	/// @brief TPBRT_TRUE when the pixels were allocated for the source (else they belong to the images extension).
	tpbrt_bool_t owned;
	/// @brief Float texture of an RGBA image whose alpha is not all 1: pbrt-v4 returns the alpha channel.
	tpbrt_bool_t use_alpha;
	/// @brief Conversion of the colors of the image to the color space of the texture.
	tpbrt_color_conversion_t conversion;
	/// @brief Image of the texture in the images extension.
	const tpbrt_image_t* image;
} tpbrt_texgen_source_t;

/**
 * @brief Texture prepared for the evaluation.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_node_t {
	/// @brief Texture.
	const tpbrt_texture_t* texture;
	/// @brief TPBRT_TRUE when the texture can be evaluated from (u, v) alone.
	tpbrt_bool_t renderable;
	/// @brief TPBRT_TRUE when the texture is evaluated (it gets an image or a texture with an image uses it).
	tpbrt_bool_t needed;
	/// @brief Length of the longest chain of inputs (1 for a texture without texture inputs).
	tpbrt_uint_t depth;
	/// @brief Width of the image chosen by the rules.
	tpbrt_uint_t width;
	/// @brief Height of the image chosen by the rules.
	tpbrt_uint_t height;
	/// @brief Inputs.
	tpbrt_texgen_input_t inputs[TPBRT_TEXGEN_MAX_INPUTS];
	/// @brief Number of inputs.
	tpbrt_uint_t inputs_count;
	/// @brief Image of an image map.
	tpbrt_texgen_source_t source;
} tpbrt_texgen_node_t;

/**
 * @brief State of the generation.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_t {
	/// @brief Load settings.
	const tpbrt_load_settings_t* settings;
	/// @brief Textures of the scene.
	const tpbrt_textures_list_t* textures;
	/// @brief Images extension, TPBRT_NULL without TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES.
	const tpbrt_scene_images_t* images;
	/// @brief One node per texture.
	tpbrt_texgen_node_t* nodes;
} tpbrt_texgen_t;

/**
 * @brief Point an image is evaluated at.
 * @ingroup texture-image-private
 */
typedef struct tpbrt_texgen_point_t {
	/// @brief U coordinate.
	tpbrt_float_t u;
	/// @brief V coordinate.
	tpbrt_float_t v;
	/// @brief Change of u from one pixel to the next one.
	tpbrt_float_t du;
	/// @brief Change of v from one row to the next one.
	tpbrt_float_t dv;
} tpbrt_texgen_point_t;

#pragma region PREPARATION

/**
 * @brief Checks if a texture class uses the 2D mapping of the texture.
 * @ingroup texture-image-private
 */
static tpbrt_bool_t tpbrt_texgen_uses_mapping(const tpbrt_texture_class_t tex_class) {
	return tex_class == TPBRT_TEXTURE_CLASS_BILERP || tex_class == TPBRT_TEXTURE_CLASS_CHECKERBOARD ||
			   tex_class == TPBRT_TEXTURE_CLASS_DOTS || tex_class == TPBRT_TEXTURE_CLASS_IMAGE_MAP ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

/**
 * @brief Collects the input handles of a texture in the order the evaluation reads them.
 * @param texture Texture.
 * @param out_handles Handles.
 * @return Number of handles, 0 for a class that cannot be evaluated from (u, v) (or has no inputs: image maps).
 * @ingroup texture-image-private
 */
static tpbrt_uint_t tpbrt_texgen_handles(const tpbrt_texture_t* const texture,
  const tpbrt_texture_handle_t* out_handles[TPBRT_TEXGEN_MAX_INPUTS]) {
	static const tpbrt_uint_t CHECKERBOARD2_D = 2u;
		switch (texture->tex_class) {
		case TPBRT_TEXTURE_CLASS_CONSTANT:	 out_handles[0] = &texture->as.constant.value; return 1u;
			case TPBRT_TEXTURE_CLASS_BILERP: {
				// order of the bilinear formula: v00, v10, v01, v11
				out_handles[0] = &texture->as.bilerp.v00;
				out_handles[1] = &texture->as.bilerp.v10;
				out_handles[2] = &texture->as.bilerp.v01;
				out_handles[3] = &texture->as.bilerp.v11;
				return TPBRT_TEXGEN_MAX_INPUTS;
			}
			case TPBRT_TEXTURE_CLASS_CHECKERBOARD: {
					if (texture->as.checkerboard.dimension != CHECKERBOARD2_D) { return 0u; }
				out_handles[0] = &texture->as.checkerboard.tex1;
				out_handles[1] = &texture->as.checkerboard.tex2;
				return 2u;
			}
			case TPBRT_TEXTURE_CLASS_DOTS: {
				// pbrt-v4 uses "inside" outside of the dots and "outside" inside of them
				out_handles[0] = &texture->as.dots.outside;
				out_handles[1] = &texture->as.dots.inside;
				return 2u;
			}
			case TPBRT_TEXTURE_CLASS_MIX: {
				out_handles[0] = &texture->as.mix.tex1;
				out_handles[1] = &texture->as.mix.tex2;
				out_handles[2] = &texture->as.mix.amount;
				return 3u;
			}
			case TPBRT_TEXTURE_CLASS_SCALE: {
				out_handles[0] = &texture->as.scale.tex;
				out_handles[1] = &texture->as.scale.scale;
				return 2u;
			}
		default: return 0u;
		}
}

/**
 * @brief Resolves an input handle: a reference to a renderable texture defined before, or a constant spectrum.
 * @param gen Generation state.
 * @param idx Index of the texture of the handle.
 * @param handle Handle.
 * @param out_input Input.
 * @param out_ok TPBRT_FALSE when the input cannot be evaluated.
 * @return Result code (errors of tpbrt_spectrum_to_rgb()).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_resolve_input(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx,
  const tpbrt_texture_handle_t* const handle, tpbrt_texgen_input_t* const out_input, tpbrt_bool_t* const out_ok) {
	const tpbrt_texture_t* const texture = &gen->textures->textures[idx];
	out_input->texture					 = TPBRT_TEXTURE_IDX_INVALID;
		if (handle->value_type == TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX) {
			const tpbrt_texture_idx_t input = handle->as.texture_idx;
			*out_ok			   = input < idx && gen->nodes[input].renderable == TPBRT_TRUE ? TPBRT_TRUE : TPBRT_FALSE;
			out_input->texture = input;
				if (*out_ok == TPBRT_TRUE) {
					tpbrt_color_conversion_init(gen->textures->textures[input].color_space, texture->color_space, TPBRT_TRUE,
					  &out_input->conversion);
				}
			return TPBRT_SUCCESS;
		}

	// like TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB converts texture values
	tpbrt_rgb_t rgb;
	const tpbrt_result_t res = tpbrt_spectrum_to_rgb(&handle->as.spectrum, gen->settings->base_directory, texture->color_space,
	  TPBRT_SPECTRUM_USAGE_REFLECTANCE, &rgb);
		if (res != TPBRT_SUCCESS) { return res; }
	out_input->value.c[0] = rgb.r;
	out_input->value.c[1] = rgb.g;
	out_input->value.c[2] = rgb.b;
	*out_ok				  = TPBRT_TRUE;
	return TPBRT_SUCCESS;
}

/**
 * @brief Clamps a resolution to [1, TPBRT_TEXTURE_IMAGE_MAX_SIZE].
 * @ingroup texture-image-private
 */
static tpbrt_uint_t tpbrt_texgen_clamp_size(const tpbrt_float_t size) {
	static const tpbrt_float_t MAX_SIZE = (tpbrt_float_t)TPBRT_TEXTURE_IMAGE_MAX_SIZE;
		if (!(size >= 1.0f)) { return 1u; }
	return size >= MAX_SIZE ? TPBRT_TEXTURE_IMAGE_MAX_SIZE : (tpbrt_uint_t)ceilf(size);
}

/**
 * @brief Prepares an image map: its image in the images extension, resolution of the file times the mapping scale.
 * @ingroup texture-image-private
 */
static void tpbrt_texgen_prepare_image_map(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx,
  tpbrt_texgen_node_t* const node) {
	static const tpbrt_image_channels_t MAX_CHANNELS = TPBRT_IMAGE_CHANNELS_RGB_ALPHA;
		if (gen->images == TPBRT_NULL || gen->images->textures == TPBRT_NULL) { return; }

	const tpbrt_image_handle_t image_handle = gen->images->textures[idx];
		if (image_handle.image_idx == TPBRT_IMAGE_IDX_INVALID) { return; }

	const tpbrt_image_t* const image = &gen->images->images[image_handle.image_idx];
		if (tpbrt_image_pixels(image) == TPBRT_NULL || image->channels == 0u || image->channels > MAX_CHANNELS) { return; }

	const tpbrt_texture_mapping_uv_params_t* const uv = &node->texture->mapping_as.uv;
	node->source.image								  = image;
	tpbrt_color_conversion_init(image->color_space, node->texture->color_space, TPBRT_TRUE, &node->source.conversion);
	node->width		 = tpbrt_texgen_clamp_size((tpbrt_float_t)image->width * fabsf(uv->u_scale));
	node->height	 = tpbrt_texgen_clamp_size((tpbrt_float_t)image->height * fabsf(uv->v_scale));
	node->renderable = TPBRT_TRUE;
}

/**
 * @brief Resolution of a texture combining others ("mix", "scale"): the largest of its texture inputs, 1 x 1 when every
 * input is a constant.
 * @ingroup texture-image-private
 */
static void tpbrt_texgen_combined_resolution(const tpbrt_texgen_t* const gen, tpbrt_texgen_node_t* const node) {
	node->width	 = 1u;
	node->height = 1u;
		for (tpbrt_uint_t i = 0u; i < node->inputs_count; ++i) {
			const tpbrt_texture_idx_t input = node->inputs[i].texture;
				if (input == TPBRT_TEXTURE_IDX_INVALID) { continue; }
			const tpbrt_texgen_node_t* const source = &gen->nodes[input];
			node->width								= source->width > node->width ? source->width : node->width;
			node->height							= source->height > node->height ? source->height : node->height;
		}
}

/**
 * @brief Prepares the inputs of a procedural texture and its resolution.
 * @return Result code (errors of tpbrt_spectrum_to_rgb()).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_prepare_inputs(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx,
  tpbrt_texgen_node_t* const node) {
	const tpbrt_texture_handle_t* handles[TPBRT_TEXGEN_MAX_INPUTS] = { TPBRT_NULL, TPBRT_NULL, TPBRT_NULL, TPBRT_NULL };
	node->inputs_count											   = tpbrt_texgen_handles(node->texture, handles);
		if (node->inputs_count == 0u) { return TPBRT_SUCCESS; }

	tpbrt_bool_t renderable = TPBRT_TRUE;
	node->depth				= 1u;
		for (tpbrt_uint_t i = 0u; i < node->inputs_count && renderable == TPBRT_TRUE; ++i) {
			const tpbrt_result_t res = tpbrt_texgen_resolve_input(gen, idx, handles[i], &node->inputs[i], &renderable);
				if (res != TPBRT_SUCCESS) { return res; }
			const tpbrt_texture_idx_t input = node->inputs[i].texture;
				if (renderable == TPBRT_TRUE && input != TPBRT_TEXTURE_IDX_INVALID &&
					gen->nodes[input].depth + 1u > node->depth) {
					node->depth = gen->nodes[input].depth + 1u;
				}
		}
	node->renderable = renderable == TPBRT_TRUE && node->depth <= TPBRT_TEXGEN_MAX_DEPTH ? TPBRT_TRUE : TPBRT_FALSE;

	const tpbrt_texture_class_t tex_class = node->texture->tex_class;
		if (tex_class == TPBRT_TEXTURE_CLASS_CONSTANT) {
			node->width	 = 1u;
			node->height = 1u;
		}
		else if (tex_class == TPBRT_TEXTURE_CLASS_MIX || tex_class == TPBRT_TEXTURE_CLASS_SCALE) {
			tpbrt_texgen_combined_resolution(gen, node);
		}
		else {
			node->width	 = gen->settings->texture_image_width;
			node->height = gen->settings->texture_image_height;
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Prepares the node of a texture (its inputs are prepared already).
 * @return Result code (errors of tpbrt_spectrum_to_rgb()).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_prepare(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx) {
	tpbrt_texgen_node_t* const node = &gen->nodes[idx];
	node->texture					= &gen->textures->textures[idx];
	node->depth						= 1u;
		// spherical, cylindrical and planar mappings need the point on the surface, not only (u, v)
		if (tpbrt_texgen_uses_mapping(node->texture->tex_class) == TPBRT_TRUE &&
			node->texture->mapping != TPBRT_TEXTURE_MAPPING_UV) {
			return TPBRT_SUCCESS;
		}
		if (node->texture->tex_class == TPBRT_TEXTURE_CLASS_IMAGE_MAP) {
			tpbrt_texgen_prepare_image_map(gen, idx, node);
			return TPBRT_SUCCESS;
		}
		// procedural textures are only evaluated (and their spectra converted) when they are generated
		if (tpbrt_load_settings_has(gen->settings, TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES) == TPBRT_FALSE) {
			return TPBRT_SUCCESS;
		}
	return tpbrt_texgen_prepare_inputs(gen, idx, node);
}

/**
 * @brief Checks if a texture gets an image: image maps with TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS,
 * procedural textures with TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES.
 * @ingroup texture-image-private
 */
static tpbrt_bool_t tpbrt_texgen_wanted(const tpbrt_texgen_t* const gen, const tpbrt_texgen_node_t* const node) {
		if (node->renderable == TPBRT_FALSE) { return TPBRT_FALSE; }
	const tpbrt_load_option_flag_t flag = node->texture->tex_class == TPBRT_TEXTURE_CLASS_IMAGE_MAP ?
											TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS :
											TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES;
	return tpbrt_load_settings_has(gen->settings, flag);
}

/**
 * @brief Final resolution of the image of a texture: the rules, changed by the callback of the options.
 * @return TPBRT_FALSE when the texture gets no image.
 * @ingroup texture-image-private
 */
static tpbrt_bool_t tpbrt_texgen_resolution(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx,
  tpbrt_uint_t* const out_width, tpbrt_uint_t* const out_height) {
	*out_width	= gen->nodes[idx].width;
	*out_height = gen->nodes[idx].height;
		if (gen->settings->texture_image_resolution == TPBRT_NULL) { return TPBRT_TRUE; }

		if (gen->settings->texture_image_resolution(gen->settings->texture_image_user_data, gen->textures, idx, out_width,
			  out_height) == TPBRT_FALSE ||
			*out_width == 0u || *out_height == 0u) {
			return TPBRT_FALSE;
		}
	*out_width	= *out_width > TPBRT_TEXTURE_IMAGE_MAX_SIZE ? TPBRT_TEXTURE_IMAGE_MAX_SIZE : *out_width;
	*out_height = *out_height > TPBRT_TEXTURE_IMAGE_MAX_SIZE ? TPBRT_TEXTURE_IMAGE_MAX_SIZE : *out_height;
	return TPBRT_TRUE;
}

/**
 * @brief Marks the inputs of every needed texture as needed (inputs come before the texture, so one pass from the end
 * reaches every input of an input).
 * @ingroup texture-image-private
 */
static void tpbrt_texgen_mark_inputs(const tpbrt_texgen_t* const gen) {
		for (tpbrt_size_t i = gen->textures->count; i-- > 0u;) {
			const tpbrt_texgen_node_t* const node = &gen->nodes[i];
				if (node->needed == TPBRT_FALSE) { continue; }
				for (tpbrt_uint_t k = 0u; k < node->inputs_count; ++k) {
						if (node->inputs[k].texture != TPBRT_TEXTURE_IDX_INVALID) {
							gen->nodes[node->inputs[k].texture].needed = TPBRT_TRUE;
						}
				}
		}
}

/**
 * @brief Makes the linear float image an image map is sampled from (decoded with the "encoding" of the texture, float
 * images are used as they are).
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_make_source(tpbrt_texgen_node_t* const node) {
	static const tpbrt_uint_t RGBA				= 4u;
	tpbrt_texgen_source_t* const source			= &node->source;
	const tpbrt_image_t* const image			= source->image;
	const tpbrt_texture_image_map_params_t* map = &node->texture->as.image_map;
		if (image->format == TPBRT_IMAGE_FORMAT_F32) {
			source->linear = *image;
			source->owned  = TPBRT_FALSE;
		}
		else {
			const tpbrt_result_t res =
			  tpbrt_image_convert_to_linear(image, map->encoding, tpbrt_image_map_gamma(map), &source->linear);
				if (res != TPBRT_SUCCESS) { return res; }
			source->owned = TPBRT_TRUE;
		}

	// pbrt-v4 keeps the alpha of an RGBA image only when it is not all 1, a float texture then returns it
	source->use_alpha = TPBRT_FALSE;
		if (node->texture->type == TPBRT_TEXTURE_TYPE_FLOAT && source->linear.channels == TPBRT_IMAGE_CHANNELS_RGB_ALPHA) {
			const tpbrt_size_t count		  = (tpbrt_size_t)source->linear.width * source->linear.height;
			const tpbrt_float_t* const pixels = source->linear.f32_pixels;
				for (tpbrt_size_t i = 0u; i < count && source->use_alpha == TPBRT_FALSE; ++i) {
						if (pixels[(i * RGBA) + RGBA - 1u] != 1.0f) { source->use_alpha = TPBRT_TRUE; }
				}
		}
	return TPBRT_SUCCESS;
}

#pragma endregion

#pragma region EVALUATION

static void tpbrt_texgen_eval(const tpbrt_texgen_t* gen, tpbrt_texture_idx_t idx, const tpbrt_texgen_point_t* point,
  tpbrt_texgen_value_t* out);

/**
 * @brief Converts the color space of a value.
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_convert(const tpbrt_color_conversion_t* const conversion,
  const tpbrt_texgen_value_t value) {
	const tpbrt_rgb_t rgb = tpbrt_color_conversion_apply(conversion, TPBRT_RGB(value.c[0], value.c[1], value.c[2]));
	return (tpbrt_texgen_value_t) {
		{ rgb.r, rgb.g, rgb.b }
	};
}

/**
 * @brief Value of an input at a point.
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_input(const tpbrt_texgen_t* const gen, const tpbrt_texgen_input_t* const input,
  const tpbrt_texgen_point_t* const point) {
		if (input->texture == TPBRT_TEXTURE_IDX_INVALID) { return input->value; }
	tpbrt_texgen_value_t value;
	tpbrt_texgen_eval(gen, input->texture, point, &value);
		// the values of float textures are not colors
		if (gen->nodes[input->texture].texture->type == TPBRT_TEXTURE_TYPE_FLOAT) { return value; }
	return tpbrt_texgen_convert(&input->conversion, value);
}

/**
 * @brief (1 - w) * a + w * b of every value.
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_lerp(const tpbrt_float_t w, const tpbrt_texgen_value_t a, const tpbrt_texgen_value_t b) {
	tpbrt_texgen_value_t out;
		for (tpbrt_uint_t c = 0u; c < TPBRT_TEXGEN_CHANNELS; ++c) { out.c[c] = (1.0f - w) * a.c[c] + w * b.c[c]; }
	return out;
}

/**
 * @brief Integral of the 1D checkerboard (d of pbrt-v4 Checkerboard()).
 * @ingroup texture-image-private
 */
static tpbrt_float_t tpbrt_texgen_checker_integral(const tpbrt_float_t x) {
	static const tpbrt_float_t TWO	= 2.0f;
	static const tpbrt_float_t HALF = 0.5f;
	const tpbrt_float_t y			= x / TWO - floorf(x / TWO) - HALF;
	return x / TWO + y * (1.0f - TWO * fabsf(y));
}

/**
 * @brief 1D checkerboard filtered with a triangle filter of radius r (bf of pbrt-v4 Checkerboard()): 1 on even cells,
 * -1 on odd cells.
 * @ingroup texture-image-private
 */
static tpbrt_float_t tpbrt_texgen_checker_filtered(const tpbrt_float_t x, const tpbrt_float_t r) {
	static const tpbrt_float_t TWO = 2.0f;
		if (floorf(x - r) == floorf(x + r)) {
			// parity without converting to an integer, which large values would overflow
			return fmodf(floorf(x), TWO) == 0.0f ? 1.0f : -1.0f;
		}
	return (tpbrt_texgen_checker_integral(x + r) - TWO * tpbrt_texgen_checker_integral(x) +
			 tpbrt_texgen_checker_integral(x - r)) /
		   (r * r);
}

/**
 * @brief Weight of tex2 of a 2D checkerboard antialiased over the pixel, like pbrt-v4 with the filter width of one
 * pixel.
 * @ingroup texture-image-private
 */
static tpbrt_float_t tpbrt_texgen_checkerboard_weight(const tpbrt_texture_mapping_uv_params_t* const uv,
  const tpbrt_texgen_point_t* const point) {
	static const tpbrt_float_t FILTER_SCALE = 1.5f;
	static const tpbrt_float_t HALF			= 0.5f;
	const tpbrt_float_t s					= uv->u_scale * point->u + uv->u_delta;
	const tpbrt_float_t t					= uv->v_scale * point->v + uv->v_delta;
	const tpbrt_float_t ds					= FILTER_SCALE * fabsf(uv->u_scale * point->du);
	const tpbrt_float_t dt					= FILTER_SCALE * fabsf(uv->v_scale * point->dv);
	return HALF - HALF * tpbrt_texgen_checker_filtered(s, ds) * tpbrt_texgen_checker_filtered(t, dt);
}

/**
 * @brief Checks if (s, t) is inside a polka dot (InsidePolkaDot of pbrt-v4).
 * @ingroup texture-image-private
 */
static tpbrt_bool_t tpbrt_texgen_inside_dot(const tpbrt_float_t s, const tpbrt_float_t t) {
	static const tpbrt_float_t RADIUS	 = 0.35f;
	static const tpbrt_float_t MAX_SHIFT = 0.5f - 0.35f;
	static const tpbrt_float_t HALF		 = 0.5f;
	static const tpbrt_float_t Z		 = 0.5f;
	// offsets of the noise lookups of pbrt-v4
	static const tpbrt_float_t S_OFFSET1 = 1.5f;
	static const tpbrt_float_t T_OFFSET1 = 2.8f;
	static const tpbrt_float_t S_OFFSET2 = 4.5f;
	static const tpbrt_float_t T_OFFSET2 = 9.8f;
	// the cell indices are integers in pbrt-v4, converting back to float keeps them exact
	const tpbrt_float_t s_cell			 = floorf(s + HALF);
	const tpbrt_float_t t_cell			 = floorf(t + HALF);
		if (tpbrt_noise(s_cell + HALF, t_cell + HALF, Z) <= 0.0f) { return TPBRT_FALSE; }

	const tpbrt_float_t s_center = s_cell + MAX_SHIFT * tpbrt_noise(s_cell + S_OFFSET1, t_cell + T_OFFSET1, Z);
	const tpbrt_float_t t_center = t_cell + MAX_SHIFT * tpbrt_noise(s_cell + S_OFFSET2, t_cell + T_OFFSET2, Z);
	const tpbrt_float_t ds		 = s - s_center;
	const tpbrt_float_t dt		 = t - t_center;
	return ds * ds + dt * dt < RADIUS * RADIUS ? TPBRT_TRUE : TPBRT_FALSE;
}

/**
 * @brief Wraps a texel coordinate (pbrt-v4 RemapPixelCoords).
 * @return TPBRT_FALSE when the texel is black (TPBRT_TEXTURE_WRAP_BLACK outside of the image).
 * @ingroup texture-image-private
 */
static tpbrt_bool_t tpbrt_texgen_wrap(const tpbrt_texture_wrap_t wrap, tpbrt_longlong_t* const coord, const tpbrt_uint_t size) {
	const tpbrt_longlong_t n = (tpbrt_longlong_t)size;
		switch (wrap) {
		case TPBRT_TEXTURE_WRAP_BLACK:	   return *coord >= 0 && *coord < n ? TPBRT_TRUE : TPBRT_FALSE;
			case TPBRT_TEXTURE_WRAP_CLAMP: {
					if (*coord < 0) { *coord = 0; }
					else if (*coord >= n) { *coord = n - 1; }
				return TPBRT_TRUE;
			}
		default: *coord = ((*coord % n) + n) % n; return TPBRT_TRUE;
		}
}

/**
 * @brief Mirrors the coordinates of a texel outside of an octahedral map (pbrt-v4 RemapPixelCoords), the result is still
 * wrapped when the texel is more than one image away.
 * @ingroup texture-image-private
 */
static void tpbrt_texgen_mirror_octahedral(tpbrt_longlong_t* const x, tpbrt_longlong_t* const y, const tpbrt_uint_t width,
  const tpbrt_uint_t height) {
	const tpbrt_longlong_t w = (tpbrt_longlong_t)width;
	const tpbrt_longlong_t h = (tpbrt_longlong_t)height;
		if (*x < 0 || *x >= w) {
			*x = *x < 0 ? -*x : 2 * w - 1 - *x;
			*y = h - 1 - *y;
		}
		if (*y < 0 || *y >= h) {
			*x = w - 1 - *x;
			*y = *y < 0 ? -*y : 2 * h - 1 - *y;
		}
}

/**
 * @brief Texel of an image map source as the texture reads it: gray for 1 or 2 channels, rgb for 3 or 4; a float
 * texture averages rgb or takes the alpha (tpbrt_texgen_source_t::use_alpha), and only the red channel of a point like
 * pbrt-v4.
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_texel(const tpbrt_texgen_node_t* const node, tpbrt_longlong_t x, tpbrt_longlong_t y) {
	static const tpbrt_image_channels_t RGB	  = TPBRT_IMAGE_CHANNELS_RGB;
	const tpbrt_texgen_source_t* const source = &node->source;
	const tpbrt_image_t* const image		  = &source->linear;
	const tpbrt_texture_wrap_t wrap			  = node->texture->as.image_map.wrap;
	tpbrt_texgen_value_t value				  = {
		{ 0.0f, 0.0f, 0.0f }
	};
		if (wrap == TPBRT_TEXTURE_WRAP_OCTAHEDRAL_SPHERE) { tpbrt_texgen_mirror_octahedral(&x, &y, image->width, image->height); }
		if (tpbrt_texgen_wrap(wrap, &x, image->width) == TPBRT_FALSE ||
			tpbrt_texgen_wrap(wrap, &y, image->height) == TPBRT_FALSE) {
			return value;
		}

	const tpbrt_float_t* const texel = &image->f32_pixels[((tpbrt_size_t)y * image->width + (tpbrt_size_t)x) * image->channels];
	const tpbrt_bool_t spectrum		 = node->texture->type == TPBRT_TEXTURE_TYPE_SPECTRUM ? TPBRT_TRUE : TPBRT_FALSE;
	const tpbrt_bool_t point = node->texture->as.image_map.filter == TPBRT_TEXTURE_FILTER_POINT ? TPBRT_TRUE : TPBRT_FALSE;
		if (image->channels < RGB || (spectrum == TPBRT_FALSE && point == TPBRT_TRUE)) {
			value.c[0] = value.c[1] = value.c[2] = texel[0];
			return value;
		}
		if (spectrum == TPBRT_TRUE) {
			value.c[0] = texel[0];
			value.c[1] = texel[1];
			value.c[2] = texel[2];
			return value;
		}
	const tpbrt_float_t v = source->use_alpha == TPBRT_TRUE ? texel[RGB] : (texel[0] + texel[1] + texel[2]) / 3.0f;
	value.c[0] = value.c[1] = value.c[2] = v;
	return value;
}

/**
 * @brief Samples an image map source at (s, t) with the filter of the texture (point, or bilinear for the others).
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_sample(const tpbrt_texgen_node_t* const node, const tpbrt_float_t s,
  const tpbrt_float_t t) {
	const tpbrt_image_t* const image = &node->source.linear;
	const tpbrt_float_t x			 = s * (tpbrt_float_t)image->width - 0.5f;
	const tpbrt_float_t y			 = t * (tpbrt_float_t)image->height - 0.5f;
		if (node->texture->as.image_map.filter == TPBRT_TEXTURE_FILTER_POINT) {
			return tpbrt_texgen_texel(node, (tpbrt_longlong_t)roundf(x), (tpbrt_longlong_t)roundf(y));
		}

	const tpbrt_float_t xf		   = floorf(x);
	const tpbrt_float_t yf		   = floorf(y);
	const tpbrt_float_t dx		   = x - xf;
	const tpbrt_float_t dy		   = y - yf;
	const tpbrt_longlong_t xi	   = (tpbrt_longlong_t)xf;
	const tpbrt_longlong_t yi	   = (tpbrt_longlong_t)yf;
	const tpbrt_texgen_value_t v00 = tpbrt_texgen_texel(node, xi, yi);
	const tpbrt_texgen_value_t v10 = tpbrt_texgen_texel(node, xi + 1, yi);
	const tpbrt_texgen_value_t v01 = tpbrt_texgen_texel(node, xi, yi + 1);
	const tpbrt_texgen_value_t v11 = tpbrt_texgen_texel(node, xi + 1, yi + 1);
	return tpbrt_texgen_lerp(dy, tpbrt_texgen_lerp(dx, v00, v10), tpbrt_texgen_lerp(dx, v01, v11));
}

/**
 * @brief Value of an image map texture (pbrt-v4 FloatImageTexture and SpectrumImageTexture): sampled with t flipped
 * (image rows go from the top), multiplied by "scale", inverted, spectrum values clamped at 0. Colors (3 or 4 channels)
 * get the color space of the texture.
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_image_map(const tpbrt_texgen_node_t* const node,
  const tpbrt_texgen_point_t* const point) {
	const tpbrt_texture_mapping_uv_params_t* const uv = &node->texture->mapping_as.uv;
	const tpbrt_texture_image_map_params_t* const map = &node->texture->as.image_map;
	const tpbrt_float_t s							  = uv->u_scale * point->u + uv->u_delta;
	const tpbrt_float_t t							  = uv->v_scale * point->v + uv->v_delta;
	tpbrt_texgen_value_t value						  = tpbrt_texgen_sample(node, s, 1.0f - t);
	const tpbrt_bool_t spectrum = node->texture->type == TPBRT_TEXTURE_TYPE_SPECTRUM ? TPBRT_TRUE : TPBRT_FALSE;
		for (tpbrt_uint_t c = 0u; c < TPBRT_TEXGEN_CHANNELS; ++c) {
			tpbrt_float_t v = map->scale * value.c[c];
				if (map->invert == TPBRT_TRUE) { v = 1.0f - v; }
			value.c[c] = (map->invert == TPBRT_TRUE || spectrum == TPBRT_TRUE) && v < 0.0f ? 0.0f : v;
		}
	const tpbrt_bool_t color =
	  spectrum == TPBRT_TRUE && node->source.linear.channels >= TPBRT_IMAGE_CHANNELS_RGB ? TPBRT_TRUE : TPBRT_FALSE;
	return color == TPBRT_TRUE ? tpbrt_texgen_convert(&node->source.conversion, value) : value;
}

/**
 * @brief Value of a procedural texture whose result depends on the position (bilerp, checkerboard, dots).
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_pattern(const tpbrt_texgen_t* const gen, const tpbrt_texgen_node_t* const node,
  const tpbrt_texgen_point_t* const point) {
	const tpbrt_texture_mapping_uv_params_t* const uv = &node->texture->mapping_as.uv;
	const tpbrt_float_t s							  = uv->u_scale * point->u + uv->u_delta;
	const tpbrt_float_t t							  = uv->v_scale * point->v + uv->v_delta;
		switch (node->texture->tex_class) {
			case TPBRT_TEXTURE_CLASS_BILERP: {
				const tpbrt_texgen_value_t bottom = tpbrt_texgen_lerp(s, tpbrt_texgen_input(gen, &node->inputs[0], point),
				  tpbrt_texgen_input(gen, &node->inputs[1], point));
				const tpbrt_texgen_value_t top	  = tpbrt_texgen_lerp(s, tpbrt_texgen_input(gen, &node->inputs[2], point),
				  tpbrt_texgen_input(gen, &node->inputs[3], point));
				return tpbrt_texgen_lerp(t, bottom, top);
			}
			case TPBRT_TEXTURE_CLASS_CHECKERBOARD: {
				const tpbrt_texgen_value_t zero = {
					{ 0.0f, 0.0f, 0.0f }
				};
				// like pbrt-v4, an input with weight 0 is not evaluated
				const tpbrt_float_t w			= tpbrt_texgen_checkerboard_weight(uv, point);
				const tpbrt_texgen_value_t tex1 = w != 1.0f ? tpbrt_texgen_input(gen, &node->inputs[0], point) : zero;
				const tpbrt_texgen_value_t tex2 = w != 0.0f ? tpbrt_texgen_input(gen, &node->inputs[1], point) : zero;
				return tpbrt_texgen_lerp(w, tex1, tex2);
			}
			default: {
				const tpbrt_uint_t input = tpbrt_texgen_inside_dot(s, t) == TPBRT_TRUE ? 0u : 1u;
				return tpbrt_texgen_input(gen, &node->inputs[input], point);
			}
		}
}

/**
 * @brief First channel of an input at a point (the value of a float input).
 * @ingroup texture-image-private
 */
static tpbrt_float_t tpbrt_texgen_input_float(const tpbrt_texgen_t* const gen, const tpbrt_texgen_input_t* const input,
  const tpbrt_texgen_point_t* const point) {
	// a copy: indexing the array of a returned struct (tpbrt_texgen_input(...).c[0]) is an MSVC extension in C (C4223)
	const tpbrt_texgen_value_t value = tpbrt_texgen_input(gen, input, point);
	return value.c[0];
}

/**
 * @brief Value of a texture combining others (mix, scale).
 * @ingroup texture-image-private
 */
static tpbrt_texgen_value_t tpbrt_texgen_combine(const tpbrt_texgen_t* const gen, const tpbrt_texgen_node_t* const node,
  const tpbrt_texgen_point_t* const point) {
	const tpbrt_texgen_value_t zero = {
		{ 0.0f, 0.0f, 0.0f }
	};
		if (node->texture->tex_class == TPBRT_TEXTURE_CLASS_MIX) {
			const tpbrt_float_t amount		= tpbrt_texgen_input_float(gen, &node->inputs[2], point);
			const tpbrt_texgen_value_t tex1 = amount != 1.0f ? tpbrt_texgen_input(gen, &node->inputs[0], point) : zero;
			const tpbrt_texgen_value_t tex2 = amount != 0.0f ? tpbrt_texgen_input(gen, &node->inputs[1], point) : zero;
			return tpbrt_texgen_lerp(amount, tex1, tex2);
		}

	const tpbrt_float_t scale = tpbrt_texgen_input_float(gen, &node->inputs[1], point);
		if (scale == 0.0f) { return zero; }
	tpbrt_texgen_value_t value = tpbrt_texgen_input(gen, &node->inputs[0], point);
		for (tpbrt_uint_t c = 0u; c < TPBRT_TEXGEN_CHANNELS; ++c) { value.c[c] *= scale; }
	return value;
}

/**
 * @brief Value of a texture at a point.
 * @param gen Generation state.
 * @param idx Index of a renderable texture.
 * @param point Point.
 * @param out Value (the same in all three for a float texture).
 * @ingroup texture-image-private
 */
static void tpbrt_texgen_eval(const tpbrt_texgen_t* const gen, const tpbrt_texture_idx_t idx,
  const tpbrt_texgen_point_t* const point, tpbrt_texgen_value_t* const out) {
	const tpbrt_texgen_node_t* const node = &gen->nodes[idx];
		switch (node->texture->tex_class) {
		case TPBRT_TEXTURE_CLASS_CONSTANT:	*out = node->inputs[0].value; break;
		case TPBRT_TEXTURE_CLASS_IMAGE_MAP: *out = tpbrt_texgen_image_map(node, point); break;
		case TPBRT_TEXTURE_CLASS_MIX:
		case TPBRT_TEXTURE_CLASS_SCALE:		*out = tpbrt_texgen_combine(gen, node, point); break;
		default:							*out = tpbrt_texgen_pattern(gen, node, point); break;
		}
		// a float texture keeps one value (constant spectra of float parameters are gray already)
		if (node->texture->type == TPBRT_TEXTURE_TYPE_FLOAT) { out->c[1] = out->c[2] = out->c[0]; }
}

/**
 * @brief Evaluates a texture at the center of every pixel of an image.
 * @param gen Generation state.
 * @param idx Index of the texture.
 * @param width Width.
 * @param height Height.
 * @param out_image Output image.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_render(const tpbrt_texgen_t* const gen, const tpbrt_size_t idx, const tpbrt_uint_t width,
  const tpbrt_uint_t height, tpbrt_image_t* const out_image) {
	const tpbrt_texture_t* const texture = gen->nodes[idx].texture;
	const tpbrt_uint_t channels			 = texture->type == TPBRT_TEXTURE_TYPE_SPECTRUM ? TPBRT_TEXGEN_CHANNELS : 1u;
	// at most TPBRT_TEXTURE_IMAGE_MAX_SIZE^2 * 3 values, which fits in 32 bits, the bytes may not
	const tpbrt_size_t values			 = (tpbrt_size_t)width * height * channels;
		if (values > SIZE_MAX / sizeof(tpbrt_float_t)) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	tpbrt_float_t* const pixels = tpbrt_malloc(values * sizeof(tpbrt_float_t));
		if (pixels == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

	static const tpbrt_float_t PIXEL_CENTER = 0.5f;
	tpbrt_texgen_point_t point;
	point.du = 1.0f / (tpbrt_float_t)width;
	point.dv = 1.0f / (tpbrt_float_t)height;
		for (tpbrt_uint_t y = 0u; y < height; ++y) {
			// row 0 is the top of the image, v = 1
			point.v = 1.0f - ((tpbrt_float_t)y + PIXEL_CENTER) * point.dv;
				for (tpbrt_uint_t x = 0u; x < width; ++x) {
					point.u = ((tpbrt_float_t)x + PIXEL_CENTER) * point.du;
					tpbrt_texgen_value_t value;
					tpbrt_texgen_eval(gen, (tpbrt_texture_idx_t)idx, &point, &value);
					tpbrt_float_t* const pixel = &pixels[((tpbrt_size_t)y * width + x) * channels];
						for (tpbrt_uint_t c = 0u; c < channels; ++c) { pixel[c] = value.c[c]; }
				}
		}

	out_image->f32_pixels  = pixels;
	out_image->width	   = width;
	out_image->height	   = height;
	out_image->channels	   = channels;
	out_image->format	   = TPBRT_IMAGE_FORMAT_F32;
	out_image->linear	   = TPBRT_TRUE;
	out_image->color_space = texture->color_space;
		// image maps keep the name of their file
		if (texture->tex_class == TPBRT_TEXTURE_CLASS_IMAGE_MAP) {
			return tpbrt_string_copy(&out_image->file_name, texture->as.image_map.file_name);
		}
	return TPBRT_SUCCESS;
}

#pragma endregion

/**
 * @brief Prepares every node, chooses the textures with images and the inputs they need, makes the image map sources.
 * @return Result code.
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_plan(const tpbrt_texgen_t* const gen, tpbrt_scene_texture_images_t* const ext,
  tpbrt_size_t* const out_count) {
	const tpbrt_size_t count = gen->textures->count;
	*out_count				 = 0u;
		for (tpbrt_size_t i = 0u; i < count; ++i) {
			const tpbrt_result_t res = tpbrt_texgen_prepare(gen, i);
				if (res != TPBRT_SUCCESS) { return res; }
		}
		// the index of the image is set now, the image itself later
		for (tpbrt_size_t i = 0u; i < count; ++i) {
				if (tpbrt_texgen_wanted(gen, &gen->nodes[i]) == TPBRT_FALSE) { continue; }
			tpbrt_uint_t width	= 0u;
			tpbrt_uint_t height = 0u;
				if (tpbrt_texgen_resolution(gen, i, &width, &height) == TPBRT_FALSE) { continue; }
			gen->nodes[i].width		   = width;
			gen->nodes[i].height	   = height;
			gen->nodes[i].needed	   = TPBRT_TRUE;
			ext->textures[i].image_idx = (tpbrt_idx_t)(*out_count)++;
		}
	tpbrt_texgen_mark_inputs(gen);
		for (tpbrt_size_t i = 0u; i < count; ++i) {
			tpbrt_texgen_node_t* const node = &gen->nodes[i];
				if (node->needed == TPBRT_TRUE && node->texture->tex_class == TPBRT_TEXTURE_CLASS_IMAGE_MAP) {
					const tpbrt_result_t res = tpbrt_texgen_make_source(node);
						if (res != TPBRT_SUCCESS) { return res; }
				}
		}
	return TPBRT_SUCCESS;
}

/**
 * @brief Makes the images of the extension after the plan.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup texture-image-private
 */
static tpbrt_result_t tpbrt_texgen_render_all(const tpbrt_texgen_t* const gen, tpbrt_scene_texture_images_t* const ext,
  const tpbrt_size_t images_count) {
		if (images_count == 0u) { return TPBRT_SUCCESS; }
	ext->images = tpbrt_calloc(images_count, sizeof(tpbrt_image_t));
		if (ext->images == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	ext->images_count  = images_count;

	tpbrt_result_t res = TPBRT_SUCCESS;
		for (tpbrt_size_t i = 0u; i < gen->textures->count && res == TPBRT_SUCCESS; ++i) {
			const tpbrt_texture_image_handle_t image_handle = ext->textures[i];
				if (image_handle.image_idx == TPBRT_IMAGE_IDX_INVALID) { continue; }
			res = tpbrt_texgen_render(gen, i, gen->nodes[i].width, gen->nodes[i].height, &ext->images[image_handle.image_idx]);
		}
	return res;
}

tpbrt_result_t tpbrt_scene_make_texture_images(const tpbrt_load_settings_t* const settings, tpbrt_scene_t* const scene) {
		if (settings == TPBRT_NULL || scene == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	tpbrt_scene_texture_images_t* const ext = tpbrt_calloc(1u, sizeof(tpbrt_scene_texture_images_t));
		if (ext == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
	ext->header.type = TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES;
	ext->header.size = (tpbrt_uint_t)sizeof(tpbrt_scene_texture_images_t);
	// owned by the scene from now on, so every error below leaves it to tpbrt_scene_free
	tpbrt_scene_append_extension(scene, &ext->header);

	const tpbrt_size_t count = scene->textures.count;
		if (count == 0u) { return TPBRT_SUCCESS; }

	tpbrt_texgen_t gen;
	gen.settings  = settings;
	gen.textures  = &scene->textures;
	gen.images	  = (const tpbrt_scene_images_t*)tpbrt_scene_find_extension(scene, TPBRT_SCENE_EXTENSION_TYPE_IMAGES);
	gen.nodes	  = tpbrt_calloc(count, sizeof(tpbrt_texgen_node_t));
	ext->textures = tpbrt_malloc(count * sizeof(tpbrt_idx_t));
		if (gen.nodes == TPBRT_NULL || ext->textures == TPBRT_NULL) {
			tpbrt_free(gen.nodes);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
		for (tpbrt_size_t i = 0u; i < count; ++i) { ext->textures[i].image_idx = TPBRT_IMAGE_IDX_INVALID; }

	tpbrt_size_t images_count = 0u;
	tpbrt_result_t res		  = tpbrt_texgen_plan(&gen, ext, &images_count);
		if (res == TPBRT_SUCCESS) { res = tpbrt_texgen_render_all(&gen, ext, images_count); }

		for (tpbrt_size_t i = 0u; i < count; ++i) {
				if (gen.nodes[i].source.owned == TPBRT_TRUE) { tpbrt_image_free(&gen.nodes[i].source.linear); }
		}
	tpbrt_free(gen.nodes);
	return res;
}

void tpbrt_scene_texture_images_free(tpbrt_scene_texture_images_t* const images) {
		if (images == TPBRT_NULL) { return; }
		for (tpbrt_size_t i = 0u; i < images->images_count; ++i) { tpbrt_image_free(&images->images[i]); }
	tpbrt_free(images->images);
	tpbrt_free(images->textures);
	images->images		 = TPBRT_NULL;
	images->images_count = 0u;
	images->textures	 = TPBRT_NULL;
}
