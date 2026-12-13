#pragma once
#ifndef _TINYPBRT_CONFIG_HPP_
#define _TINYPBRT_CONFIG_HPP_

/**
 * @file
 * @brief C++ standard of the wrapper: C++20 is the minimum, newer standards are detected automatically (like in mstd)
 * and their features are used inside the wrapper, the API is the same in every standard.
 */

#if __has_include(<version>)
#include <version>
#endif

// clang-format off
/// @brief Value of __cplusplus (MSVC reports 199711L in __cplusplus unless /Zc:__cplusplus is used, _MSVC_LANG is correct).
#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
	#define TPBRT_CPLUSPLUS _MSVC_LANG
#else
	#define TPBRT_CPLUSPLUS __cplusplus
#endif

#if TPBRT_CPLUSPLUS < 202002L
	#error "the C++ wrapper of tinypbrt requires C++20 or newer"
#endif

/// @brief 1 in C++23 or newer (GCC 13 reports 202100L and MSVC /std:c++latest 202004L for C++23).
#if TPBRT_CPLUSPLUS > 202002L
	#define TPBRT_HAS_CXX23 1
#else
	#define TPBRT_HAS_CXX23 0
#endif

/// @brief 1 when if consteval (C++23) is available.
#if TPBRT_HAS_CXX23 && defined(__cpp_if_consteval) && __cpp_if_consteval >= 202106L
	#define TPBRT_HAS_IF_CONSTEVAL 1
#else
	#define TPBRT_HAS_IF_CONSTEVAL 0
#endif
// clang-format on

#endif // _TINYPBRT_CONFIG_HPP_
