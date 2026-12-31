/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_FWD_HPP_
#define _TINYPBRT_FWD_HPP_

#include <tinypbrt/detail/cpp/config.hpp>

#include <tinypbrt/detail/extension.h>
#include <tinypbrt/detail/fwd.h>
#include <tinypbrt/detail/result.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace tpbrt {
#pragma region COMMON_DEFINES
	/**
	 * @copybrief TPBRT_FALSE
	 * @ingroup tinypbrt_cpp
	 */
	inline constexpr auto False = TPBRT_FALSE;
	/**
	 * @copybrief TPBRT_TRUE
	 * @ingroup tinypbrt_cpp
	 */
	inline constexpr auto True	= TPBRT_TRUE;

#pragma endregion

#pragma region COMMON
	/**
	 * @copybrief tpbrt_char_t
	 * @ingroup tinypbrt_cpp_common
	 */
	using char_t  = tpbrt_char_t;
	/**
	 * @copybrief tpbrt_uchar_t
	 * @ingroup tinypbrt_cpp_common
	 */
	using uchar_t = tpbrt_uchar_t;
	/**
	 * @brief Raw byte (std::byte, not a number like tpbrt_byte_t): bytes of files and memory blocks.
	 * @ingroup tinypbrt_cpp_common
	 */
	using byte_t  = std::byte;

	namespace detail {
		/**
		 * @brief Base of every C++ wrapper: a non owning view on a C struct (stores a pointer, so it is cheap to copy).
		 * @tparam Derived Derived C++ wrapper type.
		 * @tparam Native Native C library type.
		 */
		template<class Derived, class Native>
		class wrapper;

		/**
		 * @brief Adds variant visitor and type.
		 * @tparam Derived Derived C++ wrapper.
		 * @tparam Ts Variant types (must be distinct).
		 */
		template<class Derived, class... Ts>
		struct with_variant;

		/**
		 * @brief Base to all generic C++ array traits.
		 * @tparam Native Type of C library native array type.
		 * @tparam DataField Pointer to data field of array.
		 */
		template<class Native, auto DataField = nullptr>
		struct array_traits;
	} // namespace detail

	/**
	 * @brief Generic C++ array with type conversion. The kind of array depends on Native:
	 * - a C array structure ({ data, count } or a fixed C array): a view on the memory of the C library,
	 * - std::span<const NativeElement>: a view on a pointer and a count that are not a C array structure,
	 * - std::array<NativeElement, N>: an array that owns up to N elements made on the fly (e.g. computed by a function).
	 * @tparam Native C array structure, std::span or std::array.
	 * @tparam Element Desired array element type (if not the same as the native element type, transformation is performed).
	 * @tparam DataField Pointer to field with data (C array structures only).
	 * @ingroup tinypbrt_cpp_common
	 */
	template<class Native, class Element = void, auto DataField = nullptr>
	struct array;

	/**
	 * @brief C++ wrapper for the handles of the C library with one index.
	 * @tparam Native C handle structure.
	 * @ingroup tinypbrt_cpp_common
	 */
	template<class Native>
	struct handle;

	struct string;

	struct string_array;
#pragma endregion

#pragma region MATH
	/**
	 * @copybrief tpbrt_bool_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using bool_t					 = bool;
	/**
	 * @copybrief tpbrt_int_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using int_t						 = tpbrt_int_t;
	/**
	 * @copybrief tpbrt_short_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using short_t					 = tpbrt_short_t;
	/**
	 * @copybrief tpbrt_ushort_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using ushort_t					 = tpbrt_ushort_t;
	/**
	 * @copybrief tpbrt_uint_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using uint_t					 = tpbrt_uint_t;
	/**
	 * @copybrief tpbrt_float_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using float_t					 = tpbrt_float_t;
	/**
	 * @copybrief tpbrt_double_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using double_t					 = tpbrt_double_t;
	/**
	 * @copybrief tpbrt_size_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using size_t					 = tpbrt_size_t;
	/**
	 * @copybrief tpbrt_long_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using long_t					 = tpbrt_long_t;
	/**
	 * @copybrief tpbrt_ulong_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using ulong_t					 = tpbrt_ulong_t;
	/**
	 * @copybrief tpbrt_longlong_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using longlong_t				 = tpbrt_longlong_t;
	/**
	 * @copybrief tpbrt_ulonglong_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using ulonglong_t				 = tpbrt_ulonglong_t;

	/**
	 * @copybrief tpbrt_idx_t
	 * @ingroup tinypbrt_cpp_math
	 */
	using idx_t						 = tpbrt_idx_t;
	/**
	 * @copybrief TPBRT_IDX_INVALID
	 * @ingroup tinypbrt_cpp_math
	 */
	inline constexpr auto InvalidIdx = TPBRT_IDX_INVALID;


	struct bool_array;

	struct int_array;

	struct uint_array;

	struct float_array;


	struct vec2;
	/**
	 * @brief C++ wrapper for tpbrt_point2_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point2 = vec2;

	struct vec3;
	/**
	 * @brief C++ wrapper for tpbrt_vec_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using vec	  = vec3;
	/**
	 * @brief C++ wrapper for tpbrt_point3_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point3  = vec3;
	/**
	 * @brief C++ wrapper for tpbrt_point_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point	  = point3;
	/**
	 * @brief C++ wrapper for tpbrt_normal3_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using normal3 = vec3;
	/**
	 * @brief C++ wrapper for tpbrt_normal_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using normal  = normal3;


	struct vec2_array;

	/**
	 * @brief C++ wrapper for tpbrt_point2_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point2_array = vec2_array;


	struct vec3_array;

	/**
	 * @brief C++ wrapper for tpbrt_vec_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using vec_array		= vec3_array;
	/**
	 * @brief C++ wrapper for tpbrt_point3_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point3_array	= vec3_array;
	/**
	 * @brief C++ wrapper for tpbrt_point_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using point_array	= point3_array;
	/**
	 * @brief C++ wrapper for tpbrt_normal3_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using normal3_array = vec3_array;
	/**
	 * @brief C++ wrapper for tpbrt_normal_array_t.
	 * @ingroup tinypbrt_cpp_math
	 */
	using normal_array	= normal3_array;


	struct vec4;

	struct mat4;

	struct mat4_animated;
