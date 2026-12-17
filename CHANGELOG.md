# Changelog

Every release has a `## X.Y.Z` section here: pushing the tag `vX.Y.Z` publishes a GitHub release with that section as
its description (`.github/workflows/release.yml`).

## 2.1.0

### Added

- Version macros in `tinypbrt/detail/version.h` (included by every header): `TPBRT_VERSION_MAJOR`, `TPBRT_VERSION_MINOR`,
  `TPBRT_VERSION_PATCH`, `TPBRT_VERSION_STRING` / `TPBRT_VERSION` (`"x.y.z"`) and `TPBRT_VERSION_INT`
  (`x * 10000 + y * 100 + z`, e.g. `#if TPBRT_VERSION_INT >= 20100`), in C and C++.
- `tools/update_version.py vX.Y.Z`: sets the version in every place that holds it (`project()`, the version macros,
  README, `examples/cpm_project`) and adds its section to this file.

### Changed

- The C++ wrapper requires [mstd](https://github.com/MAIPA01/mstd) 2.1.2 (fixes of `mstd::event_handler`, the module
  interface units of mstd are installed to `include/mstd/modules`).

## 2.0.1

### Fixed

- The C++ wrapper requires [mstd](https://github.com/MAIPA01/mstd) 2.1.1: mstd 2.1.0 included its `cmake/third_party.cmake`
  by name, so a project with a module of the same name in `CMAKE_MODULE_PATH` replaced it and tinypbrt (with the C++
  wrapper) did not configure as its subproject.
- CMake helpers of tinypbrt no longer share names with the helpers of the project that includes tinypbrt: the include
  guards are `include_guard(GLOBAL)` and the functions, global properties, cache variables and targets start with
  `tinypbrt` (`tinypbrt_enable_clang_tidy`, `tinypbrt_setup_coverage_report`, `tinypbrt_clang_tidy_<target>`,
  `TINYPBRT_CLANG_TIDY_EXE`, ...). Before, a parent project with a helper of the same name (e.g. its own
  `coverage_report.cmake`) stopped the configuration of tinypbrt or had its functions replaced by tinypbrt's.

### Changed

- A GitHub release is named after its tag (`vX.Y.Z`).

## 2.0.0

The API changed in many places (`tpbrt_error_t` → `tpbrt_result_t`, the C++ wrapper), so the major version was
increased.

### Breaking changes

- `tinypbrt/detail/error.h` is `tinypbrt/detail/result.h`: `tpbrt_error_t` → `tpbrt_result_t`, `tpbrt_get_result_message`.
- C++ wrapper: `tpbrt::result<T>` → `tpbrt::expected<T>`; every handle is `tpbrt::handle<T>` with `idx()` and `is_valid()`
  (instead of `material_idx()`, ...); `texture_noise_params` became `texture_fbm_params`, `texture_wrinkled_params`
  and `texture_windy_params`; `tpbrt::byte_t` is `std::byte`; `operator==` returns `bool`.
- C++ wrapper requires [mstd](https://github.com/MAIPA01/mstd) 2.1.0 (with {fmt} 12.1.0): downloaded by CMake and installed
  with tinypbrt, or an installed one (`TINYPBRT_MSTD_EXTERNAL`); an installed tinypbrt finds it with
  `find_dependency(mstd)`.

### Added

- Load options (`tpbrt_load_options_t`, `tpbrt_scene_load_from_file_ex`, `tpbrt_scene_load_from_memory_ex`):
  conversion of bilinear meshes, curves, cylinders, disks and spheres to triangle meshes, loop subdivision, right-handed
  scenes, flattened instances, baked transforms, reverse orientation, spectra to RGB, builtin spectra and scattering,
  resolved file paths, wavelengths files, skipping of shapes, lights, materials, textures and media, ignoring of unknown
  directives and parameters.
- Image loading (`TINYPBRT_ENABLE_LOAD_IMAGES`, stb_image and tinyexr, PFM) and texture images: image maps with their
  parameters applied and procedural textures rendered with the formulas of pbrt-v4 (scene extensions
  `tpbrt_scene_find_extension`).
- Custom allocator of a scene (`tpbrt_allocator_t` in `tinypbrt/detail/allocator.h`), thread safe.
- C++ wrapper: `tpbrt::load_options` (also as a template argument checked at compile time), `tpbrt::allocator` (from a C
  allocator or any standard allocator, `reallocate` when the allocator has one), callbacks of texture image resolution
  (`std::optional<mstd::uvec2>`), `find_extension<...>()`, `tpbrt::scene_images`, `tpbrt::scene_texture_images`,
  `tpbrt::array` over a pointer and a count or owning its elements, asserts (`tpbrt_assert`,
  `TINYPBRT_DISABLE_ASSERT_ON_RELEASE`).
- C++23 (detected automatically, the API is the same) and the C++20 module `import tinypbrt;`
  (`TINYPBRT_BUILD_MODULES` or `find_package(tinypbrt_cpp COMPONENTS modules)`, `tinypbrt::modules`).
- GitHub Actions: CI on GCC, Clang, Apple Clang, MSVC and clang-cl in C++20 and C++23, modules, installation, clang-tidy
  23, clang-format 23, sanitizers, benchmarks; releases with packages for Linux, Windows and macOS (the C library, the
  headers and the interface of the module) for every `vX.Y.Z` tag.
