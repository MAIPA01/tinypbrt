/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_EXCEPTIONS_HPP_
#define _TINYPBRT_EXCEPTIONS_HPP_

#include <tinypbrt/detail/cpp/config.hpp>

#include <exception>
#include <utility>

namespace tpbrt::detail {
	/**
	 * @brief Exception of C++ code called by the C library (a standard allocator, a resolution callback).
	 * @details An exception cannot go through C functions, so the C++ code called by them captures it (capture()) and
	 * returns a failure. The wrapper has a pending_exception while it calls the C function and throws the exception again
	 * after the call (rethrow()). Every thread and every nested call has its own one.
	 */
	class pending_exception {
		/// @brief The captured exception (null without an exception).
		std::exception_ptr _exception;

		/// @brief The one of the call in which this call is nested.
		pending_exception* _outer;

		/// @brief The one of the innermost call of this thread (nullptr when C code called the C library).
		[[nodiscard]] static pending_exception*& _current() noexcept {
			thread_local pending_exception* current = nullptr;
			return current;
		}

	public:
		/// @brief Begins a call of a C function.
		pending_exception() noexcept : _outer(std::exchange(_current(), this)) {}

		/// @brief Ends the call.
		~pending_exception() { _current() = _outer; }

		/// @brief It is registered by its address.
		pending_exception(const pending_exception&)			   = delete;

		/// @brief It is registered by its address.
		pending_exception& operator=(const pending_exception&) = delete;

		/// @brief Keeps the exception being handled (only the first one of a call).
		static void capture() noexcept {
			pending_exception* const current = _current();
				if (current != nullptr && !current->_exception) { current->_exception = std::current_exception(); }
		}

		/// @brief Returns true when the innermost call has an exception.
		[[nodiscard]] static bool captured() noexcept { return _current() != nullptr && _current()->_exception; }

		/// @brief Throws the captured exception.
		void rethrow() const {
				if (_exception) { std::rethrow_exception(_exception); }
		}
	};
} // namespace tpbrt::detail

#endif // _TINYPBRT_EXCEPTIONS_HPP_
