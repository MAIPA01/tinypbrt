/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_CAMERA_HPP_
#define _TINYPBRT_CAMERA_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/camera.h>

#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/media.hpp>
#include <tinypbrt/detail/cpp/transform.hpp>

#include <string_view>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_camera Camera
	 * @brief Camera of the C++ wrapper (<tinypbrt/detail/cpp/camera.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_camera_type_t
	 * @ingroup tinypbrt_cpp_camera
	 */
	enum class camera_type : uchar_t {
		/// @copybrief TPBRT_CAMERA_TYPE_ORTHOGRAPHIC
		Orthographic = TPBRT_CAMERA_TYPE_ORTHOGRAPHIC,
		/// @copybrief TPBRT_CAMERA_TYPE_PERSPECTIVE
		Perspective	 = TPBRT_CAMERA_TYPE_PERSPECTIVE,
		/// @copybrief TPBRT_CAMERA_TYPE_REALISTIC
		Realistic	 = TPBRT_CAMERA_TYPE_REALISTIC,
		/// @copybrief TPBRT_CAMERA_TYPE_SPHERICAL
		Spherical	 = TPBRT_CAMERA_TYPE_SPHERICAL,
		/// @copybrief TPBRT_CAMERA_TYPE_MIN_NUM
		MinNum		 = TPBRT_CAMERA_TYPE_MIN_NUM,
		/// @copybrief TPBRT_CAMERA_TYPE_MAX_NUM
		MaxNum		 = TPBRT_CAMERA_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts camera_type enum value to string.
	 * @param type Camera type.
	 * @return String value of camera type.
	 * @ingroup tinypbrt_cpp_camera
	 */
	[[nodiscard]] constexpr std::string_view to_string(const camera_type type) noexcept {
		using enum camera_type;
			switch (type) {
			case Orthographic: return "orthographic";
			case Perspective:  return "perspective";
			case Realistic:	   return "realistic";
			case Spherical:	   return "spherical";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_camera_orthographic_params_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera_orthographic_params : detail::wrapper<camera_orthographic_params, tpbrt_camera_orthographic_params_t> {
		/// @brief Type used to read screen_window parameter.
		using screen_window_array_type = array<tpbrt_float_t[4], float_t>;

		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns frame_aspect_ratio value.
		[[nodiscard]] constexpr float_t frame_aspect_ratio() const noexcept { return _native->frame_aspect_ratio; }

		/// @brief Returns screen_window value.
		[[nodiscard]] constexpr screen_window_array_type screen_window() const noexcept { return _native->screen_window; }

		/// @brief Returns lens_radius value.
		[[nodiscard]] constexpr float_t lens_radius() const noexcept { return _native->lens_radius; }

		/// @brief Returns focal_distance value.
		[[nodiscard]] constexpr float_t focal_distance() const noexcept { return _native->focal_distance; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(frame_aspect_ratio(), screen_window(), lens_radius(), focal_distance());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_camera_perspective_params_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera_perspective_params : detail::wrapper<camera_perspective_params, tpbrt_camera_perspective_params_t> {
		/// @brief Type used to read screen_window parameter.
		using screen_window_array_type = array<tpbrt_float_t[4], float_t>;

		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns frame_aspect_ratio value.
		[[nodiscard]] constexpr float_t frame_aspect_ratio() const noexcept { return _native->frame_aspect_ratio; }

		/// @brief Returns screen_window value.
		[[nodiscard]] constexpr screen_window_array_type screen_window() const noexcept { return _native->screen_window; }

		/// @brief Returns lens_radius value.
		[[nodiscard]] constexpr float_t lens_radius() const noexcept { return _native->lens_radius; }

		/// @brief Returns focal_distance value.
		[[nodiscard]] constexpr float_t focal_distance() const noexcept { return _native->focal_distance; }

		/// @brief Returns fov value.
		[[nodiscard]] constexpr float_t fov() const noexcept { return _native->fov; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(frame_aspect_ratio(), screen_window(), lens_radius(), focal_distance(), fov());
		}
	};

	/**
	 * @copybrief tpbrt_camera_spherical_mapping_t
	 * @ingroup tinypbrt_cpp_camera
	 */
	enum class camera_spherical_mapping : uchar_t {
		/// @copybrief TPBRT_CAMERA_SPHERICAL_MAPPING_EQUAL_AREA
		EqualArea		= TPBRT_CAMERA_SPHERICAL_MAPPING_EQUAL_AREA,
		/// @copybrief TPBRT_CAMERA_SPHERICAL_MAPPING_EQUI_RECTANGULAR
		EquiRectangular = TPBRT_CAMERA_SPHERICAL_MAPPING_EQUI_RECTANGULAR,
		/// @copybrief TPBRT_CAMERA_SPHERICAL_MAPPING_MIN_NUM
		MinNum			= TPBRT_CAMERA_SPHERICAL_MAPPING_MIN_NUM,
		/// @copybrief TPBRT_CAMERA_SPHERICAL_MAPPING_MAX_NUM
		MaxNum			= TPBRT_CAMERA_SPHERICAL_MAPPING_MAX_NUM,
	};

	/**
	 * @brief Converts camera_spherical_mapping enum value to string.
	 * @param mapping Camera spherical mapping.
	 * @return String value of camera spherical mapping.
	 * @ingroup tinypbrt_cpp_camera
	 */
	[[nodiscard]] constexpr std::string_view to_string(const camera_spherical_mapping mapping) noexcept {
		using enum camera_spherical_mapping;
			switch (mapping) {
			case EqualArea:		  return "equalarea";
			case EquiRectangular: return "equirectangular";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_camera_spherical_params_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera_spherical_params : detail::wrapper<camera_spherical_params, tpbrt_camera_spherical_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns mapping value.
		[[nodiscard]] constexpr camera_spherical_mapping mapping() const noexcept {
			return static_cast<camera_spherical_mapping>(_native->mapping);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(mapping()); }
	};

	/**
	 * @copybrief tpbrt_camera_realistic_aperture_type_t
	 * @ingroup tinypbrt_cpp_camera
	 */
	enum class camera_realistic_aperture_type : uchar_t {
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_FILE_NAME
		FileName = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_FILE_NAME,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN
		Builtin	 = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_BUILTIN,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_MIN_NUM
		MinNum	 = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_MIN_NUM,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_MAX_NUM
		MaxNum	 = TPBRT_CAMERA_REALISTIC_APERTURE_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts camera_realistic_aperture_type enum value to string.
	 * @param type Camera realistic aperture type.
	 * @return String value of camera realistic aperture type.
	 * @ingroup tinypbrt_cpp_camera
	 */
	[[nodiscard]] constexpr std::string_view to_string(const camera_realistic_aperture_type type) noexcept {
		using enum camera_realistic_aperture_type;
			switch (type) {
			case FileName: return "FileName";
			case Builtin:  return "Builtin";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_camera_realistic_aperture_builtin_t
	 * @ingroup tinypbrt_cpp_camera
	 */
	enum class camera_realistic_aperture_builtin : uchar_t {
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_CIRCULAR
		Circular = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_CIRCULAR,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_GAUSSIAN
		Gaussian = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_GAUSSIAN,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_SQUARE
		Square	 = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_SQUARE,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_PENTAGON
		Pentagon = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_PENTAGON,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_STAR
		Star	 = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_STAR,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MIN_NUM
		MinNum	 = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MIN_NUM,
		/// @copybrief TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MAX_NUM
		MaxNum	 = TPBRT_CAMERA_REALISTIC_APERTURE_BUILTIN_MAX_NUM,
	};

	/**
	 * @brief Converts camera_realistic_aperture_builtin enum value to string.
	 * @param builtin Camera realistic aperture builtin.
	 * @return String value of camera realistic aperture builtin.
	 * @ingroup tinypbrt_cpp_camera
	 */
	[[nodiscard]] constexpr std::string_view to_string(const camera_realistic_aperture_builtin builtin) noexcept {
		using enum camera_realistic_aperture_builtin;
			switch (builtin) {
			case Circular: return "circular";
			case Gaussian: return "gaussian";
			case Square:   return "square";
			case Pentagon: return "pentagon";
			case Star:	   return "star";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_camera_realistic_aperture_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera_realistic_aperture
		: detail::wrapper<camera_realistic_aperture, tpbrt_camera_realistic_aperture_t>,
		  detail::with_variant<camera_realistic_aperture, camera_realistic_aperture_builtin, string> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns type value.
		[[nodiscard]] constexpr camera_realistic_aperture_type type() const noexcept {
			return static_cast<camera_realistic_aperture_type>(_native->type);
		}

		/// @brief Returns true if type is file name.
		[[nodiscard]] constexpr bool_t is_file_name() const noexcept {
			return type() == camera_realistic_aperture_type::FileName;
		}

		/// @brief Returns true if type is builtin.
		[[nodiscard]] constexpr bool_t is_builtin() const noexcept { return type() == camera_realistic_aperture_type::Builtin; }

		/// @brief Returns camera realistic aperture as file name.
		[[nodiscard]] constexpr std::optional<string> as_file_name() const noexcept {
				if (!is_file_name()) { return std::nullopt; }
			return _native->as.file_name;
		}

		/// @brief Returns camera realistic aperture as builtin.
		[[nodiscard]] constexpr std::optional<camera_realistic_aperture_builtin> as_builtin() const noexcept {
				if (!is_builtin()) { return std::nullopt; }
			return static_cast<camera_realistic_aperture_builtin>(_native->as.builtin);
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum camera_realistic_aperture_type;
				switch (type()) {
				case FileName: return _native->as.file_name;
				case Builtin:  return static_cast<camera_realistic_aperture_builtin>(_native->as.builtin);
				default:	   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(to_variant(), type()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_camera_realistic_params_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera_realistic_params : detail::wrapper<camera_realistic_params, tpbrt_camera_realistic_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns lens_file value.
		[[nodiscard]] constexpr string lens_file() const noexcept { return _native->lens_file; }

		/// @brief Returns aperture_diameter value.
		[[nodiscard]] constexpr float_t aperture_diameter() const noexcept { return _native->aperture_diameter; }

		/// @brief Returns focus_distance value.
		[[nodiscard]] constexpr float_t focus_distance() const noexcept { return _native->focus_distance; }

		/// @brief Returns aperture value.
		[[nodiscard]] constexpr camera_realistic_aperture aperture() const noexcept { return _native->aperture; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(lens_file(), aperture_diameter(), focus_distance(), aperture());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_camera_t.
	 * @ingroup tinypbrt_cpp_camera
	 */
	struct camera : detail::wrapper<camera, tpbrt_camera_t>,
					detail::with_variant<camera, camera_orthographic_params, camera_perspective_params, camera_spherical_params,
					  camera_realistic_params> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns shutter_open value.
		[[nodiscard]] constexpr float_t shutter_open() const noexcept { return _native->shutter_open; }

		/// @brief Returns shutter_close value.
		[[nodiscard]] constexpr float_t shutter_close() const noexcept { return _native->shutter_close; }

		/// @brief Returns transform value.
		[[nodiscard]] constexpr transform_animated transform() const noexcept { return _native->transform; }

		/// @brief Returns interior_media_handle value.
		[[nodiscard]] constexpr media_handle interior_media_handle() const noexcept { return _native->interior_media_handle; }

		/// @brief Returns exterior_media_handle value.
		[[nodiscard]] constexpr media_handle exterior_media_handle() const noexcept { return _native->exterior_media_handle; }

		/// @brief Returns type value.
		[[nodiscard]] constexpr camera_type type() const noexcept { return static_cast<camera_type>(_native->type); }

		/// @brief Returns true if type is orthographic.
		[[nodiscard]] constexpr bool_t is_orthographic() const noexcept { return type() == camera_type::Orthographic; }

		/// @brief Returns true if type is perspective.
		[[nodiscard]] constexpr bool_t is_perspective() const noexcept { return type() == camera_type::Perspective; }

		/// @brief Returns true if type is spherical.
		[[nodiscard]] constexpr bool_t is_spherical() const noexcept { return type() == camera_type::Spherical; }

		/// @brief Returns true if type is realistic.
		[[nodiscard]] constexpr bool_t is_realistic() const noexcept { return type() == camera_type::Realistic; }

		/// @brief Returns camera parameters as orthographic.
		[[nodiscard]] constexpr std::optional<camera_orthographic_params> as_orthographic() const noexcept {
				if (!is_orthographic()) { return std::nullopt; }
			return _native->as.orthographic;
		}

		/// @brief Returns camera parameters as perspective.
		[[nodiscard]] constexpr std::optional<camera_perspective_params> as_perspective() const noexcept {
				if (!is_perspective()) { return std::nullopt; }
			return _native->as.perspective;
		}

		/// @brief Returns camera parameters as spherical.
		[[nodiscard]] constexpr std::optional<camera_spherical_params> as_spherical() const noexcept {
				if (!is_spherical()) { return std::nullopt; }
			return _native->as.spherical;
		}

		/// @brief Returns camera parameters as realistic.
		[[nodiscard]] constexpr std::optional<camera_realistic_params> as_realistic() const noexcept {
				if (!is_realistic()) { return std::nullopt; }
			return _native->as.realistic;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum camera_type;
				switch (type()) {
				case Orthographic: return _native->as.orthographic;
				case Perspective:  return _native->as.perspective;
				case Spherical:	   return _native->as.spherical;
				case Realistic:	   return _native->as.realistic;
				default:		   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(shutter_open(), shutter_close(), transform(), interior_media_handle(), exterior_media_handle(),
			  to_variant(), type());
		}
	};
} // namespace tpbrt
#endif // _TINYPBRT_CAMERA_HPP_
