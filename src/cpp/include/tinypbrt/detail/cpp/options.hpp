/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_OPTIONS_HPP_
#define _TINYPBRT_OPTIONS_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/options.h>

#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/coord.hpp>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_options Options
	 * @brief Options of the C++ wrapper (<tinypbrt/detail/cpp/options.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @brief C++ wrapper for tpbrt_options_t.
	 * @ingroup tinypbrt_cpp_options
	 */
	struct options : detail::wrapper<options, tpbrt_options_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns mse_reference_image value.
		[[nodiscard]] constexpr string mse_reference_image() const noexcept { return _native->mse_reference_image; }

		/// @brief Returns mse_reference_out value.
		[[nodiscard]] constexpr string mse_reference_out() const noexcept { return _native->mse_reference_out; }

		/// @brief Returns seed value.
		[[nodiscard]] constexpr int_t seed() const noexcept { return _native->seed; }

		/// @brief Returns displacement_edge_scale value.
		[[nodiscard]] constexpr float_t displacement_edge_scale() const noexcept { return _native->displacement_edge_scale; }

		/// @brief Returns render_coord_sys value.
		[[nodiscard]] constexpr coord_system_type render_coord_sys() const noexcept {
			return static_cast<coord_system_type>(_native->render_coord_sys);
		}

		/// @brief Returns disable_pixel_jitter value.
		[[nodiscard]] constexpr bool_t disable_pixel_jitter() const noexcept { return _native->disable_pixel_jitter; }

		/// @brief Returns disable_texture_filtering value.
		[[nodiscard]] constexpr bool_t disable_texture_filtering() const noexcept { return _native->disable_texture_filtering; }

		/// @brief Returns disable_wave_length_jitter value.
		[[nodiscard]] constexpr bool_t disable_wave_length_jitter() const noexcept { return _native->disable_wave_length_jitter; }

		/// @brief Returns force_diffuse value.
		[[nodiscard]] constexpr bool_t force_diffuse() const noexcept { return _native->force_diffuse; }

		/// @brief Returns pixel_stats value.
		[[nodiscard]] constexpr bool_t pixel_stats() const noexcept { return _native->pixel_stats; }

		/// @brief Returns wavefront value.
		[[nodiscard]] constexpr bool_t wavefront() const noexcept { return _native->wavefront; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(mse_reference_image(), mse_reference_out(), seed(), displacement_edge_scale(),
			  render_coord_sys(), disable_pixel_jitter(), disable_texture_filtering(), disable_wave_length_jitter(),
			  force_diffuse(), pixel_stats(), wavefront());
		}
	};
} // namespace tpbrt
#endif // _TINYPBRT_OPTIONS_HPP_
