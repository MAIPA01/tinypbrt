#pragma once
#ifndef _TINYPBRT_PCH_H_
#define _TINYPBRT_PCH_H_

// memcpy_s and memset_s of C11 Annex K, where the C library has them (tpbrt_memory_copy, tpbrt_memory_zero)
#ifndef __STDC_WANT_LIB_EXT1__
#define __STDC_WANT_LIB_EXT1__ 1 // NOLINT(readability-identifier-naming): name fixed by the C standard
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(TPBRT_LOAD_IMAGES)
#include <exr.h>
#include <stb_image.h>
#endif

#ifdef __cplusplus
}
#endif

#endif // _TINYPBRT_PCH_H_
