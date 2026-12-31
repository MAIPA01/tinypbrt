# Changelog

Every release has a `## X.Y.Z` section here: pushing the tag `vX.Y.Z` publishes a GitHub release with that section as
its description (`.github/workflows/release.yml`).

## 3.0.0

The enums, the CMake options and the C++ wrapper follow the standard of the libraries of MAIPA01 (like mstd 3.3.1), so
the major version was increased.

### Breaking changes

- Enums of the C API: `TPBRT_<ENUM>_MAX_NUM` is the highest value, not the number of values (e.g.
  `TPBRT_CAMERA_TYPE_MAX_NUM == TPBRT_CAMERA_TYPE_SPHERICAL`), and every enum has `TPBRT_<ENUM>_MIN_NUM`, its lowest
  value; `tpbrt_shape_curve_degree_t` got both. Arrays indexed by a value need `[TPBRT_<ENUM>_MAX_NUM + 1]` and loops
  `<= TPBRT_<ENUM>_MAX_NUM`.
- Enums of the C++ wrapper: `MaxNum` is the highest value and `MinNum` the lowest one (they have no name of their own,
  `to_string(MaxNum)` gives the name of the highest value, not `"maxnum"`). Use `mstd::enum_range<E>` and
  `mstd::enum_size<E>()` for loops.
- `tpbrt::to_string(tpbrt::result)` gives the name of the value (`constexpr std::string_view`, e.g. `"NotFound"`) like for
  every other enum; the message is `tpbrt::get_result_message(tpbrt::result)`.
- `tpbrt::to_string` of the enums which are not read from a name in a scene file gives the name of the C++ value:
  `load_option_flag`, `scene_extension_type`, `image_format`, `image_channels` (e.g. `"ConvertToRhs"`, before it was
  `"convert_to_rhs"`) and the enums which tell which field is used: `spectrum_type`, `texture_handle_value_type`,
  `camera_realistic_aperture_type`, `material_bump_map_type`, `material_conductor_value_type`,
  `material_subsurface_scattering_value`, `media_scattering_value` (e.g. `"TextureIdx"`, before it was `"textureidx"`). The
  other enums keep the names used in scene files (e.g. `"trianglemesh"`).
- `tpbrt::expected<T>` is `mstd::expected<T, tpbrt::result>` (the interface of `std::expected`):

  | Before                                        | Now                                                              |
  |-----------------------------------------------|------------------------------------------------------------------|
  | `r.get_error()`                               | `r.error()`, `r.error_or(tpbrt::result::Success)` without a check |
  | `r.get_value()` (`std::bad_variant_access`)   | `r.value()` (a failed assert, nothing is thrown)                 |
  | `return tpbrt::result::NotFound;`             | `return tpbrt::unexpected(tpbrt::result::NotFound);`             |
  | `r.visit(...)`, `r.to_variant()`              | `if (r)`, `r.transform(...)`, `r.and_then(...)`, `r.or_else(...)` |

- `tpbrt::load_options::validate()` returns `tpbrt::expected<void>` (was `tpbrt::result`): `options.validate().has_value()`.
- An exception of a standard allocator is thrown again by the load functions, `tpbrt::allocator::allocate()` and
  `reallocate()` (they are not `noexcept` anymore), before it was `tpbrt::result::OutOfMemory`; now this code is only the
  error `TPBRT_ERROR_OUT_OF_MEMORY` of the C library.
- `tpbrt::result` and `tpbrt::scene_extension_type` have the underlying type of their C enums (were `tpbrt::uchar_t` and
  `tpbrt::uint_t`), so a code of a newer library is not cut to 8 bits.
- The macros `TPBRT_CPLUSPLUS`, `TPBRT_HAS_CXX23` and `TPBRT_HAS_IF_CONSTEVAL` of `tinypbrt/detail/cpp/config.hpp` are
  internal: `_TPBRT_CPLUSPLUS`, `_TPBRT_HAS_CXX20`, `_TPBRT_HAS_CXX23` and `_TPBRT_HAS_CXX26` (`TPBRT_HAS_IF_CONSTEVAL` is
  removed).
