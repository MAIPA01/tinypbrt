#pragma once
#ifndef _TINYPBRT_VERSION_H_
#define _TINYPBRT_VERSION_H_

/**
 * @brief Version of tinypbrt (major, minor, patch): the same as project() in CMakeLists.txt, both set by
 * tools/update_version.py.
 * @ingroup tinypbrt-public
 * @{
 */
#define TPBRT_VERSION_MAJOR 2
#define TPBRT_VERSION_MINOR 1
#define TPBRT_VERSION_PATCH 0
/** @} */

#define _TPBRT_STRINGIFY_HELPER(x) #x
#define _TPBRT_VERSION_TO_STRING(major, minor, patch)                                                    \
	_TPBRT_STRINGIFY_HELPER(major) "." _TPBRT_STRINGIFY_HELPER(minor) "." _TPBRT_STRINGIFY_HELPER(patch)
#define _TPBRT_VERSION_TO_INT(major, minor, patch) (((major) * 10000) + ((minor) * 100) + (patch))

/**
 * @brief Version as "major.minor.patch".
 * @ingroup tinypbrt-public
 */
#define TPBRT_VERSION_STRING _TPBRT_VERSION_TO_STRING(TPBRT_VERSION_MAJOR, TPBRT_VERSION_MINOR, TPBRT_VERSION_PATCH)
/**
 * @brief Version as major * 10000 + minor * 100 + patch (e.g. for #if TPBRT_VERSION_INT >= 20100).
 * @ingroup tinypbrt-public
 */
#define TPBRT_VERSION_INT _TPBRT_VERSION_TO_INT(TPBRT_VERSION_MAJOR, TPBRT_VERSION_MINOR, TPBRT_VERSION_PATCH)
/**
 * @brief Same as TPBRT_VERSION_STRING.
 * @ingroup tinypbrt-public
 */
#define TPBRT_VERSION TPBRT_VERSION_STRING

/**
 * @brief Date of the last update of tinypbrt (day, month, year), set by tools/update_version.py.
 * @ingroup tinypbrt-public
 * @{
 */
#define TPBRT_LAST_UPDATE_DAY	26
#define TPBRT_LAST_UPDATE_MONTH 12
#define TPBRT_LAST_UPDATE_YEAR	2026
/** @} */

#define _TPBRT_LAST_UPDATE_DATE_HELPER(day, month, year)                                              \
	_TPBRT_STRINGIFY_HELPER(day) "." _TPBRT_STRINGIFY_HELPER(month) "." _TPBRT_STRINGIFY_HELPER(year)

/**
 * @brief Date of the last update as "day.month.year".
 * @ingroup tinypbrt-public
 */
#define TPBRT_LAST_UPDATE_DATE                                                                             \
	_TPBRT_LAST_UPDATE_DATE_HELPER(TPBRT_LAST_UPDATE_DAY, TPBRT_LAST_UPDATE_MONTH, TPBRT_LAST_UPDATE_YEAR)

#endif // _TINYPBRT_VERSION_H_
