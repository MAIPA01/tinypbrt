/*
 * tinypbrt - pbrt-v4 scene loader in C11 with a header-only C++20 wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/tinypbrt/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */
#pragma once
#ifndef _TINYPBRT_SCENE_HPP_
#define _TINYPBRT_SCENE_HPP_

#include <tinypbrt/detail/cpp/fwd.hpp>

#include <tinypbrt/detail/scene.h>

#include <tinypbrt/detail/cpp/accelerator.hpp>
#include <tinypbrt/detail/cpp/camera.hpp>
#include <tinypbrt/detail/cpp/common.hpp>
#include <tinypbrt/detail/cpp/exceptions.hpp>
#include <tinypbrt/detail/cpp/extension.hpp>
#include <tinypbrt/detail/cpp/film.hpp>
#include <tinypbrt/detail/cpp/filter.hpp>
#include <tinypbrt/detail/cpp/image.hpp>
#include <tinypbrt/detail/cpp/integrator.hpp>
#include <tinypbrt/detail/cpp/light.hpp>
#include <tinypbrt/detail/cpp/load_options.hpp>
#include <tinypbrt/detail/cpp/material.hpp>
#include <tinypbrt/detail/cpp/media.hpp>
#include <tinypbrt/detail/cpp/object.hpp>
#include <tinypbrt/detail/cpp/object_instance.hpp>
#include <tinypbrt/detail/cpp/options.hpp>
#include <tinypbrt/detail/cpp/result.hpp>
#include <tinypbrt/detail/cpp/sampler.hpp>
#include <tinypbrt/detail/cpp/shape.hpp>
#include <tinypbrt/detail/cpp/texture.hpp>
#include <tinypbrt/detail/cpp/transform.hpp>

#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <utility>

namespace tpbrt {
	/**
	 * @defgroup tinypbrt_cpp_scene Scene
	 * @brief Scene of the C++ wrapper (<tinypbrt/detail/cpp/scene.hpp>).
	 * @ingroup tinypbrt_cpp
	 */

	/**
	 * @brief C++ wrapper for tpbrt_scene_t (a non owning view, e.g. for a scene loaded with the C API).
	 * @details Every value returned from it is a view into the scene memory as well, so it is valid as long as the
	 * scene is alive. To load and own a scene use tpbrt::scene.
	 * @ingroup tinypbrt_cpp_scene
	 */
	struct scene_view : detail::wrapper<scene_view, tpbrt_scene_t> {
		/// @brief Default wrapper constructor.
		using wrapper::wrapper;

		/// @brief Returns options value.
		[[nodiscard]] constexpr tpbrt::options options() const noexcept { return _native->options; }

		/// @brief Returns camera value.
		[[nodiscard]] constexpr tpbrt::camera camera() const noexcept { return _native->camera; }

		/// @brief Returns film value.
		[[nodiscard]] constexpr tpbrt::film film() const noexcept { return _native->film; }

		/// @brief Returns integrator value.
		[[nodiscard]] constexpr tpbrt::integrator integrator() const noexcept { return _native->integrator; }

		/// @brief Returns accelerator value.
		[[nodiscard]] constexpr tpbrt::accelerator accelerator() const noexcept { return _native->accelerator; }

		/// @brief Returns sampler value.
		[[nodiscard]] constexpr tpbrt::sampler sampler() const noexcept { return _native->sampler; }

		/// @brief Returns start_time value.
		[[nodiscard]] constexpr float_t start_time() const noexcept { return _native->start_time; }

		/// @brief Returns filter value.
		[[nodiscard]] constexpr tpbrt::filter filter() const noexcept { return _native->filter; }

		/// @brief Returns end_time value.
		[[nodiscard]] constexpr float_t end_time() const noexcept { return _native->end_time; }

		/// @brief Returns textures value.
		[[nodiscard]] constexpr tpbrt::textures_list textures() const noexcept { return _native->textures; }

		/// @brief Returns materials value.
		[[nodiscard]] constexpr tpbrt::materials_list materials() const noexcept { return _native->materials; }

