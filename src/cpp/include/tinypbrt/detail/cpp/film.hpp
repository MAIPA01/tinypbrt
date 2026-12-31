/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_FILM_HPP_
#define _TINYPBRT_FILM_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/film.h>

#include <tinypbrt/detail/cpp/color.hpp>
#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/coord.hpp>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_film Film
	 * @brief Film of the C++ wrapper (<tinypbrt/detail/cpp/film.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_film_type_t
	 * @ingroup tinypbrt_cpp_film
	 */
	enum class film_type : uchar_t {
		/// @copybrief TPBRT_FILM_TYPE_RGB
		Rgb		 = TPBRT_FILM_TYPE_RGB,
		/// @copybrief TPBRT_FILM_TYPE_GBUFFER
		Gbuffer	 = TPBRT_FILM_TYPE_GBUFFER,
		/// @copybrief TPBRT_FILM_TYPE_SPECTRAL
		Spectral = TPBRT_FILM_TYPE_SPECTRAL,
		/// @copybrief TPBRT_FILM_TYPE_MIN_NUM
		MinNum	 = TPBRT_FILM_TYPE_MIN_NUM,
		/// @copybrief TPBRT_FILM_TYPE_MAX_NUM
		MaxNum	 = TPBRT_FILM_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts film_type enum value to string.
	 * @param type Film type.
	 * @return String value of film type.
	 * @ingroup tinypbrt_cpp_film
	 */
	[[nodiscard]] constexpr std::string_view to_string(const film_type type) noexcept {
		using enum film_type;
			switch (type) {
			case Rgb:	   return "rgb";
			case Gbuffer:  return "gbuffer";
			case Spectral: return "spectral";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_film_gbuffer_params_t.
	 * @ingroup tinypbrt_cpp_film
	 */
	struct film_gbuffer_params : detail::wrapper<film_gbuffer_params, tpbrt_film_gbuffer_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns coordinate_system value.
		[[nodiscard]] constexpr coord_system_type coordinate_system() const noexcept {
			return static_cast<coord_system_type>(_native->coordinate_system);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(coordinate_system()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_film_spectral_params_t.
	 * @ingroup tinypbrt_cpp_film
	 */
	struct film_spectral_params : detail::wrapper<film_spectral_params, tpbrt_film_spectral_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns nbuckets value.
		[[nodiscard]] constexpr uint_t nbuckets() const noexcept { return _native->nbuckets; }

		/// @brief Returns lambda_min value.
		[[nodiscard]] constexpr float_t lambda_min() const noexcept { return _native->lambda_min; }

		/// @brief Returns lambda_max value.
		[[nodiscard]] constexpr float_t lambda_max() const noexcept { return _native->lambda_max; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(nbuckets(), lambda_min(), lambda_max()); }
	};

	/**
	 * @copybrief tpbrt_film_sensor_t
	 * @ingroup tinypbrt_cpp_film
	 */
	enum class film_sensor : uchar_t {
		/// @copybrief TPBRT_FILM_SENSOR_CIE_1931
		Cie1931			 = TPBRT_FILM_SENSOR_CIE_1931,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_100D
		CanonEos100d	 = TPBRT_FILM_SENSOR_CANON_EOS_100D,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_1DX_MKII
		CanonEos1dxMkii	 = TPBRT_FILM_SENSOR_CANON_EOS_1DX_MKII,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_200D
		CanonEos200d	 = TPBRT_FILM_SENSOR_CANON_EOS_200D,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_200D_MKII
		CanonEos200dMkii = TPBRT_FILM_SENSOR_CANON_EOS_200D_MKII,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_5D
		CanonEos5d		 = TPBRT_FILM_SENSOR_CANON_EOS_5D,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_5D_MKII
		CanonEos5dMkii	 = TPBRT_FILM_SENSOR_CANON_EOS_5D_MKII,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_5D_MKIII
		CanonEos5dMkiii	 = TPBRT_FILM_SENSOR_CANON_EOS_5D_MKIII,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_5D_MKIV
		CanonEos5dMkiv	 = TPBRT_FILM_SENSOR_CANON_EOS_5D_MKIV,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_5DS
		CanonEos5ds		 = TPBRT_FILM_SENSOR_CANON_EOS_5DS,
		/// @copybrief TPBRT_FILM_SENSOR_CANON_EOS_M
		CanonEosM		 = TPBRT_FILM_SENSOR_CANON_EOS_M,
		/// @copybrief TPBRT_FILM_SENSOR_HASSELBLAD_L1D_20C
		HasselbladL1d20c = TPBRT_FILM_SENSOR_HASSELBLAD_L1D_20C,
		/// @copybrief TPBRT_FILM_SENSOR_NIKON_D810
		NikonD810		 = TPBRT_FILM_SENSOR_NIKON_D810,
		/// @copybrief TPBRT_FILM_SENSOR_NIKON_D850
		NikonD850		 = TPBRT_FILM_SENSOR_NIKON_D850,
		/// @copybrief TPBRT_FILM_SENSOR_SONY_ILCE_6400
		SonyIlce6400	 = TPBRT_FILM_SENSOR_SONY_ILCE_6400,
		/// @copybrief TPBRT_FILM_SENSOR_SONY_ILCE_7M3
		SonyIlce7m3		 = TPBRT_FILM_SENSOR_SONY_ILCE_7M3,
		/// @copybrief TPBRT_FILM_SENSOR_SONY_ILCE_7RM3
		SonyIlce7rm3	 = TPBRT_FILM_SENSOR_SONY_ILCE_7RM3,
		/// @copybrief TPBRT_FILM_SENSOR_SONY_ILCE_9
		SonyIlce9		 = TPBRT_FILM_SENSOR_SONY_ILCE_9,
		/// @copybrief TPBRT_FILM_SENSOR_MIN_NUM
		MinNum			 = TPBRT_FILM_SENSOR_MIN_NUM,
		/// @copybrief TPBRT_FILM_SENSOR_MAX_NUM
		MaxNum			 = TPBRT_FILM_SENSOR_MAX_NUM,
	};

	/**
	 * @brief Converts film_sensor enum value to string.
	 * @param type Film sensor.
	 * @return String value of film sensor.
	 * @ingroup tinypbrt_cpp_film
	 */
	[[nodiscard]] constexpr std::string_view to_string(const film_sensor type) noexcept {
		using enum film_sensor;
			switch (type) {
			case Cie1931:		   return "cie1931";
			case CanonEos100d:	   return "canon_eos_100d";
			case CanonEos1dxMkii:  return "canon_eos_1dx_mkii";
			case CanonEos200d:	   return "canon_eos_200d";
			case CanonEos200dMkii: return "canon_eos_200d_mkii";
			case CanonEos5d:	   return "canon_eos_5d";
			case CanonEos5dMkii:   return "canon_eos_5d_mkii";
			case CanonEos5dMkiii:  return "canon_eos_5d_mkiii";
			case CanonEos5dMkiv:   return "canon_eos_5d_mkiv";
			case CanonEos5ds:	   return "canon_eos_5ds";
			case CanonEosM:		   return "canon_eos_m";
			case HasselbladL1d20c: return "hasselblad_l1d_20c";
			case NikonD810:		   return "nikon_d810";
			case NikonD850:		   return "nikon_d850";
			case SonyIlce6400:	   return "sony_ilce_6400";
			case SonyIlce7m3:	   return "sony_ilce_7m3";
			case SonyIlce7rm3:	   return "sony_ilce_7rm3";
			case SonyIlce9:		   return "sony_ilce_9";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_film_t.
	 * @ingroup tinypbrt_cpp_film
	 */
	struct film : detail::wrapper<film, tpbrt_film_t>,
				  detail::with_variant<film, film_gbuffer_params, film_spectral_params> {
		/// @brief Type used to read crop_window parameter.
		using crop_window_type	= array<tpbrt_float_t[4], float_t>;

		/// @brief Type used to read pixel_bounds parameter.
		using pixel_bounds_type = array<tpbrt_uint_t[4], uint_t>;

		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns crop_window value.
		[[nodiscard]] constexpr crop_window_type crop_window() const noexcept { return _native->crop_window; }

		/// @brief Returns pixel_bounds value.
		[[nodiscard]] constexpr pixel_bounds_type pixel_bounds() const noexcept { return _native->pixel_bounds; }

		/// @brief Returns file_name value.
		[[nodiscard]] constexpr string file_name() const noexcept { return _native->file_name; }

		/// @brief Returns x_resolution value.
		[[nodiscard]] constexpr uint_t x_resolution() const noexcept { return _native->x_resolution; }

		/// @brief Returns y_resolution value.
		[[nodiscard]] constexpr uint_t y_resolution() const noexcept { return _native->y_resolution; }

		/// @brief Returns diagonal value.
		[[nodiscard]] constexpr float_t diagonal() const noexcept { return _native->diagonal; }

		/// @brief Returns iso value.
		[[nodiscard]] constexpr float_t iso() const noexcept { return _native->iso; }

		/// @brief Returns white_balance value.
		[[nodiscard]] constexpr float_t white_balance() const noexcept { return _native->white_balance; }

		/// @brief Returns max_component_value value.
		[[nodiscard]] constexpr float_t max_component_value() const noexcept { return _native->max_component_value; }

		/// @brief Returns sensor value.
		[[nodiscard]] constexpr film_sensor sensor() const noexcept { return static_cast<film_sensor>(_native->sensor); }

		/// @brief Returns save_fp16 value.
		[[nodiscard]] constexpr bool_t save_fp16() const noexcept { return _native->save_fp16 == True; }

		/// @brief Returns type value.
		[[nodiscard]] constexpr film_type type() const noexcept { return static_cast<film_type>(_native->type); }

		/// @brief Returns color_space value.
		[[nodiscard]] constexpr tpbrt::color_space color_space() const noexcept {
			return static_cast<tpbrt::color_space>(_native->color_space);
		}

		/// @brief Returns true if type is gbuffer.
		[[nodiscard]] constexpr bool_t is_gbuffer() const noexcept { return type() == film_type::Gbuffer; }

		/// @brief Returns true if type is spectral.
		[[nodiscard]] constexpr bool_t is_spectral() const noexcept { return type() == film_type::Spectral; }

		/// @brief Returns film parameters as gbuffer.
		[[nodiscard]] constexpr std::optional<film_gbuffer_params> as_gbuffer() const noexcept {
				if (!is_gbuffer()) { return std::nullopt; }
			return _native->as.gbuffer;
		}

		/// @brief Returns film parameters as spectral.
		[[nodiscard]] constexpr std::optional<film_spectral_params> as_spectral() const noexcept {
				if (!is_spectral()) { return std::nullopt; }
			return _native->as.spectral;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum film_type;
				switch (type()) {
				case Gbuffer:  return _native->as.gbuffer;
				case Spectral: return _native->as.spectral;
				default:	   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(crop_window(), pixel_bounds(), file_name(), x_resolution(), y_resolution(), diagonal(), iso(),
			  white_balance(), max_component_value(), to_variant(), type(), sensor(), save_fp16(), color_space());
		}
	};
} // namespace tpbrt
#endif // _TINYPBRT_FILM_HPP_
