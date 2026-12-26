/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_COLOR_HPP_
#define _TINYPBRT_COLOR_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/color.h>

#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/math.hpp>

#include <optional>
#include <tuple>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_color Color
	 * @brief Color of the C++ wrapper (<tinypbrt/detail/cpp/color.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_color_space_t
	 * @ingroup tinypbrt_cpp_color
	 */
	enum class color_space : uchar_t {
		/// @copybrief TPBRT_COLOR_SPACE_ACES_2065_1
		// the name of the color space (ACES2065-1), digits next to digits keep an underscore
		// NOLINTNEXTLINE(readability-identifier-naming)
		Aces2065_1 = TPBRT_COLOR_SPACE_ACES_2065_1,
		/// @copybrief TPBRT_COLOR_SPACE_REC_2020
		Rec2020	   = TPBRT_COLOR_SPACE_REC_2020,
		/// @copybrief TPBRT_COLOR_SPACE_DCI_P3
		DciP3	   = TPBRT_COLOR_SPACE_DCI_P3,
		/// @copybrief TPBRT_COLOR_SPACE_SRGB
		Srgb	   = TPBRT_COLOR_SPACE_SRGB,
		/// @copybrief TPBRT_COLOR_SPACE_MIN_NUM
		MinNum	   = TPBRT_COLOR_SPACE_MIN_NUM,
		/// @copybrief TPBRT_COLOR_SPACE_MAX_NUM
		MaxNum	   = TPBRT_COLOR_SPACE_MAX_NUM,
	};

	/**
	 * @brief Converts color_space enum value to string.
	 * @param space Color space.
	 * @return String value of color space.
	 * @ingroup tinypbrt_cpp_color
	 */
	[[nodiscard]] constexpr std::string_view to_string(const color_space space) noexcept {
		using enum color_space;
			switch (space) {
			case Aces2065_1: return "aces2065-1";
			case Rec2020:	 return "rec2020";
			case DciP3:		 return "dci-p3";
			case Srgb:		 return "srgb";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_spectrum_type_t
	 * @ingroup tinypbrt_cpp_color
	 */
	enum class spectrum_type : uchar_t {
		/// @copybrief TPBRT_SPECTRUM_TYPE_WAVELENGTHS
		Wavelengths = TPBRT_SPECTRUM_TYPE_WAVELENGTHS,
		/// @copybrief TPBRT_SPECTRUM_TYPE_RGB
		Rgb			= TPBRT_SPECTRUM_TYPE_RGB,
		/// @copybrief TPBRT_SPECTRUM_TYPE_BLACKBODY
		Blackbody	= TPBRT_SPECTRUM_TYPE_BLACKBODY,
		/// @copybrief TPBRT_SPECTRUM_TYPE_FILE
		File		= TPBRT_SPECTRUM_TYPE_FILE,
		/// @copybrief TPBRT_SPECTRUM_TYPE_BUILTIN
		Builtin		= TPBRT_SPECTRUM_TYPE_BUILTIN,
		/// @copybrief TPBRT_SPECTRUM_TYPE_CONSTANT
		Constant	= TPBRT_SPECTRUM_TYPE_CONSTANT,
		/// @copybrief TPBRT_SPECTRUM_TYPE_MIN_NUM
		MinNum		= TPBRT_SPECTRUM_TYPE_MIN_NUM,
		/// @copybrief TPBRT_SPECTRUM_TYPE_MAX_NUM
		MaxNum		= TPBRT_SPECTRUM_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts spectrum_type enum value to string.
	 * @param type Spectrum type.
	 * @return String value of spectrum type.
	 * @ingroup tinypbrt_cpp_color
	 */
	[[nodiscard]] constexpr std::string_view to_string(const spectrum_type type) noexcept {
		using enum spectrum_type;
			switch (type) {
			case Wavelengths: return "wavelengths";
			case Rgb:		  return "rgb";
			case Blackbody:	  return "blackbody";
			case File:		  return "file";
			case Builtin:	  return "builtin";
			case Constant:	  return "constant";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_wavelength_t.
	 * @ingroup tinypbrt_cpp_color
	 */
	struct wavelength : detail::wrapper<wavelength, tpbrt_wavelength_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns wavelength value.
		[[nodiscard]] constexpr float_t lambda() const noexcept { return _native->wavelength; }

		/// @brief Returns value.
		[[nodiscard]] constexpr float_t value() const noexcept { return _native->value; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(lambda(), value()); }
	};

	/**
	 * @copybrief tpbrt_spectrum_builtin_t
	 * @ingroup tinypbrt_cpp_color
	 */
	enum class spectrum_builtin : uchar_t {
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_BK7
		GlassBk7	 = TPBRT_SPECTRUM_BUILTIN_GLASS_BK7,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_BAF10
		GlassBaf10	 = TPBRT_SPECTRUM_BUILTIN_GLASS_BAF10,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_FK51A
		GlassFk51a	 = TPBRT_SPECTRUM_BUILTIN_GLASS_FK51A,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_LASF9
		GlassLasf9	 = TPBRT_SPECTRUM_BUILTIN_GLASS_LASF9,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_F5
		GlassF5		 = TPBRT_SPECTRUM_BUILTIN_GLASS_F5,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_F10
		GlassF10	 = TPBRT_SPECTRUM_BUILTIN_GLASS_F10,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_GLASS_F11
		GlassF11	 = TPBRT_SPECTRUM_BUILTIN_GLASS_F11,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AG_ETA
		MetalAgEta	 = TPBRT_SPECTRUM_BUILTIN_METAL_AG_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AG_K
		MetalAgK	 = TPBRT_SPECTRUM_BUILTIN_METAL_AG_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AL_ETA
		MetalAlEta	 = TPBRT_SPECTRUM_BUILTIN_METAL_AL_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AL_K
		MetalAlK	 = TPBRT_SPECTRUM_BUILTIN_METAL_AL_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AU_ETA
		MetalAuEta	 = TPBRT_SPECTRUM_BUILTIN_METAL_AU_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_AU_K
		MetalAuK	 = TPBRT_SPECTRUM_BUILTIN_METAL_AU_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_CU_ETA
		MetalCuEta	 = TPBRT_SPECTRUM_BUILTIN_METAL_CU_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_CU_K
		MetalCuK	 = TPBRT_SPECTRUM_BUILTIN_METAL_CU_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_CU_ZN_ETA
		MetalCuZnEta = TPBRT_SPECTRUM_BUILTIN_METAL_CU_ZN_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_CU_ZN_K
		MetalCuZnK	 = TPBRT_SPECTRUM_BUILTIN_METAL_CU_ZN_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_MG_O_ETA
		MetalMgOEta	 = TPBRT_SPECTRUM_BUILTIN_METAL_MG_O_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_MG_O_K
		MetalMgOK	 = TPBRT_SPECTRUM_BUILTIN_METAL_MG_O_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_TI_O2_ETA
		MetalTiO2Eta = TPBRT_SPECTRUM_BUILTIN_METAL_TI_O2_ETA,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_METAL_TI_O2_K
		MetalTiO2K	 = TPBRT_SPECTRUM_BUILTIN_METAL_TI_O2_K,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_A
		StdIllumA	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_A,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D50
		StdIllumD50	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D50,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65
		StdIllumD65	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_D65,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F1
		StdIllumF1	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F1,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F2
		StdIllumF2	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F2,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F3
		StdIllumF3	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F3,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F4
		StdIllumF4	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F4,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F5
		StdIllumF5	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F5,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F6
		StdIllumF6	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F6,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F7
		StdIllumF7	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F7,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F8
		StdIllumF8	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F8,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F9
		StdIllumF9	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F9,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F10
		StdIllumF10	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F10,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F11
		StdIllumF11	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F11,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F12
		StdIllumF12	 = TPBRT_SPECTRUM_BUILTIN_STD_ILLUM_F12,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60
		IllumAcesD60 = TPBRT_SPECTRUM_BUILTIN_ILLUM_ACES_D60,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_MIN_NUM
		MinNum		 = TPBRT_SPECTRUM_BUILTIN_MIN_NUM,
		/// @copybrief TPBRT_SPECTRUM_BUILTIN_MAX_NUM
		MaxNum		 = TPBRT_SPECTRUM_BUILTIN_MAX_NUM,
	};

	/**
	 * @brief Converts spectrum_builtin enum value to string.
	 * @param builtin Spectrum builtin.
	 * @return String value of spectrum builtin.
	 * @ingroup tinypbrt_cpp_color
	 */
	[[nodiscard]] constexpr std::string_view to_string(const spectrum_builtin builtin) noexcept {
		using enum spectrum_builtin;
			switch (builtin) {
			case GlassBk7:	   return "glass-BK7";
			case GlassBaf10:   return "glass-BAF10";
			case GlassFk51a:   return "glass-FK51A";
			case GlassLasf9:   return "glass-LASF9";
			case GlassF5:	   return "glass-F5";
			case GlassF10:	   return "glass-F10";
			case GlassF11:	   return "glass-F11";
			case MetalAgEta:   return "metal-Ag-eta";
			case MetalAgK:	   return "metal-Ag-k";
			case MetalAlEta:   return "metal-Al-eta";
			case MetalAlK:	   return "metal-Al-k";
			case MetalAuEta:   return "metal-Au-eta";
			case MetalAuK:	   return "metal-Au-k";
			case MetalCuEta:   return "metal-Cu-eta";
			case MetalCuK:	   return "metal-Cu-k";
			case MetalCuZnEta: return "metal-CuZn-eta";
			case MetalCuZnK:   return "metal-CuZn-k";
			case MetalMgOEta:  return "metal-MgO-eta";
			case MetalMgOK:	   return "metal-MgO-k";
			case MetalTiO2Eta: return "metal-TiO2-eta";
			case MetalTiO2K:   return "metal-TiO2-k";
			case StdIllumA:	   return "stdillum-A";
			case StdIllumD50:  return "stdillum-D50";
			case StdIllumD65:  return "stdillum-D65";
			case StdIllumF1:   return "stdillum-F1";
			case StdIllumF2:   return "stdillum-F2";
			case StdIllumF3:   return "stdillum-F3";
			case StdIllumF4:   return "stdillum-F4";
			case StdIllumF5:   return "stdillum-F5";
			case StdIllumF6:   return "stdillum-F6";
			case StdIllumF7:   return "stdillum-F7";
			case StdIllumF8:   return "stdillum-F8";
			case StdIllumF9:   return "stdillum-F9";
			case StdIllumF10:  return "stdillum-F10";
			case StdIllumF11:  return "stdillum-F11";
			case StdIllumF12:  return "stdillum-F12";
			case IllumAcesD60: return "illum-acesD60";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_blackbody_t (a separate type, so a blackbody spectrum is not confused with a constant one
	 * when visiting the spectrum variant - in C both are tpbrt_float_t).
	 * @ingroup tinypbrt_cpp_color
	 */
	struct blackbody : detail::wrapper<blackbody, tpbrt_blackbody_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns blackbody temperature in Kelvin.
		[[nodiscard]] constexpr float_t temperature() const noexcept { return *_native; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(temperature()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_spectrum_t.
	 * @ingroup tinypbrt_cpp_color
	 */
	struct spectrum : detail::wrapper<spectrum, tpbrt_spectrum_t>,
					  detail::with_variant<spectrum, wavelength_array, rgb, blackbody, string, spectrum_builtin, float_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns type value.
		[[nodiscard]] constexpr spectrum_type type() const noexcept { return static_cast<spectrum_type>(_native->type); }

		/// @brief Returns true if type is wavelengths.
		[[nodiscard]] constexpr bool_t is_wavelengths() const noexcept { return type() == spectrum_type::Wavelengths; }

		/// @brief Returns true if type is rgb.
		[[nodiscard]] constexpr bool_t is_rgb() const noexcept { return type() == spectrum_type::Rgb; }

		/// @brief Returns true if type is blackbody.
		[[nodiscard]] constexpr bool_t is_blackbody() const noexcept { return type() == spectrum_type::Blackbody; }

		/// @brief Returns true if type is file.
		[[nodiscard]] constexpr bool_t is_file() const noexcept { return type() == spectrum_type::File; }

		/// @brief Returns true if type is builtin.
		[[nodiscard]] constexpr bool_t is_builtin() const noexcept { return type() == spectrum_type::Builtin; }

		/// @brief Returns true if type is constant.
		[[nodiscard]] constexpr bool_t is_constant() const noexcept { return type() == spectrum_type::Constant; }

		/// @brief Returns spectrum value as wavelengths.
		[[nodiscard]] constexpr std::optional<wavelength_array> as_wavelengths() const noexcept {
				if (!is_wavelengths()) { return std::nullopt; }
			return _native->as.wavelengths;
		}

		/// @brief Returns spectrum value as rgb.
		[[nodiscard]] constexpr std::optional<rgb> as_rgb() const noexcept {
				if (!is_rgb()) { return std::nullopt; }
			return _native->as.rgb;
		}

		/// @brief Returns spectrum value as blackbody.
		[[nodiscard]] constexpr std::optional<blackbody> as_blackbody() const noexcept {
				if (!is_blackbody()) { return std::nullopt; }
			return _native->as.blackbody;
		}

		/// @brief Returns spectrum value as file.
		[[nodiscard]] constexpr std::optional<string> as_file() const noexcept {
				if (!is_file()) { return std::nullopt; }
			return _native->as.file_name;
		}

		/// @brief Returns spectrum value as builtin.
		[[nodiscard]] constexpr std::optional<spectrum_builtin> as_builtin() const noexcept {
				if (!is_builtin()) { return std::nullopt; }
			return static_cast<spectrum_builtin>(_native->as.builtin);
		}

		/// @brief Returns spectrum value as constant.
		[[nodiscard]] constexpr std::optional<float_t> as_constant() const noexcept {
				if (!is_constant()) { return std::nullopt; }
			return _native->as.constant;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum spectrum_type;
				switch (type()) {
				case Wavelengths: return _native->as.wavelengths;
				case Rgb:		  return _native->as.rgb;
				case Blackbody:
					return blackbody(
					  _native->as.blackbody
					); // float in C: without the explicit type the variant would pick float_t
				case File:	   return _native->as.file_name;
				case Builtin:  return static_cast<spectrum_builtin>(_native->as.builtin);
				case Constant: return _native->as.constant;
				default:	   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(to_variant(), type()); }
	};
} // namespace tpbrt
#endif // _TINYPBRT_COLOR_HPP_
