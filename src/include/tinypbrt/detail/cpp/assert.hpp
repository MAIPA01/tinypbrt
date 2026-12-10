#pragma once
#ifndef _TINYPBRT_ASSERT_HPP_
#define _TINYPBRT_ASSERT_HPP_

#include <cstdio>
#include <string_view>

#include <tinypbrt/detail/cpp/mstd.hpp>

/**
 * @defgroup assert-cpp-public Asserts
 * @brief Checks of the C++ wrapper for wrong use (indices out of range, values of an empty expected, invalid load
 * options). A failed assert writes a message to stderr and stops in the debugger (mstd), the program continues; the C
 * library never asserts, it returns error codes.
 */

namespace tpbrt::detail {
	/**
	 * @brief Writes the message of a failed assert to stderr.
	 * @param message Message (expression, place and the optional text).
	 * @ingroup assert-cpp-public
	 */
	inline void log_assert(const std::string_view message) noexcept {
		std::fwrite(message.data(), sizeof(char), message.size(), stderr);
		std::fputc('\n', stderr);
	}
} // namespace tpbrt::detail

#if defined(NDEBUG) && defined(TPBRT_DISABLE_ASSERT_ON_RELEASE)
/**
 * @brief Assert of the C++ wrapper, (void)0 in release builds with TPBRT_DISABLE_ASSERT_ON_RELEASE.
 * @param expression Checked expression.
 * @param ... Optional fmt format string and its arguments.
 * @ingroup assert-cpp-public
 */
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define TPBRT_ASSERT(expression, ...) MSTD_EMPTY_ASSERT_BASE(expression, nullptr __VA_OPT__(, ) __VA_ARGS__)
#else
/**
 * @brief Assert of the C++ wrapper: writes a message to stderr and stops in the debugger (MSVC debug builds) when
 * the expression is false. Inside a constant expression a failed assert is a compile error.
 * @param expression Checked expression.
 * @param ... Optional fmt format string and its arguments.
 * @ingroup assert-cpp-public
 */
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define TPBRT_ASSERT(expression, ...)                                                                                   \
	MSTD_STOP_ASSERT_BASE(expression,                                                                                   \
	  [](const std::string_view& message) -> void { ::tpbrt::detail::log_assert(message); } __VA_OPT__(, ) __VA_ARGS__)
#endif

#endif // _TINYPBRT_ASSERT_HPP_
