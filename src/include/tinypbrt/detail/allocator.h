#pragma once
#ifndef _TINYPBRT_ALLOCATOR_H_
#define _TINYPBRT_ALLOCATOR_H_

#include <tinypbrt/detail/fwd.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup tinypbrt_c_allocator Allocator
	 * @ingroup tinypbrt_c
	 * @brief Custom memory allocator of a scene (tpbrt_load_options_t::allocator).
	 */

	/**
	 * @brief Custom memory allocator.
	 * @details The loader copies the structure into the scene and uses it for every allocation of the scene and of the
	 * loading itself; tpbrt_scene_free() frees the scene with it, so user_data has to stay valid until then. allocate and
	 * deallocate are required, reallocate is optional (without it a new block is allocated and the data copied). The
	 * library passes the exact sizes of the blocks. Several threads may load scenes at the same time, each one calls only
	 * the allocator of its own scene.
	 *
	 * Function names are not malloc/realloc/free on purpose: those are often function-like macros (e.g. CRT
	 * debug heap), which would break calls like allocator->free(...).
	 * @ingroup tinypbrt_c_allocator
	 */
	typedef struct tpbrt_allocator_t {
		/// @brief Allocates size bytes aligned like malloc.
		void* (*allocate)(void* user_data, tpbrt_size_t size);
		/// @brief Resizes a block returned by allocate.
		void* (*reallocate)(void* user_data, void* ptr, tpbrt_size_t old_size, tpbrt_size_t new_size);
		/// @brief Frees a block returned by allocate or reallocate.
		void (*deallocate)(void* user_data, void* ptr, tpbrt_size_t size);
		/// @brief Value passed to every function.
		void* user_data;
	} tpbrt_allocator_t;

#ifdef __cplusplus
}
#endif

#endif // _TINYPBRT_ALLOCATOR_H_
