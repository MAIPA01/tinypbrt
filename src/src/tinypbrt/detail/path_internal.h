#pragma once
#ifndef _TINYPBRT_PATH_INTERNAL_H_
#define _TINYPBRT_PATH_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/common.h>
#include <tinypbrt/detail/error.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup path-private Path
	 * @ingroup tinypbrt-private
	 * @brief Lexical file path helpers (no file system access except the current directory).
	 */

	/**
	 * @brief Checks if the path is absolute ("/...", "\...", "C:..." or "\\server\...").
	 * @param path Path to check.
	 * @return TPBRT_TRUE if the path is absolute else TPBRT_FALSE.
	 * @ingroup path-private
	 */
	tpbrt_bool_t tpbrt_path_is_absolute(tpbrt_string_t path);

	/**
	 * @brief Makes an absolute, normalized directory path (relative paths are relative to the current directory).
	 * @param directory Directory path ("" or "." for the current directory).
	 * @param out_path Output path (must be freed with tpbrt_string_free()).
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_FILE_NOT_FOUND
	 * when the current directory is not available, TPBRT_ERROR_NONE).
	 * @ingroup path-private
	 */
	tpbrt_error_t tpbrt_path_absolute_directory(const tpbrt_char_t* directory, tpbrt_string_t* out_path);

	/**
	 * @brief Resolves path against an absolute directory: relative paths are joined with it, then "." and ".." segments
	 * are removed. Absolute paths are only normalized.
	 * @param absolute_directory Absolute directory.
	 * @param path Path to resolve.
	 * @param out_path Output path (must be freed with tpbrt_string_free()).
	 * @return Error code (possible errors TPBRT_ERROR_INVALID_POINTER, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
	 * @ingroup path-private
	 */
	tpbrt_error_t tpbrt_path_resolve(tpbrt_string_t absolute_directory, tpbrt_string_t path, tpbrt_string_t* out_path);

	/**
	 * @brief Reads the whole file.
	 * @param path Path to the file.
	 * @param out_data Output data, '\0' terminated (must be freed with tpbrt_string_free()).
	 * @return Error code (possible errors TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_NONE).
	 * @ingroup path-private
	 */
	tpbrt_error_t tpbrt_file_read(const tpbrt_char_t* path, tpbrt_string_t* out_data);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_PATH_INTERNAL_H_
