/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_MATH_HPP_
#define _TINYPBRT_MATH_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/math.h>

#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/mstd.hpp>

#include <algorithm>
#include <optional>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_math Math
	 * @brief Math of the C++ wrapper (<tinypbrt/detail/cpp/math.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @brief C++ wrapper for tpbrt_opt_float_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct opt_float : detail::wrapper<opt_float, tpbrt_opt_float_t> {
		/// @brief std::optional type.
		using optional_type = std::optional<float_t>;

		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns value value.
		[[nodiscard]] constexpr float_t value() const noexcept { return _native->value; }

		/// @brief Returns has_value value.
		[[nodiscard]] constexpr bool_t has_value() const noexcept { return _native->has_value == True; }

		/// @brief Converts to std::optional.
		[[nodiscard]] constexpr optional_type to_optional() const noexcept {
				if (!has_value()) { return std::nullopt; }
			return value();
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(value(), has_value()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_bool_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct bool_array : array<tpbrt_bool_array_t, bool_t> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief C++ wrapper for tpbrt_int_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct int_array : array<tpbrt_int_array_t, int_t> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief C++ wrapper for tpbrt_uint_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct uint_array : array<tpbrt_uint_array_t, uint_t> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief C++ wrapper for tpbrt_float_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct float_array : array<tpbrt_float_array_t, float_t> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief Generic C++ wrapper for all tpbrt_vec*_t types.
	 * @tparam NativeVec Type of the C struct.
	 */
	template<class NativeVec>
	struct vec_base : array<NativeVec, float_t, &NativeVec::v> {
		/// @brief Vec length.
		static constexpr size_t Length = array<NativeVec, float_t, &NativeVec::v>::Extent;

		/// @brief Default array constructor.
		using array<NativeVec, float_t, &NativeVec::v>::array;

	protected:
		/// @brief C native struct.
		using array<NativeVec, float_t, &NativeVec::v>::_native;

	public:
		/// @brief Returns vec length.
		[[nodiscard]] static constexpr size_t length() noexcept { return Length; }

		/// @brief Converts to mstd::vec (a copy with the math of mstd).
		[[nodiscard]] constexpr mstd::vec<Length, float_t> to_vec() const noexcept {
			return mstd::vec<Length, float_t>(_native->v);
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_vec2_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct vec2 : vec_base<tpbrt_vec2_t> {
		/// @brief Base conversion constructor.
		using vec_base::vec_base;

		/// @brief Returns x value.
		[[nodiscard]] constexpr float_t x() const noexcept { return _native->x; }

		/// @brief Returns r value.
		[[nodiscard]] constexpr float_t r() const noexcept { return _native->r; }

		/// @brief Returns y value.
		[[nodiscard]] constexpr float_t y() const noexcept { return _native->y; }

		/// @brief Returns g value.
		[[nodiscard]] constexpr float_t g() const noexcept { return _native->g; }

		/// @brief Conversion operator to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(x(), y()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_vec3_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct vec3 : vec_base<tpbrt_vec3_t> {
		/// @brief Base conversion constructor.
		using vec_base::vec_base;

		/// @brief Returns x value.
		[[nodiscard]] constexpr float_t x() const noexcept { return _native->x; }

		/// @brief Returns r value.
		[[nodiscard]] constexpr float_t r() const noexcept { return _native->r; }

		/// @brief Returns y value.
		[[nodiscard]] constexpr float_t y() const noexcept { return _native->y; }

		/// @brief Returns g value.
		[[nodiscard]] constexpr float_t g() const noexcept { return _native->g; }

		/// @brief Returns z value.
		[[nodiscard]] constexpr float_t z() const noexcept { return _native->z; }

		/// @brief Returns b value.
		[[nodiscard]] constexpr float_t b() const noexcept { return _native->b; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(x(), y(), z()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_vec4_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct vec4 : vec_base<tpbrt_vec4_t> {
		/// @brief Base conversion constructor.
		using vec_base::vec_base;

		/// @brief Returns x value.
		[[nodiscard]] constexpr float_t x() const noexcept { return _native->x; }

		/// @brief Returns r value.
		[[nodiscard]] constexpr float_t r() const noexcept { return _native->r; }

		/// @brief Returns y value.
		[[nodiscard]] constexpr float_t y() const noexcept { return _native->y; }

		/// @brief Returns g value.
		[[nodiscard]] constexpr float_t g() const noexcept { return _native->g; }

		/// @brief Returns z value.
		[[nodiscard]] constexpr float_t z() const noexcept { return _native->z; }

		/// @brief Returns b value.
		[[nodiscard]] constexpr float_t b() const noexcept { return _native->b; }

		/// @brief Returns w value.
		[[nodiscard]] constexpr float_t w() const noexcept { return _native->w; }

		/// @brief Returns a value.
		[[nodiscard]] constexpr float_t a() const noexcept { return _native->a; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(x(), y(), z(), w()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_vec2_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct vec2_array : array<tpbrt_vec2_array_t, vec2> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief C++ wrapper for tpbrt_vec3_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct vec3_array : array<tpbrt_vec3_array_t, vec3> {
		/// @brief Default array constructor.
		using array::array;
	};

	/**
	 * @brief C++ wrapper for tpbrt_mat4_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct mat4 : array<tpbrt_mat4_t, vec4, &tpbrt_mat4_t::rows> {
		/// @brief Row Vec length.
		static constexpr size_t RowLength	= 4u;

		/// @brief Rows count.
		static constexpr size_t RowsCount	= Extent;

		/// @brief Values count.
		static constexpr size_t ValuesCount = RowsCount * RowLength;

		/// @brief Default array constructor.
		using array::array;

		/// @brief Returns values count.
		[[nodiscard]] constexpr size_t length() const noexcept { return size(); }

		/// @brief Conversion to values span.
		[[nodiscard]] constexpr std::span<const float_t, ValuesCount> to_values_span() const noexcept { return { _native->m }; }

		/**
		 * @brief Converts to mstd::mat (a copy with the math of mstd).
		 * @details mat4 is row-major and mstd::mat is column-major, so the values are transposed: the element in a given row
		 * and column stays the same and to_mat() * vector transforms a column vector like in pbrt.
		 */
		[[nodiscard]] constexpr mstd::mat<RowLength, RowsCount, float_t> to_mat() const noexcept {
			return mstd::mat<RowsCount, RowLength, float_t>(_native->m).transposed();
		}

		/// @brief Returns element at given index.
		[[nodiscard]] constexpr float_t value_at(const size_t index) const noexcept { return _native->m[index]; }

		/// @brief Conversion operator to pointer to array of floats.
		[[nodiscard]] constexpr operator const float_t*() const noexcept { return _native->m; } // NOLINT
	};

	/**
	 * @brief C++ wrapper for tpbrt_mat4_animated_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	struct mat4_animated : detail::wrapper<mat4_animated, tpbrt_mat4_animated_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns start value.
		[[nodiscard]] constexpr mat4 start() const noexcept { return _native->start; }

		/// @brief Returns end value.
		[[nodiscard]] constexpr mat4 end() const noexcept { return _native->end; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(start(), end()); }
	};
} // namespace tpbrt
#endif // _TINYPBRT_MATH_HPP_