		/// @brief Returns medias value.
		[[nodiscard]] constexpr tpbrt::medias_list medias() const noexcept { return _native->medias; }

		/// @brief Returns lights value.
		[[nodiscard]] constexpr tpbrt::lights_list lights() const noexcept { return _native->lights; }

		/// @brief Returns shapes value.
		[[nodiscard]] constexpr tpbrt::shapes_list shapes() const noexcept { return _native->shapes; }

		/// @brief Returns objects value.
		[[nodiscard]] constexpr tpbrt::objects_list objects() const noexcept { return _native->objects; }

		/// @brief Returns instances value.
		[[nodiscard]] constexpr tpbrt::objects_instances_list instances() const noexcept { return _native->instances; }

		/// @brief Returns transforms value.
		[[nodiscard]] constexpr tpbrt::transforms_list transforms() const noexcept { return _native->transforms; }

		/**
		 * @brief Returns the extension of the given type.
		 * @param type Extension type.
		 * @return Header of the extension or std::nullopt when the scene has none of that type.
		 */
		[[nodiscard]] std::optional<scene_extension> find_extension(const scene_extension_type type) const noexcept {
			const tpbrt_scene_extension_t* const found =
			  tpbrt_scene_find_extension(_native, static_cast<tpbrt_scene_extension_type_t>(type));
				if (found == nullptr) { return std::nullopt; }
			return scene_extension(*found);
		}

		/**
		 * @brief Returns the extension with the given wrapper (e.g. find_extension<scene_images>()).
		 * @tparam Extension Wrapper of the extension (scene_images or scene_texture_images).
		 * @return Extension or std::nullopt when the scene has none of that type.
		 */
		template<class Extension>
		requires requires { Extension::Type; }
		[[nodiscard]] std::optional<Extension> find_extension() const noexcept {
			const tpbrt_scene_extension_t* const found =
			  tpbrt_scene_find_extension(_native, static_cast<tpbrt_scene_extension_type_t>(Extension::Type));
				if (found == nullptr) { return std::nullopt; }
			// the header is the first member of every extension
			const auto* const extension = reinterpret_cast< // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)
			  const Extension::native_type*
			>(found);
			return Extension(*extension, *_native);
		}

		/**
		 * @brief Returns the extension of the given type with its wrapper (e.g. find_extension<scene_extension_type::Images>()).
		 * @tparam Type Extension type.
		 * @return Extension or std::nullopt when the scene has none of that type.
		 */
		template<scene_extension_type Type>
		[[nodiscard]] std::optional<scene_extension_t<Type>> find_extension() const noexcept {
			return find_extension<scene_extension_t<Type>>();
		}

		/**
		 * @brief Returns the images of the scene (find_extension<scene_images>()).
		 * @return Images or std::nullopt when the scene was loaded without TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES.
		 */
		[[nodiscard]] std::optional<scene_images> images() const noexcept { return find_extension<scene_images>(); }

		/**
		 * @brief Returns the texture images of the scene (find_extension<scene_texture_images>()).
		 * @return Texture images or std::nullopt when the scene was loaded without
		 * TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS and TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES.
		 */
		[[nodiscard]] std::optional<scene_texture_images> texture_images() const noexcept {
			return find_extension<scene_texture_images>();
		}

		/// @brief Conversion to tuple.
		[[nodiscard]] constexpr auto reflect() const noexcept {
			return std::make_tuple(options(), camera(), film(), integrator(), accelerator(), sampler(), start_time(), filter(),
			  end_time(), textures(), materials(), medias(), lights(), shapes(), objects(), instances(), transforms());
		}
	};

