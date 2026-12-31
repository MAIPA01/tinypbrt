/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_CONFIG_HPP_
#define _TINYPBRT_CONFIG_HPP_

/**
 * @file
 * @brief C++ standard of the wrapper: C++20 is the minimum, newer standards are detected automatically (like in mstd)
 * and their features are used inside the wrapper, the API is the same in every standard. The version macros are in
 * <tinypbrt/detail/version.h> (TPBRT_VERSION, TPBRT_LAST_UPDATE_DATE).
 */

#include <tinypbrt/detail/version.h>

#pragma region VERSION_CHECKS
// clang-format off
// MSVC reports 199711L in __cplusplus unless /Zc:__cplusplus is used, _MSVC_LANG is always correct
#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
	#define _TPBRT_CPLUSPLUS _MSVC_LANG
#else
	#define _TPBRT_CPLUSPLUS __cplusplus
#endif

#if _TPBRT_CPLUSPLUS < 202002L
	#error "the C++ wrapper of tinypbrt requires C++20 or newer"
#endif

#if __has_include(<version>)
	#include <version>
#endif

#define _TPBRT_HAS_CXX20 1

// GCC 13 reports 202100L and MSVC /std:c++latest 202004L for C++23
#if _TPBRT_CPLUSPLUS > 202002L
	#define _TPBRT_HAS_CXX23 1
#else
	#define _TPBRT_HAS_CXX23 0
#endif

// compilers implement C++26 gradually: every feature of it also needs its own check (__cpp_*)
#if _TPBRT_HAS_CXX23 && _TPBRT_CPLUSPLUS > 202302L
	#define _TPBRT_HAS_CXX26 1
#else
	#define _TPBRT_HAS_CXX26 0
#endif
// clang-format on
#pragma endregion

#pragma region DELETE
// deleted function with a reason shown by the compiler (C++26, GCC 15 and Clang 19), Clang also defines
// __cpp_deleted_function in older modes, where the reason is a warning
#if _TPBRT_HAS_CXX26 && defined(__cpp_deleted_function)
#define _TPBRT_DELETE(reason) delete (reason)
#else
#define _TPBRT_DELETE(reason) delete
#endif
#pragma endregion

#pragma region EXCEPTIONS
// handling exceptions of other code (standard allocators, callbacks), nothing without exceptions (-fno-exceptions)
#ifdef __cpp_exceptions
#define _TPBRT_TRY		 try
#define _TPBRT_CATCH_ALL catch (...)
#else
#define _TPBRT_TRY		 if constexpr (true)
#define _TPBRT_CATCH_ALL else
#endif
#pragma endregion

#endif // _TINYPBRT_CONFIG_HPP_
