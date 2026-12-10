#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_HPP_
#define _TINYPBRT_LOAD_OPTIONS_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/load_options.h>

#include <string_view>
#include <type_traits>

#include <tinypbrt/detail/cpp/assert.hpp>
#include <tinypbrt/detail/cpp/mstd.hpp>
#include <tinypbrt/detail/cpp/result.hpp>

namespace tpbrt {
	/**
	 * @defgroup load-options-cpp-public Load options
	 * @ingroup tinypbrt-cpp-public
	 */

	/**
	 * @copybrief tpbrt_load_option_flag_t
	 * @details Flags that contain other flags (ConvertSpectraToRgb, ConvertImagesToLinear, ApplyImageTextureParams) have
	 * their bits in their value, like in C.
	 * @ingroup load-options-cpp-public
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
		/// @copybrief TPBRT_LOAD_OPTION_FLAG_ALL
		All								  = TPBRT_LOAD_OPTION_FLAG_ALL,
	};

	/**
	 * @brief Converts load_option_flag enum value to string.
	 * @param flag Load option flag.
	 * @return String value of the flag.
	 * @ingroup load-options-cpp-public
	 */
	[[nodiscard]] constexpr std::string_view to_string(const load_option_flag flag) noexcept {
		using enum load_option_flag;
			switch (flag) {
			case None:								return "none";
			case ConvertBilinearMeshToTriangleMesh: return "convert_bilinear_mesh_to_triangle_mesh";
			case ConvertCurveToTriangleMesh:		return "convert_curve_to_triangle_mesh";
			case ConvertCylinderToTriangleMesh:		return "convert_cylinder_to_triangle_mesh";
			case ConvertDiskToTriangleMesh:			return "convert_disk_to_triangle_mesh";
			case ConvertSphereToTriangleMesh:		return "convert_sphere_to_triangle_mesh";
			case ApplyLoopSubdivision:				return "apply_loop_subdivision";
			case ApplyReverseOrientation:			return "apply_reverse_orientation";
			case FlattenInstances:					return "flatten_instances";
			case BakeTransforms:					return "bake_transforms";
			case IgnoreUnknownDirectives:			return "ignore_unknown_directives";
			case IgnoreUnknownParameters:			return "ignore_unknown_parameters";
			case ResolveFilePaths:					return "resolve_file_paths";
			case ResolveBuiltinSpectra:				return "resolve_builtin_spectra";
			case LoadWavelengthsFiles:				return "load_wavelengths_files";
			case ConvertSpectraToRgb:				return "convert_spectra_to_rgb";
			case ResolveBuiltinScattering:			return "resolve_builtin_scattering";
			case SkipMaterials:						return "skip_materials";
			case SkipTextures:						return "skip_textures";
			case SkipLights:						return "skip_lights";
			case SkipShapes:						return "skip_shapes";
			case SkipMedias:						return "skip_medias";
			case ConvertToRhs:						return "convert_to_rhs";
			case LoadImages:						return "load_images";
			case ConvertImagesToLinear:				return "convert_images_to_linear";
			case ApplyImageTextureParams:			return "apply_image_texture_params";
			case GenerateTextureImages:				return "generate_texture_images";
			case All:								return "all";
			default:								return "UNKNOWN";
			}
	}

	/**
	 * @brief Combination of load_option_flag values (mstd::flags: |, &, ^, ~ and contains()).
	 * @ingroup load-options-cpp-public
	 */
	using load_option_flags = mstd::flags<load_option_flag>;

	/**
	 * @brief Combines two flags.
	 * @param lhs First flag.
	 * @param rhs Second flag.
	 * @return Both flags.
	 * @ingroup load-options-cpp-public
	 */
	[[nodiscard]] constexpr load_option_flags operator|(const load_option_flag lhs, const load_option_flag rhs) noexcept {
		return load_option_flags(lhs) | rhs;
	}

	/**
	 * @copybrief tpbrt_supported_load_option_flags
	 * @return Flags this build of the library supports.
	 * @ingroup load-options-cpp-public
	 */
	[[nodiscard]] inline load_option_flags supported_load_option_flags() noexcept {
		return load_option_flags(tpbrt_supported_load_option_flags());
	}

	using texture_image_resolution_t = tpbrt_texture_image_resolution_t;

