#include <tinypbrt/pch.h>

#include <tinypbrt/detail/memory_internal.h>

/**
 * @brief Header in front of every block of a custom allocator, keeps the size of the block and the alignment of malloc.
 * @ingroup memory-private
 */
typedef union tpbrt_memory_header_t {
	/// @brief Size requested by the library.
	tpbrt_size_t size;
	/// @brief Alignment of pointers.
	void* pointer;
	/// @brief Alignment of long double.
	long double long_double;
	/// @brief Alignment of long long.
	long long long_long;
} tpbrt_memory_header_t;

/**
 * @brief Allocator of the current scope of this thread (TPBRT_NULL = malloc).
 * @ingroup memory-private
 */
static TPBRT_THREAD_LOCAL const tpbrt_allocator_t* TPBRT_MEMORY_CURRENT = TPBRT_NULL;

void tpbrt_memory_scope_begin(const tpbrt_allocator_t* const allocator, tpbrt_memory_scope_t* const out_scope) {
	out_scope->previous	 = TPBRT_MEMORY_CURRENT;
	TPBRT_MEMORY_CURRENT = allocator;
}

void tpbrt_memory_scope_end(const tpbrt_memory_scope_t* const scope) { TPBRT_MEMORY_CURRENT = scope->previous; }

tpbrt_bool_t tpbrt_allocator_is_valid(const tpbrt_allocator_t* const allocator) {
	return allocator != TPBRT_NULL && allocator->allocate != TPBRT_NULL && allocator->deallocate != TPBRT_NULL ? TPBRT_TRUE :
																												 TPBRT_FALSE;
}

/**
 * @brief Header of a block of a custom allocator.
 * @ingroup memory-private
 */
static tpbrt_memory_header_t* tpbrt_memory_header(void* const ptr) { return (tpbrt_memory_header_t*)ptr - 1; }

/**
 * @brief Size of a block for a request (0 bytes get 1, see tpbrt_malloc()).
 * @ingroup memory-private
 */
static tpbrt_size_t tpbrt_memory_block_size(const tpbrt_size_t size) { return size == 0u ? 1u : size; }

void* tpbrt_malloc(const tpbrt_size_t size) {
	const tpbrt_size_t bytes				 = tpbrt_memory_block_size(size);
	const tpbrt_allocator_t* const allocator = TPBRT_MEMORY_CURRENT;
		if (allocator == TPBRT_NULL) { return malloc(bytes); }
		if (bytes > SIZE_MAX - sizeof(tpbrt_memory_header_t)) { return TPBRT_NULL; }

	tpbrt_memory_header_t* const header = allocator->allocate(allocator->user_data, sizeof(tpbrt_memory_header_t) + bytes);
		if (header == TPBRT_NULL) { return TPBRT_NULL; }
	header->size = bytes;
	return header + 1;
}

void* tpbrt_calloc(const tpbrt_size_t count, const tpbrt_size_t size) {
		if (size != 0u && count > SIZE_MAX / size) { return TPBRT_NULL; }

	const tpbrt_size_t bytes = tpbrt_memory_block_size(count * size);
		if (TPBRT_MEMORY_CURRENT == TPBRT_NULL) { return calloc(1u, bytes); }

	void* const ptr = tpbrt_malloc(bytes);
		if (ptr != TPBRT_NULL) { memset(ptr, 0, bytes); }
	return ptr;
}

void* tpbrt_realloc(void* const ptr, const tpbrt_size_t size) {
	const tpbrt_size_t bytes				 = tpbrt_memory_block_size(size);
	const tpbrt_allocator_t* const allocator = TPBRT_MEMORY_CURRENT;
		if (allocator == TPBRT_NULL) { return realloc(ptr, bytes); }
		if (ptr == TPBRT_NULL) { return tpbrt_malloc(bytes); }
		if (bytes > SIZE_MAX - sizeof(tpbrt_memory_header_t)) { return TPBRT_NULL; }

	tpbrt_memory_header_t* const old_header = tpbrt_memory_header(ptr);
	const tpbrt_size_t old_size				= old_header->size;
		if (allocator->reallocate != TPBRT_NULL) {
			tpbrt_memory_header_t* const header = allocator->reallocate(allocator->user_data, old_header,
			  sizeof(tpbrt_memory_header_t) + old_size, sizeof(tpbrt_memory_header_t) + bytes);
				if (header == TPBRT_NULL) { return TPBRT_NULL; }
			header->size = bytes;
			return header + 1;
		}

	// no reallocate: a new block, the data copied, the old block freed
	void* const new_ptr = tpbrt_malloc(bytes);
		if (new_ptr == TPBRT_NULL) { return TPBRT_NULL; }
	memcpy(new_ptr, ptr, old_size < bytes ? old_size : bytes);
	tpbrt_free(ptr);
	return new_ptr;
}

void tpbrt_free(void* const ptr) {
		if (ptr == TPBRT_NULL) { return; }

	const tpbrt_allocator_t* const allocator = TPBRT_MEMORY_CURRENT;
		if (allocator == TPBRT_NULL) {
			free(ptr);
			return;
		}

	tpbrt_memory_header_t* const header = tpbrt_memory_header(ptr);
	allocator->deallocate(allocator->user_data, header, sizeof(tpbrt_memory_header_t) + header->size);
}
