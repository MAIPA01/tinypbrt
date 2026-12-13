#include <tinypbrt/pch.h>

#include <tinypbrt/detail/path_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/memory_internal.h>

#include <errno.h>

#if defined(_WIN32)
#include <direct.h>
/**
 * @brief Separator used when joining paths.
 * @ingroup path-private
 */
#define TPBRT_PATH_SEPARATOR '\\'
#else
#include <unistd.h>
/**
 * @brief Separator used when joining paths.
 * @ingroup path-private
 */
#define TPBRT_PATH_SEPARATOR '/'
#endif

/**
 * @brief Checks if the character is a path separator.
 * @ingroup path-private
 */
static tpbrt_bool_t tpbrt_path_is_separator(const tpbrt_char_t c) { return c == '/' || c == '\\' ? TPBRT_TRUE : TPBRT_FALSE; }

/**
 * @brief Checks if the path starts with a drive letter ("C:").
 * @ingroup path-private
 */
static tpbrt_bool_t tpbrt_path_has_drive(const tpbrt_string_t path) {
	return path.size >= 2u && path.data[1] == ':' &&
			   ((path.data[0] >= 'A' && path.data[0] <= 'Z') || (path.data[0] >= 'a' && path.data[0] <= 'z')) ?
			 TPBRT_TRUE :
			 TPBRT_FALSE;
}

tpbrt_bool_t tpbrt_path_is_absolute(const tpbrt_string_t path) {
		if (path.data == TPBRT_NULL || path.size == 0u) { return TPBRT_FALSE; }
	return tpbrt_path_is_separator(path.data[0]) == TPBRT_TRUE || tpbrt_path_has_drive(path) == TPBRT_TRUE ? TPBRT_TRUE :
																											 TPBRT_FALSE;
}

/**
 * @brief Length of the root of an absolute path that ".." never removes: "C:\", "\\" (UNC) or "/". Root separators
 * are replaced with the native one.
 * @ingroup path-private
 */
static tpbrt_size_t tpbrt_path_root_length(tpbrt_char_t* const path, const tpbrt_size_t size) {
	tpbrt_size_t root = 0u;
		if (size >= 2u && path[1] == ':') { root = 2u; }
		if (root < size && tpbrt_path_is_separator(path[root]) == TPBRT_TRUE) {
			path[root] = TPBRT_PATH_SEPARATOR;
			++root;
				if (root == 1u && size > 1u && tpbrt_path_is_separator(path[1]) == TPBRT_TRUE) {
					path[1] = TPBRT_PATH_SEPARATOR;
					root	= 2u;
				}
		}
	return root;
}

/**
 * @brief Appends one segment to the normalized part of a path: "." and empty segments are skipped, ".." removes the last
 * segment (never the root).
 * @param path Path buffer.
 * @param root Root length.
 * @param out Length of the normalized part, updated.
 * @param begin First character of the segment.
 * @param length Segment length.
 * @param separator TPBRT_TRUE if a separator follows the segment.
 * @ingroup path-private
 */
static void tpbrt_path_append_segment(tpbrt_char_t* const path, const tpbrt_size_t root, tpbrt_size_t* const out,
  const tpbrt_size_t begin, const tpbrt_size_t length, const tpbrt_bool_t separator) {
		if (length == 0u || (length == 1u && path[begin] == '.')) { return; }

		if (length == 2u && path[begin] == '.' && path[begin + 1u] == '.') {
				if (*out > root) {
					--*out; // separator after the last segment
						while (*out > root && tpbrt_path_is_separator(path[*out - 1u]) == TPBRT_FALSE) { --*out; }
				}
			return;
		}

		// the segment moves to the front (out <= begin), so a copy from the first character is safe
		for (tpbrt_size_t i = 0u; i < length; ++i) { path[*out + i] = path[begin + i]; }
	*out += length;
		if (separator == TPBRT_TRUE) { path[(*out)++] = TPBRT_PATH_SEPARATOR; }
}

/**
 * @brief Removes "." and ".." segments and repeated separators from an absolute path in place.
 * @param path Path buffer (size characters, will be '\0' terminated, never longer than before).
 * @param size Path length.
 * @return New path length.
 * @ingroup path-private
 */
static tpbrt_size_t tpbrt_path_normalize(tpbrt_char_t* const path, const tpbrt_size_t size) {
	const tpbrt_size_t root = tpbrt_path_root_length(path, size);

	tpbrt_size_t out		= root;
	tpbrt_size_t i			= root;
		while (i < size) {
			tpbrt_size_t end = i;
				while (end < size && tpbrt_path_is_separator(path[end]) == TPBRT_FALSE) { ++end; }
			tpbrt_path_append_segment(path, root, &out, i, end - i, end < size ? TPBRT_TRUE : TPBRT_FALSE);
			i = end + 1u;
		}

		// no trailing separator except the root
		if (out > root && tpbrt_path_is_separator(path[out - 1u]) == TPBRT_TRUE) { --out; }
	path[out] = '\0';
	return out;
}

/**
 * @brief Joins two paths with a separator and normalizes the result.
 * @ingroup path-private
 */
