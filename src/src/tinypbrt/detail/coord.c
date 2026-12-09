#include <tinypbrt/pch.h>

#include <tinypbrt/detail/coord_internal.h>

#include <tinypbrt/detail/memory_internal.h>

#include <tinypbrt/detail/common_internal.h>
#include <tinypbrt/detail/math_internal.h>

/**
 * @brief Empty coord system map initialization.
 * @ingroup coord-private
 */
#define TPBRT_EMPTY_COORD_SYSTEM_MAP (tpbrt_coord_system_map_t) { .entries = TPBRT_NULL, .count = 0, .capacity = 0 }

tpbrt_error_t tpbrt_coord_system_type_from_string(const tpbrt_string_t coord_str, tpbrt_coord_system_type_t* const coord) {
	static const tpbrt_string_t CoordsStrs[TPBRT_COORD_SYSTEM_TYPE_MAX_NUM] = {
		TPBRT_STRING_INIT("cameraworld"),
		TPBRT_STRING_INIT("camera"),
		TPBRT_STRING_INIT("world"),
	};

		if (coord == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		if (tpbrt_string_empty(coord_str) == TPBRT_TRUE) { return TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE; }

		for (tpbrt_coord_system_type_t c = 0; c < TPBRT_COORD_SYSTEM_TYPE_MAX_NUM; ++c) {
				if (tpbrt_string_equals(coord_str, CoordsStrs[c]) == TPBRT_TRUE) {
					*coord = c;
					return TPBRT_ERROR_NONE;
				}
		}

	return TPBRT_ERROR_INVALID_COORD_SYSTEM_TYPE;
}

tpbrt_error_t tpbrt_coord_system_map_init(tpbrt_coord_system_map_t* const map) {
		if (map == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	*map = TPBRT_EMPTY_COORD_SYSTEM_MAP;
	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_coord_system_map_insert(tpbrt_coord_system_map_t* const map, const tpbrt_string_t name,
											const tpbrt_mat4_animated_t* const transform) {
		if (map == TPBRT_NULL || transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

	const tpbrt_coord_system_map_entry_t entry = (tpbrt_coord_system_map_entry_t) { .name = name, .transform = *transform };

		for (tpbrt_size_t i = 0; i < map->count; ++i) {
				if (tpbrt_string_equals(map->entries[i].name, name) == TPBRT_TRUE) {
					map->entries[i].transform = *transform;
					return TPBRT_ERROR_NONE;
				}
		}

		if (map->count >= map->capacity) {
			static const tpbrt_uint_t DefaultMinCapacity = 8u;
			const tpbrt_uint_t new_capacity				 = map->capacity == 0 ? DefaultMinCapacity : map->capacity * 2u;
			tpbrt_coord_system_map_entry_t* const new_entries =
			  tpbrt_realloc(map->entries, new_capacity * sizeof(tpbrt_coord_system_map_entry_t));
				if (new_entries == TPBRT_NULL) { return TPBRT_ERROR_OUT_OF_MEMORY; }
			map->entries  = new_entries;
			map->capacity = new_capacity;
		}
	map->entries[map->count++] = entry;

	return TPBRT_ERROR_NONE;
}

tpbrt_error_t tpbrt_coord_system_map_get(const tpbrt_coord_system_map_t* const map, const tpbrt_string_t name,
										 tpbrt_mat4_animated_t* const out_transform) {
		if (map == TPBRT_NULL || out_transform == TPBRT_NULL) { return TPBRT_ERROR_INVALID_POINTER; }

		for (tpbrt_size_t i = 0; i < map->count; i++) {
				if (tpbrt_string_equals(map->entries[i].name, name) == TPBRT_TRUE) {
					*out_transform = map->entries[i].transform;
					return TPBRT_ERROR_NONE;
				}
		}
	return TPBRT_ERROR_NOT_FOUND;
}

void tpbrt_coord_system_map_free(tpbrt_coord_system_map_t* const map) {
		if (map == TPBRT_NULL) { return; }

		if (map->entries != TPBRT_NULL) { tpbrt_free(map->entries); }
	*map = TPBRT_EMPTY_COORD_SYSTEM_MAP;
}