	/**
	 * @brief C++ wrapper for tpbrt_load_options_t: a value (not a view) initialized like TPBRT_LOAD_OPTIONS_INIT.
	 * @details It is a structural type, so it can also be a template argument of the load functions, which then check
	 * it at compile time (validate()). The setters assert valid values; every value 0 means the default value of C.
	 * @ingroup load-options-cpp-public
	 */
	struct load_options {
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

		/// @brief Returns allocator value.
		[[nodiscard]] constexpr const tpbrt_allocator_t* allocator() const noexcept { return native.allocator; }

		/// @brief Sets the allocator (nullptr for malloc, realloc and free).
		constexpr load_options& set_allocator(const tpbrt_allocator_t* const allocator) noexcept {
			native.allocator = allocator;
			return _checked();
		}

		/// @brief Returns texture_image_width value.
		[[nodiscard]] constexpr uint_t texture_image_width() const noexcept { return native.texture_image_width; }

		/// @brief Returns texture_image_height value.
		[[nodiscard]] constexpr uint_t texture_image_height() const noexcept { return native.texture_image_height; }

		/// @brief Sets the resolution of the images of procedural textures (at most TPBRT_TEXTURE_IMAGE_MAX_SIZE).
		constexpr load_options& set_texture_image_size(const uint_t width, const uint_t height) noexcept {
			native.texture_image_width	= width;
			native.texture_image_height = height;
			return _checked();
		}

		/// @brief Returns texture_image_resolution value.
		[[nodiscard]] constexpr texture_image_resolution_t texture_image_resolution() const noexcept {
			return native.texture_image_resolution;
		}

		/// @brief Returns texture_image_user_data value.
		[[nodiscard]] constexpr void* texture_image_user_data() const noexcept { return native.texture_image_user_data; }

		/// @brief Sets the callback choosing the resolution of every texture image and its user data.
		constexpr load_options& set_texture_image_resolution(const texture_image_resolution_t callback,
		  void* const user_data) noexcept {
			native.texture_image_resolution = callback;
			native.texture_image_user_data	= user_data;
			return *this;
		}

		/**
		 * @brief Checks the options like tpbrt_scene_load_from_file_ex does (except flags of features left out of the
		 * build, see supported_load_option_flags(), and an allocator in a constant expression).
		 * @return result::Success or result::InvalidLoadOptions.
		 */
		[[nodiscard]] constexpr result validate() const noexcept {
			const auto at_least		 = [](const uint_t segments, const uint_t min) { return segments == 0u || segments >= min; };
			const bool_t known_flags = (native.flags & ~static_cast<load_option_flags_t>(load_option_flag::All)) == 0u;
			const bool_t segments =
			  at_least(native.curve_segments, MinCurveSegments) && at_least(native.curve_width_segments, MinCurveSegments) &&
			  at_least(native.cylinder_u_segments, MinAroundSegments) && at_least(native.cylinder_v_segments, MinAlongSegments) &&
			  at_least(native.disk_u_segments, MinAroundSegments) && at_least(native.disk_v_segments, MinAlongSegments) &&
			  at_least(native.sphere_u_segments, MinAroundSegments) && at_least(native.sphere_v_segments, MinSphereVSegments);
			const bool_t texture_images = native.texture_image_width <= TPBRT_TEXTURE_IMAGE_MAX_SIZE &&
										  native.texture_image_height <= TPBRT_TEXTURE_IMAGE_MAX_SIZE;
			// not in a const local: clang would see its initializer as manifestly constant-evaluated
			const auto allocator		= [this] {
				return std::is_constant_evaluated() || native.allocator == nullptr ||
					   (native.allocator->allocate != nullptr && native.allocator->deallocate != nullptr);
			};
			return native.size == sizeof(tpbrt_load_options_t) && known_flags && allocator() && segments && texture_images ?
					 result::Success :
					 result::InvalidLoadOptions;
		}

		/// @brief Conversion to the C options.
		[[nodiscard]] constexpr operator const tpbrt_load_options_t&() const noexcept { return native; } // NOLINT

	private:
		/// @brief Asserts valid options after a setter.
		constexpr load_options& _checked() noexcept {
			TPBRT_ASSERT(validate() == result::Success, "invalid load options (see tpbrt::load_options::validate)");
			return *this;
		}
	};
} // namespace tpbrt

#endif // _TINYPBRT_LOAD_OPTIONS_HPP_