- CMake:
  - `cmake_minimum_required(VERSION 3.23...4.1)` (3.30 before);
  - `TINYPBRT_BUILD_BENCHMARK` → `TINYPBRT_BUILD_BENCHMARKS`, off by default, one program `tinypbrt-benchmarks` (was
    `tinypbrt-benchmark` and `tinypbrt-cpp-benchmark`);
  - `TINYPBRT_BUILD_COVERAGE`, `TINYPBRT_BUILD_DOCUMENTATION` and `TINYPBRT_ENABLE_CLANG_TIDY` are off by default;
  - removed `TINYPBRT_WARNINGS_AS_ERRORS`, `TINYPBRT_ENABLE_PEDANTIC` (warnings are set by the `tinypbrt_warnings` target
    when tinypbrt is the top-level project), `TINYPBRT_SANITIZERS` (`TINYPBRT_ENABLE_SANITIZERS` is AddressSanitizer
    and UndefinedBehaviorSanitizer, `TINYPBRT_ENABLE_THREAD_SANITIZER` ThreadSanitizer),
    `TINYPBRT_DOCUMENTATION_OUTPUT_DIR` and `TINYPBRT_DOCUMENTATION_WARN_UNDOCUMENTED`;
  - the target of the C++ wrapper: `tinypbrt::tinypbrt_cpp` → `tinypbrt::cpp`, also of the installed package
    (`find_package(tinypbrt_cpp)` is the same);
  - targets: `coverage` → `coverage_report_tinypbrt-tests`, `docs` → `tinypbrt_docs`, `tinypbrt_cpp_header_check` →
    `tinypbrt_header_check` (also the C headers), `tinypbrt_clang_tidy_*` and `tinypbrt-sync-version` are removed
    (clang-tidy runs while building, `tools/update_version.py` sets the version);
  - the installed packages are in `lib/cmake/tinypbrt` and `lib/cmake/tinypbrt_cpp` (were in `cmake`), the interface of
    the module in `include/tinypbrt/module` (was `include/tinypbrt/modules`);
  - `TPBRT_DISABLE_ASSERT_ON_RELEASE` of an installed `tinypbrt_cpp` comes from the component `no_assert_on_release`.
- The sources of the C library are in `src/c` and of the C++ wrapper in `src/cpp` (were together in `src/include` and
  `src/src`). `#include <tinypbrt/...>` and the installed files are the same; only a project which adds
  the headers without the CMake targets needs the include directories `src/c/include` and `src/cpp/include`.
- The oldest compilers of the C++ wrapper are GCC 13 and Clang 16 (C++20 and C++23), GCC 14 and Clang 17 (C++26).
- Scenes which pbrt-v4 rejects fail: the end of the file inside a directive (e.g. an unclosed `[`) is
  `TPBRT_ERROR_UNEXPECTED_END_OF_FILE` and an `Attribute` with an unknown target `TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET`.
  Also:
  - a scene without `WorldBegin` or with an open `AttributeBegin` or `ObjectBegin` is `TPBRT_ERROR_UNEXPECTED_END_OF_FILE`;
  - a parameter not read by its directive (e.g. a wrong name) is `TPBRT_ERROR_UNUSED_PARAMETER`, except the parameters of
    `Attribute`; `TPBRT_LOAD_OPTION_FLAG_IGNORE_UNKNOWN_PARAMETERS` ignores them;
  - a degenerate `LookAt`, negative `rgb` values and a wrong number of values of a vector or a spectrum are
    `TPBRT_ERROR_INVALID_PARAM_VALUE`;
  - `AttributeBegin`, `TransformBegin`, `ReverseOrientation` and `Import` before `WorldBegin` and `ObjectBegin` or
    `ObjectInstance` in an object are `TPBRT_ERROR_UNEXPECTED_TOKEN`.
