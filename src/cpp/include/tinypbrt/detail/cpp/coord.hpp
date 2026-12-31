/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_COORD_HPP_
#define _TINYPBRT_COORD_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/coord.h>

#include <string_view>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_coord Coordinates
	 * @brief Coordinates of the C++ wrapper (<tinypbrt/detail/cpp/coord.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_coord_system_type_t
	 * @ingroup tinypbrt_cpp_coord
	 */
	enum class coord_system_type : uchar_t {
		/// @copybrief TPBRT_COORD_SYSTEM_TYPE_CAMERA_WORLD
		CameraWorld = TPBRT_COORD_SYSTEM_TYPE_CAMERA_WORLD,
		/// @copybrief TPBRT_COORD_SYSTEM_TYPE_CAMERA
		Camera		= TPBRT_COORD_SYSTEM_TYPE_CAMERA,
		/// @copybrief TPBRT_COORD_SYSTEM_TYPE_WORLD
		World		= TPBRT_COORD_SYSTEM_TYPE_WORLD,
		/// @copybrief TPBRT_COORD_SYSTEM_TYPE_MIN_NUM
		MinNum		= TPBRT_COORD_SYSTEM_TYPE_MIN_NUM,
		/// @copybrief TPBRT_COORD_SYSTEM_TYPE_MAX_NUM
		MaxNum		= TPBRT_COORD_SYSTEM_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts coord_system_type enum value to string.
	 * @param type Coordinate system type.
	 * @return String value of coordinate system type.
	 * @ingroup tinypbrt_cpp_coord
	 */
	[[nodiscard]] constexpr std::string_view to_string(const coord_system_type type) noexcept {
		using enum coord_system_type;
			switch (type) {
			case CameraWorld: return "cameraworld";
			case Camera:	  return "camera";
			case World:		  return "world";
			}
		return "UNKNOWN";
	}
} // namespace tpbrt
#endif // _TINYPBRT_COORD_HPP_