	/**
	 * @brief Scene loaded from a pbrt-v4 file or string, owning all its memory (move only, freed in the destructor).
	 * @details All accessors from tpbrt::scene_view return views into the scene memory: they stay valid while the scene
	 * lives, also after the scene object is moved (the C scene lives on the heap and does not move). A moved-from scene
	 * has no elements.
	 *
	 * The load functions return the errors of the C library as tpbrt::result. Exceptions of the C++ standard library, of a
	 * standard allocator and of callbacks in the options are not changed into a result: the load functions throw them.
	 * @ingroup tinypbrt_cpp_scene
	 */
	class scene : public scene_view {
		/// @brief Deleter calling tpbrt_scene_free.
		struct deleter {
			/// @brief Frees all scene resources and the scene itself.
			void operator()(tpbrt_scene_t* const c_scene) const noexcept {
				tpbrt_scene_free(c_scene);
				delete c_scene; // NOLINT(cppcoreguidelines-owning-memory)
			}
		};

		/// @brief Scene without elements seen after a move.
		static constexpr tpbrt_scene_t _MovedFrom {};

		/// @brief Owned C scene.
		std::unique_ptr<tpbrt_scene_t, deleter> _owned;

		/// @brief Takes ownership of a loaded C scene.
		explicit scene(std::unique_ptr<tpbrt_scene_t, deleter> owned) noexcept : scene_view(*owned), _owned(std::move(owned)) {}

		/// @brief Loads scene with given C loader (called with the C options and the output scene).
		template<class Loader>
		[[nodiscard]] static expected<scene> _load(const load_options& options, const Loader& loader) {
			tpbrt_assert(options.validate() == result::Success, "invalid load options (see tpbrt::load_options::validate)");
			auto owned = std::unique_ptr<tpbrt_scene_t, deleter>(new tpbrt_scene_t {}); // NOLINT
			const detail::pending_exception pending;
			const auto res = static_cast<result>(loader(&options.native, owned.get()));
				// on error the C loader already freed everything it allocated, only the struct itself is left
				if (res != result::Success) { delete owned.release(); } // NOLINT(cppcoreguidelines-owning-memory)
			pending.rethrow();
				if (res != result::Success) { return res; }
			return scene(std::move(owned));
		}

	public:
		/// @brief Moves scene (views created from other stay valid, they point to the same heap memory), other is left empty.
		scene(scene&& other) noexcept : scene_view(*std::exchange(other._native, &_MovedFrom)), _owned(std::move(other._owned)) {}

		/// @brief Moves scene (the scene held before is freed), other is left empty.
		scene& operator=(scene&& other) noexcept {
			_owned	= std::move(other._owned);
			_native = std::exchange(other._native, &_MovedFrom); // a scene moved to itself keeps its data
			return *this;
		}

		/// @brief Scene owns C memory, so it cannot be copied.
		scene(const scene&)			   = delete;

		/// @brief Scene owns C memory, so it cannot be copied.
		scene& operator=(const scene&) = delete;

		/// @brief Frees the scene.
		~scene()					   = default;

		/**
		 * @brief Loads scene from given file.
		 * @param filepath Path to scene file.
		 * @param options Load options (asserted with load_options::validate()).
		 * @return Result with error code or with scene.
		 */
		[[nodiscard]] static expected<scene> load_from_file(const std::string& filepath, const load_options& options = {}) {
			return _load(options, [&](const tpbrt_load_options_t* const native, tpbrt_scene_t* const out) {
				return tpbrt_scene_load_from_file_ex(filepath.c_str(), native, out);
			});
		}

		/**
		 * @brief Loads scene from given file with load options checked at compile time.
		 * @tparam Options Load options (load_options::validate() must give result::Success).
		 * @param filepath Path to scene file.
		 * @return Result with error code or with scene.
		 */
		template<load_options Options>
		[[nodiscard]] static expected<scene> load_from_file(const std::string& filepath) {
			static_assert(Options.validate() == result::Success, "invalid load options (see tpbrt::load_options::validate)");
			return load_from_file(filepath, Options);
		}

		/**
		 * @brief Loads scene from memory (null-terminated string).
		 * @param data Scene text (must end with '\0').
		 * @param working_directory Directory used to resolve Include / Import and other relative paths.
		 * @param options Load options (asserted with load_options::validate()).
		 * @return Result with error code or with scene.
		 */
		[[nodiscard]] static expected<scene> load_from_memory(const char_t* const data,
		  const std::string& working_directory = ".", const load_options& options = {}) {
				if (data == nullptr) { return result::InvalidPointer; }
			return _load(options, [&](const tpbrt_load_options_t* const native, tpbrt_scene_t* const out) {
				return tpbrt_scene_load_from_memory_ex(data, working_directory.c_str(), native, out);
			});
		}