- Coated materials have textures where pbrt-v4 reads them: `thickness` of `tpbrt_material_coated_diffuse_params_t` and
  `tpbrt_material_coated_conductor_params_t` (was `tpbrt_float_t`) and `as.conductor.eta`, `as.conductor.k` and
  `as.reflectance` of `tpbrt_material_coated_conductor_params_t` (were `tpbrt_spectrum_t`) are `tpbrt_texture_handle_t`, in
  the wrapper `tpbrt::texture_handle`.
- A material with a normal map and a displacement map has the normal map, before it had the displacement map.
- `le_scale` of `tpbrt_media_uniform_grid_params_t` is a `tpbrt_float_array_t` (was `tpbrt_float_t`), in the wrapper
  `tpbrt::float_array`: one value for every cell, one value for the whole grid or no values (a scale of 1).
- Default values and numbers of samples are the ones of pbrt-v4:

  | Value                                               | Before                       | Now                               |
  |-----------------------------------------------------|------------------------------|-----------------------------------|
  | `focaldistance` of `perspective` and `orthographic` | 1e30                         | 1e6                               |
  | `pixelsamples` of `independent`                     | 16                           | 4                                 |
  | `pixelsamples` 100 of `sobol` and `paddedsobol`     | 128                          | 100                               |
  | `pixelsamples` 100 of `zsobol`                      | 128                          | 64 (rounded down to a power of 2) |
  | `eumelanin` of `hair` with another color parameter  | 1.3                          | no value (an invalid handle)      |
  | `screenwindow` with `frameaspectratio`              | from the resolution          | from `frameaspectratio`           |
  | `seed` of the samplers and of `sppm`                | 0                            | the option `seed`                 |
  | `mfp` of `subsurface` with only `reflectance`       | no value (an invalid handle) | 1                                 |
  | `sigma_a` and `sigma_s` of the same `subsurface`    | the default rgb              | no value (an invalid handle)      |

- Texture images (`TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES`, `TPBRT_LOAD_OPTION_FLAG_APPLY_IMAGE_TEXTURE_PARAMS`) have
  the values of pbrt-v4: `inside` of `dots` is outside of the dots, colors of image files are converted to the color space of
  the texture, the alpha of integer images is decoded with the `encoding` (also with
  `TPBRT_LOAD_OPTION_FLAG_CONVERT_IMAGES_TO_LINEAR`) and a float image map with the filter `point` is the red channel.
- `TPBRT_LOAD_OPTION_FLAG_CONVERT_SPECTRA_TO_RGB` gives medium emission (`Le`) a luminance of 1 like lights, before it kept
  the absolute value of the spectrum.
- `TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS` keeps the data of curves and loop subdivision surfaces and gives them the
  transform `S * M` like spheres, before their data was mirrored and the transform was `S * M * S`: mirrored data changes v
  of curves and the default texture coordinates of subdivision surfaces.
- A mesh without `uv` whose winding is reversed (`TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS`,
  `TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION`) gets `uv` with the default texture coordinates of pbrt-v4, vertices
  which are different corners in different faces are repeated.
- `TPBRT_INTEGRATOR_LIGHT_SAMPLER_MAX_NUM` and `TPBRT_TEXTURE_WRAP_MAX_NUM` are the new values `EXHAUSTIVE` and
  `OCTAHEDRAL_SPHERE`: a `switch` over these enums needs them.
- The last value of a repeated parameter is used.
- Removed the result codes which are not returned anymore: `TPBRT_ERROR_DUPLICATE_PARAM_NAME` and
  `TPBRT_ERROR_INVALID_COORD_SYSTEM_NAME` (`tpbrt::result::DuplicateParamName` and `InvalidCoordSystemName`). The codes after
  them have lower numbers: use the names, not the numbers.
- The files of the repository: the module is `src/cpp/module/tinypbrt.mpp`, the benchmarks are in `benchmarks/`, the Doxygen
  configuration is the `Doxyfile` of the repository (was `docs/Doxyfile.in`), the presets are named
  `<platform>-<compiler>-<debug|release>-cpp<20|23|26>` and the checks (`linux-clang-coverage`, `linux-clang-tidy`, ...).

