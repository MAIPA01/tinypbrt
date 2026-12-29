# API overview {#api_overview}

The format of the scene files is described in @ref pbrt_v4_format.

| Header                           | Contents                                                                                          |
|----------------------------------|---------------------------------------------------------------------------------------------------|
| `tinypbrt/tinypbrt.h`            | everything (include this one)                                                                     |
| `tinypbrt/detail/scene.h`        | `tpbrt_scene_t`, `tpbrt_scene_load_from_file`, `tpbrt_scene_load_from_memory`, `tpbrt_scene_free` |
| `tinypbrt/detail/load_options.h` | `tpbrt_load_options_t`, `TPBRT_LOAD_OPTIONS_INIT`, flags for `tpbrt_scene_load_*_ex`              |
| `tinypbrt/detail/allocator.h`    | `tpbrt_allocator_t` (custom allocator of a scene)                                                 |
| `tinypbrt/detail/result.h`       | `tpbrt_result_t` (`TPBRT_SUCCESS`, `TPBRT_ERROR_*`), `tpbrt_get_result_message`                   |
| `tinypbrt/detail/extension.h`    | `tpbrt_scene_extension_t`, `tpbrt_scene_find_extension`                                           |
| `tinypbrt/detail/image.h`        | images and texture images extensions (`tpbrt_scene_images_t`, `tpbrt_scene_texture_images_t`)    |
| `tinypbrt/detail/material.h`     | materials, `tpbrt_get_material_by_name`, `tpbrt_get_material_by_handle`                           |
| `tinypbrt/detail/texture.h`      | textures and texture handles                                                                      |
| `tinypbrt/detail/transform.h`    | the shared matrix pool, `tpbrt_get_transform`                                                     |
| `tinypbrt/detail/version.h`      | `TPBRT_VERSION` ("x.y.z"), `TPBRT_VERSION_INT`, `TPBRT_VERSION_MAJOR`/`MINOR`/`PATCH`             |

## C++20 wrapper

| Header                                 | Contents                                                                                                    |
|----------------------------------------|-------------------------------------------------------------------------------------------------------------|
| `tinypbrt/tinypbrt.hpp`                | everything (include this one), namespace `tpbrt`                                                            |
| `tinypbrt/detail/cpp/scene.hpp`        | `tpbrt::scene` (owns the C scene), `tpbrt::scene_view`, `tpbrt::load_scene_from_file`/`_memory`             |
| `tinypbrt/detail/cpp/load_options.hpp` | `tpbrt::load_options`, `tpbrt::load_option_flag(s)` (`mstd::flags`), sizes as `mstd::uvec2` |
| `tinypbrt/detail/cpp/allocator.hpp`    | `tpbrt::allocator` (wrapper of `tpbrt_allocator_t` and of standard allocators)                              |
| `tinypbrt/detail/cpp/extension.hpp`    | `tpbrt::scene_extension`, `tpbrt::scene_extension_type`                                                     |
| `tinypbrt/detail/cpp/image.hpp`        | `tpbrt::image`, `tpbrt::scene_images`, `tpbrt::scene_texture_images`                                        |
| `tinypbrt/detail/cpp/result.hpp`       | `tpbrt::result`, `tpbrt::expected<T>`, `tpbrt::unexpected`, `tpbrt::to_string(result)` (name), `tpbrt::get_result_message` (message) |
| `tinypbrt/detail/cpp/common.hpp`       | `tpbrt::string`, `tpbrt::array` (views or owning, see its docs), `tpbrt::handle<T>`, `std::hash` of handles and strings |
| `tinypbrt/detail/cpp/math.hpp`         | `tpbrt::vec2/3/4`, `tpbrt::mat4` (`to_vec()`, `to_mat()`: types of mstd), arrays of numbers                 |
| `tinypbrt/detail/cpp/exceptions.hpp`   | internal: exceptions of callbacks and allocators, thrown again after the C functions                        |
| `tinypbrt/detail/cpp/assert.hpp`       | `tpbrt_assert` (mstd assert, off in release with `TPBRT_DISABLE_ASSERT_ON_RELEASE`)                         |
| `tinypbrt/detail/cpp/fwd.hpp`          | forward declarations, scalar aliases (`tpbrt::byte_t` = `std::byte`) and constants                          |
| `tinypbrt/detail/cpp/config.hpp`       | detection of the C++ standard (internal `_TPBRT_HAS_CXX20/23/26`): C++20 minimum, newer ones used inside |
| `src/module/tinypbrt.mpp`              | `import tinypbrt;` (`TINYPBRT_BUILD_MODULES`, `tinypbrt::modules`): namespace `tpbrt` and the mstd types of the API |

Every C struct has a view type of the same name without the `tpbrt_` prefix and `_t` suffix (`tpbrt_material_t` →
`tpbrt::material`). Views do not own memory, they point into the scene and are valid as long as the scene lives.
Tagged unions are exposed as `std::variant` (`visit`, `to_variant`, `as<T>()`, `holds<T>()` and `as_xxx()`/`is_xxx()`),
handles (`tpbrt::handle<T>`: `idx()`, `is_valid()`) and names are resolved with `at()` of the matching list, which returns `tpbrt::expected<T>`.

## Examples

- @ref examples/quickstart/main.c "quickstart"
- @ref examples/scene_info/main.c "scene_info"
- @ref examples/materials/main.c "materials"
- @ref examples/cpp/quickstart/main.cpp "C++ quickstart"
- @ref examples/cpp/scene_info/main.cpp "C++ scene_info"
- @ref examples/cpp/materials/main.cpp "C++ materials"
