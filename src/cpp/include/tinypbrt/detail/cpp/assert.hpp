/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_ASSERT_HPP_
#define _TINYPBRT_ASSERT_HPP_

#include <tinypbrt/detail/cpp/mstd.hpp>

#include <cstdio>
#include <string_view>

/**
 * @defgroup tinypbrt_cpp_assert Asserts
 * @brief Checks of the C++ wrapper for wrong use (indices out of range, values of an empty expected, invalid load
 * options). A failed assert writes a message to stderr and stops in the debugger (mstd), the program continues; the C
 * library never asserts, it returns error codes.
 */

namespace tpbrt::detail {
	/**
	 * @brief Writes the message of a failed assert to stderr.
	 * @param message Message (expression, place and the optional text).
	 * @ingroup tinypbrt_cpp_assert
	 */
	inline void log_assert(const std::string_view message) noexcept {
		std::fwrite(message.data(), sizeof(char), message.size(), stderr);
		std::fputc('\n', stderr);
	}
} // namespace tpbrt::detail

// tpbrt_assert is the only lower case macro of the library: it is used like a function (like assert and mstd_assert).
#if defined(NDEBUG) && defined(TPBRT_DISABLE_ASSERT_ON_RELEASE)
/**
 * @brief Assert of the C++ wrapper, (void)0 in release builds with TPBRT_DISABLE_ASSERT_ON_RELEASE.
 * @param expression Checked expression.
 * @param ... Optional fmt format string and its arguments.
 * @ingroup tinypbrt_cpp_assert
 */
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,readability-identifier-naming)
#define tpbrt_assert(expression, ...) MSTD_EMPTY_ASSERT_BASE(expression __VA_OPT__(, ) __VA_ARGS__)
#else
/**
 * @brief Assert of the C++ wrapper: writes a message to stderr and stops in the debugger (debug builds with _DEBUG)
 * when the expression is false. Inside a constant expression a failed assert is a compile error.
 * @param expression Checked expression.
 * @param ... Optional fmt format string and its arguments.
 * @ingroup tinypbrt_cpp_assert
 */
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,readability-identifier-naming)
#define tpbrt_assert(expression, ...)                                                                                  \
	MSTD_STOP_ASSERT_BASE(expression,                                                                                  \
	  [](const std::string_view message) -> void { ::tpbrt::detail::log_assert(message); } __VA_OPT__(, ) __VA_ARGS__)
#endif

#endif // _TINYPBRT_ASSERT_HPP_
