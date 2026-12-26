/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_ALLOCATOR_HPP_
#define _TINYPBRT_ALLOCATOR_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/allocator.h>

#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/mstd.hpp>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <memory>
#include <type_traits>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_allocator Allocator
	 * @brief Allocator of the C++ wrapper (<tinypbrt/detail/cpp/allocator.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	namespace detail {
		/// @brief Standard allocator (any type supported by std::allocator_traits).
		template<class Allocator>
		concept standard_allocator = requires (Allocator& allocator, size_t count) {
			typename Allocator::value_type; // checked first: std::allocator_traits of other types does not compile
			std::allocator_traits<Allocator>::allocate(allocator, count);
		};

		/// @brief Allocator that can resize a block: pointer reallocate(pointer ptr, size_type old_count, size_type new_count).
		template<class Allocator>
		concept reallocating_allocator = requires (Allocator& allocator, std::allocator_traits<Allocator>::pointer ptr,
		  std::allocator_traits<Allocator>::size_type count) {
			{
				allocator.reallocate(ptr, count, count)
			} -> std::convertible_to<typename std::allocator_traits<Allocator>::pointer>;
		};

		/**
		 * @brief Functions of tpbrt_allocator_t calling a standard allocator rebound to std::max_align_t (blocks aligned
		 * like malloc). Exceptions of the allocator are failed allocations.
		 */
		template<class Allocator>
		class allocator_functions {
			/// @brief Traits of the allocator of the blocks.
			using block_traits = std::allocator_traits<Allocator>::template rebind_traits<std::max_align_t>;

			/// @brief Pointer to a block from a pointer of the C library.
			[[nodiscard]] static constexpr block_traits::pointer _pointer(void* const ptr) noexcept {
				return std::pointer_traits<typename block_traits::pointer>::pointer_to(*static_cast<std::max_align_t*>(ptr));
			}

			/// @brief Returns the allocator of the blocks.
			[[nodiscard]] static constexpr block_traits::allocator_type _get(void* const user_data) noexcept {
					if constexpr (stateless<Allocator>) { return typename block_traits::allocator_type(Allocator {}); }
					else { return typename block_traits::allocator_type(*static_cast<Allocator*>(user_data)); }
			}

			/// @brief Returns the number of blocks of size bytes (at least 1).
			[[nodiscard]] static constexpr size_t _blocks(const size_t size) noexcept {
				return std::max<size_t>(1u, (size + sizeof(std::max_align_t) - 1u) / sizeof(std::max_align_t));
			}

			/// @brief tpbrt_allocator_t::allocate.
			[[nodiscard]] static void* _allocate(void* const user_data, const tpbrt_size_t size) noexcept {
				_MSTD_TRY {
					auto blocks = _get(user_data);
					return std::to_address(block_traits::allocate(blocks, _blocks(size)));
				}
				_MSTD_CATCH_ALL { return nullptr; }
			}

			/// @brief tpbrt_allocator_t::reallocate (only for an allocator with reallocate).
			[[nodiscard]] static void* _reallocate(void* const user_data, void* const ptr, const tpbrt_size_t old_size,
			  const tpbrt_size_t new_size) noexcept {
				_MSTD_TRY {
					auto blocks = _get(user_data);
					return std::to_address(blocks.reallocate(_pointer(ptr), _blocks(old_size), _blocks(new_size)));
				}
				_MSTD_CATCH_ALL { return nullptr; }
			}

			/// @brief Returns tpbrt_allocator_t::reallocate: _reallocate for an allocator with reallocate, nullptr otherwise.
			[[nodiscard]] static constexpr decltype(tpbrt_allocator_t::reallocate) _reallocate_function() noexcept {
					if constexpr (reallocating_allocator<typename block_traits::allocator_type>) { return &_reallocate; }
					else { return nullptr; }
			}

			/// @brief tpbrt_allocator_t::deallocate.
			static void _deallocate(void* const user_data, void* const ptr, const tpbrt_size_t size) noexcept {
				auto blocks = _get(user_data);
				block_traits::deallocate(blocks, _pointer(ptr), _blocks(size));
			}

		public:
			/// @brief Returns the C allocator, user_data is the allocator (nullptr for an allocator without state).
			[[nodiscard]] static constexpr tpbrt_allocator_t make(void* const user_data) noexcept {
				return {
					.allocate	= &_allocate,
					.reallocate = _reallocate_function(),
					.deallocate = &_deallocate,
					.user_data	= user_data,
				};
			}
		};
	} // namespace detail

	/**
	 * @brief C++ wrapper for tpbrt_allocator_t: a value (a copy of the four pointers of C) made from a C allocator or from a
	 * standard allocator (std::allocator, std::pmr::polymorphic_allocator or any type supported by std::allocator_traits).
	 * @details Blocks of a standard allocator are arrays of std::max_align_t, so they are aligned like malloc. An allocator
	 * without state (e.g. std::allocator, of()) is created in every call; an allocator with state is used by reference and
	 * has to live until the scene is freed (destructor of tpbrt::scene). The wrapper is copied into the scene, so it has to
	 * live only until the loading ends (see load_options::set_allocator()). An exception of the allocator is a failed
	 * allocation (result::OutOfMemory).
	 *
	 * Standard allocators cannot resize a block, so the library allocates a new one and copies the data. An allocator with
	 * a method pointer reallocate(pointer ptr, size_type old_count, size_type new_count) (like allocate and deallocate)
	 * is used for it instead: it returns the resized block with the first min(old_count, new_count) elements, or throws
	 * (or returns a null pointer) and keeps the old block. The counts are numbers of blocks of std::max_align_t.
	 * @ingroup tinypbrt_cpp_allocator
	 */
	struct allocator {
	private:
		/// @brief C allocator.
		tpbrt_allocator_t _native;

	public:
		/// @brief Wrapper of a C allocator.
		constexpr explicit allocator(const tpbrt_allocator_t& native) noexcept : _native(native) {}

		/// @brief Wrapper of a standard allocator that has to live until the scene is freed.
		template<detail::standard_allocator Allocator>
		constexpr explicit allocator(Allocator& allocator) noexcept
			: _native(detail::allocator_functions<Allocator>::make(std::addressof(allocator))) {}

		/// @brief A temporary standard allocator would not live until the scene is freed.
		template<class Allocator>
		requires (!std::is_lvalue_reference_v<Allocator> && detail::standard_allocator<std::remove_cvref_t<Allocator>>)
		allocator(Allocator&&) = _TPBRT_DELETE("a temporary standard allocator would not live until the scene is freed");

		/// @brief Wrapper of a standard allocator without state (e.g. std::allocator<std::byte>), it can be constexpr.
		template<detail::standard_allocator Allocator>
		requires detail::stateless<Allocator>
		[[nodiscard]] static constexpr allocator of() noexcept {
			return allocator(detail::allocator_functions<Allocator>::make(nullptr));
		}

		/// @brief Allocates size bytes aligned like malloc (nullptr when it fails).
		[[nodiscard]] void* allocate(const size_t size) const noexcept { return _native.allocate(_native.user_data, size); }

		/// @brief Returns true when the allocator resizes blocks itself (otherwise reallocate() allocates and copies).
		[[nodiscard]] constexpr bool has_reallocate() const noexcept { return _native.reallocate != nullptr; }

		/// @brief Resizes a block of old_size bytes to new_size bytes (nullptr when it fails, the old block stays valid).
		[[nodiscard]] void* reallocate(void* const ptr, const size_t old_size, const size_t new_size) const noexcept {
				if (has_reallocate()) { return _native.reallocate(_native.user_data, ptr, old_size, new_size); }
			void* const resized = allocate(new_size);
				if (resized != nullptr) {
					std::copy_n(static_cast<const std::byte*>(ptr), std::min(old_size, new_size),
					  static_cast<std::byte*>(resized));
					deallocate(ptr, old_size);
				}
			return resized;
		}

		/// @brief Frees a block of size bytes returned by allocate() or reallocate().
		void deallocate(void* const ptr, const size_t size) const noexcept { _native.deallocate(_native.user_data, ptr, size); }

		/// @brief Returns the value passed to every function (the standard allocator with state).
		[[nodiscard]] constexpr void* user_data() const noexcept { return _native.user_data; }

		/// @brief Returns the C allocator.
		[[nodiscard]] constexpr const tpbrt_allocator_t& native() const noexcept { return _native; }

		/// @brief Equal when both have the same functions and user data.
		[[nodiscard]] constexpr bool operator==(const allocator& other) const noexcept {
			return _native.allocate == other._native.allocate && _native.reallocate == other._native.reallocate &&
				   _native.deallocate == other._native.deallocate && _native.user_data == other._native.user_data;
		}
	};
} // namespace tpbrt

#endif // _TINYPBRT_ALLOCATOR_HPP_