#pragma endregion

#pragma region TRANSFORM
	/**
	 * @copybrief tpbrt_transform_idx_t.
	 * @ingroup tinypbrt_cpp_transform
	 */
	using transform_idx_t					  = tpbrt_transform_idx_t;
	/**
	 * @copybrief TPBRT_TRANSFORM_IDX_INVALID.
	 * @ingroup tinypbrt_cpp_transform
	 */
	inline constexpr auto TransformInvalidIdx = TPBRT_TRANSFORM_IDX_INVALID;

	struct transforms_list;

	/**
	 * @brief C++ wrapper for tpbrt_transform_handle_t.
	 * @ingroup tinypbrt_cpp_transform
	 */
	using transform_handle = handle<tpbrt_transform_handle_t>;

	struct transform_animated;
#pragma endregion

#pragma region TEXTURE
	enum class texture_handle_value_type : uchar_t;
	enum class texture_type : uchar_t;
	enum class texture_class : uchar_t;
	enum class texture_wrap : uchar_t;
	enum class texture_filter : uchar_t;
	enum class texture_encoding : uchar_t;
	enum class texture_mapping : uchar_t;

	/**
	 * @copybrief tpbrt_texture_idx_t
	 * @ingroup tinypbrt_cpp_texture
	 */
	using texture_idx_t						= tpbrt_texture_idx_t;
	/**
	 * @copybrief TPBRT_TEXTURE_IDX_INVALID
	 * @ingroup tinypbrt_cpp_texture
	 */
	inline constexpr auto TextureInvalidIdx = TPBRT_TEXTURE_IDX_INVALID;

	struct texture_handle;

	struct texture;

	struct textures_list;
#pragma endregion

#pragma region SHAPE
	enum class shape_type : uchar_t;
	enum class shape_curve_basis : uchar_t;
	enum class shape_curve_degree : uchar_t;
	enum class shape_curve_type : uchar_t;

	struct shape;

	struct shapes_list;
#pragma endregion

#pragma region SCENE
	struct scene_view;

	class scene;
#pragma endregion

#pragma region SAMPLER
	struct sampler;
#pragma endregion

#pragma region OPTIONS
	struct options;
#pragma endregion

#pragma region OBJECT
	/**
	 * @copybrief tpbrt_object_idx_t
	 * @ingroup tinypbrt_cpp_object
	 */
	using object_idx_t					   = tpbrt_object_idx_t;
	/**
	 * @copybrief TPBRT_OBJECT_IDX_INVALID
	 * @ingroup tinypbrt_cpp_object
	 */
	inline constexpr auto ObjectInvalidIdx = TPBRT_OBJECT_IDX_INVALID;

	/**
	 * @brief C++ wrapper for tpbrt_object_handle_t.
	 * @ingroup tinypbrt_cpp_object
	 */
	using object_handle					   = handle<tpbrt_object_handle_t>;

	struct object;

	struct objects_list;
#pragma endregion

#pragma region OBJECT_INSTANCE
	struct object_instance;

	struct objects_instances_list;
#pragma endregion

#pragma region MEDIA
	enum class media_type : uchar_t;
	enum class media_scattering_value : uchar_t;

	/**
	 * @copybrief tpbrt_media_idx_t
	 * @ingroup tinypbrt_cpp_media
	 */
	using media_idx_t					  = tpbrt_media_idx_t;
	/**
	 * @copybrief TPBRT_MEDIA_IDX_INVALID
	 * @ingroup tinypbrt_cpp_media
	 */
	inline constexpr auto MediaInvalidIdx = TPBRT_MEDIA_IDX_INVALID;

	struct medias_list;

	/**
	 * @brief C++ wrapper for tpbrt_media_handle_t.
	 * @ingroup tinypbrt_cpp_media
	 */
	using media_handle = handle<tpbrt_media_handle_t>;

	struct media;
