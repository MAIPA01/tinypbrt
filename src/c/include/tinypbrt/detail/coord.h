#pragma once
#ifndef _TINYPBRT_COORD_H_
#define _TINYPBRT_COORD_H_

#include <tinypbrt/detail/fwd.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_coord Coordinates
	 * @brief Coordinates of the C API (<tinypbrt/detail/coord.h>).
	 * @ingroup tinypbrt_c
	 */

	/**
	 * @brief Coordinate System type.
	 * @ingroup tinypbrt_c_coord
	 */
	typedef enum tpbrt_coord_system_type_t {
		/// @brief Translates the scene so that the camera is at the origin.
		TPBRT_COORD_SYSTEM_TYPE_CAMERA_WORLD = 0,
		/// @brief Uses camera space (performance may suffer due to the scene being rotated).
		TPBRT_COORD_SYSTEM_TYPE_CAMERA		 = 1,
		/// @brief Uses world space (accuracy may suffer due to floating-point precision).
		TPBRT_COORD_SYSTEM_TYPE_WORLD		 = 2,
		/// @brief Lowest value.
		TPBRT_COORD_SYSTEM_TYPE_MIN_NUM		 = TPBRT_COORD_SYSTEM_TYPE_CAMERA_WORLD,
		/// @brief Highest value.
		TPBRT_COORD_SYSTEM_TYPE_MAX_NUM		 = TPBRT_COORD_SYSTEM_TYPE_WORLD,
	} tpbrt_coord_system_type_t;

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_COORD_H_
