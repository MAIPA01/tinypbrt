/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_INTEGRATOR_HPP_
#define _TINYPBRT_INTEGRATOR_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/integrator.h>

#include <tinypbrt/detail/cpp/common.hpp>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_integrator Integrator
	 * @brief Integrator of the C++ wrapper (<tinypbrt/detail/cpp/integrator.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_integrator_type_t
	 * @ingroup tinypbrt_cpp_integrator
	 */
	enum class integrator_type : uchar_t {
		/// @copybrief TPBRT_INTEGRATOR_TYPE_AMBIENT_OCCLUSION
		AmbientOcclusion = TPBRT_INTEGRATOR_TYPE_AMBIENT_OCCLUSION,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_BDPT
		Bdpt			 = TPBRT_INTEGRATOR_TYPE_BDPT,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_LIGHT_PATH
		LightPath		 = TPBRT_INTEGRATOR_TYPE_LIGHT_PATH,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_MLT
		Mlt				 = TPBRT_INTEGRATOR_TYPE_MLT,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_PATH
		Path			 = TPBRT_INTEGRATOR_TYPE_PATH,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_RANDOM_WALK
		RandomWalk		 = TPBRT_INTEGRATOR_TYPE_RANDOM_WALK,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_SIMPLE_PATH
		SimplePath		 = TPBRT_INTEGRATOR_TYPE_SIMPLE_PATH,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_SIMPLE_VOL_PATH
		SimpleVolPath	 = TPBRT_INTEGRATOR_TYPE_SIMPLE_VOL_PATH,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_SPPM
		Sppm			 = TPBRT_INTEGRATOR_TYPE_SPPM,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_VOL_PATH
		VolPath			 = TPBRT_INTEGRATOR_TYPE_VOL_PATH,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_MIN_NUM
		MinNum			 = TPBRT_INTEGRATOR_TYPE_MIN_NUM,
		/// @copybrief TPBRT_INTEGRATOR_TYPE_MAX_NUM
		MaxNum			 = TPBRT_INTEGRATOR_TYPE_MAX_NUM,
	};

	/**
	 * @brief Converts integrator_type enum value to string.
	 * @param type Integrator type.
	 * @return String value of integrator type.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	[[nodiscard]] constexpr std::string_view to_string(const integrator_type type) noexcept {
		using enum integrator_type;
			switch (type) {
			case AmbientOcclusion: return "ambientocclusion";
			case Bdpt:			   return "bdpt";
			case LightPath:		   return "lightpath";
			case Mlt:			   return "mlt";
			case Path:			   return "path";
			case RandomWalk:	   return "randomwalk";
			case SimplePath:	   return "simplepath";
			case SimpleVolPath:	   return "simplevolpath";
			case Sppm:			   return "sppm";
			case VolPath:		   return "volpath";
			}
		return "UNKNOWN";
	}

	/**
	 * @copybrief tpbrt_integrator_light_sampler_t
	 * @ingroup tinypbrt_cpp_integrator
	 */
	enum class integrator_light_sampler : uchar_t {
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_BVH
		Bvh		   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_BVH,
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_UNIFORM
		Uniform	   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_UNIFORM,
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_POWER
		Power	   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_POWER,
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_EXHAUSTIVE
		Exhaustive = TPBRT_INTEGRATOR_LIGHT_SAMPLER_EXHAUSTIVE,
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_MIN_NUM
		MinNum	   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_MIN_NUM,
		/// @copybrief TPBRT_INTEGRATOR_LIGHT_SAMPLER_MAX_NUM
		MaxNum	   = TPBRT_INTEGRATOR_LIGHT_SAMPLER_MAX_NUM,
	};

	/**
	 * @brief Converts integrator_light_sampler enum value to string.
	 * @param sampler Integrator light sampler.
	 * @return String value of integrator light sampler.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	[[nodiscard]] constexpr std::string_view to_string(const integrator_light_sampler sampler) noexcept {
		using enum integrator_light_sampler;
			switch (sampler) {
			case Bvh:		 return "bvh";
			case Uniform:	 return "uniform";
			case Power:		 return "power";
			case Exhaustive: return "exhaustive";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief C++ wrapper for tpbrt_integrator_ambient_occlusion_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_ambient_occlusion_params
		: detail::wrapper<integrator_ambient_occlusion_params, tpbrt_integrator_ambient_occlusion_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_distance value.
		[[nodiscard]] constexpr float_t max_distance() const noexcept { return _native->max_distance; }

		/// @brief Returns cos_sample value.
		[[nodiscard]] constexpr bool_t cos_sample() const noexcept { return _native->cos_sample; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(max_distance(), cos_sample()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_bdpt_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_bdpt_params : detail::wrapper<integrator_bdpt_params, tpbrt_integrator_bdpt_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns regularize value.
		[[nodiscard]] constexpr bool_t regularize() const noexcept { return _native->regularize; }

		/// @brief Returns visualize_strategies value.
		[[nodiscard]] constexpr bool_t visualize_strategies() const noexcept { return _native->visualize_strategies; }

		/// @brief Returns visualize_weights value.
		[[nodiscard]] constexpr bool_t visualize_weights() const noexcept { return _native->visualize_weights; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), regularize(), visualize_strategies(), visualize_weights());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_light_path_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_light_path_params : detail::wrapper<integrator_light_path_params, tpbrt_integrator_light_path_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(max_depth()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_mlt_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_mlt_params : detail::wrapper<integrator_mlt_params, tpbrt_integrator_mlt_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns bootstrap_samples value.
		[[nodiscard]] constexpr uint_t bootstrap_samples() const noexcept { return _native->bootstrap_samples; }

		/// @brief Returns chains value.
		[[nodiscard]] constexpr uint_t chains() const noexcept { return _native->chains; }

		/// @brief Returns mutations_per_pixel value.
		[[nodiscard]] constexpr uint_t mutations_per_pixel() const noexcept { return _native->mutations_per_pixel; }

		/// @brief Returns large_step_probability value.
		[[nodiscard]] constexpr float_t large_step_probability() const noexcept { return _native->large_step_probability; }

		/// @brief Returns sigma value.
		[[nodiscard]] constexpr float_t sigma() const noexcept { return _native->sigma; }

		/// @brief Returns regularize value.
		[[nodiscard]] constexpr bool_t regularize() const noexcept { return _native->regularize; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), bootstrap_samples(), chains(), mutations_per_pixel(), large_step_probability(),
			  sigma(), regularize());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_path_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_path_params : detail::wrapper<integrator_path_params, tpbrt_integrator_path_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns light_sampler value.
		[[nodiscard]] constexpr integrator_light_sampler light_sampler() const noexcept {
			return static_cast<integrator_light_sampler>(_native->light_sampler);
		}

		/// @brief Returns regularize value.
		[[nodiscard]] constexpr bool_t regularize() const noexcept { return _native->regularize; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), light_sampler(), regularize());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_random_walk_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_random_walk_params : detail::wrapper<integrator_random_walk_params, tpbrt_integrator_random_walk_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(max_depth()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_simple_path_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_simple_path_params : detail::wrapper<integrator_simple_path_params, tpbrt_integrator_simple_path_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns sample_bsdf value.
		[[nodiscard]] constexpr bool_t sample_bsdf() const noexcept { return _native->sample_bsdf; }

		/// @brief Returns sample_lights value.
		[[nodiscard]] constexpr bool_t sample_lights() const noexcept { return _native->sample_lights; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), sample_bsdf(), sample_lights());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_simple_vol_path_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_simple_vol_path_params
		: detail::wrapper<integrator_simple_vol_path_params, tpbrt_integrator_simple_vol_path_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(max_depth()); }
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_sppm_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_sppm_params : detail::wrapper<integrator_sppm_params, tpbrt_integrator_sppm_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns photons_per_iteration value.
		[[nodiscard]] constexpr int_t photons_per_iteration() const noexcept { return _native->photons_per_iteration; }

		/// @brief Returns radius value.
		[[nodiscard]] constexpr float_t radius() const noexcept { return _native->radius; }

		/// @brief Returns seed value.
		[[nodiscard]] constexpr int_t seed() const noexcept { return _native->seed; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), photons_per_iteration(), radius(), seed());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_vol_path_params_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator_vol_path_params : detail::wrapper<integrator_vol_path_params, tpbrt_integrator_vol_path_params_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns max_depth value.
		[[nodiscard]] constexpr uint_t max_depth() const noexcept { return _native->max_depth; }

		/// @brief Returns light_sampler value.
		[[nodiscard]] constexpr integrator_light_sampler light_sampler() const noexcept {
			return static_cast<integrator_light_sampler>(_native->light_sampler);
		}

		/// @brief Returns regularize value.
		[[nodiscard]] constexpr bool_t regularize() const noexcept { return _native->regularize; }

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(max_depth(), light_sampler(), regularize());
		}
	};

	/**
	 * @brief C++ wrapper for tpbrt_integrator_t.
	 * @ingroup tinypbrt_cpp_integrator
	 */
	struct integrator : detail::wrapper<integrator, tpbrt_integrator_t>,
						detail::with_variant<integrator, integrator_ambient_occlusion_params, integrator_bdpt_params,
						  integrator_light_path_params, integrator_mlt_params, integrator_path_params,
						  integrator_random_walk_params, integrator_simple_path_params, integrator_simple_vol_path_params,
						  integrator_sppm_params, integrator_vol_path_params> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns type value.
		[[nodiscard]] constexpr integrator_type type() const noexcept { return static_cast<integrator_type>(_native->type); }

		/// @brief Returns true if type is ambient_occlusion.
		[[nodiscard]] constexpr bool_t is_ambient_occlusion() const noexcept {
			return type() == integrator_type::AmbientOcclusion;
		}

		/// @brief Returns true if type is bdpt.
		[[nodiscard]] constexpr bool_t is_bdpt() const noexcept { return type() == integrator_type::Bdpt; }

		/// @brief Returns true if type is light_path.
		[[nodiscard]] constexpr bool_t is_light_path() const noexcept { return type() == integrator_type::LightPath; }

		/// @brief Returns true if type is mlt.
		[[nodiscard]] constexpr bool_t is_mlt() const noexcept { return type() == integrator_type::Mlt; }

		/// @brief Returns true if type is path.
		[[nodiscard]] constexpr bool_t is_path() const noexcept { return type() == integrator_type::Path; }

		/// @brief Returns true if type is random_walk.
		[[nodiscard]] constexpr bool_t is_random_walk() const noexcept { return type() == integrator_type::RandomWalk; }

		/// @brief Returns true if type is simple_path.
		[[nodiscard]] constexpr bool_t is_simple_path() const noexcept { return type() == integrator_type::SimplePath; }

		/// @brief Returns true if type is simple_vol_path.
		[[nodiscard]] constexpr bool_t is_simple_vol_path() const noexcept { return type() == integrator_type::SimpleVolPath; }

		/// @brief Returns true if type is sppm.
		[[nodiscard]] constexpr bool_t is_sppm() const noexcept { return type() == integrator_type::Sppm; }

		/// @brief Returns true if type is vol_path.
		[[nodiscard]] constexpr bool_t is_vol_path() const noexcept { return type() == integrator_type::VolPath; }

		/// @brief Returns integrator parameters as ambient_occlusion.
		[[nodiscard]] constexpr std::optional<integrator_ambient_occlusion_params> as_ambient_occlusion() const noexcept {
				if (!is_ambient_occlusion()) { return std::nullopt; }
			return _native->as.ambient_occlusion;
		}

		/// @brief Returns integrator parameters as bdpt.
		[[nodiscard]] constexpr std::optional<integrator_bdpt_params> as_bdpt() const noexcept {
				if (!is_bdpt()) { return std::nullopt; }
			return _native->as.bdpt;
		}

		/// @brief Returns integrator parameters as light_path.
		[[nodiscard]] constexpr std::optional<integrator_light_path_params> as_light_path() const noexcept {
				if (!is_light_path()) { return std::nullopt; }
			return _native->as.light_path;
		}

		/// @brief Returns integrator parameters as mlt.
		[[nodiscard]] constexpr std::optional<integrator_mlt_params> as_mlt() const noexcept {
				if (!is_mlt()) { return std::nullopt; }
			return _native->as.mlt;
		}

		/// @brief Returns integrator parameters as path.
		[[nodiscard]] constexpr std::optional<integrator_path_params> as_path() const noexcept {
				if (!is_path()) { return std::nullopt; }
			return _native->as.path;
		}

		/// @brief Returns integrator parameters as random_walk.
		[[nodiscard]] constexpr std::optional<integrator_random_walk_params> as_random_walk() const noexcept {
				if (!is_random_walk()) { return std::nullopt; }
			return _native->as.random_walk;
		}

		/// @brief Returns integrator parameters as simple_path.
		[[nodiscard]] constexpr std::optional<integrator_simple_path_params> as_simple_path() const noexcept {
				if (!is_simple_path()) { return std::nullopt; }
			return _native->as.simple_path;
		}

		/// @brief Returns integrator parameters as simple_vol_path.
		[[nodiscard]] constexpr std::optional<integrator_simple_vol_path_params> as_simple_vol_path() const noexcept {
				if (!is_simple_vol_path()) { return std::nullopt; }
			return _native->as.simple_vol_path;
		}

		/// @brief Returns integrator parameters as sppm.
		[[nodiscard]] constexpr std::optional<integrator_sppm_params> as_sppm() const noexcept {
				if (!is_sppm()) { return std::nullopt; }
			return _native->as.sppm;
		}

		/// @brief Returns integrator parameters as vol_path.
		[[nodiscard]] constexpr std::optional<integrator_vol_path_params> as_vol_path() const noexcept {
				if (!is_vol_path()) { return std::nullopt; }
			return _native->as.vol_path;
		}

		/// @brief Conversion to variant.
		[[nodiscard]] constexpr variant_type to_variant() const noexcept {
			using enum integrator_type;
				switch (type()) {
				case AmbientOcclusion: return _native->as.ambient_occlusion;
				case Bdpt:			   return _native->as.bdpt;
				case LightPath:		   return _native->as.light_path;
				case Mlt:			   return _native->as.mlt;
				case Path:			   return _native->as.path;
				case RandomWalk:	   return _native->as.random_walk;
				case SimplePath:	   return _native->as.simple_path;
				case SimpleVolPath:	   return _native->as.simple_vol_path;
				case Sppm:			   return _native->as.sppm;
				case VolPath:		   return _native->as.vol_path;
				default:			   break;
				}
			return std::nullopt;
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept { return std::make_tuple(to_variant(), type()); }
	};
} // namespace tpbrt
#endif // _TINYPBRT_INTEGRATOR_HPP_
