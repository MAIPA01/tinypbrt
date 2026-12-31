# tinypbrt

[![CI](https://github.com/MAIPA01/tinypbrt/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/MAIPA01/tinypbrt/actions/workflows/ci.yml)
[![Documentation](https://github.com/MAIPA01/tinypbrt/actions/workflows/docs.yml/badge.svg?branch=main)](https://maipa01.github.io/tinypbrt/)
[![Coverage](https://img.shields.io/endpoint?url=https%3A%2F%2Fmaipa01.github.io%2Ftinypbrt%2Fcoverage%2Fbadge.json)](https://maipa01.github.io/tinypbrt/coverage/)
[![Version](https://img.shields.io/github/v/release/MAIPA01/tinypbrt)](https://github.com/MAIPA01/tinypbrt/releases)
[![License](https://img.shields.io/badge/license-BSD--3--Clause%20with%20attribution-blue)](LICENSE)
[![C11/17/23](https://img.shields.io/badge/C-11%20%7C%2017%20%7C%2023-blue)](https://en.cppreference.com/w/c)
[![C++](https://img.shields.io/badge/C%2B%2B-20%20%7C%2023%20%7C%2026-blue)](https://en.cppreference.com/w/cpp/20)
[![Modules](https://img.shields.io/badge/C%2B%2B20%20modules-import%20tinypbrt-blue)](#c-modules)
[![CMake](https://img.shields.io/badge/CMake-3.23%2B-blue)](https://cmake.org)
[![Library](https://img.shields.io/badge/library-compiled%20C%20%2B%20header--only%20C%2B%2B-blue)](#installation)
[![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-blue)](#requirements)
[![Compilers](https://img.shields.io/badge/compilers-GCC%20%7C%20Clang%20%7C%20Apple%20Clang%20%7C%20MSVC%20%7C%20clang--cl-blue)](#requirements)

## About

Tiny but powerful [pbrt-v4](https://pbrt.org/fileformat-v4) scene file loader written in C11 (C17 and C23 are used when
available), with an optional header-only C++20 wrapper (C++23 and C++26 are used when available, also as a module:
`import tinypbrt;`).

The repository has two libraries, and the C++ one is built on the C one:

| Library | What it is | CMake target | Include | Names |
|:--------|:-----------|:-------------|:--------|:------|
| **tinypbrt** | the loader, C11/17/23, compiled (static or shared), no dependencies | `tinypbrt::tinypbrt` | `<tinypbrt/tinypbrt.h>` | `tpbrt_*`, `TPBRT_*` |
| **tinypbrt_cpp** (optional) | C++20/23/26 wrapper of the C library: header-only, also a module | `tinypbrt::tinypbrt_cpp`, `tinypbrt::modules` | `<tinypbrt/tinypbrt.hpp>`, `import tinypbrt;` | namespace `tpbrt` |

The C library is usable on its own from C or any language with a C FFI. The C++ wrapper follows the standard of the C++
libraries of MAIPA01 (like [mstd](https://github.com/MAIPA01/mstd)): views over the C structures, RAII, `std::variant`,
ranges and `tpbrt::expected<T>`, with the same speed as the C API.

tinypbrt parses `.pbrt` scene descriptions (cameras, film, samplers, integrators, shapes, materials, textures, lights,
participating media, object instancing, animated transforms, `Include`/`Import`)
into plain C structures that you can feed into your own renderer. It does not render anything. By default it does not
load external assets (PLY meshes, images, spectrum files) but gives you their file names; [load options](#load-options)
can read the images (`LOAD_IMAGES`, needs `TINYPBRT_ENABLE_LOAD_IMAGES`) and the spectrum files
(`LOAD_WAVELENGTHS_FILES`). PLY meshes are never loaded.

The scene format itself (syntax, directives, every parameter with its type and default value) is described in
[The scene format of pbrt-v4](docs/pages/pbrt_v4_format.md).

```c
tpbrt_scene_t scene;
if (tpbrt_scene_load_from_file("scene.pbrt", &scene) == TPBRT_SUCCESS) {
    printf("%zu shapes\n", scene.shapes.count);
    tpbrt_scene_free(&scene);
}
```

The same in C++ ([C++ wrapper](#c-wrapper)) - the scene frees itself and tagged unions become `std::variant`:

```cpp
if (const auto scene = tpbrt::load_scene_from_file("scene.pbrt")) {
    std::printf("%zu shapes\n", scene->shapes().size());
}
```

The documentation (generated from the headers with Doxygen) is at <https://maipa01.github.io/tinypbrt/> and the coverage
report of the tests at <https://maipa01.github.io/tinypbrt/coverage/>.

## Requirements

- CMake 3.23 or newer (3.28 for the C++ module)
- image loading (optional, `TINYPBRT_ENABLE_LOAD_IMAGES`): stb_image (v2.34) and tinyexr (3.4.0), downloaded with CPM
- `.gz` scene files (optional, `TINYPBRT_ENABLE_LOAD_GZIP`): the zlib of stb_image (v2.34), downloaded with CPM

### For the C library

- C11, C17 or C23, it builds warning-free with `-Wall -Wextra -Wpedantic`; no runtime dependencies (only the C
  standard library, `libm` is linked automatically where needed)

The oldest compilers of the C library (every one is built and tested by CI in each standard, Debug and Release):

| Compiler | C11 | C17 | C23 |
|:---------|:---:|:---:|:---:|
| GCC | 9 | 9 | 9 |
| Clang | 14 | 14 | 14 |
| Apple Clang (Xcode) | 16 | 16 | 16 |
| MSVC 19.44, toolset 14.44 (Visual Studio 2022 17.14) | ✓ | ✓ | ✓ |

C11 is the minimum and a newer standard is detected automatically (`__STDC_VERSION__`): the library is compiled with the
default standard of the compiler or with `CMAKE_C_STANDARD`. C23 is used only as far as the compiler and its C library
implement it, the API and the results are the same in every standard. `CMAKE_C_STANDARD=23` needs CMake 4.2 with MSVC and
4.1 with clang-cl. What C23 adds inside the library:

| Feature | Used for |
|:--------|:---------|
| `ckd_mul` (`<stdckdint.h>`) | sizes of arrays with a check of the overflow |
| `stdc_bit_floor` (`<stdbit.h>`) | the previous power of two |
| `constexpr` | constants: a value which the type cannot hold is an error of the compilation |
| `[[nodiscard]]` | a warning when a new block or the result of a check is ignored |
| `static_assert`, `thread_local` | the keywords instead of `_Static_assert` and `_Thread_local` |

The tests of the C library are written in C++ (GoogleTest), so building them needs a compiler of the C++ wrapper too
(CI builds the C library with GCC 9 and Clang 14 and its tests with GCC 14). GCC older than 13 does not know
`#pragma region` of the headers (`-Wunknown-pragmas`, only with `-Wall`).

### For the C++ wrapper

- optional (`TINYPBRT_BUILD_CPP_WRAPPER`): C++20, C++23 or C++26 and
  [mstd](https://github.com/MAIPA01/mstd) 3.3.1 with [{fmt}](https://github.com/fmtlib/fmt) 12.1.0 (header-only for the
  wrapper, downloaded with CPM and installed together with tinypbrt, or an installed mstd with
  `TINYPBRT_MSTD_EXTERNAL`; an installed `tinypbrt_cpp` looks them up with `find_dependency(mstd)`)
- the C++ module (optional, `import tinypbrt;`): CMake 3.28+ with Ninja or Visual Studio and Clang 17+ (with
  `clang-scan-deps`), MSVC or GCC 15+ (in Release, GCC bug 108080)

The oldest compilers of the C++ wrapper (every one is built and tested by CI in each standard, Debug and Release):

| Compiler | C++20 | C++23 | C++26 |
|:-----------|:-----:|:-----:|:-----:|
| GCC | 13 | 13 | 14 |
| Clang | 16 | 16 | 17 |
| Apple Clang (Xcode) | 16 | 16 | 16 |
| MSVC 19.44, toolset 14.44 (Visual Studio 2022 17.14) | ✓ | ✓ | ✓ |

clang-cl has no version of its own: the oldest one is set by the STL of the installed Visual Studio. GCC 11 and 12 do not
accept `load_options` with a callback as a template argument, and Clang 15 needs `typename` that C++20 made optional.
Clang 16 with C++23 needs libstdc++ 12 or libc++ (its `<ranges>` from libstdc++ 13 does not compile). C++26 is used
only as far as the compiler implements it, the API is the same in every standard.

## Options

### Compilation defines options

| Option | Default | Description |
|:--|:--:|:--|
| `TINYPBRT_DISABLE_ASSERT_ON_RELEASE` | `OFF` | turns the asserts of the C++ wrapper into `(void)0` in release builds (`NDEBUG`), define `TPBRT_DISABLE_ASSERT_ON_RELEASE` (component `no_assert_on_release` of the installed `tinypbrt_cpp`) |
| `TINYPBRT_BUILD_SHARED` | `BUILD_SHARED_LIBS` | build tinypbrt as a shared library ([details](#static-or-shared-library)), `TPBRT_SHARED_LIBS` is defined for its users |
| `TINYPBRT_BUILD_CPP_WRAPPER` | `ON` | provide the C++20 wrapper `tinypbrt::tinypbrt_cpp` ([details](#c-wrapper)) |
| `TINYPBRT_ENABLE_LOAD_IMAGES` | `OFF` | read images with stb_image and tinyexr ([details](#images)) |
| `TINYPBRT_ENABLE_LOAD_GZIP` | `OFF` | read `.gz` scene files with the zlib of stb_image ([details](#compressed-scene-files)) |

### External libraries options

| Option | Default | Description |
|:--|:--:|:--|
| `TINYPBRT_MSTD_EXTERNAL` | `OFF` | use an installed mstd (`find_package`, tested and compatible mstd version: 3.3.1) instead of CPM, it is not installed then |
| `TINYPBRT_STB_IMAGE_EXTERNAL` | `OFF` | use `stb_image.h` of your project (`TINYPBRT_STB_IMAGE_INCLUDE_DIR`, tested and compatible version: 2.34) |
| `TINYPBRT_TINYEXR_EXTERNAL` | `OFF` | link a tinyexr 3.x target of your project (`TINYPBRT_TINYEXR_TARGET`, optionally from `find_package(${TINYPBRT_TINYEXR_PACKAGE})`, tested and compatible tinyexr version: 3.4.0) |

### Project developing options

| Option | Default | Description |
|:--|:--:|:--|
| `TINYPBRT_BUILD_TESTS` | top-level only | build the GoogleTest suites, the C API test and the program without exceptions |
| `TINYPBRT_BUILD_MODULES` | `OFF` | build the C++20 module `import tinypbrt;` (`tinypbrt::modules`, [details](#c-modules)) |
| `TINYPBRT_BUILD_EXAMPLES` | top-level only | build the examples (tests with `TINYPBRT_BUILD_TESTS`) |
| `TINYPBRT_BUILD_BENCHMARKS` | `OFF` | build `tinypbrt-benchmarks` ([details](#benchmarks)) |
| `TINYPBRT_BUILD_COVERAGE` | `OFF` | LLVM coverage and the `coverage_report_tinypbrt-tests` target (Clang) |
| `TINYPBRT_BUILD_FUZZERS` | `OFF` | build the libFuzzer target `fuzz_scene` (Clang) |
| `TINYPBRT_ENABLE_SANITIZERS` | `OFF` | AddressSanitizer and UndefinedBehaviorSanitizer (GCC, Clang) |
| `TINYPBRT_ENABLE_THREAD_SANITIZER` | `OFF` | ThreadSanitizer (GCC, Clang), not together with `TINYPBRT_ENABLE_SANITIZERS` |
| `TINYPBRT_BUILD_DOCUMENTATION` | `OFF` | the `tinypbrt_docs` target (Doxygen) |
| `TINYPBRT_ENABLE_CLANG_TIDY` | `OFF` | run clang-tidy while building the C++ code (`TINYPBRT_CLANG_TIDY_WARNINGS_AS_ERRORS`, `ON`) |
| `TINYPBRT_ENABLE_CLANG_FORMAT` | top-level only | the `tinypbrt_format` and `tinypbrt_format_check` targets |
| `TINYPBRT_INSTALL` | top-level only | generate install rules |
| `TINYPBRT_INSTALL_TEST` | `OFF` | build the tests and examples against an installed tinypbrt (`CMAKE_PREFIX_PATH`) |
| `TINYPBRT_SYNC_VERSION` | top-level only | write the version of `project()` into this README and `examples/cpm_project` when configuring |

Warnings, sanitizers and coverage are set by the `tinypbrt_warnings` target of this project, only when tinypbrt is the
top-level project: they are never added to your targets. Link-time optimization and static linking are left to your
project (e.g. `CMAKE_INTERPROCEDURAL_OPTIMIZATION`).

## Installation

The CMake target is **`tinypbrt::tinypbrt`** for C and **`tinypbrt::tinypbrt_cpp`** for the C++20 wrapper (it links the C
library for you; disable it with `TINYPBRT_BUILD_CPP_WRAPPER=OFF`). Tests and examples are built only when tinypbrt is the
top-level project, so adding it as a dependency builds just the library.

### As subproject (CPM, FetchContent, add_subdirectory)

#### CPM.cmake (recommended)

[CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) downloads and caches the dependency for you.

```cmake
cmake_minimum_required(VERSION 3.23)
project(my_renderer LANGUAGES C)

# https://github.com/cpm-cmake/CPM.cmake#adding-cpm
include(cmake/CPM.cmake)

CPMAddPackage("gh:MAIPA01/tinypbrt@v3.0.0")

add_executable(my_renderer main.c)
target_link_libraries(my_renderer PRIVATE tinypbrt::tinypbrt)

# or, for C++20:
# add_executable(my_renderer main.cpp)
# target_link_libraries(my_renderer PRIVATE tinypbrt::tinypbrt_cpp)
```

`gh:MAIPA01/tinypbrt@v3.0.0` fetches the git tag `v3.0.0`. To follow a branch or pin a commit, or to pass options, use
the long form:

```cmake
CPMAddPackage(
        NAME tinypbrt
        GITHUB_REPOSITORY MAIPA01/tinypbrt
        GIT_TAG main            # branch, tag or commit hash
        OPTIONS
        "TINYPBRT_BUILD_SHARED ON"         # optional: build tinypbrt as a .dll/.so (default: static)
        "TINYPBRT_ENABLE_LOAD_IMAGES ON"   # optional: read images with stb_image and tinyexr (default: off)
        "TINYPBRT_ENABLE_LOAD_GZIP ON"     # optional: read .gz scene files (default: off)
)
```

If your project does not use CPM yet, the smallest setup is to download `CPM.cmake` at configure time:

```cmake
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")
if (NOT EXISTS ${CPM_DOWNLOAD_LOCATION})
    file(DOWNLOAD https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake ${CPM_DOWNLOAD_LOCATION})
endif ()
include(${CPM_DOWNLOAD_LOCATION})
```

Set the `CPM_SOURCE_CACHE` environment variable (for example to `~/.cache/CPM`) to share downloaded packages between
projects.

#### FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(tinypbrt
        GIT_REPOSITORY https://github.com/MAIPA01/tinypbrt.git
        GIT_TAG v3.0.0
)
FetchContent_MakeAvailable(tinypbrt)

target_link_libraries(my_renderer PRIVATE tinypbrt::tinypbrt)
```

#### add_subdirectory

```cmake
add_subdirectory(external/tinypbrt)
target_link_libraries(my_renderer PRIVATE tinypbrt::tinypbrt)
```

### Installed package (find_package)

```sh
cmake -S tinypbrt -B build -DCMAKE_BUILD_TYPE=Release -DTINYPBRT_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix /opt/tinypbrt
```

```cmake
find_package(tinypbrt 3.0 REQUIRED CONFIG)   # -DCMAKE_PREFIX_PATH=/opt/tinypbrt
target_link_libraries(my_renderer PRIVATE tinypbrt::tinypbrt)

# C++ wrapper (finds tinypbrt and mstd by itself)
find_package(tinypbrt_cpp 3.0 REQUIRED CONFIG)
target_link_libraries(my_cpp_renderer PRIVATE tinypbrt::tinypbrt_cpp)

# import tinypbrt; (the installed interface is compiled in this project: CMake 3.28+, Ninja or Visual Studio)
find_package(tinypbrt_cpp 3.0 REQUIRED CONFIG COMPONENTS modules)
target_link_libraries(my_module_renderer PRIVATE tinypbrt::modules)
```

Only the C library is compiled and installed as a library: the C++ wrapper is header-only and the interface of its
module (`include/tinypbrt/module/tinypbrt.mpp`) is installed like a header, the `modules` component compiles it in your
project. mstd and fmt (dependencies of the wrapper) downloaded by CMake are installed together with tinypbrt, like fmt
with mstd. With `TINYPBRT_MSTD_EXTERNAL=ON` tinypbrt uses an installed mstd (`find_package`, e.g.
`-DCMAKE_PREFIX_PATH=/opt/mstd`) and does not install it - the packages of releases are built like that, so install
mstd (it installs fmt) next to them:

```sh
git clone --branch v3.3.1 https://github.com/MAIPA01/mstd.git
cmake -S mstd -B mstd/build -DCMAKE_BUILD_TYPE=Release -DMSTD_BUILD_TESTS=OFF -DMSTD_INSTALL=ON
cmake --build mstd/build && cmake --install mstd/build --prefix /opt/mstd
```

### Components

`find_package(tinypbrt_cpp X.Y REQUIRED CONFIG COMPONENTS ...)` of an installed tinypbrt:

| Component | Target | Description |
|:--|:--|:--|
| `no_assert_on_release` | `tinypbrt::no_assert_on_release` | defines `TPBRT_DISABLE_ASSERT_ON_RELEASE` (link it with `tinypbrt::tinypbrt_cpp`) |
| `modules` | `tinypbrt::modules` | `import tinypbrt;` from the installed interface (CMake 3.28+, Ninja or Visual Studio) |

The package `tinypbrt` (the C library) has no components.

### Static or shared library

tinypbrt is a static library by default. Set `TINYPBRT_BUILD_SHARED=ON` (or the global
`BUILD_SHARED_LIBS=ON`) to build `tinypbrt.dll` / `libtinypbrt.so` / `libtinypbrt.dylib` instead. Nothing changes in
your code: linking `tinypbrt::tinypbrt` adds the `TPBRT_SHARED_LIBS` definition for you, and the public functions are
declared with `TPBRT_API`:

|                                        | building tinypbrt                        | using tinypbrt          |
|----------------------------------------|------------------------------------------|-------------------------|
| Windows (MSVC, clang-cl, Clang, MinGW) | `__declspec(dllexport)`                  | `__declspec(dllimport)` |
| Linux / macOS (GCC, Clang)             | `__attribute__((visibility("default")))` | same                    |
| static library                         | *(empty)*                                | *(empty)*               |

Only the public API (`tpbrt_scene_load_*`, `tpbrt_scene_free`, `tpbrt_get_*`) is exported; everything else is hidden. On
Windows the DLL has to be found at run time - for example copy it next to your executable:

```cmake
if (WIN32)
    add_custom_command(TARGET my_renderer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:my_renderer> $<TARGET_FILE_DIR:my_renderer>
            COMMAND_EXPAND_LISTS)
endif ()
```

If you build tinypbrt without CMake, define `TPBRT_SHARED_LIBS` everywhere and `TPBRT_EXPORTS`
only while compiling the library.

## C++ modules

With `TINYPBRT_BUILD_MODULES=ON` (or `find_package(tinypbrt_cpp COMPONENTS modules)` of an installed tinypbrt) the
wrapper is also a C++20 module: link `tinypbrt::modules` and `import tinypbrt;`. The module exports namespace `tpbrt`
and the mstd types of its API (`mstd::vec`, `mstd::uvec2`, `mstd::flags`); the C API and the macros (`tpbrt_assert`,
`TPBRT_*`, for example `TPBRT_VERSION` of `<tinypbrt/detail/version.h>`) come from the headers: include them next to the
import. `src/cpp/module/tinypbrt.mpp` is generated by `tools/modules/generate_module.py` (CI checks that it is up to date).

```cpp
import tinypbrt;

int main() {
	const auto scene = tpbrt::load_scene_from_memory("WorldBegin\nShape \"sphere\"\n");
	return scene && scene->shapes().size() == 1u ? 0 : 1;
}
```

## Features

The loader is the C library; the C++ wrapper gives the same scene in C++ ([C++ wrapper](#c-wrapper)). The sections below
show the C API and then the wrapper.

- **The whole pbrt-v4 scene language**
    - transforms: `Identity`, `Translate`, `Scale`, `Rotate`, `LookAt`, `Transform`, `ConcatTransform`,
      `CoordinateSystem`, `CoordSysTransform` (including the built-in `"camera"` system),
      `TransformTimes`, `ActiveTransform` (motion blur: every transform has a start and an end matrix)
    - scene options: `Camera`, `Film`, `Sampler`, `Integrator`, `Accelerator`, `PixelFilter`,
      `ColorSpace`, `Option` (with a type or without it, also after `WorldBegin`)
    - world: `AttributeBegin`/`AttributeEnd`, `Attribute` defaults, `ReverseOrientation`, `Shape`,
      `Material`, `MakeNamedMaterial`/`NamedMaterial`, `Texture`, `LightSource`, `AreaLightSource`,
      `MakeNamedMedium`/`MediumInterface`, `ObjectBegin`/`ObjectEnd`/`ObjectInstance`
    - `Include` and `Import` (paths relative to the directory of the main file); a file of `Import` has its own copy of
      the graphics state and its own coordinate systems, it can be used only after `WorldBegin`; a file of `Include` can
      also continue the last directive before it (e.g. have only the parameters of a shape), like in pbrt-v4
    - deprecated `TransformBegin`/`TransformEnd` are accepted
- **Parameters** of every type (`integer`, `float`, `point2/3`, `vector2/3`, `normal`, `bool`,
  `string`, `rgb`, `spectrum`, `blackbody`, `texture`) with pbrt-v4 defaults applied
- **Spectra** as RGB, blackbody, `(wavelength, value)` pairs, named built-ins (`"metal-Cu-eta"`,
  `"stdillum-D65"`, ...) or a file name
- **pbrt-v4 semantics** where they matter: the camera is created at `WorldBegin`, so `Film`
  may come after `Camera`; `uroughness`/`vroughness` default to `roughness`; the explicit parameter wins over
  `Attribute` and the last one over the repeated ones; textures, materials, media and objects can be used before their
  definition (a named material in `mix` only after it); `WorldBegin` resets the transform and defines the coordinate
  system `"world"`; a normal map wins over a displacement map; vertex values of a mesh with a wrong count and excess
  indices are discarded; string escapes (`\n`, `\t`, `\\`, escaped quotes, ...) are decoded
- **Validation**: unknown types, wrong parameter types, parameters not used by their directive, a wrong number of
  values, negative RGB values, out-of-range mesh indices, mismatched `AttributeBegin`/`ObjectBegin` nesting,
  `AttributeBegin` and `ReverseOrientation` before `WorldBegin`, unknown
  targets of `Attribute`, a degenerate `LookAt`, the end of the file inside a directive or a block or before
  `WorldBegin`, include cycles - every problem is reported as an error code
- **Compact output**: identical matrices are stored once and referenced by handles
- **Optional `.gz` scene files** (`TINYPBRT_ENABLE_LOAD_GZIP`): the main file and the files of `Include` and `Import`
- **Optional image loading** (`TINYPBRT_ENABLE_LOAD_IMAGES`): PNG, JPEG, TGA, BMP, HDR, ... (stb_image), OpenEXR
  (tinyexr) and PFM, raw or converted to linear floats
- **Texture images**: image maps with their `scale`, `invert`, mapping and wrap applied, and procedural textures
  (`checkerboard`, `dots`, `bilerp`, `mix`, ...) rendered with the formulas of pbrt-v4, ready to upload to a GPU
- **Custom allocator** per scene, thread safe: every byte of the scene and of the loading goes through it
- **C++20 wrapper** (`tinypbrt::tinypbrt_cpp`, header-only): RAII scene, zero-copy views, `std::variant` for every
  tagged union, ranges-compatible lists and `tpbrt::expected<T>` instead of output parameters - with the same performance
  as the C API; C++20, C++23 and C++26, also as a C++20 module (`import tinypbrt;`, `TINYPBRT_BUILD_MODULES`)

The whole format of the scene files - syntax, directives, every parameter with its type and default value - and the
differences between pbrt-v4 and tinypbrt are described in [The scene format of pbrt-v4](docs/pages/pbrt_v4_format.md).

| Category     | Supported types                                                                                                                                                         |
|--------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Cameras      | `perspective`, `orthographic`, `realistic`, `spherical`                                                                                                                 |
| Films        | `rgb`, `gbuffer`, `spectral`                                                                                                                                            |
| Samplers     | `zsobol`, `halton`, `sobol`, `paddedsobol`, `independent`, `stratified`, `pmj02bn`                                                                                      |
| Integrators  | `volpath`, `path`, `bdpt`, `mlt`, `sppm`, `lightpath`, `randomwalk`, `simplepath`, `simplevolpath`, `ambientocclusion`                                                  |
| Filters      | `gaussian`, `box`, `mitchell`, `sinc`, `triangle`                                                                                                                       |
| Accelerators | `bvh`, `kdtree`                                                                                                                                                         |
| Shapes       | `sphere`, `cylinder`, `disk`, `trianglemesh`, `bilinearmesh`, `curve`, `plymesh`, `loopsubdiv`                                                                          |
| Materials    | `diffuse`, `coateddiffuse`, `conductor`, `coatedconductor`, `dielectric`, `thindielectric`, `diffusetransmission`, `hair`, `measured`, `mix`, `subsurface`, `interface` |
| Textures     | `constant`, `checkerboard`, `imagemap`, `bilerp`, `dots`, `fbm`, `wrinkled`, `windy`, `marble`, `mix`, `directionmix`, `scale`, `ptex`                                  |
| Lights       | `point`, `spot`, `distant`, `infinite`, `goniometric`, `projection`, area `diffuse`                                                                                     |
| Media        | `homogeneous`, `uniformgrid`, `rgbgrid`, `cloud`, `nanovdb`                                                                                                             |

### Using the scene

Everything you get back lives in `tpbrt_scene_t` and is owned by it: call `tpbrt_scene_free`
once you are done (and only after a successful load).

| Field                                                                         | Contents                                                                                   |
|-------------------------------------------------------------------------------|--------------------------------------------------------------------------------------------|
| `camera`, `film`, `sampler`, `integrator`, `accelerator`, `filter`, `options` | scene-wide settings with pbrt-v4 defaults filled in                                        |
| `start_time`, `end_time`                                                      | shutter interval from `TransformTimes`                                                     |
| `shapes`                                                                      | shapes outside of `ObjectBegin` blocks                                                     |
| `objects`, `instances`                                                        | object definitions (their shapes are in `objects.objects[i].children`) and their instances |
| `materials`, `textures`, `medias`                                             | every material, texture and medium, named or not                                           |
| `lights.lights_sources`, `lights.area_lights`                                 | light sources and area lights referenced by shapes                                         |
| `transforms`                                                                  | shared pool of matrices referenced by transform handles                                    |

Things worth knowing:

- **Tagged unions.** Every object with variants has a `type` field and an `as` union, e.g.
  `shape->type == TPBRT_SHAPE_TYPE_SPHERE` → `shape->as.sphere`.
- **Strings are not NUL-terminated.** `tpbrt_string_t` is `{ data, size }`; print it with
  `printf("%.*s", (int)s.size, s.data)`.
- **Handles instead of pointers.** Shapes refer to materials, area lights, media and transforms by small handles.
  Resolve them with `tpbrt_get_material_by_handle`, `tpbrt_get_area_light_by_handle`,
  `tpbrt_get_media_by_handle`, `tpbrt_get_texture_by_handle`, `tpbrt_get_object_by_handle` and
  `tpbrt_get_transform`. Named objects can be looked up with the `*_by_name` variants. Lists are passed by pointer
  (`tpbrt_get_material_by_name(&scene.materials, name, &material)`); name lookups use a small hash index built while
  loading (O (1), about 5 bytes per named object, nothing at all for scenes with at most 8 names in a list).
- **Transforms.** Matrices are row-major `float m[16]` mapping object space to world space (for the camera: camera to
  world). Shapes, instances and the camera have a `start_transform` and an
  `end_transform` for motion blur; both handles are equal when the transform is not animated (always with
  `TPBRT_LOAD_OPTION_FLAG_IGNORE_ANIMATIONS`). Lights, media and textures have a single transform, as in pbrt-v4.
- **Texture parameters** (`tpbrt_texture_handle_t`) are either a reference to a texture
  (`value_type == TPBRT_TEXTURE_HANDLE_VALUE_TYPE_TEXTURE_IDX`) or an inline value (`..._SPECTRUM`); plain floats are
  stored as constant spectra (`as.spectrum.as.constant`).
- **Spectra** (`tpbrt_spectrum_t`) are RGB (in the `color_space` of the texture, material, light, area light or medium),
  blackbody temperature, wavelength/value pairs, a built-in name, a file name or a constant. The colors of an `Attribute`
  from another color space are converted, so a color outside of the gamut has a negative component.
- **External files** (PLY meshes, images, spectra, NanoVDB grids, lens files) are not opened; their paths are stored as
  written in the scene file. Images and spectrum files can be read with [load options](#load-options).

### Load options

`tpbrt_scene_load_from_file_ex` and `tpbrt_scene_load_from_memory_ex` take `tpbrt_load_options_t` (`TPBRT_NULL` = the
same as the functions without `_ex`). They prepare the scene for simpler renderers and tools:

```c
tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;   // sets options.size, everything else = defaults
options.flags = TPBRT_LOAD_OPTION_FLAG_CONVERT_SPHERE_TO_TRIANGLE_MESH | TPBRT_LOAD_OPTION_FLAG_APPLY_LOOP_SUBDIVISION;
options.sphere_u_segments = 64;                           // 0 = default (32 x 16 for a sphere)

tpbrt_scene_t scene;
tpbrt_result_t res = tpbrt_scene_load_from_file_ex("scene.pbrt", &options, &scene);
```

| Flag                                                | Effect                                                                                                                                                                                                                                                    |
|-----------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `..._CONVERT_BILINEAR_MESH_TO_TRIANGLE_MESH`        | two triangles per patch; without `uv` every patch gets its own vertices with patch uvs                                                                                                                                                                    |
| `..._CONVERT_CURVE_TO_TRIANGLE_MESH`                | a `ribbon` becomes a strip oriented by its normals, `flat` and `cylinder` curves become tubes (same silhouette from every direction); `curve_segments` along every Bezier segment (default 2^`splitdepth`), `curve_width_segments` across / around        |
| `..._CONVERT_CYLINDER/DISK/SPHERE_TO_TRIANGLE_MESH` | tessellation respecting `zmin`/`zmax`/`phimax`/`innerradius`, with normals and uvs (pbrt-v4 parameterization)                                                                                                                                             |
| `..._APPLY_LOOP_SUBDIVISION`                        | `loopsubdiv` subdivided `levels` times, moved to the limit surface, with the normals of pbrt-v4 (opposite to the winding, not of unit length)                                                                                                             |
| `..._APPLY_REVERSE_ORIENTATION`                     | triangle meshes created with `ReverseOrientation` get reversed winding and normals; without `uv` they get the default ones of pbrt-v4                                                                                                                     |
| `..._RESOLVE_FILE_PATHS`                            | relative input file paths (textures, PLY, spectra, lens, normal maps, ...) become absolute, resolved like `Include` against the main file's directory; the output image is kept                                                                           |
| `..._IGNORE_UNKNOWN_DIRECTIVES`                     | unknown directives are skipped with their arguments instead of an error                                                                                                                                                                                   |
| `..._IGNORE_UNKNOWN_PARAMETERS`                     | parameters of unknown type (e.g. `"color Kd"` from pbrt-v3) and parameters not used by their directive (e.g. a wrong name) are skipped instead of an error                                                                                                                                                               |
| `..._SKIP_MATERIALS/TEXTURES/LIGHTS/SHAPES/MEDIAS`  | the directives are only parsed; handles pointing to skipped elements are invalid, `SKIP_LIGHTS` includes area lights, `SKIP_SHAPES` includes objects and instances, `SKIP_MEDIAS` makes `MediumInterface` set no media                                    |
| `..._FLATTEN_INSTANCES`                             | every `ObjectInstance` becomes copies of the object shapes (transform = instance * shape), objects and instances are removed                                                                                                                              |
| `..._BAKE_TRANSFORMS`                               | static transforms of meshes are applied to vertices, normals (not normalized, like in pbrt-v4) and tangents (transform becomes identity); a handedness flip moves to `reverse_orientation` like in pbrt-v4                                                |
| `..._IGNORE_ANIMATIONS`                             | for renderers without motion blur: the transforms of `ActiveTransform EndTime` are ignored, every `end_transform` is the `start_transform`                                                                                                                |
| `..._NORMALIZE_NORMALS`                             | normals of the vertices of meshes and curves get unit length, the interpolated ones can differ from pbrt-v4, see [below](#normals)                                                                                                                        |
| `..._RESOLVE_BUILTIN_SPECTRA`                       | named spectra (`"metal-Cu-eta"`, `"stdillum-D65"`, default light spectra, ...) become `(wavelength, value)` samples - the pbrt-v4 data, see [below](#spectral-data)                                                                                       |
| `..._RESOLVE_BUILTIN_SCATTERING`                    | named measured media (`"preset"` of media, `"name"` of `subsurface`, e.g. `"Apple"`) become rgb `sigma_a`/`sigma_s` (pbrt-v4 values in mm^-1, sRGB converted to the active color space); `subsurface` gets `g` = 0 like in pbrt-v4                        |
| `..._LOAD_WAVELENGTHS_FILES`                        | spectrum files are read into `(wavelength, value)` samples (`#` comments, paths resolved like `RESOLVE_FILE_PATHS`)                                                                                                                                       |
| `..._CONVERT_SPECTRA_TO_RGB`                        | contains `RESOLVE_BUILTIN_SPECTRA` and `LOAD_WAVELENGTHS_FILES`, then every spectrum (samples, blackbody) becomes rgb in the color space active where it was defined                                                                                      |
| `..._CONVERT_TO_RHS`                                | the world is mirrored over x and the camera looks along -z (OpenGL/glTF), so a right-handed renderer gives the pbrt-v4 image; triangle and bilinear meshes are mirrored in their data and keep the handedness of their transforms, see [below](#right-handed-scenes) |
| `..._LOAD_IMAGES`                                   | images of image map textures, normal maps, lights and area lights are read into the images [extension](#scene-extensions), every file once, pixels as stored in the file; needs `TINYPBRT_ENABLE_LOAD_IMAGES`, see [below](#images)                       |
| `..._CONVERT_IMAGES_TO_LINEAR`                      | contains `LOAD_IMAGES`, the images become linear floats decoded with the encoding of their use (texture `encoding`, sRGB for lights, linear for normal maps), see [below](#images)                                                                        |
| `..._APPLY_IMAGE_TEXTURE_PARAMS`                    | contains `LOAD_IMAGES`, every image map texture gets an image in the texture images extension with `encoding`, `scale`, `invert`, mapping, `wrap` and `filter` applied, see [below](#texture-images)                                                      |
| `..._GENERATE_TEXTURE_IMAGES`                       | procedural textures (`constant`, `bilerp`, 2D `checkerboard`, `dots`, `mix`, `scale`) are rendered into the texture images extension (`texture_image_width` x `texture_image_height`), works in every build, see [below](#texture-images)                 |

A flag that "contains" other flags has their bits in its value (`CONVERT_SPECTRA_TO_RGB` = its own bit |
`RESOLVE_BUILTIN_SPECTRA` | `LOAD_WAVELENGTHS_FILES`), so setting it sets them too and it is set only when all its bits
are set.

Converted shapes keep everything else (transform, material, area light, media, alpha) and the geometric normal of the
original shape (`reverse_orientation` is toggled where pbrt-v4 has a normal opposite to the winding). A mesh without
`uv` whose winding is reversed gets `uv` with the default texture coordinates of pbrt-v4 (they depend on the order of
the corners); a vertex which is a different corner in different faces is repeated then. Shapes inside `ObjectBegin` and
included files are converted too. Invalid options (unknown flag, too few segments, `size` not set, an incomplete
allocator) fail with `TPBRT_ERROR_INVALID_LOAD_OPTIONS`; a flag the library was built without fails with
`TPBRT_ERROR_FEATURE_DISABLED` (`tpbrt_supported_load_option_flags()` returns the flags of the build). New fields are
only appended to the structure and `size` tells the library which fields the caller knows, so a program built against an
older header keeps working with a newer shared library.

#### Normals

The normals of vertices are **not** always of unit length: the ones from the file are kept as written, and the ones of
`APPLY_LOOP_SUBDIVISION` and `BAKE_TRANSFORMS` have the lengths of pbrt-v4. pbrt-v4 interpolates them over the face and
normalizes only the result, so a longer normal has more weight. To get the same shading do the same:

```c
n = normalize(b0 * n0 + b1 * n1 + b2 * n2);   // needed also for unit n0, n1, n2; use the normal of the face for (0, 0, 0)
```

A renderer which needs unit normals at the vertices (e.g. packed vertex formats, or shading at the vertices) can set
`NORMALIZE_NORMALS`. Then all of them have the same weight, so between the vertices the normal can point in another
direction than in pbrt-v4. For example `(1, 0, 0)` and `(0, 0, 1)` baked with `Scale 1 1 4` are `(1, 0, 0)` and
`(0, 0, 0.25)`: half way between them pbrt-v4 has a normal 14 degrees from the x axis, with `NORMALIZE_NORMALS` it is 45
degrees. A normal `(0, 0, 0)` stays. This has nothing to do with animations: `IGNORE_ANIMATIONS` does not change it.
The normals are in the space of the shape, so its transform can change their lengths again; with `BAKE_TRANSFORMS` they
are of unit length in the world (in the object for shapes of instances).

#### Images

With `-DTINYPBRT_ENABLE_LOAD_IMAGES=ON` (off by default) `LOAD_IMAGES` reads every image the scene refers to:

| Format                                  | Decoder   | Pixels (`tpbrt_image_t::format`)      |
|-----------------------------------------|-----------|---------------------------------------|
| PNG, JPEG, TGA, BMP, PSD, GIF, PIC, PNM | stb_image | `U8`, or `U16` for 16 bit PNG and PNM |
| Radiance HDR                            | stb_image | `F32`                                 |
| OpenEXR (gray, RGB(A), Y/RY/BY)         | tinyexr   | `F32` (half and uint become floats)   |
| PFM                                     | tinypbrt  | `F32`                                 |

Without the option no code that reads image files is compiled (the decoders, PFM included, are left out of the
library and the code sees no `TPBRT_LOAD_IMAGES` definition); `GENERATE_TEXTURE_IMAGES` still works.

```c
tpbrt_load_options_t options = TPBRT_LOAD_OPTIONS_INIT;
options.flags = TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES;
tpbrt_scene_t scene;
if (tpbrt_scene_load_from_file_ex("scene.pbrt", &options, &scene) == TPBRT_SUCCESS) {
	const tpbrt_scene_images_t* images =
	  (const tpbrt_scene_images_t*)tpbrt_scene_find_extension(&scene, TPBRT_SCENE_EXTENSION_TYPE_IMAGES);
	for (tpbrt_size_t i = 0; i < scene.textures.count; ++i) {
		if (images->textures[i].image_idx == TPBRT_IMAGE_IDX_INVALID) { continue; }   // not an image map
		const tpbrt_image_t* image = &images->images[images->textures[i].image_idx];
		// image->width x image->height pixels, image->channels values each, rows from the top
	}
	tpbrt_scene_free(&scene);
}
```

`tpbrt_scene_images_t` has one index array per list of the scene (`textures`, `materials` for normal maps,
`light_sources` for `goniometric`, `infinite` and `projection` lights, `area_lights`), so objects that use the same
file share one image. The pixels are the values of the file, rows go from the top to the bottom, channels of a pixel are
next to each other. pbrt-v4 decodes integer images of lights as sRGB, normal maps as linear and image map textures with
their `encoding`; with `CONVERT_IMAGES_TO_LINEAR` the images are decoded that way into linear `F32` (`sRGB`, `linear`,
`gamma g`, the alpha too; float images are linear already), a file used with different encodings then gives
one image per encoding. `scale` and `invert` of textures are applied only in the [texture images](#texture-images). A
missing file is `TPBRT_ERROR_FILE_NOT_FOUND`, a damaged or unsupported one `TPBRT_ERROR_INVALID_IMAGE`.

`tpbrt_image_t::color_space` is the color space of RGB pixels: sRGB, or the one of the `chromaticities` of an EXR file
(`ACES2065-1`, `Rec2020`, `DCI-P3` or sRGB like in pbrt-v4; for others sRGB with the
[warning](#warnings) `TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE`). The pixels are not converted to another color space.

From an EXR file the first part with flat pixels is read (scanline or tiled, level 0, every compression of tinyexr
but DWAA/DWAB): one channel as gray, `R`, `G`, `B` and the optional `A`, or luminance with subsampled chroma
(`Y`, `RY`, `BY`) converted to RGBA.

stb_image and tinyexr 3.4.0 (pure C11) are downloaded with CPM and compiled into tinypbrt, or taken from your project
with `TINYPBRT_STB_IMAGE_EXTERNAL` (`stb_image.h` found with `find_path`) and `TINYPBRT_TINYEXR_EXTERNAL` (a
target of tinyexr 3.x in `TINYPBRT_TINYEXR_TARGET`, optionally from `find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG)`).
Both allocate through the [allocator](#custom-allocator) of the scene (only the small state of the ZSTD decoder inside
tinyexr comes from `malloc`). stb_image is compiled with `STB_IMAGE_STATIC`, so
it never clashes with another copy in your program. The functions of tinyexr have C names (`exr_*`): a **static**
tinypbrt with the built-in tinyexr cannot be linked into a program that has its own tinyexr 3.x - use
`TINYPBRT_TINYEXR_EXTERNAL=ON` then (a shared tinypbrt keeps them hidden).

#### Texture images

`APPLY_IMAGE_TEXTURE_PARAMS` and `GENERATE_TEXTURE_IMAGES` give every texture they can an image with what pbrt-v4
evaluates for it at the (u, v) of a surface: `tpbrt_scene_texture_images_t::textures[i]` is the image of
`scene.textures.textures[i]` (or `TPBRT_IMAGE_IDX_INVALID`). The images are linear `F32` with 1 channel for float
textures and RGB (in `tpbrt_texture_t::color_space`) for spectrum textures (from the color space of the image). An image
covers u and v from 0 to 1 with the mapping of the texture (`uscale`, `vscale`, `udelta`, `vdelta`) already in it, laid
out like an image file: pixel (x, y) is the value at u = (x + 0.5) / width, v = 1 - (y + 0.5) / height, so a renderer
samples it with the plain uv of the mesh. Outside of [0, 1] repeating the image matches pbrt-v4 only for periodic
patterns (a checkerboard with an even `uscale`); spectrum values are not clamped to [0, 1] (pbrt-v4 clamps albedo where
the texture is used).

| Texture                                                                                                   | Image                                                                                                                                                                     |
|-----------------------------------------------------------------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `imagemap`                                                                                                | `encoding`, `scale`, `invert`, `wrap`, `filter` (bilinear or point from the full resolution image); a float texture averages RGB or takes a non-opaque alpha (`point`: the red channel) like pbrt-v4 |
| `constant`                                                                                                | 1 x 1                                                                                                                                                                     |
| `bilerp`, `dots`                                                                                          | the formulas of pbrt-v4 (`dots` at the same places; like in pbrt-v4 `inside` is the value outside of the dots)                                                            |
| `checkerboard` (`dimension` 2)                                                                            | antialiased like pbrt-v4 with the filter width of one pixel                                                                                                               |
| `mix`, `scale`                                                                                            | from their inputs, which have to get an image too (image map inputs need `LOAD_IMAGES`)                                                                                   |
| `fbm`, `wrinkled`, `windy`, `marble`, 3D `checkerboard`, `directionmix`, `ptex`, mappings other than `uv` | no image: they need the point or the normal of the surface, not only (u, v)                                                                                               |

The resolution comes from rules: `texture_image_width` x `texture_image_height` of the options for procedural textures
(0 = 512), 1 x 1 for constants, the file resolution times `uscale` and `vscale` for image maps, the largest input for
`mix` and `scale`. An optional callback changes it per texture, or skips a texture:

```c
static tpbrt_bool_t resolution(void* user, const tpbrt_textures_list_t* textures, tpbrt_size_t i,
                               tpbrt_uint_t* width, tpbrt_uint_t* height) {
	const tpbrt_texture_t* t = &textures->textures[i];
	if (t->tex_class == TPBRT_TEXTURE_CLASS_CHECKERBOARD) {   // 16 pixels per check
		*width  = (tpbrt_uint_t)(16.0f * fabsf(t->mapping_as.uv.u_scale));
		*height = (tpbrt_uint_t)(16.0f * fabsf(t->mapping_as.uv.v_scale));
	}
	return TPBRT_TRUE;                                          // TPBRT_FALSE: no image for this texture
}

options.flags |= TPBRT_LOAD_OPTION_FLAG_GENERATE_TEXTURE_IMAGES;
options.texture_image_width = options.texture_image_height = 256;
options.texture_image_resolution = resolution;
```

Resolutions are limited to `TPBRT_TEXTURE_IMAGE_MAX_SIZE` (16384) per side: larger option values are
`TPBRT_ERROR_INVALID_LOAD_OPTIONS`, larger callback results are clamped.

#### Warnings

Some scenes load, but pbrt-v4 warns about them. An optional callback gets the codes of these warnings while the scene is
loaded, without it they are skipped:

```c
static void on_warning(void* user, tpbrt_warning_t warning) {
	if (warning == TPBRT_WARNING_GONIOMETRIC_LIGHT_WITHOUT_FILE) { fputs("a goniometric light has no file\n", stderr); }
	if (warning == TPBRT_WARNING_UNKNOWN_IMAGE_COLOR_SPACE) { fputs("an EXR image is taken as sRGB\n", stderr); }
}

options.warning_callback = on_warning;   // options.warning_user_data is passed as user
```

#### Custom allocator

`options.allocator` points to a `tpbrt_allocator_t` (`<tinypbrt/detail/allocator.h>`) used for every allocation of the scene and of the loading itself
(the file contents, temporary lists, images). The scene keeps a copy of it and `tpbrt_scene_free` gives every block
back to it, so `user_data` has to live until then:

```c
static void* my_allocate(void* user, size_t size) { return arena_alloc(user, size); }
static void my_deallocate(void* user, void* ptr, size_t size) { arena_free(user, ptr, size); }

tpbrt_allocator_t allocator = { 0 };
allocator.allocate   = my_allocate;
allocator.deallocate = my_deallocate;    // reallocate is optional: allocate + copy + deallocate without it
allocator.user_data  = &arena;
options.allocator    = &allocator;       // copied by the loader
```

`allocate` and `deallocate` are required (`TPBRT_ERROR_INVALID_LOAD_OPTIONS` otherwise). The library passes the exact
size of every block to `deallocate` and `reallocate` and expects `malloc` alignment. Each thread may load its own scene
with its own allocator at the same time. Every block remembers its allocator in a small header, so freeing does not
depend on the thread or on `scene.internal`: a scene can be moved (copied as a structure) and freed anywhere, and a freed
scene is zeroed, so freeing it twice is harmless.

#### Right-handed scenes

pbrt-v4 is left-handed: its camera looks along +z with x to the right. `CONVERT_TO_RHS` mirrors the whole world
(`x -> -x`, `S = diag(-1, 1, 1)`) together with the camera, so the rendered image does not change:

- the camera-to-world transform `M` becomes `S * M * F` with `F = diag(1, 1, -1)`: a proper rotation with the camera
  looking along -z, x right and y up,
- triangle and bilinear meshes are mirrored in their own data (positions, normals, tangents, reversed winding) and their
  transforms (and those of object instances) become `S * M * S`, so winding still gives outward normals and these
  transforms keep their handedness; without `uv` they get the default ones of pbrt-v4. A bilinear mesh with
  `emissionfilename` and without `uv` keeps the order of its corners, `reverse_orientation` keeps its normal,
- everything else (lights, media, texture transforms, spheres, cylinders, disks, curves, loop subdivision surfaces and PLY
  files, which tinypbrt does not read) gets `S * M`; such a transform swaps handedness, so spheres, cylinders, disks and
  curves get a toggled `reverse_orientation` and keep their normals. The data in object space does not change, so the
  texture coordinates stay too (v of a curve depends on the handedness of the space in which it is intersected). Texture
  space stays as it is, so 3D textures, texture mappings and direction mix give the same values at the mirrored points.

Two things are up to the renderer, because no data can change them:

- matrices with a mirror have no rotation to interpolate: take the mirror out of an animated `S * M` first, so
  `S * interpolate(S * start, S * end)` (`S * S * M = M`); with `IGNORE_ANIMATIONS` there is nothing to interpolate,
- a vector from a cross product points the other way in the mirrored world: the second axis of the frame of a normal map
  (`cross(n, dpdu)` in pbrt-v4) has to be negated.

#### Spectral data

`RESOLVE_BUILTIN_SPECTRA` and `CONVERT_SPECTRA_TO_RGB` use the spectral data of pbrt-v4 (CIE 1931 color matching
functions, standard illuminants, metals, glasses and the RGB color spaces), stored exactly as pbrt-v4 builds it at
runtime. The conversion to rgb follows what pbrt-v4 would render with an rgb film:

- reflectances and other material and medium values (`eta`, `k`, `sigma_a`, ...) are seen under the illuminant of the
  color space, so a constant spectrum `c` becomes `rgb(c, c, c)`,
- light spectra (`L`, `I`, area lights, blackbody) and medium emission (`Le`) keep only their color with luminance 1,
  because pbrt-v4 divides the scale by the luminance of the spectrum (`scale`, `power` and `Lescale` stay separate
  parameters).

The data comes from [pbrt-v4](https://github.com/mmp/pbrt-v4) under the Apache License 2.0; it is generated into
`src/c/src/tinypbrt/detail/spectrum_data.c` by `tools/generate_spectrum_data.py`. See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

### Scene extensions

Data added after 2.0 does not change `tpbrt_scene_t`: it hangs on `scene.extensions`, a chain of structures that all
start with `tpbrt_scene_extension_t { type, size, next }` (like `pNext` in Vulkan). Look for the ones you know with
`tpbrt_scene_find_extension(&scene, type)` and cast the result to the structure of the type; a library that does not
write a type returns `TPBRT_NULL`. Extensions only ever grow at the end: `TPBRT_SCENE_EXTENSION_HAS(ext, type, field)`
tells if the library that wrote one knows a field. They are owned by the scene and freed by `tpbrt_scene_free`.

| Type                                        | Structure                      | Written with                                                                         |
|---------------------------------------------|--------------------------------|--------------------------------------------------------------------------------------|
| `TPBRT_SCENE_EXTENSION_TYPE_IMAGES`         | `tpbrt_scene_images_t`         | `LOAD_IMAGES` ([details](#images))                                                   |
| `TPBRT_SCENE_EXTENSION_TYPE_TEXTURE_IMAGES` | `tpbrt_scene_texture_images_t` | `APPLY_IMAGE_TEXTURE_PARAMS`, `GENERATE_TEXTURE_IMAGES` ([details](#texture-images)) |

### Error handling

All functions return `tpbrt_result_t`: `TPBRT_SUCCESS` (0) or one of the `TPBRT_ERROR_*` codes, like `VkResult` of
Vulkan. Loading stops at the first error and frees everything that was allocated, so a failed `tpbrt_scene_load_*`
needs no cleanup. `tpbrt_get_result_message` turns a code into a readable message:

```c
char message[128];
tpbrt_get_result_message(res, message, sizeof(message));
```

Parameters are matched by name **and** declared type, as in pbrt-v4: `Shape "sphere" "string radius" "big"`
(or `"integer radius" 2`) fails with `TPBRT_ERROR_PARAM_TYPE_MISMATCH` - *"Parameter is declared with a different type
than expected"*. `point`/`vector`/`normal` are accepted as synonyms of `point3`/`vector3`/`normal3`. Numbers are parsed
independently of the C locale, and a token must be a complete number (`1.5abc` or an
`integer` written as `2.0` is an error). Redefining a named material, medium, object or a texture of the same type is an
error (`TPBRT_ERROR_DUPLICATE_*`), like in pbrt-v4; `float` and `spectrum` textures have separate namespaces.

### C++ wrapper

`#include <tinypbrt/tinypbrt.hpp>` and link `tinypbrt::tinypbrt_cpp` (C++20). The wrapper is header-only and adds no
copies: every type is a small view over the C structure, so it is as fast as the C API (see
[Benchmarks](#benchmarks)).

The standard is detected like in mstd: C++20 is the minimum and a newer one (C++23, C++26) is used automatically when your
target is compiled with it (`__cplusplus`, `_MSVC_LANG`), the API is the same in every standard. Every enum has
`MinNum` and `MaxNum` (its lowest and highest value) and `tpbrt::to_string`, so `mstd::enum_range` goes over its values:
`for (const auto type : mstd::enum_range<tpbrt::shape_type>)`.
The wrapper is also a C++20 module ([C++ modules](#c-modules)).

```cpp
#include <tinypbrt/tinypbrt.hpp>

#include <cstdio>
#include <utility>

template<class... Fs> struct overloaded : Fs... { using Fs::operator()...; };

int main(int argc, char** argv) {
	if (argc < 2) { return 1; }
	auto loaded = tpbrt::load_scene_from_file(argv[1]);   // tpbrt::expected<tpbrt::scene>
	if (!loaded) {
		std::fprintf(stderr, "%s\n", tpbrt::get_result_message(loaded.error()).c_str());
		return 1;
	}
	const tpbrt::scene scene = std::move(*loaded);          // owns the C scene, frees it in the destructor

	for (const tpbrt::shape shape : scene.shapes()) {
		shape.visit(overloaded {
		  [](const tpbrt::shape_sphere_params& sphere) { std::printf("sphere r=%g\n", sphere.radius()); },
		  [](const tpbrt::shape_triangle_mesh_params& mesh) { std::printf("%zu vertices\n", mesh.p().size()); },
		  [](const auto&) {},
		});

		if (const auto material = scene.materials().at(shape.material())) {   // handle -> tpbrt::expected<material>
			std::printf("  material %s\n", tpbrt::to_string(material->type()).data());
		}
	}
	if (const auto gold = scene.materials().at("gold"); gold && gold->is_conductor()) { /* lookup by name */ }
}
```

| C                                                 | C++                                                                                                                                         |
|---------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------|
| `tpbrt_scene_t` + `tpbrt_scene_free`              | `tpbrt::scene` (RAII, move-only) or `tpbrt::scene_view` over a scene you own                                                                |
| `tpbrt_load_options_t`, `TPBRT_LOAD_OPTIONS_INIT` | `tpbrt::load_options` (defaults in the constructor, setters checked by asserts)                                                             |
| `tpbrt_allocator_t`, `tpbrt_texture_image_resolution_t` | `tpbrt::allocator` (from a C or any standard allocator; `options.allocator()` → `std::optional`), any callable returning `std::optional<mstd::uvec2>` |
| `tpbrt_warning_t`, `tpbrt_warning_callback_t`     | `tpbrt::warning`, any callable taking it (`options.set_warning_callback(...)`)                                                               |
| `tpbrt_scene_find_extension`                      | `find_extension(type)`, `find_extension<type>()`, `find_extension<tpbrt::scene_images>()`, `images()`, `texture_images()` → `std::optional` |
| `tpbrt_material_handle_t`, ...                    | `tpbrt::material_handle` = `tpbrt::handle<...>`: `idx()`, `is_valid()`                                                                      |
| `tpbrt_result_t` + output parameter               | `tpbrt::expected<T>` = `mstd::expected<T, tpbrt::result>` (`if (r)`, `*r`, `r->`, `error()`, `value_or()`, `transform()`, `and_then()`)      |
| `tpbrt_vec3_t`, `tpbrt_mat4_t`, ...               | `tpbrt::vec3`, `tpbrt::mat4`: `to_vec()` → `mstd::vec`, `to_mat()` → `mstd::mat` (column-major, transposed) |
| `tpbrt_string_t`                                  | `tpbrt::string` (`std::string_view`-like, comparable with strings)                                                                          |
| `{ data, count }` arrays and lists                | `tpbrt::array<...>`: `size()`, `[]`, `at()`, iterators, `std::ranges`                                             |
| `tpbrt_byte_t`, `tpbrt_int_t`, ...                | `tpbrt::byte_t` (= `std::byte`), `tpbrt::int_t`, ...                                                                                        |
| `type` + `as` union                               | `type()`, `is_xxx()`, `as_xxx()` → `std::optional`, `visit()`, `as<T>()`, `holds<T>()`                                                      |
| `tpbrt_get_material_by_handle` / `_by_name`       | `scene.materials().at(handle)` / `.at("name")` (also textures, media, objects, ...)                                                         |
| `tpbrt_result_t`, `TPBRT_ERROR_OUT_OF_MEMORY`     | `tpbrt::result`, `tpbrt::result::OutOfMemory` (the error type of `tpbrt::expected<T>`)                                                      |
| `TPBRT_SHAPE_TYPE_SPHERE`, ...                    | `enum class` with CamelCase values (`tpbrt::shape_type::Sphere`), `tpbrt::to_string(...)`                                                   |

Things worth knowing:

- **Views.** All wrappers (except `tpbrt::scene`) are non-owning, pointer-sized and cheap to copy - take them by value.
  They stay valid as long as the scene lives, also after the `tpbrt::scene` object was moved (the C data does not
  move, the moved-from scene is empty). `.native()` returns the C structure, so both APIs can be mixed freely.
- **Variants.** Every alternative of a variant is a distinct type, so `std::visit` always knows what it got: a blackbody
  temperature is `tpbrt::blackbody`, not a `float` like a constant spectrum, and `fbm`/`wrinkled`/`windy` textures have
  their own parameter types. `visit` returns `std::optional` with the visitor's result (empty for an unknown type), or
  nothing for a `void` visitor.
- **Errors.** Errors of the C library are values (`tpbrt::expected<T>` holds a value or a `tpbrt::result` error code,
  e.g. `OutOfMemory` when an allocation of the C library failed). Exceptions of the C++ standard library, of a standard
  allocator and of callbacks stay exceptions: they do not go through the C code, the load function throws them again.
  `tpbrt::expected<T>` is `mstd::expected<T, tpbrt::result>`, `std::expected` of C++23 in every standard: check it first,
  `*r`, `r->` and `r.value()` of an error and `r.error()` of a value are failed asserts, nothing is thrown. `operator[]` is
  checked by an assert too, `at()` returns an error. Lookups can be chained and new errors are made with
  `tpbrt::unexpected`:

  ```cpp
  const auto type = scene.materials().at("gold").transform([](const tpbrt::material& m) { return m.type(); });
  tpbrt::expected<int> f() { return tpbrt::unexpected(tpbrt::result::NotFound); }
  if (f() == tpbrt::result::NotFound) { ... }   // false also when there is a value
  ```

  The wrapper also works with `-fno-exceptions`.
- **Comparison and hashes.** Views compare by value (`==` and `<=>` compare the contents, not the addresses). Handles,
  `tpbrt::load_option_flags` and `tpbrt::string` have `std::hash` (e.g.
  `std::unordered_map<tpbrt::material_handle, my_material>`), the hash of strings is transparent; vectors and matrices
  have the hash of mstd after `to_vec()` and `to_mat()`.
- **Names.** `tpbrt::to_string` gives the names used in scene files for the enums which are read from a name in a scene
  file (`"trianglemesh"`). The other enums have the names of their C++ values: load option flags, extensions, results, the
  formats and channels of images (`"ConvertToRhs"`, `"TextureImages"`, `"OutOfMemory"`, `"GrayAlpha"`) and the enums which
  tell which field of a value is used, e.g. `tpbrt::spectrum_type` and `tpbrt::texture_handle_value_type` (`"TextureIdx"`).
- **Load options.** `tpbrt::load_options` starts with the defaults (no `TPBRT_LOAD_OPTIONS_INIT`), converts from flags
  and is a structural type, so it can be a template argument checked at compile time or a function argument checked at
  run time; both forms keep the name of the function and the options are optional in both:

  ```cpp
  using enum tpbrt::load_option_flag;
  auto a = tpbrt::load_scene_from_file("scene.pbrt");                                        // defaults
  auto b = tpbrt::load_scene_from_file<LoadImages | GenerateTextureImages>("scene.pbrt");    // static_assert(validate())
  auto c = tpbrt::load_scene_from_file("scene.pbrt", tpbrt::load_options(ConvertSphereToTriangleMesh).set_sphere_segments(64, 32));

  if (const auto images = b->find_extension<tpbrt::scene_images>()) {                         // or b->images()
      for (const tpbrt::image_handle handle : images->textures()) {                            // one per texture
          if (const auto image = images->at(handle)) { std::printf("%u x %u\n", image->width(), image->height()); }
      }
  }
  ```

- **Callbacks and allocators.** The resolution of texture images is chosen by any callable returning
  `std::optional<mstd::uvec2>` (`width()`, `height()`; `std::nullopt` or a width or height of 0 = no image). A lambda
  without captures is passed by value and also works in options given as a template argument, a callable with state is
  passed by reference and has to live until the loading ends. `tpbrt::allocator` (`allocator.hpp`) wraps a
  `tpbrt_allocator_t` or any standard allocator (`std::allocator`, `std::pmr::polymorphic_allocator`, ...): an allocator
  with state is used by reference and has to live until the scene is freed, one without state is made by
  `tpbrt::allocator::of<std::allocator<std::byte>>()` (also `constexpr`). Standard allocators cannot resize a block (the
  library allocates a new one and copies the data), so an allocator with
  `pointer reallocate(pointer ptr, size_type old_count, size_type new_count)` is used for it instead.
  `options.allocator()` returns `std::optional<tpbrt::allocator>` (`std::nullopt` = `malloc`/`realloc`/`free`):

  ```cpp
  std::pmr::monotonic_buffer_resource resource;
  std::pmr::polymorphic_allocator<std::byte> polymorphic(&resource);
  const tpbrt::allocator allocator(polymorphic);

  const auto options = tpbrt::load_options(GenerateTextureImages)
                           .set_texture_image_size({ 256, 256 })
                           .set_texture_image_resolution([](const tpbrt::texture& texture, const tpbrt::textures_list&,
                                                            const mstd::uvec2& size) -> std::optional<mstd::uvec2> {
                               if (texture.name().to_string_view() == "sky") { return std::nullopt; }
                               return size;
                           })
                           .set_warning_callback([](const tpbrt::warning warning) {
                               std::cerr << tpbrt::to_string(warning) << '\n';
                           })
                           .set_allocator(allocator);
  auto d = tpbrt::load_scene_from_file("scene.pbrt", options);
  ```

- **Asserts.** Mistakes of the program (an index out of range in `operator[]`, invalid load options) write a message
  to stderr with `tpbrt_assert` (an assert of [mstd](https://github.com/MAIPA01/mstd)) and stop debug builds; in a
  constant expression they are compile errors. With `TINYPBRT_DISABLE_ASSERT_ON_RELEASE` they are removed from release builds
  (`NDEBUG`); the ones of `tpbrt::expected` are from mstd (`MSTD_DISABLE_ASSERT_ON_RELEASE`). The C
  library has no asserts: everything it checks comes from files or the caller and is returned as a `tpbrt_result_t`.

## Usage examples

### Quick start

```c
#include <stdio.h>

#include <tinypbrt/tinypbrt.h>

int main(int argc, char** argv) {
	if (argc < 2) {
		fprintf(stderr, "usage: %s scene.pbrt\n", argv[0]);
		return 1;
	}

	tpbrt_scene_t scene;
	const tpbrt_result_t res = tpbrt_scene_load_from_file(argv[1], &scene);
	if (res != TPBRT_SUCCESS) {
		char message[128];
		tpbrt_get_result_message(res, message, sizeof(message));
		fprintf(stderr, "failed to load %s: %s (%d)\n", argv[1], message, (int)res);
		return 1; // on error the scene is already freed
	}

	printf("film:   %ux%u -> %.*s\n", scene.film.x_resolution, scene.film.y_resolution, (int)scene.film.file_name.size,
	  scene.film.file_name.data);
	printf("shapes: %zu, lights: %zu, materials: %zu, textures: %zu\n", scene.shapes.count,
	  scene.lights.lights_sources.count, scene.materials.count, scene.textures.count);

	for (size_t i = 0; i < scene.shapes.count; ++i) {
		const tpbrt_shape_t* shape = &scene.shapes.shapes[i];

		// object -> world matrix (row-major: m[row * 4 + column])
		const tpbrt_mat4_t* object_to_world = NULL;
		tpbrt_get_transform(&scene.transforms, shape->transform.start_transform, &object_to_world);

		const tpbrt_material_t* material = NULL;
		tpbrt_get_material_by_handle(&scene.materials, shape->material, &material);

		if (shape->type == TPBRT_SHAPE_TYPE_SPHERE) {
			printf("sphere r=%g at (%g %g %g)\n", shape->as.sphere.radius, object_to_world->m[3], object_to_world->m[7],
			  object_to_world->m[11]);
		}
		else if (shape->type == TPBRT_SHAPE_TYPE_TRIANGLE_MESH) {
			printf("triangle mesh: %zu vertices, %zu triangles\n", shape->as.triangle_mesh.p.count,
			  shape->as.triangle_mesh.indices.count / 3);
		}
		(void)material;
	}

	tpbrt_scene_free(&scene);
	return 0;
}
```

Scenes can also be parsed from memory. The second argument is the directory used to resolve
`Include`/`Import` paths:

```c
const char* source =
    "Camera \"perspective\" \"float fov\" 45\n"
    "WorldBegin\n"
    "Include \"geometry.pbrt\"\n";

tpbrt_scene_t scene;
tpbrt_result_t res = tpbrt_scene_load_from_memory(source, "assets/scenes", &scene);
```

#### Compressed scene files

With `-DTINYPBRT_ENABLE_LOAD_GZIP=ON` (off by default) a scene file whose name ends with `.gz` is decompressed in memory:
the file given to `tpbrt_scene_load_from_file` and the files of `Include` and `Import` (big scenes for pbrt-v4 are often
split into `geometry.pbrt.gz`, ...). A damaged file (its checksum is checked) or one larger than 2 GB is
`TPBRT_ERROR_INVALID_GZIP`. Without the option every `.gz` file is `TPBRT_ERROR_FEATURE_DISABLED`. Other compressed files
(e.g. `.ply.gz` of `plymesh`) are given to you as file names, like the other external assets.

### Examples

[`examples/`](examples) contains small C11 programs built on the public API (`-DTINYPBRT_BUILD_EXAMPLES=ON`, on by
default when tinypbrt is the top-level project), together with two scenes in `examples/scenes`:

| Example            | Shows                                                                                                     |
|--------------------|-----------------------------------------------------------------------------------------------------------|
| `quickstart`       | the program from [Quick start](#quick-start)                                                              |
| `scene_info`       | camera, film, sampler, integrator, filter and accelerator settings; shapes, materials, textures and media |
| `load_from_memory` | parsing from memory, `Include` relative to a working directory, error codes and messages                  |
| `materials`        | shape → material → texture handles, inline values vs. texture references, lookup by name                  |
| `lights`           | light sources in world space (`from`/`to` transformed by the light's CTM), area lights on shapes          |
| `export_obj`       | converting meshes, spheres, cylinders, disks and object instances to a Wavefront OBJ file                 |

The C++20 versions in [`examples/cpp`](examples/cpp) use the wrapper (built when `TINYPBRT_BUILD_CPP_WRAPPER=ON`). Every
example is also a ctest test: the comment at the top of its source lists the lines it has to print (`// Output:`).

| Example                           | Shows                                                                                    |
|-----------------------------------|------------------------------------------------------------------------------------------|
| `tinypbrt-cpp-example-quickstart` | RAII scene, `visit` with overloaded lambdas, handle lookups returning `tpbrt::expected`  |
| `tinypbrt-cpp-example-scene_info` | settings via `tpbrt::to_string`, a generic visitor with `if constexpr`, lights, textures |
| `tinypbrt-cpp-example-materials`  | `std::views::filter` / `std::ranges::count_if` on lists, lookup by name, texture handles |

```sh
./build/examples/tinypbrt-example-scene_info examples/scenes/forest.pbrt
./build/examples/tinypbrt-example-export_obj examples/scenes/forest.pbrt forest.obj
./build/examples/tinypbrt-cpp-example-materials examples/scenes/cornell_box.pbrt gold
```

[`examples/cpm_project`](examples/cpm_project) is a standalone CMake project that pulls tinypbrt with CPM, exactly as
described above. Pass `-DCPM_tinypbrt_SOURCE=/path/to/tinypbrt` to build it against a local checkout.

## Benchmarks

`tinypbrt-benchmarks` (Google Benchmark, `-DTINYPBRT_BUILD_BENCHMARKS=ON`, preset `linux-clang-benchmarks`) loads
generated scenes of growing size, each stressing a different part of the parser: many shapes with their own transforms,
one large triangle mesh (number parsing), named materials and textures (name lookups), object instances, shared transforms
(matrix deduplication), deeply nested attributes and a mixed scene. It also measures handle resolution and lookups by
name on a loaded scene, and the cost of the C++ wrapper: every `BM_<what>_cpp*` benchmark has a twin `BM_<what>_c` doing
the same work with the C API (loading, iterating shapes with `visit`/`as_xxx()`, iterating a 1M-vertex mesh, lookup by
name). Use a Release build:

```sh
cmake --preset linux-clang-benchmarks
cmake --build --preset linux-clang-benchmarks
./build/linux-clang-benchmarks/benchmarks/tinypbrt-benchmarks
./build/linux-clang-benchmarks/benchmarks/tinypbrt-benchmarks --benchmark_filter=triangle_mesh
./build/linux-clang-benchmarks/benchmarks/tinypbrt-benchmarks my_scene.pbrt other.pbrt   # also time your own files
./build/linux-clang-benchmarks/benchmarks/tinypbrt-benchmarks --benchmark_format=json > before.json
```

`bytes_per_second` is the parser throughput, `items_per_second` the number of scene elements (shapes, vertices,
instances...) per second. Compare two JSON runs with
[`tools/compare.py`](https://github.com/google/benchmark/blob/main/docs/tools.md) from Google Benchmark; on a shared or
busy machine compare the medians of repetitions (`--benchmark_repetitions=10`) and the number of instructions
(`valgrind --tool=callgrind`). CI runs them on every push and keeps the JSON as an artifact (shared runners are noisy).

## Development

The C library is in [`src/c`](src/c) (`include`: public headers, `src`: sources and internal headers), the C++ wrapper in
[`src/cpp`](src/cpp) (`include`: headers, `module`: `import tinypbrt;`).

```sh
git clone https://github.com/MAIPA01/tinypbrt.git
cd tinypbrt
cmake --preset linux-gcc-debug-cpp20        # or linux-clang-*, x64-*, msvc-x64-*, macos-clang-* (cmake --list-presets)
cmake --build --preset linux-gcc-debug-cpp20
ctest --preset linux-gcc-debug-cpp20
```

The presets cover every supported standard (`cpp20` with C11, `cpp23` with C17, `cpp26` with C23, Debug and Release) on
Linux (GCC, Clang), Windows (Clang x64/x86, MSVC x64; MSVC C++26 through
[`cmake/msvc_cxx26.cmake`](cmake/msvc_cxx26.cmake)) and macOS, and the checks: `linux-clang-modules`,
`msvc-x64-modules`, `linux-gcc-shared`, `linux-clang-coverage`, `linux-clang-tidy`, `linux-gcc-sanitizers`,
`linux-clang-sanitizers`, `linux-clang-thread-sanitizer`, `linux-clang-fuzzers`, `linux-clang-benchmarks` and
`linux-docs`. `python3 tools/verify/verify.py` (`quick`) or `python3 tools/verify/verify.py full` runs the checks of CI
locally on the same presets (logs in `build/verify/`).

- **Tests.** `tinypbrt-tests` (GoogleTest) covers the parser, parameters, every directive and object type, error paths,
  null arguments, running out of memory at any allocation and the allocators; `tinypbrt-c-api-tests` checks that the
  public headers compile and work as strict C (C11 or `CMAKE_C_STANDARD`); `tinypbrt-cpp-tests` tests the wrapper (every
  variant alternative, every enum against the C parser, asserts, lookups, threads, that whole scenes read through the
  wrapper give the same values as the C API); `tinypbrt-no-exceptions-test` builds the wrapper with `-fno-exceptions`;
  `tinypbrt-module-tests` uses `import tinypbrt;`; the target `tinypbrt_header_check` compiles every public header on
  its own (C headers also as C).
- **Format.** `cmake --build <build> --target tinypbrt_format` (or `tinypbrt_format_check`), clang-format 23.1.5.
- **clang-tidy.** The `linux-clang-tidy` preset (`TINYPBRT_ENABLE_CLANG_TIDY=ON`, clang-tidy 23.1.6) checks the C++ code
  while it is built, also `tinypbrt_header_check`: `cmake --build --preset linux-clang-tidy --target all tinypbrt_header_check`.
  The C code keeps its own configuration ([`src/c/src/.clang-tidy`](src/c/src/.clang-tidy)).
- **Coverage.** `cmake --build --preset linux-clang-coverage --target coverage_report_tinypbrt-tests` runs every test
  and writes an HTML report with MC/DC to `build/linux-clang-coverage/coverage_report/index.html`;
  `python3 tools/coverage/check_coverage.py build/linux-clang-coverage 95 95 90 --c-branches 80` checks the minimums of CI
  (lines and functions of the library, branches of the C++ wrapper and of the C library, which checks every pointer also
  in its internal functions).
- **Install test.** `./install_test.sh` (or `install_test.bat`) installs tinypbrt into `dist` and builds the tests and
  examples against it:
  `./install_test.sh -DTINYPBRT_BUILD_MODULES=ON -DTINYPBRT_ENABLE_LOAD_IMAGES=ON -DTINYPBRT_ENABLE_LOAD_GZIP=ON`.
- **Sanitizers.** `linux-gcc-sanitizers`, `linux-clang-sanitizers` (AddressSanitizer, UndefinedBehaviorSanitizer) and
  `linux-clang-thread-sanitizer` (with `TSAN_OPTIONS=halt_on_error=1`).
- **Fuzzing.** `linux-clang-fuzzers` builds `fuzz_scene` (libFuzzer, the parser with random load options), also a short
  ctest; run it longer with `./build/linux-clang-fuzzers/tests/fuzz_scene corpus -dict=tests/fuzz/fuzz_scene.dict
  -max_total_time=120`.
- **Benchmarks.** [Benchmarks](#benchmarks).
- **Documentation.** `cmake --build --preset linux-docs --target tinypbrt_docs` runs Doxygen with the
  [`Doxyfile`](Doxyfile) and writes `build/linux-docs/docs/html/index.html`; this README is the main page, more pages are
  in [`docs/pages`](docs/pages). Every public entity is documented, CI fails on any warning. The documentation and the
  coverage report of `main` are published on GitHub Pages by [`docs.yml`](.github/workflows/docs.yml) (in the settings
  of the repository: *Pages → Source: GitHub Actions*).

GitHub Actions ([`ci.yml`](.github/workflows/ci.yml)) check every push and pull request: clang-format, the version,
Debug and Release builds with the tests on GCC, Clang, Apple Clang, MSVC and clang-cl in C++20 with C11, C++23 with C17
and C++26 with C23 (also the oldest compilers and a shared library), the newest GCC and Clang in C++26 with C23, the
module, the installation, clang-tidy, the sanitizers, ThreadSanitizer, the fuzzer, the benchmarks, the coverage minimums
and the documentation.

### Versioning


`python3 tools/update_version.py vx.y.z` sets the version everywhere at once: `project(tinypbrt VERSION x.y.z ...)` in
the main `CMakeLists.txt`, the version macros and the date of the last update (`TPBRT_LAST_UPDATE_DATE`, `--keep-date`
keeps it), `PROJECT_NUMBER` of the `Doxyfile`, this README (`@vx.y.z`, `GIT_TAG vx.y.z`, `find_package(tinypbrt x.y)`)
and [`examples/cpm_project`](examples/cpm_project), and it adds a `## x.y.z` section to [`CHANGELOG.md`](CHANGELOG.md).
The library (`VERSION`/`SOVERSION`), the installed package version files and the Doxygen documentation read
`PROJECT_VERSION`. Configuring tinypbrt as the top-level project also writes the version of `project()` into the other
files ([`cmake/version_sync.cmake`](cmake/version_sync.cmake), `TINYPBRT_SYNC_VERSION`); the `tinypbrt-version-check`
test fails when they are out of date, and CI runs `tools/update_version.py <version> --keep-date`, which has to change
nothing. Push the matching
`vx.y.z` git tag when releasing, so the CPM and FetchContent snippets work.

The version is also available in C and C++ code (`tinypbrt/detail/version.h`, included by every header of tinypbrt):

```c
#if TPBRT_VERSION_INT >= 20100 /* x * 10000 + y * 100 + z */
printf("tinypbrt %s (%d.%d.%d)\n", TPBRT_VERSION, TPBRT_VERSION_MAJOR, TPBRT_VERSION_MINOR, TPBRT_VERSION_PATCH);
#endif
```

Macros are not exported by `import tinypbrt;`: include `<tinypbrt/detail/version.h>` next to the import.

### Releases


A pushed `vx.y.z` tag publishes a GitHub release ([`.github/workflows/release.yml`](.github/workflows/release.yml)):

1. `python3 tools/update_version.py vx.y.z` (the version in `project()`, the version macros, README and
   `examples/cpm_project`),
2. fill in the new `## x.y.z` section of [`CHANGELOG.md`](CHANGELOG.md) - it becomes the description of the release,
3. `git tag vx.y.z && git push origin vx.y.z` (a tag with `-`, e.g. `v2.1.0-rc1`, is a pre-release).

The workflow fails when the tag, `CMakeLists.txt`, the versioned files or `CHANGELOG.md` do not match. The release has a
package for Linux (x64), Windows (x64, MSVC) and macOS (arm64): `cmake --install` of a Release static library with
image loading and `.gz` files (the only compiled part), the C and C++ headers, the interface of the module
(`tinypbrt.mpp`), the CMake packages and the licenses. Like fmt in the package of mstd, mstd and fmt are not in it: the workflow installs mstd
first and builds tinypbrt with `TINYPBRT_MSTD_EXTERNAL=ON`, install mstd next to the package to use it. Every
package is checked by building [`tests/install`](tests/install) against it (with `import tinypbrt;` on Linux and
Windows; Apple Clang has no `clang-scan-deps` for modules); point `CMAKE_PREFIX_PATH` at the unpacked directory and at
mstd to use it. The packages are built by [`.github/workflows/package.yml`](.github/workflows/package.yml), which CI also
runs for every pull request, so a tag only publishes packages that were already built and checked.

## Changelog

The changes of every version are in [CHANGELOG.md](CHANGELOG.md).

## License

tinypbrt is released under the BSD 3-Clause License with an attribution requirement - see
[LICENSE](LICENSE) for the full terms.

The spectral data in `src/c/src/tinypbrt/detail/spectrum_data.c` comes from pbrt-v4 and stays under the Apache License
2.0 ([licenses/pbrt-v4-LICENSE.txt](licenses/pbrt-v4-LICENSE.txt)) - see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
With `TINYPBRT_ENABLE_LOAD_IMAGES` the library also contains stb_image (MIT or public domain), tinyexr (BSD 3-Clause,
with notices of fpnge and fpng) and Zstandard (BSD 3-Clause), with `TINYPBRT_ENABLE_LOAD_GZIP`
stb_image; their licenses are in [`licenses/`](licenses). All of them are installed to
`share/doc/tinypbrt` together with `LICENSE`.

## Acknowledgments

- [pbrt-v4](https://github.com/mmp/pbrt-v4) by Matt Pharr, Wenzel Jakob and Greg Humphreys: the scene format and the
  spectral data
- [mstd](https://github.com/MAIPA01/mstd) and [{fmt}](https://github.com/fmtlib/fmt): flags, asserts and vectors of the
  C++ wrapper
- [stb_image](https://github.com/nothings/stb) and [tinyexr](https://github.com/syoyo/tinyexr): image loading
  and the decompression of `.gz` files
- [GoogleTest](https://github.com/google/googletest), [Google Benchmark](https://github.com/google/benchmark) and
  [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake)
