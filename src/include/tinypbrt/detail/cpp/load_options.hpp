/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_HPP_
#define _TINYPBRT_LOAD_OPTIONS_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/load_options.h>

#include <tinypbrt/detail/cpp/allocator.hpp>
#include <tinypbrt/detail/cpp/assert.hpp>
#include <tinypbrt/detail/cpp/exceptions.hpp>
#include <tinypbrt/detail/cpp/mstd.hpp>
#include <tinypbrt/detail/cpp/result.hpp>
#include <tinypbrt/detail/cpp/texture.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_load_options Load options
	 * @brief Load options of the C++ wrapper (<tinypbrt/detail/cpp/load_options.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @copybrief tpbrt_load_option_flag_t
	 * @details Flags that contain other flags (ConvertSpectraToRgb, ConvertImagesToLinear, ApplyImageTextureParams) have
	 * their bits in their value, like in C.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	enum class load_option_flag : load_option_flags_t {
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_NONE
		None							  = TPBRT_LOAD_OPTION_FLAG_NONE,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH
		ConvertBilinearMeshToTriangleMesh = TPBRT_LOAD_OPTION_FLAG_CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH
		ConvertCurveToTriangleMesh		  = TPBRT_LOAD_OPTION_FLAG_CONVERT_CURVE_TO_TRIANGLE_MESH,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH
		ConvertCylinderToTriangleMesh	  = TPBRT_LOAD_OPTION_FLAG_CONVERT_CYLINDER_TO_TRIANGLE_MESH,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH
		ConvertDiskToTriangleMesh		  = TPBRT_LOAD_OPTION_FLAG_CONVERT_DISK_TO_TRIANGLE_MESH,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH
		ConvertSphereToTriangleMesh		  = TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION
		ApplyLoopSubdivision			  = TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION
		ApplyReverseOrientation			  = TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES
		FlattenInstances				  = TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS
		BakeTransforms					  = TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES
		IgnoreUnknownDirectives			  = TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_DIRECTIVES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS
		IgnoreUnknownParameters			  = TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS
		ResolveFilePaths				  = TPBRT_LOAD_OPTION_FLAG_RESOLVE_FILE_PATHS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA
		ResolveBuiltinSpectra			  = TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SPECTRA,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES
		LoadWavelengthsFiles			  = TPBRT_LOAD_OPTION_FLAG_LOAD_WAVELENGTHS_FILES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB
		ConvertSpectraToRgb				  = TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING
		ResolveBuiltinScattering		  = TPBRT_LOAD_OPTION_FLAG_RESOLVE_BUILTIN_SCATTERING,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS
		SkipMaterials					  = TPBRT_LOAD_OPTION_FLAG_SKIP_MATERIALS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES
		SkipTextures					  = TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS
		SkipLights						  = TPBRT_LOAD_OPTION_FLAG_SKIP_LIGHTS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES
		SkipShapes						  = TPBRT_LOAD_OPTION_FLAG_SKIP_SHAPES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS
		SkipMedias						  = TPBRT_LOAD_OPTION_FLAG_SKIP_MEDIAS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS
		ConvertToRhs					  = TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES
		LoadImages						  = TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR
		ConvertImagesToLinear			  = TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS
		ApplyImageTextureParams			  = TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES
		GenerateTextureImages			  = TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS
		IgnoreAnimations				  = TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS
		NormalizeNormals				  = TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS,
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_ALL
		All								  = TPBRT_LOAD_OPTION_FLAG_ALL,
	};

	/**
	 * @brief Converts load_option_flag enum value to string.
	 * @param flag Load option flag.
	 * @return String value of the flag.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	[[nodiscard]] constexpr std::string_view to_string(const load_option_flag flag) noexcept {
		using enum load_option_flag;
			switch (flag) {
			case None:								return "None";
			case ConvertBilinearMeshToTriangleMesh: return "ConvertBilinearMeshToTriangleMesh";
			case ConvertCurveToTriangleMesh:		return "ConvertCurveToTriangleMesh";
			case ConvertCylinderToTriangleMesh:		return "ConvertCylinderToTriangleMesh";
			case ConvertDiskToTriangleMesh:			return "ConvertDiskToTriangleMesh";
			case ConvertSphereToTriangleMesh:		return "ConvertSphereToTriangleMesh";
			case ApplyLoopSubdivision:				return "ApplyLoopSubdivision";
			case ApplyReverseOrientation:			return "ApplyReverseOrientation";
			case FlattenInstances:					return "FlattenInstances";
			case BakeTransforms:					return "BakeTransforms";
			case IgnoreUnknownDirectives:			return "IgnoreUnknownDirectives";
			case IgnoreUnknownParameters:			return "IgnoreUnknownParameters";
			case ResolveFilePaths:					return "ResolveFilePaths";
			case ResolveBuiltinSpectra:				return "ResolveBuiltinSpectra";
			case LoadWavelengthsFiles:				return "LoadWavelengthsFiles";
			case ConvertSpectraToRgb:				return "ConvertSpectraToRgb";
			case ResolveBuiltinScattering:			return "ResolveBuiltinScattering";
			case SkipMaterials:						return "SkipMaterials";
			case SkipTextures:						return "SkipTextures";
			case SkipLights:						return "SkipLights";
			case SkipShapes:						return "SkipShapes";
			case SkipMedias:						return "SkipMedias";
			case ConvertToRhs:						return "ConvertToRhs";
			case LoadImages:						return "LoadImages";
			case ConvertImagesToLinear:				return "ConvertImagesToLinear";
			case ApplyImageTextureParams:			return "ApplyImageTextureParams";
			case GenerateTextureImages:				return "GenerateTextureImages";
			case IgnoreAnimations:					return "IgnoreAnimations";
			case NormalizeNormals:					return "NormalizeNormals";
			case All:								return "All";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief Combination of load_option_flag values (mstd::flags: |, &, ^, ~ and contains()).
	 * @ingroup tinypbrt_cpp_load_options
	 */
	using load_option_flags = mstd::flags<load_option_flag>;

	/**
	 * @brief Combines two flags.
	 * @param lhs First flag.
	 * @param rhs Second flag.
	 * @return Both flags.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	[[nodiscard]] constexpr load_option_flags operator|(const load_option_flag lhs, const load_option_flag rhs) noexcept {
		return load_option_flags(lhs) | rhs;
	}

	/**
	 * @copybrief tpbrt_supported_load_option_flags
	 * @return Flags this build of the library supports.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	[[nodiscard]] inline load_option_flags supported_load_option_flags() noexcept {
		return load_option_flags(tpbrt_supported_load_option_flags());
	}

	/**
	 * @brief Callback choosing the resolution of the image of a texture (see tpbrt_texture_image_resolution_t):
	 * std::optional<mstd::uvec2>(texture texture, textures_list textures, mstd::uvec2 size). size (width(), height()) is
	 * the resolution chosen by the rules of the options, std::nullopt (or a width or height of 0) means no
	 * image. textures are all textures of the scene, the inputs of a texture have smaller indices. An exception of the
	 * callback is thrown again by the load functions of the wrapper.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	template<class Callback>
	concept texture_image_resolution_callback =
	  std::is_object_v<Callback> &&
	  std::is_invocable_r_v<std::optional<mstd::uvec2>, Callback&, texture, textures_list, mstd::uvec2>;

	/**
	 * @copybrief tpbrt_warning_t
	 * @ingroup tinypbrt_cpp_load_options
	 */
	// 32 bits like tpbrt_warning_t: a newer library can have more warnings
	// NOLINTNEXTLINE(performance-enum-size)
	enum class warning : std::underlying_type_t<tpbrt_warning_t> {
		/// @copybrief TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE
		GoniometricLightWithoutFile = TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE,
		/// @copybrief TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE
		UnknownImageColorSpace		= TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE,
		/// @copybrief TPBRT_WARNING_MIN_NUM
		MinNum						= TPBRT_WARNING_MIN_NUM,
		/// @copybrief TPBRT_WARNING_MAX_NUM
		MaxNum						= TPBRT_WARNING_MAX_NUM,
		/// @copybrief TPBRT_WARNING_MIN_ENUM
		MinEnum						= TPBRT_WARNING_MIN_ENUM,
		/// @copybrief TPBRT_WARNING_MAX_ENUM
		MaxEnum						= TPBRT_WARNING_MAX_ENUM,
	};

	/**
	 * @brief Converts warning enum value to string.
	 * @param value Warning.
	 * @return String value of warning.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	[[nodiscard]] constexpr std::string_view to_string(const warning value) noexcept {
		using enum warning;
			switch (value) {
			case GoniometricLightWithoutFile: return "GoniometricLightWithoutFile";
			case UnknownImageColorSpace:	  return "UnknownImageColorSpace";
			case MinEnum:
			case MaxEnum:					  break;
			}
		return "UNKNOWN";
	}

	/**
	 * @brief Callback getting the warnings of a scene (see tpbrt_warning_callback_t): void(warning warning). An exception
	 * of the callback is thrown again by the load functions of the wrapper.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	template<class Callback> concept warning_callback = std::is_object_v<Callback> && std::is_invocable_v<Callback&, warning>;

	/**
	 * @brief C++ wrapper for tpbrt_load_options_t: a value (not a view) initialized like TPBRT_LOAD_OPTIONS_INIT.
	 * @details It is a structural type, so it can also be a template argument of the load functions, which then check
	 * it at compile time (validate()). The setters assert valid values; every value 0 means the default value of C.
	 * @ingroup tinypbrt_cpp_load_options
	 */
	struct load_options {
	private:
		/// @brief Checks the allocator (only at run time: its functions are not known in a constant expression).
		[[nodiscard]] constexpr bool_t _valid_allocator() const noexcept {
				if (std::is_constant_evaluated()) { return true; }
			return native.allocator == nullptr ||
				   (native.allocator->allocate != nullptr && native.allocator->deallocate != nullptr);
		}

		/// @brief tpbrt_texture_image_resolution_t calling the C++ callback.
		template<class Callback>
		static tpbrt_bool_t _texture_image_resolution(void* const user_data, const tpbrt_textures_list_t* const textures,
		  const tpbrt_size_t texture_idx, tpbrt_uint_t* const width, tpbrt_uint_t* const height) noexcept {
				if (detail::pending_exception::captured()) { return TPBRT_FALSE; } // the loading fails anyway
			const textures_list list(*textures);
			const mstd::uvec2 size(*width, *height);
			std::optional<mstd::uvec2> chosen;
			_TPBRT_TRY {
					if constexpr (detail::stateless<Callback>) {
						Callback callback {};
						chosen = std::invoke(callback, list[texture_idx], list, size);
					}
					else { chosen = std::invoke(*static_cast<Callback*>(user_data), list[texture_idx], list, size); }
			}
			_TPBRT_CATCH_ALL { detail::pending_exception::capture(); }
				if (!chosen || chosen->width() == 0u || chosen->height() == 0u) { return TPBRT_FALSE; }
			*width	= chosen->width();
			*height = chosen->height();
			return TPBRT_TRUE;
		}

		/// @brief tpbrt_warning_callback_t calling the C++ callback.
		template<class Callback>
		static void _warning_callback(void* const user_data, const tpbrt_warning_t value) noexcept {
				if (detail::pending_exception::captured()) { return; } // the loading fails anyway
			_TPBRT_TRY {
					if constexpr (detail::stateless<Callback>) {
						Callback callback {};
						std::invoke(callback, static_cast<warning>(value));
					}
					else { std::invoke(*static_cast<Callback*>(user_data), static_cast<warning>(value)); }
			}
			_TPBRT_CATCH_ALL { detail::pending_exception::capture(); }
		}

		/// @brief Asserts valid options after a setter.
		constexpr load_options& _checked() noexcept {
			tpbrt_assert(validate().has_value(), "invalid load options (see tpbrt::load_options::validate)");
			return *this;
		}

	public:
		/// @brief Fewest segments along a curve and across a ribbon or around a tube.
		static constexpr uint_t MinCurveSegments   = 1u;
		/// @brief Fewest segments around the axis of a cylinder, disk or sphere.
		static constexpr uint_t MinAroundSegments  = 3u;
		/// @brief Fewest segments along a cylinder and between the radii of a disk.
		static constexpr uint_t MinAlongSegments   = 1u;
		/// @brief Fewest segments from zmin to zmax of a sphere.
		static constexpr uint_t MinSphereVSegments = 2u;

		/// @brief C options (public, so load_options is a structural type and can be a template argument).
		tpbrt_load_options_t native				   = TPBRT_LOAD_OPTIONS_INIT;

		/// @brief Default options (TPBRT_LOAD_OPTIONS_INIT).
		constexpr load_options() noexcept		   = default;

		/// @brief Default options with the given flags.
		constexpr load_options(const load_option_flags flags) noexcept { set_flags(flags); } // NOLINT

		/// @brief Default options with the given flag.
		constexpr load_options(const load_option_flag flag) noexcept : load_options(load_option_flags(flag)) {} // NOLINT

		/// @brief Returns the flags.
		[[nodiscard]] constexpr load_option_flags flags() const noexcept { return load_option_flags(native.flags); }

		/// @brief Returns true when every bit of the flag is set.
		[[nodiscard]] constexpr bool_t has(const load_option_flags flags) const noexcept { return this->flags().contains(flags); }

		/// @brief Sets the flags.
		constexpr load_options& set_flags(const load_option_flags flags) noexcept {
			native.flags = flags.value();
			return _checked();
		}

		/// @brief Adds flags to the set ones.
		constexpr load_options& add_flags(const load_option_flags flags) noexcept { return set_flags(this->flags() | flags); }

		/// @brief Returns curve_segments value.
		[[nodiscard]] constexpr uint_t curve_segments() const noexcept { return native.curve_segments; }

		/// @brief Returns curve_width_segments value.
		[[nodiscard]] constexpr uint_t curve_width_segments() const noexcept { return native.curve_width_segments; }

		/// @brief Sets the segments of converted curves (tpbrt_load_options_t::curve_segments, curve_width_segments).
		constexpr load_options& set_curve_segments(const uint_t segments, const uint_t width_segments) noexcept {
			native.curve_segments		= segments;
			native.curve_width_segments = width_segments;
			return _checked();
		}

		/// @brief Returns cylinder_u_segments value.
		[[nodiscard]] constexpr uint_t cylinder_u_segments() const noexcept { return native.cylinder_u_segments; }

		/// @brief Returns cylinder_v_segments value.
		[[nodiscard]] constexpr uint_t cylinder_v_segments() const noexcept { return native.cylinder_v_segments; }

		/// @brief Sets the segments of converted cylinders.
		constexpr load_options& set_cylinder_segments(const uint_t u_segments, const uint_t v_segments) noexcept {
			native.cylinder_u_segments = u_segments;
			native.cylinder_v_segments = v_segments;
			return _checked();
		}

		/// @brief Returns disk_u_segments value.
		[[nodiscard]] constexpr uint_t disk_u_segments() const noexcept { return native.disk_u_segments; }

		/// @brief Returns disk_v_segments value.
		[[nodiscard]] constexpr uint_t disk_v_segments() const noexcept { return native.disk_v_segments; }

		/// @brief Sets the segments of converted disks.
		constexpr load_options& set_disk_segments(const uint_t u_segments, const uint_t v_segments) noexcept {
			native.disk_u_segments = u_segments;
			native.disk_v_segments = v_segments;
			return _checked();
		}

		/// @brief Returns sphere_u_segments value.
		[[nodiscard]] constexpr uint_t sphere_u_segments() const noexcept { return native.sphere_u_segments; }

		/// @brief Returns sphere_v_segments value.
		[[nodiscard]] constexpr uint_t sphere_v_segments() const noexcept { return native.sphere_v_segments; }

		/// @brief Sets the segments of converted spheres.
		constexpr load_options& set_sphere_segments(const uint_t u_segments, const uint_t v_segments) noexcept {
			native.sphere_u_segments = u_segments;
			native.sphere_v_segments = v_segments;
			return _checked();
		}

		/// @brief Returns the allocator (std::nullopt: malloc, realloc and free of the library).
		[[nodiscard]] constexpr std::optional<tpbrt::allocator> allocator() const noexcept {
				if (native.allocator == nullptr) { return std::nullopt; }
			return tpbrt::allocator(*native.allocator);
		}

		/// @brief Sets the allocator, it has to live until the loading ends.
		constexpr load_options& set_allocator(const tpbrt::allocator& allocator) noexcept {
			native.allocator = &allocator.native();
			return _checked();
		}

		/// @brief A temporary allocator would not live until the loading ends.
		load_options& set_allocator(const tpbrt::allocator&&) = _TPBRT_DELETE(
		  "a temporary allocator would not live until the loading ends"
		);

		/// @brief Sets malloc, realloc and free of the library.
		constexpr load_options& set_allocator(std::nullopt_t /*default_allocator*/) noexcept {
			native.allocator = nullptr;
			return *this;
		}

		/// @brief Returns the resolution (width(), height()) of the images of procedural textures (0 = the default of C).
		[[nodiscard]] constexpr mstd::uvec2 texture_image_size() const noexcept {
			return { native.texture_image_width, native.texture_image_height };
		}

		/// @brief Sets the resolution of the images of procedural textures (from 0 to TPBRT_TEXTURE_IMAGE_MAX_SIZE).
		constexpr load_options& set_texture_image_size(const mstd::uvec2& size) noexcept {
			native.texture_image_width	= size.width();
			native.texture_image_height = size.height();
			return _checked();
		}

		/**
		 * @brief Sets the callback choosing the resolution of every texture image, without state (e.g. a lambda without
		 * captures), so it also works in options given as a template argument.
		 */
		template<texture_image_resolution_callback Callback>
		requires detail::stateless<Callback>
		constexpr load_options& set_texture_image_resolution(Callback /*callback*/) noexcept {
			native.texture_image_resolution = &_texture_image_resolution<Callback>;
			native.texture_image_user_data	= nullptr;
			return *this;
		}

		/// @brief Sets the callback choosing the resolution of every texture image, it has to live until the loading ends.
		template<texture_image_resolution_callback Callback>
		requires (!detail::stateless<std::remove_const_t<Callback>>)
		constexpr load_options& set_texture_image_resolution(Callback& callback) noexcept {
			native.texture_image_resolution = &_texture_image_resolution<Callback>;
			native.texture_image_user_data	= const_cast<void*>(static_cast<const void*>(std::addressof(callback))); // NOLINT
			return *this;
		}

		/// @brief A temporary callback with state would not live until the loading ends.
		template<class Callback>
		requires (!std::is_lvalue_reference_v<Callback> && !detail::stateless<std::remove_cvref_t<Callback>>)
		load_options& set_texture_image_resolution(Callback&&) = _TPBRT_DELETE(
		  "a temporary callback with state would not live until the loading ends"
		);

		/**
		 * @brief Sets the callback getting the warnings, without state (e.g. a lambda without captures), so it also works
		 * in options given as a template argument.
		 */
		template<warning_callback Callback>
		requires detail::stateless<Callback>
		constexpr load_options& set_warning_callback(Callback /*callback*/) noexcept {
			native.warning_callback	 = &_warning_callback<Callback>;
			native.warning_user_data = nullptr;
			return *this;
		}

		/// @brief Sets the callback getting the warnings, it has to live until the loading ends.
		template<warning_callback Callback>
		requires (!detail::stateless<std::remove_const_t<Callback>>)
		constexpr load_options& set_warning_callback(Callback& callback) noexcept {
			native.warning_callback	 = &_warning_callback<Callback>;
			native.warning_user_data = const_cast<void*>(static_cast<const void*>(std::addressof(callback))); // NOLINT
			return *this;
		}

		/// @brief A temporary callback with state would not live until the loading ends.
		template<class Callback>
		requires (!std::is_lvalue_reference_v<Callback> && !detail::stateless<std::remove_cvref_t<Callback>>)
		load_options& set_warning_callback(Callback&&) = _TPBRT_DELETE(
		  "a temporary callback with state would not live until the loading ends"
		);

		/**
		 * @brief Checks the options like tpbrt_scene_load_from_file_ex does (except flags of features left out of the
		 * build, see supported_load_option_flags(), and an allocator in a constant expression).
		 * @return Nothing (valid options) or result::InvalidLoadOptions.
		 */
		[[nodiscard]] constexpr expected<void> validate() const noexcept {
			const auto at_least		 = [](const uint_t segments, const uint_t min) { return segments == 0u || segments >= min; };
			const bool_t known_flags = (native.flags & ~static_cast<load_option_flags_t>(load_option_flag::All)) == 0u;
			const bool_t segments =
			  at_least(native.curve_segments, MinCurveSegments) && at_least(native.curve_width_segments, MinCurveSegments) &&
			  at_least(native.cylinder_u_segments, MinAroundSegments) && at_least(native.cylinder_v_segments, MinAlongSegments) &&
			  at_least(native.disk_u_segments, MinAroundSegments) && at_least(native.disk_v_segments, MinAlongSegments) &&
			  at_least(native.sphere_u_segments, MinAroundSegments) && at_least(native.sphere_v_segments, MinSphereVSegments);
			const bool_t texture_images = native.texture_image_width <= TPBRT_TEXTURE_IMAGE_MAX_SIZE &&
										  native.texture_image_height <= TPBRT_TEXTURE_IMAGE_MAX_SIZE;
				if (native.size != sizeof(tpbrt_load_options_t) || !known_flags || !_valid_allocator() || !segments ||
					!texture_images) {
					return unexpected(result::InvalidLoadOptions);
				}
			return {};
		}

		/// @brief Conversion to the C options.
		[[nodiscard]] constexpr operator const tpbrt_load_options_t&() const noexcept { return native; } // NOLINT
	};
} // namespace tpbrt

#endif // _TINYPBRT_LOAD_OPTIONS_HPP_
