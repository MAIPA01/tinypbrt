/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_OBJECT_INSTANCE_HPP_
#define _TINYPBRT_OBJECT_INSTANCE_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/object_instance.h>

#include <tinypbrt/detail/cpp/object.hpp>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_object_instance Object Instance
	 * @brief Object Instance of the C++ wrapper (<tinypbrt/detail/cpp/object_instance.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @brief C++ wrapper for tpbrt_object_instance_t.
	 * @ingroup tinypbrt_cpp_object_instance
	 */
	struct object_instance : detail::wrapper<object_instance, tpbrt_object_instance_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns object value.
		[[nodiscard]] constexpr object_handle object() const noexcept { return _native->object; }

		/// @brief Returns transform value.
		[[nodiscard]] constexpr transform_animated transform() const noexcept { return _native->transform; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(object(), transform()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_objects_instances_list_t.
	 * @ingroup tinypbrt_cpp_object_instance
	 */
	struct objects_instances_list
		: array<tpbrt_objects_instances_list_t, object_instance, &tpbrt_objects_instances_list_t::instances> {
		/// @brief Default array constructor.
		using array::array;
	};
} // namespace tpbrt
#endif // _TINYPBRT_OBJECT_INSTANCE_HPP_
