#pragma once
#ifndef _TINYPBRT_TINYEXR_MSVC_H_
#define _TINYPBRT_TINYEXR_MSVC_H_

/*
 * GCC builtins which tinyexr (3.4.0, exr_jph.c and exr_jph_simd.c) calls without a guard in its x86 SIMD code. MSVC has
 * none of them, the calls compile as implicit declarations and the link fails, so this header is forced (/FI) into the
 * tinyexr sources compiled with MSVC (cmake/load_images.cmake). Like the builtins, the result for 0 is undefined.
 */

#include <intrin.h>

// NOLINTBEGIN
static __inline int __builtin_ctz(const unsigned int x) {
	unsigned long index;
	_BitScanForward(&index, x);
	return (int)index;
}

static __inline int __builtin_clz(const unsigned int x) {
	unsigned long index;
	_BitScanReverse(&index, x);
	return 31 - (int)index;
}

static __inline int __builtin_ctzll(const unsigned long long x) {
	const unsigned int low = (unsigned int)x;
	return low != 0u ? __builtin_ctz(low) : 32 + __builtin_ctz((unsigned int)(x >> 32u));
}

static __inline int __builtin_clzll(const unsigned long long x) {
	const unsigned int high = (unsigned int)(x >> 32u);
	return high != 0u ? __builtin_clz(high) : 32 + __builtin_clz((unsigned int)x);
}

// NOLINTEND

#endif
