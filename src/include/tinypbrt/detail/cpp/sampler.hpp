/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_SAMPLERS_HPP_
#define _TINYPBRT_SAMPLERS_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/sampler.h>

#include <tinypbrt/detail/cpp/common.hpp>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_sampler Sampler
	 * @brief Sampler of the C++ wrapper (<tinypbrt/detail/cpp/sampler.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_sampler_type_t
	 * @ingroup tinypbrt_cpp_sampler
	 */
	enum class sampler_type : uchar_t {
		/// @copybrief TPBRT_SAMPLER_TYPE_HALTON
		Halton		= TPBRT_SAMPLER_TYPE_HALTON,
		/// @copybrief TPBRT_SAMPLER_TYPE_INDEPENDENT
		Independent = TPBRT_SAMPLER_TYPE_INDEPENDENT,
		/// @copybrief TPBRT_SAMPLER_TYPE_PADDED_SOBOL
		PaddedSobol = TPBRT_SAMPLER_TYPE_PADDED_SOBOL,
		/// @copybrief TPBRT_SAMPLER_TYPE_SOBOL
		Sobol		= TPBRT_SAMPLER_TYPE_SOBOL,
		/// @copybrief TPBRT_SAMPLER_TYPE_STRATIFIED
		Stratified	= TPBRT_SAMPLER_TYPE_STRATIFIED,
		/// @copybrief TPBRT_SAMPLER_TYPE_Z_SOBOL
		ZSobol		= TPBRT_SAMPLER_TYPE_Z_SOBOL,
		/// @copybrief TPBRT_SAMPLER_TYPE_PMJ02BN
		Pmj02bn		= TPBRT_SAMPLER_TYPE_PMJ02BN,
		/// @copybrief TPBRT_SAMPLER_TYPE_MIN_NUM
		MinNum		= TPBRT_SAMPLER_TYPE_MIN_NUM,
		/// @copybrief TPBRT_SAMPLER_TYPE_MAX_NUM
		MaxNum		= TPBRT_SAMPLER_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts sampler_type enum value to string.
	 * @param type Sampler type.
	 * @return String value of sampler type.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	[[nodiscard]] constexpr std::string_view to_string(const sampler_type type) noexcept {
		using enum sampler_type;
			switch (type) {
			case Halton:	  return "halton";
			case Independent: return "independent";
			case PaddedSobol: return "paddedsobol";
			case Sobol:		  return "sobol";
			case Stratified:  return "stratified";
			case ZSobol:	  return "zsobol";
			case Pmj02bn:	  return "pmj02bn";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_sampler_type_t
	 * @ingroup tinypbrt_cpp_sampler
	 */
	enum class sampler_random : uchar_t {
		/// @copybrief TPBRT_SAMPLER_RANDOM_NONE
		None		  = TPBRT_SAMPLER_RANDOM_NONE,
		/// @copybrief TPBRT_SAMPLER_RANDOM_PERMUTE_DIGITS
		PermuteDigits = TPBRT_SAMPLER_RANDOM_PERMUTE_DIGITS,
		/// @copybrief TPBRT_SAMPLER_RANDOM_OWEN
		Owen		  = TPBRT_SAMPLER_RANDOM_OWEN,
		/// @copybrief TPBRT_SAMPLER_RANDOM_FAST_OWEN
		FastOwen	  = TPBRT_SAMPLER_RANDOM_FAST_OWEN,
		/// @copybrief TPBRT_SAMPLER_RANDOM_MIN_NUM
		MinNum		  = TPBRT_SAMPLER_RANDOM_MIN_NUM,
		/// @copybrief TPBRT_SAMPLER_RANDOM_MAX_NUM
		MaxNum		  = TPBRT_SAMPLER_RANDOM_MAX_NUM,
	};

	/**
	 * @brief Converts sampler_random enum value to string.
	 * @param random Sampler random.
	 * @return String value of sampler random.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	[[nodiscard]] constexpr std::string_view to_string(const sampler_random random) noexcept {
		using enum sampler_random;
			switch (random) {
			case None:			return "none";
			case PermuteDigits: return "permutedigits";
			case Owen:			return "owen";
			case FastOwen:		return "fastowen";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_sampler_halton_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_halton_params : detail::wrapper<sampler_halton_params, tpbrt_sampler_halton_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Returns randomization value.
		[[nodiscard]] constexpr sampler_random randomization() const noexcept {
			return static_cast<sampler_random>(_native->randomization);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples(), randomization()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_independent_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_independent_params : detail::wrapper<sampler_independent_params, tpbrt_sampler_independent_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_padded_sobol_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_padded_sobol_params : detail::wrapper<sampler_padded_sobol_params, tpbrt_sampler_padded_sobol_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Returns randomization value.
		[[nodiscard]] constexpr sampler_random randomization() const noexcept {
			return static_cast<sampler_random>(_native->randomization);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples(), randomization()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_sobol_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_sobol_params : detail::wrapper<sampler_sobol_params, tpbrt_sampler_sobol_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Returns randomization value.
		[[nodiscard]] constexpr sampler_random randomization() const noexcept {
			return static_cast<sampler_random>(_native->randomization);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples(), randomization()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_stratified_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_stratified_params : detail::wrapper<sampler_stratified_params, tpbrt_sampler_stratified_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns x_samples value.
		[[nodiscard]] constexpr uint_t x_samples() const noexcept { return _native->x_samples; }

		/// @brief Returns y_samples value.
		[[nodiscard]] constexpr uint_t y_samples() const noexcept { return _native->y_samples; }

		/// @brief Returns jitter value.
		[[nodiscard]] constexpr bool_t jitter() const noexcept { return _native->jitter; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(x_samples(), y_samples(), jitter()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_z_sobol_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_z_sobol_params : detail::wrapper<sampler_z_sobol_params, tpbrt_sampler_z_sobol_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Returns randomization value.
		[[nodiscard]] constexpr sampler_random randomization() const noexcept {
			return static_cast<sampler_random>(_native->randomization);
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples(), randomization()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_pmj02bn_params_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler_pmj02bn_params : detail::wrapper<sampler_pmj02bn_params, tpbrt_sampler_pmj02bn_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns pixel_samples value.
		[[nodiscard]] constexpr uint_t pixel_samples() const noexcept { return _native->pixel_samples; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(pixel_samples()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_sampler_t.
	 * @ingroup tinypbrt_cpp_sampler
	 */
	struct sampler : detail::wrapper<sampler, tpbrt_sampler_t>,
					 detail::with_variant<sampler, sampler_halton_params, sampler_independent_params, sampler_padded_sobol_params,
					   sampler_sobol_params, sampler_stratified_params, sampler_z_sobol_params, sampler_pmj02bn_params> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns seed value.
		[[nodiscard]] constexpr int_t seed() const noexcept { return _native->seed; }

		/// @brief Returns type value.
		[[nodiscard]] constexpr sampler_type type() const noexcept { return static_cast<sampler_type>(_native->type); }

		/// @brief Returns true if type is halton.
		[[nodiscard]] constexpr bool_t is_halton() const noexcept { return type() == sampler_type::Halton; }

		/// @brief Returns true if type is independent.
		[[nodiscard]] constexpr bool_t is_independent() const noexcept { return type() == sampler_type::Independent; }

		/// @brief Returns true if type is padded_sobol.
		[[nodiscard]] constexpr bool_t is_padded_sobol() const noexcept { return type() == sampler_type::PaddedSobol; }

		/// @brief Returns true if type is sobol.
		[[nodiscard]] constexpr bool_t is_sobol() const noexcept { return type() == sampler_type::Sobol; }

		/// @brief Returns true if type is stratified.
		[[nodiscard]] constexpr bool_t is_stratified() const noexcept { return type() == sampler_type::Stratified; }

		/// @brief Returns true if type is z_sobol.
		[[nodiscard]] constexpr bool_t is_z_sobol() const noexcept { return type() == sampler_type::ZSobol; }

		/// @brief Returns true if type is pmj02bn.
		[[nodiscard]] constexpr bool_t is_pmj02bn() const noexcept { return type() == sampler_type::Pmj02bn; }

		/// @brief Returns sampler parameters as halton.
		[[nodiscard]] constexpr std::optional<sampler_halton_params> as_halton() const noexcept {
				if (!is_halton()) { return std::nullopt; }
			return _native->as.halton;
		}

		/// @brief Returns sampler parameters as independent.
		[[nodiscard]] constexpr std::optional<sampler_independent_params> as_independent() const noexcept {
				if (!is_independent()) { return std::nullopt; }
			return _native->as.independent;
		}

		/// @brief Returns sampler parameters as padded_sobol.
		[[nodiscard]] constexpr std::optional<sampler_padded_sobol_params> as_padded_sobol() const noexcept {
				if (!is_padded_sobol()) { return std::nullopt; }
			return _native->as.padded_sobol;
		}

		/// @brief Returns sampler parameters as sobol.
		[[nodiscard]] constexpr std::optional<sampler_sobol_params> as_sobol() const noexcept {
				if (!is_sobol()) { return std::nullopt; }
			return _native->as.sobol;
		}

		/// @brief Returns sampler parameters as stratified.
		[[nodiscard]] constexpr std::optional<sampler_stratified_params> as_stratified() const noexcept {
				if (!is_stratified()) { return std::nullopt; }
			return _native->as.stratified;
		}

		/// @brief Returns sampler parameters as z_sobol.
		[[nodiscard]] constexpr std::optional<sampler_z_sobol_params> as_z_sobol() const noexcept {
				if (!is_z_sobol()) { return std::nullopt; }
			return _native->as.z_sobol;
		}

		/// @brief Returns sampler parameters as pmj02bn.
		[[nodiscard]] constexpr std::optional<sampler_pmj02bn_params> as_pmj02bn() const noexcept {
				if (!is_pmj02bn()) { return std::nullopt; }
			return _native->as.pmj02bn;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum sampler_type;
				switch (type()) {
				case Halton:	  return _native->as.halton;
				case Independent: return _native->as.independent;
				case PaddedSobol: return _native->as.padded_sobol;
				case Sobol:		  return _native->as.sobol;
				case Stratified:  return _native->as.stratified;
				case ZSobol:	  return _native->as.z_sobol;
				case Pmj02bn:	  return _native->as.pmj02bn;
				default:		  break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(seed(), to_variant(), type()); }
	};
} // namespace tpbrt
#endif // _TINYPBRT_SAMPLERS_HPP_
