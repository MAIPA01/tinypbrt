#include <tinypbrt/pch.h>

#include <tinypbrt/detail/memory_internal.h>

#include <tinypbrt/detail/math_internal.h>

/**
 * @brief Data in front of every block.
 * @ingroup memory-private
 */
typedef struct tpbrt_memory_block_t {
	/// @brief Size requested by the library.
	tpbrt_size_t size;
	/// @brief Allocator of the block, TPBRT_NULL for malloc.
	const tpbrt_allocator_t* allocator;
} tpbrt_memory_block_t;

/**
 * @brief Header in front of every block, keeps the alignment of malloc for the data behind it.
 * @ingroup memory-private
 */
typedef union tpbrt_memory_header_t {
	/// @brief Data of the block.
	tpbrt_memory_block_t block;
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
static _TPBRT_THREAD_LOCAL const tpbrt_allocator_t* TPBRT_MEMORY_CURRENT = TPBRT_NULL;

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
 * @brief Header of a block.
 * @ingroup memory-private
 */
static tpbrt_memory_header_t* tpbrt_memory_header(void* const ptr) { return (tpbrt_memory_header_t*)ptr - 1; }

/**
 * @brief Size of a block for a request (0 bytes get 1, see tpbrt_malloc()).
 * @ingroup memory-private
 */
static tpbrt_size_t tpbrt_memory_block_size(const tpbrt_size_t size) { return size == 0u ? 1u : size; }

/**
 * @brief Allocates a block with its header (TPBRT_NULL allocator: malloc).
 * @param allocator Allocator of the block.
 * @param size Size of the block without the header (at most TPBRT_SIZE_MAX - sizeof(tpbrt_memory_header_t)).
 * @return Header or TPBRT_NULL.
 * @ingroup memory-private
 */
static tpbrt_memory_header_t* tpbrt_memory_allocate(const tpbrt_allocator_t* const allocator, const tpbrt_size_t size) {
	const tpbrt_size_t total = sizeof(tpbrt_memory_header_t) + size;
	return allocator == TPBRT_NULL ? malloc(total) : allocator->allocate(allocator->user_data, total);
}

/**
 * @brief Fills the header of a new block.
 * @param header Header or TPBRT_NULL (out of memory).
 * @param size Size of the block without the header.
 * @param allocator Allocator of the block.
 * @return The block behind the header or TPBRT_NULL.
 * @ingroup memory-private
 */
static void* tpbrt_memory_block_init(tpbrt_memory_header_t* const header, const tpbrt_size_t size,
  const tpbrt_allocator_t* const allocator) {
		if (header == TPBRT_NULL) { return TPBRT_NULL; }
	header->block.size		= size;
	header->block.allocator = allocator;
	return header + 1;
}

/**
 * @brief Checks if a block of size bytes and its header fit in tpbrt_size_t.
 * @ingroup memory-private
 */
static tpbrt_bool_t tpbrt_memory_size_fits(const tpbrt_size_t size) {
	return size <= TPBRT_SIZE_MAX - sizeof(tpbrt_memory_header_t) ? TPBRT_TRUE : TPBRT_FALSE;
}

void* tpbrt_malloc_allocator_owner(const tpbrt_allocator_t* const allocator, const tpbrt_size_t size) {
		if (size < sizeof(tpbrt_allocator_t) || tpbrt_memory_size_fits(size) == TPBRT_FALSE) { return TPBRT_NULL; }

	tpbrt_memory_header_t* const header = tpbrt_memory_allocate(allocator, size);
		if (header == TPBRT_NULL) { return TPBRT_NULL; }

	void* const block = header + 1;
	tpbrt_memory_zero(block, size);
		if (allocator == TPBRT_NULL) { return tpbrt_memory_block_init(header, size, TPBRT_NULL); }

	// the block belongs to the copy it holds
	tpbrt_allocator_t* const copy = block;
	*copy						  = *allocator;
	return tpbrt_memory_block_init(header, size, copy);
}

void* tpbrt_malloc(const tpbrt_size_t size) {
	const tpbrt_size_t bytes = tpbrt_memory_block_size(size);
		if (tpbrt_memory_size_fits(bytes) == TPBRT_FALSE) { return TPBRT_NULL; }

	const tpbrt_allocator_t* const allocator = TPBRT_MEMORY_CURRENT;
	return tpbrt_memory_block_init(tpbrt_memory_allocate(allocator, bytes), bytes, allocator);
}

void* tpbrt_malloc_array(const tpbrt_size_t count, const tpbrt_size_t size) {
	tpbrt_size_t bytes = 0u;
	return tpbrt_size_mul(count, size, &bytes) == TPBRT_TRUE ? tpbrt_malloc(bytes) : TPBRT_NULL;
}

void* tpbrt_calloc(const tpbrt_size_t count, const tpbrt_size_t size) {
	void* const ptr = tpbrt_malloc_array(count, size);
		if (ptr != TPBRT_NULL) { tpbrt_memory_zero(ptr, tpbrt_memory_block_size(count * size)); }
	return ptr;
}

void* tpbrt_realloc(void* const ptr, const tpbrt_size_t size) {
		if (ptr == TPBRT_NULL) { return tpbrt_malloc(size); }

	const tpbrt_size_t bytes = tpbrt_memory_block_size(size);
		if (tpbrt_memory_size_fits(bytes) == TPBRT_FALSE) { return TPBRT_NULL; }

	// the block stays with its own allocator, whatever the current scope is
	tpbrt_memory_header_t* const old_header	 = tpbrt_memory_header(ptr);
	const tpbrt_allocator_t* const allocator = old_header->block.allocator;
	const tpbrt_size_t old_size				 = old_header->block.size;
	const tpbrt_size_t header_size			 = sizeof(tpbrt_memory_header_t);
		if (allocator == TPBRT_NULL) {
			return tpbrt_memory_block_init(realloc(old_header, header_size + bytes), bytes, TPBRT_NULL);
		}
		if (allocator->reallocate != TPBRT_NULL) {
			tpbrt_memory_header_t* const header =
			  allocator->reallocate(allocator->user_data, old_header, header_size + old_size, header_size + bytes);
			return tpbrt_memory_block_init(header, bytes, allocator);
		}

	// no reallocate: a new block, the data copied, the old block freed
	void* const new_ptr = tpbrt_memory_block_init(tpbrt_memory_allocate(allocator, bytes), bytes, allocator);
		if (new_ptr == TPBRT_NULL) { return TPBRT_NULL; }
	tpbrt_memory_copy(new_ptr, ptr, old_size < bytes ? old_size : bytes);
	tpbrt_free(ptr);
	return new_ptr;
}

void tpbrt_free(void* const ptr) {
		if (ptr == TPBRT_NULL) { return; }

	tpbrt_memory_header_t* const header = tpbrt_memory_header(ptr);
		if (header->block.allocator == TPBRT_NULL) {
			free(header);
			return;
		}

	// a copy: the allocator may live inside the block (tpbrt_malloc_allocator_owner())
	const tpbrt_allocator_t allocator = *header->block.allocator;
	allocator.deallocate(allocator.user_data, header, sizeof(tpbrt_memory_header_t) + header->block.size);
}

void tpbrt_memory_copy(void* const dst, const void* const src, const tpbrt_size_t size) {
#if defined(__STDC_LIB_EXT1__) || defined(_MSC_VER)
	(void)memcpy_s(dst, size, src, size);
#else
	// glibc, musl and macOS have no Annex K, compilers turn the loop into memcpy
	tpbrt_byte_t* const to		   = dst;
	const tpbrt_byte_t* const from = src;
		for (tpbrt_size_t i = 0u; i < size; ++i) { to[i] = from[i]; }
#endif
}

void tpbrt_memory_zero(void* const dst, const tpbrt_size_t size) {
#if defined(__STDC_LIB_EXT1__)
	(void)memset_s(dst, size, 0, size);
#else
	// MSVC has memcpy_s but no memset_s, compilers turn the loop into memset
	tpbrt_byte_t* const to = dst;
		for (tpbrt_size_t i = 0u; i < size; ++i) { to[i] = 0u; }
#endif
}
