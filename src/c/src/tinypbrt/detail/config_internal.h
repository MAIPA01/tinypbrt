#pragma once
#ifndef _TINYPBRT_CONFIG_INTERNAL_H_
#define _TINYPBRT_CONFIG_INTERNAL_H_

/**
 * @file
 * @brief C standard of the library: C11 is the minimum, newer standards are detected automatically (like in the C++ wrapper)
 * and their features are used inside the library, the API is the same in every standard. The tests include the internal
 * headers from C++, there the macros use the features of C++20.
 */

#pragma region VERSION_CHECKS
// clang-format off
#if defined(__cplusplus)
	#define _TPBRT_STDC_VERSION 0L
#elif defined(__STDC_VERSION__)
	#define _TPBRT_STDC_VERSION __STDC_VERSION__
#else
	// MSVC without /std:c11
	#define _TPBRT_STDC_VERSION 0L
#endif

#if !defined(__cplusplus) && _TPBRT_STDC_VERSION < 201112L
	#error "the C library of tinypbrt requires C11 or newer"
#endif

// C17 only corrects C11, there is nothing new to use
#if _TPBRT_STDC_VERSION >= 201710L
	#define _TPBRT_HAS_C17 1
#else
	#define _TPBRT_HAS_C17 0
#endif

// a part of C23: compilers which do not have all of it yet report 202000L (GCC before 15, Clang before 18), C has no macros
// like __cpp_* of C++, so every feature also needs its own check
#if _TPBRT_STDC_VERSION > 201710L
	#define _TPBRT_HAS_C23 1
#else
	#define _TPBRT_HAS_C23 0
#endif

// the whole C23 (its keywords: static_assert, thread_local)
#if _TPBRT_STDC_VERSION >= 202311L
	#define _TPBRT_HAS_C23_KEYWORDS 1
#else
	#define _TPBRT_HAS_C23_KEYWORDS 0
#endif
// clang-format on
#pragma endregion

#pragma region HEADERS
// headers of C23, the C library can be older than the compiler
#if _TPBRT_HAS_C23 && defined(__has_include)
#if __has_include(<stdckdint.h>)
#include <stdckdint.h>
#endif
#if __has_include(<stdbit.h>)
#include <stdbit.h>
#endif
#endif

// ckd_mul: multiplication which reports overflow
#ifdef __STDC_VERSION_STDCKDINT_H__
#define _TPBRT_HAS_STDCKDINT 1
#else
#define _TPBRT_HAS_STDCKDINT 0
#endif

// stdc_bit_floor: the largest power of two not greater than a number
#ifdef __STDC_VERSION_STDBIT_H__
#define _TPBRT_HAS_STDBIT 1
#else
#define _TPBRT_HAS_STDBIT 0
#endif
#pragma endregion

#pragma region KEYWORDS
/**
 * @brief Condition checked while compiling.
 * @ingroup tinypbrt-private
 */
#if defined(__cplusplus) || _TPBRT_HAS_C23_KEYWORDS
#define _TPBRT_STATIC_ASSERT(condition, message) static_assert(condition, message)
#else
#define _TPBRT_STATIC_ASSERT(condition, message) _Static_assert(condition, message)
#endif

/**
 * @brief Thread local storage (MSVC has no _Thread_local before C23).
 * @ingroup tinypbrt-private
 */
#if defined(__cplusplus) || _TPBRT_HAS_C23_KEYWORDS
#define _TPBRT_THREAD_LOCAL thread_local
#elif defined(_MSC_VER) && !defined(__clang__)
#define _TPBRT_THREAD_LOCAL __declspec(thread)
#else
#define _TPBRT_THREAD_LOCAL _Thread_local
#endif

/**
 * @brief Static constant of an arithmetic type (_TPBRT_CONSTANT tpbrt_float_t HALF = 0.5f;): constexpr of C23 (GCC 13, Clang
 * 19), where a value which the type cannot hold is an error, const in older standards. GCC wrongly reports a constexpr used
 * only in ?: as unused.
 * @ingroup tinypbrt-private
 */
#if _TPBRT_HAS_C23 && defined(__clang__) && __clang_major__ >= 19
#define _TPBRT_CONSTANT static constexpr
#elif _TPBRT_HAS_C23 && !defined(__clang__) && defined(__GNUC__) && __GNUC__ >= 13
#define _TPBRT_CONSTANT [[maybe_unused]] static constexpr
#else
#define _TPBRT_CONSTANT static const
#endif

/**
 * @brief The compiler warns when the result of the function is ignored (C23 and C++).
 * @ingroup tinypbrt-private
 */
#if defined(__cplusplus)
#define _TPBRT_NODISCARD [[nodiscard]]
#elif _TPBRT_HAS_C23 && defined(__has_c_attribute)
#if __has_c_attribute(nodiscard)
#define _TPBRT_NODISCARD [[nodiscard]]
#endif
#endif
#ifndef _TPBRT_NODISCARD
#define _TPBRT_NODISCARD
#endif
#pragma endregion

#endif // _TINYPBRT_CONFIG_INTERNAL_H_
