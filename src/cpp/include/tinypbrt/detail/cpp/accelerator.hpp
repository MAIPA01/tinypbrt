/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_ACCELERATOR_HPP_
#define _TINYPBRT_ACCELERATOR_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/accelerator.h>

#include <tinypbrt/detail/cpp/common.hpp>

#include <string_view>
#include <tuple>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_accelerator Accelerator
	 * @brief Accelerator of the C++ wrapper (<tinypbrt/detail/cpp/accelerator.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_accelerator_type_t
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	enum class accelerator_type : uchar_t {
		/// @copybrief TPBRT_ACCELERATOR_TYPE_BVH
		Bvh	   = TPBRT_ACCELERATOR_TYPE_BVH,
		/// @copybrief TPBRT_ACCELERATOR_TYPE_KD_TREE
		KdTree = TPBRT_ACCELERATOR_TYPE_KD_TREE,
		/// @copybrief TPBRT_ACCELERATOR_TYPE_MIN_NUM
		MinNum = TPBRT_ACCELERATOR_TYPE_MIN_NUM,
		/// @copybrief TPBRT_ACCELERATOR_TYPE_MAX_NUM
		MaxNum = TPBRT_ACCELERATOR_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts accelerator_type enum value to string.
	 * @param type Accelerator type.
	 * @return String value of accelerator type.
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	[[nodiscard]] constexpr std::string_view to_string(const accelerator_type type) noexcept {
		using enum accelerator_type;
			switch (type) {
			case Bvh:	 return "bvh";
			case KdTree: return "kdtree";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_accelerator_bvh_split_method_t
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	enum class accelerator_bvh_split_method : uchar_t {
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_SAH
		Sah	   = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_SAH,
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MIDDLE
		Middle = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MIDDLE,
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_EQUAL
		Equal  = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_EQUAL,
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_HLBVH
		Hlbvh  = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_HLBVH,
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MIN_NUM
		MinNum = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MIN_NUM,
		/// @copybrief TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MAX_NUM
		MaxNum = TPBRT_ACCELERATOR_BVH_SPLIT_METHOD_MAX_NUM,
	};

	/**
	 * @brief Converts accelerator_bvh_split_method enum value to string.
	 * @param method Accelerator bvh split method.
	 * @return String value of accelerator bvh split method.
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	[[nodiscard]] constexpr std::string_view to_string(const accelerator_bvh_split_method method) noexcept {
		using enum accelerator_bvh_split_method;
			switch (method) {
			case Sah:	 return "sah";
			case Middle: return "middle";
			case Equal:	 return "equal";
			case Hlbvh:	 return "hlbvh";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_accelerator_bvh_params_t.
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	struct accelerator_bvh_params : detail::wrapper<accelerator_bvh_params, tpbrt_accelerator_bvh_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_node_prims value.
		[[nodiscard]] constexpr uint_t max_node_prims() const noexcept { return _native->max_node_prims; }

		/// @brief Returns split_method value.
		[[nodiscard]] constexpr accelerator_bvh_split_method split_method() const noexcept {
			return static_cast<accelerator_bvh_split_method>(_native->split_method);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(max_node_prims(), split_method()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_accelerator_kd_tree_params_t.
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	struct accelerator_kd_tree_params : detail::wrapper<accelerator_kd_tree_params, tpbrt_accelerator_kd_tree_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns intersect_cost value.
		[[nodiscard]] constexpr uint_t intersect_cost() const noexcept { return _native->intersect_cost; }

		/// @brief Returns traversal_cost value.
		[[nodiscard]] constexpr uint_t traversal_cost() const noexcept { return _native->traversal_cost; }

		/// @brief Returns empty_bonus value.
		[[nodiscard]] constexpr float_t empty_bonus() const noexcept { return _native->empty_bonus; }

		/// @brief Returns max_prims value.
		[[nodiscard]] constexpr uint_t max_prims() const noexcept { return _native->max_prims; }

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr int_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(intersect_cost(), traversal_cost(), empty_bonus(), max_prims(), max_depth());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_accelerator_t.
	 * @ingroup tinypbrt_cpp_accelerator
	 */
	struct accelerator : detail::wrapper<accelerator, tpbrt_accelerator_t>,
						 detail::with_variant<accelerator, accelerator_bvh_params, accelerator_kd_tree_params> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns type value.
		[[nodiscard]] constexpr accelerator_type type() const noexcept { return static_cast<accelerator_type>(_native->type); }

		/// @brief Returns true if type is bvh.
		[[nodiscard]] constexpr bool_t is_bvh() const noexcept { return type() == accelerator_type::Bvh; }

		/// @brief Returns true if type is kd tree.
		[[nodiscard]] constexpr bool_t is_kd_tree() const noexcept { return type() == accelerator_type::KdTree; }

		/// @brief Returns accelerator parameters as bvh.
		[[nodiscard]] constexpr std::optional<accelerator_bvh_params> as_bvh() const noexcept {
				if (!is_bvh()) { return std::nullopt; }
			return _native->as.bvh;
		}

		/// @brief Returns accelerator parameters as kd tree.
		[[nodiscard]] constexpr std::optional<accelerator_kd_tree_params> as_kd_tree() const noexcept {
				if (!is_kd_tree()) { return std::nullopt; }
			return _native->as.kd_tree;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum accelerator_type;
				switch (type()) {
				case Bvh:	 return _native->as.bvh;
				case KdTree: return _native->as.kd_tree;
				default:	 break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(to_variant(), type()); }
	};
} // namespace tpbrt
#endif // _TINYPBRT_ACCELERATOR_HPP_