### Added

- C17 and C23: the C library detects the standard like the C++ wrapper (C11 is the minimum) and uses `ckd_mul`,
  `stdc_bit_floor`, `constexpr`, `[[nodiscard]]`, `static_assert` and `thread_local` of C23 where the compiler has them. The
  API is the same in every standard. CI tests C11, C17 and C23 on every compiler.
- `TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS` (`tpbrt::load_option_flag::IgnoreAnimations`): the end transforms are ignored,
  for renderers without motion blur.
- `TPBRT_LOAD_OPTION_FLAG_NORMALIZE_NORMALS` (`tpbrt::load_option_flag::NormalizeNormals`): the normals of vertices have unit
  length.
- C++26: the wrapper builds and is tested in C++20, C++23 and C++26 (MSVC with `cmake/msvc_cxx26.cmake`); functions
  forbidden on purpose give their reason in C++26 (`_TPBRT_DELETE`).
- `TPBRT_LAST_UPDATE_DAY`, `TPBRT_LAST_UPDATE_MONTH`, `TPBRT_LAST_UPDATE_YEAR` and `TPBRT_LAST_UPDATE_DATE`
  (`"day.month.year"`) in `tinypbrt/detail/version.h`; `tools/update_version.py --keep-date`.
- `tpbrt::get_result_message(tpbrt::result)` (`std::string`), `tpbrt::unexpected` (an error for `tpbrt::expected`) and `{fmt}` formatting of `tpbrt::result`.
- Result codes `TPBRT_ERROR_UNEXPECTED_END_OF_FILE` and `TPBRT_ERROR_INVALID_ATTRIBUTE_TARGET`
  (`tpbrt::result::UnexpectedEndOfFile` and `tpbrt::result::InvalidAttributeTarget`).
- `TPBRT_RESULT_MIN_ENUM` and `TPBRT_RESULT_MAX_ENUM`: `tpbrt_result_t` is a signed 32-bit enumeration, so codes of a
  newer library are values of it in C++ too (like `TPBRT_SCENE_EXTENSION_TYPE_MAX_ENUM`); `tpbrt_get_result_message`
  gives "Unknown result" for every unknown code, also the negative ones.
- Result code `TPBRT_ERROR_UNUSED_PARAMETER` (`tpbrt::result::UnusedParameter`).
- `TINYPBRT_ENABLE_LOAD_GZIP` (off by default): the main file and the files of `Include` and `Import` can be `.gz` files.
  A damaged one is `TPBRT_ERROR_INVALID_GZIP` (`tpbrt::result::InvalidGzip`), without the option a `.gz` file is
  `TPBRT_ERROR_FEATURE_DISABLED`.
- Parameters of pbrt-v4 which were not read: the sampler `pmj02bn` (`TPBRT_SAMPLER_TYPE_PMJ02BN`), `interface.eta` of
  `coatedconductor` (`interface_eta`), `gridname` and `temperaturename` of `nanovdb` (`grid_name`, `temperature_name`),
  `faceIndices` of `trianglemesh` and `bilinearmesh` (`face_indices`) and `emissionfilename` of `bilinearmesh`
  (`emission_file_name`).
- `TPBRT_SCENE_EXTENSION_TYPE_MIN_ENUM`, `tpbrt::scene_extension_type::MinEnum` and `MaxEnum`: a type of a newer library is
  a value of the enumeration.
- Conversions to the types of mstd: `to_vec()` of `tpbrt::vec2`, `vec3` (also points, normals and colors) and `vec4`,
  `to_mat()` of `tpbrt::mat4` (`mstd::mat` is column-major, so the values are transposed).
- `std::hash` of `tpbrt::handle`, of `tpbrt::load_option_flags` (from mstd) and of `tpbrt::string` (transparent, the same as
  of `std::string_view`).