static tpbrt_result_t tpbrt_path_join(const tpbrt_string_t a, const tpbrt_string_t b, tpbrt_string_t* const out_path) {
	const tpbrt_size_t size	   = a.size + 1u + b.size;
	tpbrt_char_t* const buffer = tpbrt_malloc((size + 1u) * sizeof(tpbrt_char_t));
		if (buffer == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }

		if (a.size > 0u) { tpbrt_memory_copy(buffer, a.data, a.size * sizeof(tpbrt_char_t)); }
	buffer[a.size] = TPBRT_PATH_SEPARATOR;
		if (b.size > 0u) { tpbrt_memory_copy(buffer + a.size + 1u, b.data, b.size * sizeof(tpbrt_char_t)); }

	out_path->data = buffer;
	out_path->size = tpbrt_path_normalize(buffer, size);
	return TPBRT_SUCCESS;
}

/**
 * @brief Gets the current directory.
 * @param out_path Output path.
 * @return Result code (possible errors TPBRT_ERROR_OUT_OF_MEMORY, TPBRT_ERROR_FILE_NOT_FOUND).
 * @ingroup path-private
 */
static tpbrt_result_t tpbrt_path_current_directory(tpbrt_string_t* const out_path) {
	enum { INITIAL_SIZE = 256, MAX_SIZE = 1 << 16 };

		for (tpbrt_size_t size = INITIAL_SIZE; size <= MAX_SIZE; size *= 2u) {
			tpbrt_char_t* const buffer = tpbrt_malloc(size * sizeof(tpbrt_char_t));
				if (buffer == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
#if defined(_WIN32)
			const tpbrt_char_t* const result = _getcwd(buffer, (int)size);
#else
			const tpbrt_char_t* const result = getcwd(buffer, size);
#endif
				if (result != TPBRT_NULL) {
					out_path->data = buffer;
					out_path->size = strlen(buffer);
					return TPBRT_SUCCESS;
				}
			tpbrt_free(buffer);
				// anything else than a too small buffer (ERANGE) will not get better with a bigger one
				if (errno != ERANGE) { break; }
		}
	return TPBRT_ERROR_FILE_NOT_FOUND;
}

tpbrt_result_t tpbrt_path_absolute_directory(const tpbrt_char_t* const directory, tpbrt_string_t* const out_path) {
		if (directory == TPBRT_NULL || out_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_string_t dir = { .data = directory, .size = strlen(directory) };
		if (tpbrt_path_is_absolute(dir) == TPBRT_TRUE) { return tpbrt_path_join(dir, TPBRT_EMPTY_STRING, out_path); }

	tpbrt_string_t cwd;
	tpbrt_result_t res = tpbrt_path_current_directory(&cwd);
		if (res != TPBRT_SUCCESS) { return res; }

	res = tpbrt_path_join(cwd, dir, out_path);
	tpbrt_string_free(&cwd);
	return res;
}

tpbrt_result_t tpbrt_path_resolve(const tpbrt_string_t absolute_directory, const tpbrt_string_t path,
  tpbrt_string_t* const out_path) {
		if (out_path == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_path_is_absolute(path) == TPBRT_TRUE) { return tpbrt_path_join(path, TPBRT_EMPTY_STRING, out_path); }
	return tpbrt_path_join(absolute_directory, path, out_path);
}

/**
 * @brief Check if it has secure crt.
 * @ingroup path-private
 */
#if defined(_MSC_VER) || defined(__STDC_LIB_EXT1__)
#define TPBRT_HAS_SECURE_CRT TPBRT_TRUE
#else
#define TPBRT_HAS_SECURE_CRT TPBRT_FALSE
#endif

/**
 * @brief Opens file.
 * @param path Path to file.
 * @param mode Open file mode.
 * @return Pointer to file object.
 * @ingroup path-private
 */
static FILE* tpbrt_fopen(const tpbrt_char_t* const path, const tpbrt_char_t* const mode) {
#if TPBRT_HAS_SECURE_CRT
	FILE* f = TPBRT_NULL;
	return fopen_s(&f, path, mode) == 0u ? f : TPBRT_NULL;
#else
	return fopen(path, mode);
#endif
}

/**
 * @brief Reads file.
 * @param path Path to file.
 * @param out_data Output file data.
 * @return Result code (possible errors TPBRT_ERROR_FILE_NOT_FOUND, TPBRT_ERROR_OUT_OF_MEMORY).
 * @ingroup path-private
 */
tpbrt_result_t tpbrt_file_read(const tpbrt_char_t* const path, tpbrt_string_t* const out_data) {
	FILE* f = tpbrt_fopen(path, "rb");
		if (f == TPBRT_NULL) { return TPBRT_ERROR_FILE_NOT_FOUND; }

	fseek(f, 0, SEEK_END);
	const tpbrt_long_t size = ftell(f); // ftell returns long (64 bits on Linux and macOS)
	fseek(f, 0, SEEK_SET);
		if (size < 0) {
			fclose(f);
			return TPBRT_ERROR_FILE_NOT_FOUND;
		}

	tpbrt_char_t* buffer = tpbrt_malloc((tpbrt_size_t)size + 1u);
		if (buffer == TPBRT_NULL) {
			fclose(f);
			return TPBRT_ERROR_OUT_OF_MEMORY;
		}
	const tpbrt_size_t read = fread(buffer, 1u, (tpbrt_size_t)size, f);
	buffer[read]			= '\0';
	fclose(f);

	*out_data = (tpbrt_string_t) { .data = buffer, .size = read };
	return TPBRT_SUCCESS;
}
