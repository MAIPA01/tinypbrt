/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_EXTENSION_HPP_
#define _TINYPBRT_EXTENSION_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/extension.h>

#include <tinypbrt/detail/cpp/common.hpp>

#include <optional>
#include <string_view>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_extension Extension
	 * @brief Extension of the C++ wrapper (<tinypbrt/detail/cpp/extension.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_scene_extension_type_t
	 * @ingroup tinypbrt_cpp_extension
	 */
	// 32 bits like tpbrt_scene_extension_type_t: the chain can have types of a newer library
	// NOLINTNEXTLINE(performance-enum-size)
	enum class scene_extension_type : std::underlying_type_t<tpbrt_scene_extension_type_t> {
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_NONE
		None		  = TPBRT_SCENE_EXTENSION_TYPE_NONE,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_IMAGES
		Images		  = TPBRT_SCENE_EXTENSION_TYPE_IMAGES,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES
		TextureImages = TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_MIN_NUM
		MinNum		  = TPBRT_SCENE_EXTENSION_TYPE_MIN_NUM,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_MAX_NUM
		MaxNum		  = TPBRT_SCENE_EXTENSION_TYPE_MAX_NUM,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_MIN_ENUM
		MinEnum		  = TPBRT_SCENE_EXTENSION_TYPE_MIN_ENUM,
		/// @copybrief TPBRT_SCENE_EXTENSION_TYPE_MAX_ENUM
		MaxEnum		  = TPBRT_SCENE_EXTENSION_TYPE_MAX_ENUM,
	};

	/**
	 * @brief Converts scene_extension_type enum value to string.
	 * @param type Extension type.
	 * @return String value of extension type.
	 * @ingroup tinypbrt_cpp_extension
	 */
	[[nodiscard]] constexpr std::string_view to_string(const scene_extension_type type) noexcept {
		using enum scene_extension_type;
			switch (type) {
			case None:			return "None";
			case Images:		return "Images";
			case TextureImages: return "TextureImages";
			case MinEnum:
			case MaxEnum:		break;
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_scene_extension_t, the header of every extension of the scene.
	 * @ingroup tinypbrt_cpp_extension
	 */
	struct scene_extension : detail::wrapper<scene_extension, tpbrt_scene_extension_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns type value.
		[[nodiscard]] constexpr scene_extension_type type() const noexcept {
			return static_cast<scene_extension_type>(_native->type);
		}

		/// @brief Returns size value (bytes of the whole extension written by the library).
		[[nodiscard]] constexpr uint_t size() const noexcept { return _native->size; }

		/// @brief Returns the next extension of the scene (std::nullopt at the end).
		[[nodiscard]] constexpr std::optional<scene_extension> next() const noexcept {
				if (_native->next == nullptr) { return std::nullopt; }
			return scene_extension(*_native->next);
		}
	};

	namespace detail {
		/**
		 * @brief Wrapper of every extension type (specialized next to the wrappers).
		 * @tparam Type Extension type.
		 */
		template<scene_extension_type Type>
		struct scene_extension_of;
	} // namespace detail

	/**
	 * @brief Wrapper of the extension of the given type (e.g. scene_images for scene_extension_type::Images).
	 * @tparam Type Extension type.
	 * @ingroup tinypbrt_cpp_extension
	 */
	template<scene_extension_type Type>
	using scene_extension_t = detail::scene_extension_of<Type>::type;
} // namespace tpbrt

#endif // _TINYPBRT_EXTENSION_HPP_