- The component `no_assert_on_release` of the package `tinypbrt_cpp`.
- Warnings: `warning_callback` and `warning_user_data` of `tpbrt_load_options_t`, `tpbrt_warning_t`,
  `tpbrt::load_options::set_warning_callback()` and `tpbrt::warning`. A `goniometric` light without `filename` is the
  first one (before it was an error).
- `color_space` of `tpbrt_film_t`, `tpbrt_material_t`, `tpbrt_light_source_t`, `tpbrt_area_light_t` and `tpbrt_media_t` (in
  the wrapper `color_space()`): the `ColorSpace` in effect when the object was defined, `rgb` values are in it. Before,
  only textures had it.
- `color_space` of `tpbrt_image_t` (`tpbrt::image::color_space()`): sRGB, the color space of the `chromaticities` of an EXR
  file or the one of the texture for a texture image. Unknown `chromaticities` give the warning
  `TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE` (`tpbrt::warning::UnknownImageColorSpace`).
- `exhaustive` of `lightsampler` (`TPBRT_INTEGRATOR_LIGHT_SAMPLER_EXHAUSTIVE`), `octahedralsphere` of `wrap`
  (`TPBRT_TEXTURE_WRAP_OCTAHEDRAL_SPHERE`, also in texture images) and `EWA`, the second name of the filter `ewa`.
- `docs/pages/pbrt_v4_format.md`: the whole format of the scene files of pbrt-v4 (syntax, directives, every parameter with
  its type and default value) and the differences of tinypbrt; a test loads its examples and checks the default values.
- CMake options `TINYPBRT_BUILD_FUZZERS`, `TINYPBRT_ENABLE_THREAD_SANITIZER` and `TINYPBRT_ENABLE_CLANG_FORMAT`
  (targets `tinypbrt_format` and `tinypbrt_format_check`).
- Tests: every enum (C and C++), failed asserts, null arguments of every function, errors of scenes, running out of memory
  while loading every type of every directive and the example scenes, threads, a program built with `-fno-exceptions`, a
  libFuzzer target of the parser (`tests/fuzz/fuzz_scene.cpp`); the examples are tests which check their output;
  `TINYPBRT_INSTALL_TEST` runs all tests and examples on the installed package (`install_test.sh`, `install_test.bat`).
- `tools/verify/verify.py` (the checks of CI on the presets), `tools/coverage/check_coverage.py` (minimums of coverage
  and the badge) and `tools/patch/make_patch.py`.

### Changed

