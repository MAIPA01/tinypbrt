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
	 * @defgroup coord-cpp-public Coordinates
	 * @ingroup tinypbrt-cpp-public
	 */

	/**
	 * @copybrief tpbrt_coord_system_type_t
	 * @ingroup coord-cpp-public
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
	 * @ingroup coord-cpp-public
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
