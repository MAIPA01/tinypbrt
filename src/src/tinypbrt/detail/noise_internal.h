#pragma once
#ifndef _TINYPBRT_NOISE_INTERNAL_H_
#define _TINYPBRT_NOISE_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup noise-private Noise
	 * @ingroup tinypbrt-private
	 * @brief Perlin noise of pbrt-v4 (src/pbrt/util/noise.cpp): the same permutation table, gradients and weights, so
	 * procedural textures built on it give the same patterns.
	 */

	/**
	 * @brief Noise(x, y, z) of pbrt-v4.
	 * @param x X coordinate.
	 * @param y Y coordinate.
	 * @param z Z coordinate.
	 * @return Noise value in about [-1, 1], 0 at integer coordinates.
	 * @ingroup noise-private
	 */
	tpbrt_float_t tpbrt_noise(tpbrt_float_t x, tpbrt_float_t y, tpbrt_float_t z);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_NOISE_INTERNAL_H_
