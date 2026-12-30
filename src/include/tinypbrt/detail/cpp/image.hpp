/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_IMAGE_HPP_
#define _TINYPBRT_IMAGE_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/image.h>
#include <tinypbrt/detail/scene.h>

#include <tinypbrt/detail/cpp/color.hpp>
#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/extension.hpp>

#include <span>
#include <string_view>
#include <tuple>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_image Image
	 * @brief Image of the C++ wrapper (<tinypbrt/detail/cpp/image.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_image_format_t
	 * @ingroup tinypbrt_cpp_image
	 */
	enum class image_format : uchar_t {
		/// @copybrief TPBRT_IMAGE_FORMAT_U8
		U8	   = TPBRT_IMAGE_FORMAT_U8,
		/// @copybrief TPBRT_IMAGE_FORMAT_U16
		U16	   = TPBRT_IMAGE_FORMAT_U16,
		/// @copybrief TPBRT_IMAGE_FORMAT_F32
		F32	   = TPBRT_IMAGE_FORMAT_F32,
		/// @copybrief TPBRT_IMAGE_FORMAT_MIN_NUM
		MinNum = TPBRT_IMAGE_FORMAT_MIN_NUM,
		/// @copybrief TPBRT_IMAGE_FORMAT_MAX_NUM
		MaxNum = TPBRT_IMAGE_FORMAT_MAX_NUM,
	};

	/**
	 * @brief Converts image_format enum value to string.
	 * @param format Image format.
	 * @return String value of image format.
	 * @ingroup tinypbrt_cpp_image
	 */
	[[nodiscard]] constexpr std::string_view to_string(const image_format format) noexcept {
		using enum image_format;
			switch (format) {
			case U8:  return "U8";
			case U16: return "U16";
			case F32: return "F32";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_image_channels_t
	 * @ingroup tinypbrt_cpp_image
	 */
	enum class image_channels : uchar_t {
		/// @copybrief TPBRT_IMAGE_CHANNELS_NONE
		None	  = TPBRT_IMAGE_CHANNELS_NONE,
		/// @copybrief TPBRT_IMAGE_CHANNELS_GRAY
		Gray	  = TPBRT_IMAGE_CHANNELS_GRAY,
		/// @copybrief TPBRT_IMAGE_CHANNELS_GRAY_ALPHA
		GrayAlpha = TPBRT_IMAGE_CHANNELS_GRAY_ALPHA,
		/// @copybrief TPBRT_IMAGE_CHANNELS_RGB
		Rgb		  = TPBRT_IMAGE_CHANNELS_RGB,
		/// @copybrief TPBRT_IMAGE_CHANNELS_RGB_ALPHA
		RgbAlpha  = TPBRT_IMAGE_CHANNELS_RGB_ALPHA,
		/// @copybrief TPBRT_IMAGE_CHANNELS_MIN_NUM
		MinNum	  = TPBRT_IMAGE_CHANNELS_MIN_NUM,
		/// @copybrief TPBRT_IMAGE_CHANNELS_MAX_NUM
		MaxNum	  = TPBRT_IMAGE_CHANNELS_MAX_NUM,
	};

	/**
	 * @brief Converts image_channels enum value to string.
	 * @param channels Image channels.
	 * @return String value of image channels.
	 * @ingroup tinypbrt_cpp_image
	 */
	[[nodiscard]] constexpr std::string_view to_string(const image_channels channels) noexcept {
		using enum image_channels;
			switch (channels) {
			case None:		return "None";
			case Gray:		return "Gray";
			case GrayAlpha: return "GrayAlpha";
			case Rgb:		return "Rgb";
			case RgbAlpha:	return "RgbAlpha";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_image_t.
	 * @ingroup tinypbrt_cpp_image
	 */
	struct image : detail::wrapper<image, tpbrt_image_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns file_name value.
		[[nodiscard]] constexpr string file_name() const noexcept { return _native->file_name; }

		/// @brief Returns width value.
		[[nodiscard]] constexpr uint_t width() const noexcept { return _native->width; }

		/// @brief Returns height value.
		[[nodiscard]] constexpr uint_t height() const noexcept { return _native->height; }

		/// @brief Returns channels value.
		[[nodiscard]] constexpr image_channels channels() const noexcept {
			return static_cast<image_channels>(_native->channels);
		}

		/// @brief Returns format value.
		[[nodiscard]] constexpr image_format format() const noexcept { return static_cast<image_format>(_native->format); }

		/// @brief Returns linear value.
		[[nodiscard]] constexpr bool_t linear() const noexcept { return _native->linear != False; }

		/// @brief Returns color_space value.
		[[nodiscard]] constexpr tpbrt::color_space color_space() const noexcept {
			return static_cast<tpbrt::color_space>(_native->color_space);
		}

		/// @brief Returns the number of values (width * height * channels).
		[[nodiscard]] constexpr size_t values_count() const noexcept {
			return static_cast<size_t>(width()) * height() * static_cast<size_t>(_native->channels);
		}

		/// @brief Returns the values of a TPBRT_IMAGE_FORMAT_U8 image (empty for another format).
		[[nodiscard]] constexpr array<std::span<const uchar_t>> u8_pixels() const noexcept {
			return _pixels(image_format::U8, _native->u8_pixels);
		}

		/// @brief Returns the values of a TPBRT_IMAGE_FORMAT_U16 image (empty for another format).
		[[nodiscard]] constexpr array<std::span<const ushort_t>> u16_pixels() const noexcept {
			return _pixels(image_format::U16, _native->u16_pixels);
		}

		/// @brief Returns the values of a TPBRT_IMAGE_FORMAT_F32 image (empty for another format).
		[[nodiscard]] constexpr array<std::span<const float_t>> f32_pixels() const noexcept {
			return _pixels(image_format::F32, _native->f32_pixels);
		}

		/// @brief Conversion to tuple (the pixels are compared by their address).
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(file_name(), width(), height(), channels(), format(), linear(), color_space(),
			  u8_pixels().data(), u16_pixels().data(), f32_pixels().data());
		}

	private:
		/// @brief Pixels of the union member that belongs to the format.
		template<class T>
		[[nodiscard]] constexpr array<std::span<const T>> _pixels(const image_format member,
		  const T* const pixels) const noexcept {
				if (format() != member || pixels == nullptr) { return {}; }
			return { pixels, values_count() };
		}
	};

	namespace detail {
		/**
		 * @brief Image an image handle points to.
		 * @param images Images of the extension.
		 * @param idx Index of the handle.
		 * @return Image, result::InvalidHandle for an invalid handle and result::IndexOutOfRange for a wrong index.
		 */
		[[nodiscard]] constexpr expected<image> image_at(const array<std::span<const tpbrt_image_t>, image> images,
		  const idx_t idx) noexcept {
				if (idx == ImageInvalidIdx) { return unexpected(result::InvalidHandle); }
			return images.at(idx);
		}
	} // namespace detail

	/**
	 * @brief C++ wrapper for tpbrt_scene_images_t (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES). The handle arrays have one
	 * element for every texture, material, light source and area light of the scene.
	 * @ingroup tinypbrt_cpp_image
	 */
	struct scene_images : detail::wrapper<scene_images, tpbrt_scene_images_t> {
		/// @brief Extension type of this wrapper.
		static constexpr auto Type = scene_extension_type::Images;

		/// @brief Wrapper of the extension of a scene (the lists of the scene give the lengths of the handle arrays).
		constexpr scene_images(const tpbrt_scene_images_t& native, const tpbrt_scene_t& scene) noexcept
			: wrapper(native), _scene(&scene) {}

		/// @brief Returns header value.
		[[nodiscard]] constexpr scene_extension header() const noexcept { return _native->header; }

		/// @brief Returns the images.
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_t>, image> images() const noexcept {
			return { _native->images, _native->images_count };
		}

		/// @brief Returns the image of every texture (invalid handles for textures without an image map).
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_handle_t>, image_handle> textures() const noexcept {
			return { _native->textures, _scene->textures.count };
		}

		/// @brief Returns the normal map of every material.
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_handle_t>, image_handle> materials() const noexcept {
			return { _native->materials, _scene->materials.count };
		}

		/// @brief Returns the image of every light source.
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_handle_t>, image_handle> light_sources() const noexcept {
			return { _native->light_sources, _scene->lights.lights_sources.count };
		}

		/// @brief Returns the image of every area light.
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_handle_t>, image_handle> area_lights() const noexcept {
			return { _native->area_lights, _scene->lights.area_lights.count };
		}

		/// @brief Returns the image a handle points to (result::InvalidHandle for an invalid handle).
		[[nodiscard]] constexpr expected<image> at(const image_handle handle) const noexcept {
			return detail::image_at(images(), handle.idx());
		}

		/// @brief Returns the image a handle points to (result::InvalidHandle for an invalid handle).
		[[nodiscard]] constexpr expected<image> operator[](const image_handle handle) const noexcept { return at(handle); }

	private:
		/// @brief Scene of the extension.
		const tpbrt_scene_t* _scene;
	};

	/**
	 * @brief C++ wrapper for tpbrt_scene_texture_images_t (TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS and
	 * TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES). The handle array has one element for every texture of the scene.
	 * @ingroup tinypbrt_cpp_image
	 */
	struct scene_texture_images : detail::wrapper<scene_texture_images, tpbrt_scene_texture_images_t> {
		/// @brief Extension type of this wrapper.
		static constexpr auto Type = scene_extension_type::TextureImages;

		/// @brief Wrapper of the extension of a scene (the textures of the scene give the length of the handle array).
		constexpr scene_texture_images(const tpbrt_scene_texture_images_t& native, const tpbrt_scene_t& scene) noexcept
			: wrapper(native), _scene(&scene) {}

		/// @brief Returns header value.
		[[nodiscard]] constexpr scene_extension header() const noexcept { return _native->header; }

		/// @brief Returns the images.
		[[nodiscard]] constexpr array<std::span<const tpbrt_image_t>, image> images() const noexcept {
			return { _native->images, _native->images_count };
		}

		/// @brief Returns the image of every texture (invalid handles for textures without an image).
		[[nodiscard]] constexpr array<std::span<const tpbrt_texture_image_handle_t>, texture_image_handle>
		  textures() const noexcept {
			return { _native->textures, _scene->textures.count };
		}

		/// @brief Returns the image a handle points to (result::InvalidHandle for an invalid handle).
		[[nodiscard]] constexpr expected<image> at(const texture_image_handle handle) const noexcept {
			return detail::image_at(images(), handle.idx());
		}

		/// @brief Returns the image a handle points to (result::InvalidHandle for an invalid handle).
		[[nodiscard]] constexpr expected<image> operator[](const texture_image_handle handle) const noexcept {
			return at(handle);
		}

	private:
		/// @brief Scene of the extension.
		const tpbrt_scene_t* _scene;
	};

	/// @cond
	namespace detail {
		template<>
		struct scene_extension_of<scene_extension_type::Images> {
			using type = scene_images;
		};

		template<>
		struct scene_extension_of<scene_extension_type::TextureImages> {
			using type = scene_texture_images;
		};
	} // namespace detail

	/// @endcond
} // namespace tpbrt

#endif // _TINYPBRT_IMAGE_HPP_
