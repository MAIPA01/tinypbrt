#pragma once
#ifndef _TINYPBRT_LOAD_OPTIONS_HPP_
#define _TINYPBRT_LOAD_OPTIONS_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/load_options.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>

#include <tinypbrt/detail/cpp/assert.hpp>
#include <tinypbrt/detail/cpp/mstd.hpp>
#include <tinypbrt/detail/cpp/result.hpp>
#include <tinypbrt/detail/cpp/texture.hpp>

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

	namespace detail {
		/// @brief Type without state (e.g. a lambda without captures or std::allocator): a new object behaves the same.
		template<class T> concept stateless = std::is_empty_v<T> && std::is_default_constructible_v<T>;

		/// @brief Allocator that can resize a block: pointer reallocate(pointer ptr, size_type old_count, size_type new_count).
		template<class Allocator>
		concept reallocating_allocator = requires (Allocator& allocator, std::allocator_traits<Allocator>::pointer ptr,
		  std::allocator_traits<Allocator>::size_type count) {
			{
				allocator.reallocate(ptr, count, count)
			} -> std::convertible_to<typename std::allocator_traits<Allocator>::pointer>;
		};
	} // namespace detail

	/**
	 * @brief Callback choosing the resolution of the image of a texture (see tpbrt_texture_image_resolution_t):
	 * std::optional<mstd::uvec2>(texture texture, textures_list textures, mstd::uvec2 size). size (width(), height()) is
	 * the resolution chosen by the rules of the options, std::nullopt (or a width or height not greater than 0) means no
	 * image. textures are all textures of the scene, the inputs of a texture have smaller indices.
	 * @ingroup load-options-cpp-public
	 */
	template<class Callback>
	concept texture_image_resolution_callback =
	  std::is_object_v<Callback> &&
	  std::is_invocable_r_v<std::optional<mstd::uvec2>, Callback&, texture, textures_list, mstd::uvec2>;

	/**
	 * @brief Adapter of a standard allocator (std::allocator, std::pmr::polymorphic_allocator or any type supported by
	 * std::allocator_traits) to tpbrt_allocator_t, see load_options::set_allocator().
	 * @details Blocks are allocated as arrays of std::max_align_t, so they are aligned like malloc. An allocator without
	 * state (e.g. std::allocator) is created in every call; an allocator with state is used by reference and has to live
	 * until the scene is freed (destructor of tpbrt::scene). The adapter is copied into the scene, so it has to live only
	 * until the loading ends. An exception of the allocator is a failed allocation (result::OutOfMemory).
	 *
	 * Standard allocators cannot resize a block, so the library allocates a new one and copies the data. An allocator with
	 * a method pointer reallocate(pointer ptr, size_type old_count, size_type new_count) (like allocate and deallocate)
	 * is used for it instead: it returns the resized block with the first min(old_count, new_count) elements, or throws
	 * (or returns a null pointer) and keeps the old block.
	 * @tparam Allocator Standard allocator of any value type (it is rebound to std::max_align_t).
	 * @ingroup load-options-cpp-public
	 */
	template<class Allocator>
	class allocator {
	public:
		/// @brief Adapted allocator type.
		using allocator_type = Allocator;

		/// @brief Adapter of an allocator without state.
		constexpr allocator() noexcept requires detail::stateless<Allocator>
			: _native {
				  .allocate	  = &_allocate,
				  .reallocate = _reallocate_function(),
				  .deallocate = &_deallocate,
				  .user_data  = nullptr,
			  } {}

		/// @brief Adapter of an allocator that has to live until the scene is freed.
		constexpr explicit allocator(Allocator& allocator) noexcept
			: _native {
				  .allocate	  = &_allocate,
				  .reallocate = _reallocate_function(),
				  .deallocate = &_deallocate,
				  .user_data  = std::addressof(allocator),
			  } {}

		/// @brief A temporary allocator would not live until the scene is freed.
		allocator(Allocator&&) = delete;

		/// @brief Returns the C allocator.
		[[nodiscard]] constexpr const tpbrt_allocator_t& native() const noexcept { return _native; }

	private:
		/// @brief Traits of the allocator of the blocks.
		using block_traits = typename std::allocator_traits<Allocator>::template rebind_traits<std::max_align_t>;

		/// @brief Pointer to a block from a pointer of the C library.
		[[nodiscard]] static constexpr block_traits::pointer _pointer(void* const ptr) noexcept {
			return std::pointer_traits<typename block_traits::pointer>::pointer_to(*static_cast<std::max_align_t*>(ptr));
		}

		/// @brief Returns the allocator of the blocks.
		[[nodiscard]] static constexpr block_traits::allocator_type _get(void* const user_data) noexcept {
				if constexpr (detail::stateless<Allocator>) { return typename block_traits::allocator_type(Allocator {}); }
				else { return typename block_traits::allocator_type(*static_cast<Allocator*>(user_data)); }
		}

		/// @brief Returns the number of blocks of size bytes (at least 1).
		[[nodiscard]] static constexpr size_t _blocks(const size_t size) noexcept {
			return std::max<size_t>(1u, (size + sizeof(std::max_align_t) - 1u) / sizeof(std::max_align_t));
		}

		/// @brief tpbrt_allocator_t::allocate.
		[[nodiscard]] static void* _allocate(void* const user_data, const tpbrt_size_t size) noexcept {
				try {
					auto blocks = _get(user_data);
					return std::to_address(block_traits::allocate(blocks, _blocks(size)));
				}
				catch (...) {
					return nullptr;
				}
		}

		/// @brief tpbrt_allocator_t::reallocate (only for an allocator with reallocate).
		[[nodiscard]] static void* _reallocate(void* const user_data, void* const ptr, const tpbrt_size_t old_size,
		  const tpbrt_size_t new_size) noexcept {
				try {
					auto blocks = _get(user_data);
					return std::to_address(blocks.reallocate(_pointer(ptr), _blocks(old_size), _blocks(new_size)));
				}
				catch (...) {
					return nullptr;
				}
		}

		/// @brief Returns tpbrt_allocator_t::reallocate: _reallocate for an allocator with reallocate, nullptr otherwise.
		[[nodiscard]] static constexpr decltype(tpbrt_allocator_t::reallocate) _reallocate_function() noexcept {
				if constexpr (detail::reallocating_allocator<typename block_traits::allocator_type>) { return &_reallocate; }
				else { return nullptr; }
		}

		/// @brief tpbrt_allocator_t::deallocate.
		static void _deallocate(void* const user_data, void* const ptr, const tpbrt_size_t size) noexcept {
			auto blocks = _get(user_data);
			block_traits::deallocate(blocks, _pointer(ptr), _blocks(size));
		}

		/// @brief C allocator.
		tpbrt_allocator_t _native;
	};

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
		[[nodiscard]] constexpr bool has(const load_option_flags flags) const noexcept { return this->flags().contains(flags); }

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

		/// @brief Sets the allocator (nullptr for malloc, realloc and free), it has to live until the loading ends.
		constexpr load_options& set_allocator(const tpbrt_allocator_t* const allocator) noexcept {
			native.allocator = allocator;
			return _checked();
		}

		/// @brief Sets the adapter of a standard allocator, it has to live until the loading ends.
		template<class Allocator>
		constexpr load_options& set_allocator(const tpbrt::allocator<Allocator>& allocator) noexcept {
			return set_allocator(&allocator.native());
		}

		/// @brief A temporary adapter would not live until the loading ends.
		template<class Allocator>
		load_options& set_allocator(const tpbrt::allocator<Allocator>&&) = delete;

		/// @brief Returns the resolution (width(), height()) of the images of procedural textures (0 = the default of C).
		[[nodiscard]] constexpr mstd::uvec2 texture_image_size() const noexcept {
			return { native.texture_image_width, native.texture_image_height };
		}

		/// @brief Sets the resolution of the images of procedural textures (from 0 to TPBRT_TEXTURE_IMAGE_MAX_SIZE).
		constexpr load_options& set_texture_image_size(const mstd::uvec2& size) noexcept {
			// a negative size becomes a value greater than TPBRT_TEXTURE_IMAGE_MAX_SIZE, which validate() rejects
			native.texture_image_width	= static_cast<uint_t>(size.width());
			native.texture_image_height = static_cast<uint_t>(size.height());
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
		load_options& set_texture_image_resolution(Callback&&) = delete;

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
			return native.size == sizeof(tpbrt_load_options_t) && known_flags && _valid_allocator() && segments &&
					   texture_images ?
					 result::Success :
					 result::InvalidLoadOptions;
		}

		/// @brief Conversion to the C options.
		[[nodiscard]] constexpr operator const tpbrt_load_options_t&() const noexcept { return native; } // NOLINT

	private:
		/// @brief Checks the allocator (only at run time: its functions are not known in a constant expression).
		[[nodiscard]] constexpr bool_t _valid_allocator() const noexcept {
#if TPBRT_HAS_IF_CONSTEVAL
				if consteval { return true; }
#else
				if (std::is_constant_evaluated()) { return true; }
#endif
			return native.allocator == nullptr ||
				   (native.allocator->allocate != nullptr && native.allocator->deallocate != nullptr);
		}

		/// @brief tpbrt_texture_image_resolution_t calling the C++ callback.
		template<class Callback>
		static tpbrt_bool_t _texture_image_resolution(void* const user_data, const tpbrt_textures_list_t* const textures,
		  const tpbrt_size_t texture_idx, tpbrt_uint_t* const width, tpbrt_uint_t* const height) noexcept {
			const textures_list list(*textures);
			const mstd::uvec2 size(*width, *height);
			std::optional<mstd::uvec2> chosen;
				if constexpr (detail::stateless<Callback>) {
					Callback callback {};
					chosen = std::invoke(callback, list[texture_idx], list, size);
				}
				else { chosen = std::invoke(*static_cast<Callback*>(user_data), list[texture_idx], list, size); }
				if (!chosen || chosen->width() <= 0 || chosen->height() <= 0) { return TPBRT_FALSE; }
			*width	= chosen->width();
			*height = chosen->height();
			return TPBRT_TRUE;
		}

		/// @brief Asserts valid options after a setter.
		constexpr load_options& _checked() noexcept {
			tpbrt_assert(validate() == result::Success, "invalid load options (see tpbrt::load_options::validate)");
			return *this;
		}
	};
} // namespace tpbrt

#endif // _TINYPBRT_LOAD_OPTIONS_HPP_
