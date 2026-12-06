#pragma once
#ifndef _TINYPBRT_MEMORY_INTERNAL_H_
#define _TINYPBRT_MEMORY_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/load_options.h>

/**
 * @brief Thread local storage (MSVC C has no _Thread_local).
 * @ingroup memory-private
 */
#if defined(__cplusplus)
#define TPBRT_THREAD_LOCAL thread_local
#elif defined(_MSC_VER) && !defined(__clang__)
#define TPBRT_THREAD_LOCAL __declspec(thread)
#else
#define TPBRT_THREAD_LOCAL _Thread_local
#endif

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup memory-private Memory
	 * @ingroup tinypbrt-private
	 * @brief Every allocation of the library. The public entry points (loading and tpbrt_scene_free()) open a scope with
	 * the allocator of the scene, everything allocated or freed inside the scope uses it. Outside of a scope (internal
	 * functions called directly) malloc, realloc and free are used.
	 * @details The scope is thread local, so loading scenes on many threads at once works, every thread with its own
	 * allocator. A custom allocator gets the exact size of every block: the library keeps the size in a small header in
	 * front of the block.
	 */

	/**
	 * @brief Saved state of a memory scope.
	 * @ingroup memory-private
	 */
	typedef struct tpbrt_memory_scope_t {
		/// @brief Allocator of the enclosing scope (TPBRT_NULL = malloc).
		const tpbrt_allocator_t* previous;
	} tpbrt_memory_scope_t;

	/**
	 * @brief Starts using an allocator on this thread until tpbrt_memory_scope_end().
	 * @param allocator Allocator, TPBRT_NULL for malloc/realloc/free. Must stay valid until the scope ends.
	 * @param out_scope Saved state to pass to tpbrt_memory_scope_end().
	 * @ingroup memory-private
	 */
	void tpbrt_memory_scope_begin(const tpbrt_allocator_t* allocator, tpbrt_memory_scope_t* out_scope);

	/**
	 * @brief Restores the allocator that was used before tpbrt_memory_scope_begin().
	 * @param scope Saved state.
	 * @ingroup memory-private
	 */
	void tpbrt_memory_scope_end(const tpbrt_memory_scope_t* scope);

	/**
	 * @brief Checks if an allocator can be used: allocate and deallocate are required, reallocate is optional.
	 * @param allocator Allocator.
	 * @return TPBRT_TRUE if it can be used.
	 * @ingroup memory-private
	 */
	tpbrt_bool_t tpbrt_allocator_is_valid(const tpbrt_allocator_t* allocator);

	/**
	 * @brief Allocates size bytes (malloc). A request of 0 bytes gets a block of 1 byte, so TPBRT_NULL always means out
	 * of memory (malloc(0) may return TPBRT_NULL).
	 * @ingroup memory-private
	 */
	void* tpbrt_malloc(tpbrt_size_t size);

	/**
	 * @brief Allocates count zeroed items of size bytes (calloc), 0 bytes like tpbrt_malloc().
	 * @ingroup memory-private
	 */
	void* tpbrt_calloc(tpbrt_size_t count, tpbrt_size_t size);

	/**
	 * @brief Resizes a block (realloc), TPBRT_NULL ptr allocates. 0 bytes like tpbrt_malloc(), never frees the block.
	 * @ingroup memory-private
	 */
	void* tpbrt_realloc(void* ptr, tpbrt_size_t size);

	/**
	 * @brief Frees a block (free), TPBRT_NULL is ignored.
	 * @ingroup memory-private
	 */
	void tpbrt_free(void* ptr);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_MEMORY_INTERNAL_H_