		/**
		 * @brief Loads scene from memory (std::string is always null-terminated, so it is passed without a copy).
		 * @param data Scene text.
		 * @param working_directory Directory used to resolve Include / Import and other relative paths.
		 * @param options Load options (asserted with load_options::validate()).
		 * @return Result with error code or with scene.
		 */
		[[nodiscard]] static expected<scene> load_from_memory(const std::string& data, const std::string& working_directory = ".",
		  const load_options& options = {}) {
			return load_from_memory(data.c_str(), working_directory, options);
		}

		/**
		 * @brief Loads scene from memory with load options checked at compile time.
		 * @tparam Options Load options (load_options::validate() must give result::Success).
		 * @param data Scene text (std::string or a null-terminated string).
		 * @param working_directory Directory used to resolve Include / Import and other relative paths.
		 * @return Result with error code or with scene.
		 */
		template<load_options Options, class Data>
		requires std::is_convertible_v<const Data&, const std::string&> || std::is_convertible_v<const Data&, const char_t*>
		[[nodiscard]] static expected<scene> load_from_memory(const Data& data, const std::string& working_directory = ".") {
			static_assert(Options.validate() == result::Success, "invalid load options (see tpbrt::load_options::validate)");
			return load_from_memory(data, working_directory, Options);
		}
	};

	/**
	 * @brief Loads scene from given file (scene::load_from_file).
	 * @param filepath Path to scene file.
	 * @param options Load options (asserted with load_options::validate()).
	 * @return Result with error code or with scene.
	 * @ingroup tinypbrt_cpp_scene
	 */
	[[nodiscard]] inline expected<scene> load_scene_from_file(const std::string& filepath, const load_options& options = {}) {
		return scene::load_from_file(filepath, options);
	}

	/**
	 * @brief Loads scene from given file with load options checked at compile time (scene::load_from_file).
	 * @tparam Options Load options (load_options::validate() must give result::Success).
	 * @param filepath Path to scene file.
	 * @return Result with error code or with scene.
	 * @ingroup tinypbrt_cpp_scene
	 */
	template<load_options Options>
	[[nodiscard]] expected<scene> load_scene_from_file(const std::string& filepath) {
		return scene::load_from_file<Options>(filepath);
	}

	/**
	 * @brief Loads scene from memory (scene::load_from_memory).
	 * @param data Scene text (std::string or a null-terminated string).
	 * @param working_directory Directory used to resolve Include / Import and other relative paths.
	 * @param options Load options (asserted with load_options::validate()).
	 * @return Result with error code or with scene.
	 * @ingroup tinypbrt_cpp_scene
	 */
	template<class Data>
	requires std::is_convertible_v<const Data&, const std::string&> || std::is_convertible_v<const Data&, const char_t*>
	[[nodiscard]] expected<scene> load_scene_from_memory(const Data& data, const std::string& working_directory = ".",
	  const load_options& options = {}) {
		return scene::load_from_memory(data, working_directory, options);
	}

	/**
	 * @brief Loads scene from memory with load options checked at compile time (scene::load_from_memory).
	 * @tparam Options Load options (load_options::validate() must give result::Success).
	 * @param data Scene text (std::string or a null-terminated string).
	 * @param working_directory Directory used to resolve Include / Import and other relative paths.
	 * @return Result with error code or with scene.
	 * @ingroup tinypbrt_cpp_scene
	 */
	template<load_options Options, class Data>
	requires std::is_convertible_v<const Data&, const std::string&> || std::is_convertible_v<const Data&, const char_t*>
	[[nodiscard]] expected<scene> load_scene_from_memory(const Data& data, const std::string& working_directory = ".") {
		return scene::load_from_memory<Options>(data, working_directory);
	}
} // namespace tpbrt
#endif // _TINYPBRT_SCENE_HPP_
