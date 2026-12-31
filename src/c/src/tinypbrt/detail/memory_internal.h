#pragma once
#ifndef _TINYPBRT_MEMORY_INTERNAL_H_
#define _TINYPBRT_MEMORY_INTERNAL_H_

#include <tinypbrt/detail/fwd_internal.h>

#include <tinypbrt/detail/load_options.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @defgroup memory-private Memory
	 * @ingroup tinypbrt-private
	 * @brief Every allocation of the library. The public entry points (loading) open a scope with the allocator of the
	 * scene, every block allocated inside the scope comes from it. Outside a scope malloc is used.
	 * @details The scope is thread local, so loading scenes on many threads at once works, every thread with its own
	 * allocator. Every block starts with a small header that keeps its size (a custom allocator gets the exact size of
	 * every block) and its allocator, so freeing and resizing never depend on a scope or on the data of the scene: a
	 * block always goes back where it came from.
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
	 * @brief Allocates a zeroed block that starts with a copy of an allocator and belongs to that copy. Blocks allocated
	 * in a scope of the copy belong to it too, so the block has to be freed (tpbrt_free()) after all of them.
	 * @param allocator Allocator to copy, TPBRT_NULL for malloc (nothing is copied then).
	 * @param size Size of the block in bytes, at least sizeof(tpbrt_allocator_t).
	 * @return Block (the copy at its beginning) or TPBRT_NULL when out of memory.
	 * @ingroup memory-private
	 */
	_TPBRT_NODISCARD void* tpbrt_malloc_allocator_owner(const tpbrt_allocator_t* allocator, tpbrt_size_t size);

	/**
	 * @brief Allocates size bytes (malloc). A request of 0 bytes gets a block of 1 byte, so TPBRT_NULL always means out
	 * of memory (malloc(0) may return TPBRT_NULL).
	 * @ingroup memory-private
	 */
	_TPBRT_NODISCARD void* tpbrt_malloc(tpbrt_size_t size);

	/**
	 * @brief Allocates an array of count items of size bytes, 0 bytes like tpbrt_malloc().
	 * @return Block or TPBRT_NULL when out of memory, also when the size of the array does not fit in tpbrt_size_t.
	 * @ingroup memory-private
	 */
	_TPBRT_NODISCARD void* tpbrt_malloc_array(tpbrt_size_t count, tpbrt_size_t size);

	/**
	 * @brief Allocates count zeroed items of size bytes (calloc), 0 bytes like tpbrt_malloc().
	 * @ingroup memory-private
	 */
	_TPBRT_NODISCARD void* tpbrt_calloc(tpbrt_size_t count, tpbrt_size_t size);

	/**
	 * @brief Resizes a block (realloc) with the allocator of the block, TPBRT_NULL ptr allocates. 0 bytes like
	 * tpbrt_malloc(), never frees the block.
	 * @ingroup memory-private
	 */
	_TPBRT_NODISCARD void* tpbrt_realloc(void* ptr, tpbrt_size_t size);

	/**
	 * @brief Frees a block (free) with the allocator of the block, TPBRT_NULL is ignored.
	 * @ingroup memory-private
	 */
	void tpbrt_free(void* ptr);

	/**
	 * @brief Copies size bytes, the blocks must not overlap. memcpy_s of C11 Annex K where the C library has it (MSVC,
	 * __STDC_LIB_EXT1__), otherwise a loop which compilers turn into memcpy (glibc, musl and macOS have no Annex K and
	 * plain memcpy is what clang-analyzer-security.insecureAPI warns about).
	 * @param dst Destination (at least size bytes).
	 * @param src Source (at least size bytes).
	 * @param size Number of bytes.
	 * @ingroup memory-private
	 */
	void tpbrt_memory_copy(void* dst, const void* src, tpbrt_size_t size);

	/**
	 * @brief Sets size bytes to zero: memset_s of C11 Annex K where the C library has it (__STDC_LIB_EXT1__), otherwise a
	 * loop which compilers turn into memset (see tpbrt_memory_copy()).
	 * @param dst Destination (at least size bytes).
	 * @param size Number of bytes.
	 * @ingroup memory-private
	 */
	void tpbrt_memory_zero(void* dst, tpbrt_size_t size);

#ifdef __cplusplus
}
#endif
#endif // _TINYPBRT_MEMORY_INTERNAL_H_