#pragma endregion

#pragma region MATERIAL
	enum class material_type : uchar_t;
	enum class material_bump_map_type : uchar_t;

	/**
	 * @copybrief tpbrt_material_idx_t
	 * @ingroup tinypbrt_cpp_material
	 */
	using material_idx_t					 = tpbrt_material_idx_t;
	/**
	 * @copybrief TPBRT_MATERIAL_IDX_INVALID
	 * @ingroup tinypbrt_cpp_material
	 */
	inline constexpr auto MaterialInvalidIdx = TPBRT_MATERIAL_IDX_INVALID;

	/**
	 * @brief C++ wrapper for tpbrt_material_handle_t.
	 * @ingroup tinypbrt_cpp_material
	 */
	using material_handle					 = handle<tpbrt_material_handle_t>;

	struct material;

	struct materials_list;
#pragma endregion

#pragma region LIGHT
	enum class light_source_type : uchar_t;
	enum class area_light_type : uchar_t;

	struct light_source;

	/**
	 * @copybrief tpbrt_area_light_idx_t
	 * @ingroup tinypbrt_cpp_light
	 */
	using area_light_idx_t					  = tpbrt_area_light_idx_t;
	/**
	 * @copybrief TPBRT_AREA_LIGHT_IDX_INVALID
	 * @ingroup tinypbrt_cpp_light
	 */
	inline constexpr auto AreaLightInvalidIdx = TPBRT_AREA_LIGHT_IDX_INVALID;


	/**
	 * @brief C++ wrapper for tpbrt_area_light_handle_t.
	 * @ingroup tinypbrt_cpp_light
	 */
	using area_light_handle					  = handle<tpbrt_area_light_handle_t>;

	struct area_light;

	struct area_lights_list;

	struct lights_list;
#pragma endregion

#pragma region INTEGRATOR
	enum class integrator_type : uchar_t;
	struct integrator;
#pragma endregion

#pragma region FILTER
	enum class filter_type : uchar_t;
	struct filter;
#pragma endregion

#pragma region FILM
	enum class film_type : uchar_t;
	struct film;
#pragma endregion

#pragma region COLOR
	enum class color_space : uchar_t;
	enum class spectrum_builtin : uchar_t;

	struct wavelength;

	struct blackbody;

	/**
	 * @brief C++ wrapper for tpbrt_rgb_t.
	 * @ingroup tinypbrt_cpp_color
	 */
	using rgb = vec3;

	struct spectrum;

	/**
	 * @brief C++ wrapper for tpbrt_wavelength_array_t.
	 * @ingroup tinypbrt_cpp_color
	 */
	using wavelength_array = array<tpbrt_wavelength_array_t, wavelength>;

	/**
	 * @brief C++ wrapper for tpbrt_rgb_array_t.
	 * @ingroup tinypbrt_cpp_color
	 */
	using rgb_array		   = array<tpbrt_rgb_array_t, rgb>;
#pragma endregion

#pragma region CAMERA
	enum class camera_type : uchar_t;
	struct camera;
#pragma endregion

#pragma region IMAGE
	/**
	 * @copybrief tpbrt_image_idx_t
	 * @ingroup tinypbrt_cpp_image
	 */
	using image_idx_t					  = tpbrt_image_idx_t;
	/**
	 * @copybrief TPBRT_IMAGE_IDX_INVALID
	 * @ingroup tinypbrt_cpp_image
	 */
	inline constexpr auto ImageInvalidIdx = TPBRT_IMAGE_IDX_INVALID;

	enum class image_format : uchar_t;
	enum class image_channels : uchar_t;

	struct image;

	/**
	 * @brief C++ wrapper for tpbrt_image_handle_t.
	 * @ingroup tinypbrt_cpp_image
	 */
	using image_handle		   = handle<tpbrt_image_handle_t>;
	/**
	 * @brief C++ wrapper for tpbrt_texture_image_handle_t.
	 * @ingroup tinypbrt_cpp_image
	 */
	using texture_image_handle = handle<tpbrt_texture_image_handle_t>;

	struct scene_images;
	struct scene_texture_images;
#pragma endregion

#pragma region EXTENSION
	enum class scene_extension_type : std::underlying_type_t<tpbrt_scene_extension_type_t>;
	struct scene_extension;
#pragma endregion

#pragma region LOAD_OPTIONS
	/**
	 * @copybrief tpbrt_load_option_flags_t
	 * @ingroup tinypbrt_cpp_load_options
	 */
	using load_option_flags_t = tpbrt_load_option_flags_t;
	enum class load_option_flag : load_option_flags_t;
	struct load_options;
#pragma endregion

#pragma region ACCELERATOR
	enum class accelerator_type : uchar_t;
	struct accelerator;
#pragma endregion

#pragma region RESULT
	enum class result : std::underlying_type_t<tpbrt_result_t>;
#pragma endregion
} // namespace tpbrt
#endif // _TINYPBRT_FWD_HPP_