- The C++ wrapper requires [mstd](https://github.com/MAIPA01/mstd) 3.3.1 (with {fmt} 12.1.0).
- The C++ wrapper follows the configuration of clang-tidy of mstd (`modernize-*`, `bugprone-*`, `performance-*`), its
  headers have a license header and include `config.hpp` first; every public entity of the C and C++ headers is
  documented (Doxygen with `EXTRACT_ALL = NO` and no warnings, groups `tinypbrt`, `tinypbrt_c_<file>` and
  `tinypbrt_cpp_<file>`).
- The README follows the order of the README of mstd, describes both libraries (C and C++) and has tables of the oldest
  compilers of the C library and of the C++ wrapper.
- The documentation and the coverage report are published by `docs.yml` (was `pages.yml`).

### Fixed

- An owning `tpbrt::array` made with more elements than its capacity (a failed assert) keeps the capacity as its size,
  before its size was the given count and the elements after the capacity were read from outside the array.
- `operator[]` of the arrays of the C++ wrapper accepts an index of every integer type: an `int` index of `tpbrt::mat4`
  and of fixed-size arrays (e.g. `screen_window()`) was ambiguous on 32-bit targets.
- The end of the file inside a directive was the normal end: `Shape "sphere" "float radius" [ 1` loaded without the
  shape.
- `Attribute` with a target other than `shape`, `light`, `material`, `medium` and `texture` was ignored.
- Scenes are read like by pbrt-v4:
  - `WorldBegin` resets `ActiveTransform` and defines the coordinate system `"world"`;
  - normals, tangents and texture coordinates of a mesh with a wrong count and excess indices are discarded, before they
    were an error;
  - a file of `Import` has its own copy of the graphics state and its own coordinate systems, before its changes stayed in
    the file that imports it;
  - textures, materials, media and objects can be used before their definition (a named material in `mix` only after it);
  - names of spectra can be in brackets (`"spectrum eta" [ "metal-Ag-eta" ]`) and the declaration of a parameter can start
    with spaces (`" float roughness"`);
  - `CoordSysTransform` sets the start and the end transform also when `ActiveTransform` selects one of them;
  - a file of `Include` can continue the last directive before it (e.g. with more parameters);
  - `Material ""` and `Material "none"` are `interface`;
  - `mfp` of `subsurface` is a spectrum texture (`float` values are still read), `color` of `hair` is read as
    `reflectance` and `temperaturecutoff` of `nanovdb` as `temperatureoffset`;
  - `remaproughness` of `coatedconductor` is used for both layers, before it was ignored;
  - one value of an array does not need brackets (`"float density" 1`), before it was an error;
  - `Option` can be without a type (`Option "disablepixeljitter" true`) and after `WorldBegin`, the case, `_` and `-` of its
    name are ignored;
  - the case of the names of color spaces is ignored (`ColorSpace "sRGB"`).
- With `TPBRT_LOAD_OPTION_FLAG_SKIP_TEXTURES` a `conductor` or `coatedconductor` with a named `reflectance` texture stays a
  conductor with a reflectance (an invalid handle), before it had the default `eta` and `k`.
- An exception of the callback of `load_options::set_texture_image_resolution()` ended the program (`std::terminate`),
  now the load function throws it again.
- `tpbrt::allocator` of a standard allocator refuses sizes too large for its blocks, before a size close to the largest
  `size_t` was rounded up to 0 and a block of 16 bytes was returned.
- Running out of memory while `AttributeBegin`, `ObjectBegin` or `Import` copied the graphics state was ignored: the scene
  could load without the values of `Attribute`, now it is `TPBRT_ERROR_OUT_OF_MEMORY`.
- A moved-from `tpbrt::scene` is empty, before it was a view of the data of the new owner.
- A repeated option with a file name (`msereferenceimage`, `msereferenceout`) leaked its former value.
- Normals which were opposite to the ones of pbrt-v4 (`reverse_orientation` is toggled now):
  - spheres, cylinders and disks with `TPBRT_LOAD_OPTION_FLAG_CONVERT_TO_RHS`;
  - spheres, cylinders, disks and curves of a mirrored instance with `TPBRT_LOAD_OPTION_FLAG_FLATTEN_INSTANCES`;
  - the same shapes under a transform which swaps handedness, converted to triangle meshes;
  - `loopsubdiv` with `TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION`.
- The default `sigma_a` and `sigma_s` of `subsurface` are sRGB, before they were in the color space of the material.
- A texture image of a texture with inputs from another color space converts them to its own one.
- `rgb` values of `Attribute` are converted from the color space of the `Attribute` to the one of the object which uses
  them, before they were read in the color space of the object.
- The normals of `TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION` are the ones of pbrt-v4 (from the tangents of the limit
  surface, not of unit length), before they were averages of the normals of the triangles. A vertex shared by separate fans of
  triangles is moved like in pbrt-v4, before it stayed at its place.
- `TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS` does not normalize the normals of meshes, like pbrt-v4: interpolated normals had
  another direction after a non-uniform scale.
- `TPBRT_LOAD_OPTION_FLAG_BAKE_TRANSFORMS` toggles `reverse_orientation` also for meshes with normals (and negates these
  normals) when the transform swaps handedness, before their winding was opposite to their normals, also after
  `TPBRT_LOAD_OPTION_FLAG_APPLY_REVERSE_ORIENTATION`.
- The triangles of `TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION` have the order of the corners of pbrt-v4, so the default
  texture coordinates are the same.
- EXR images with `chromaticities` were taken as sRGB in texture images.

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
