# Image loading (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES, the code sees TPBRT_LOAD_IMAGES): reading image files with
# stb_image for PNG, JPEG, TGA, BMP, HDR, ... and tinyexr (v3, pure C11) for EXR; PFM is read by tinypbrt itself. Without
# the option none of it is compiled. Both libraries are downloaded with CPM by default and compiled into
# tinypbrt with the allocator of the scene, or taken from the parent project:
#   TINYPBRT_STB_IMAGE_EXTERNAL      stb_image.h found with find_path (hint: TINYPBRT_STB_IMAGE_INCLUDE_DIR); tinypbrt
#                                    compiles it with STB_IMAGE_STATIC, so another copy in the program does not clash.
#   TINYPBRT_TINYEXR_EXTERNAL        a target of tinyexr v3 (the exr.h API) in TINYPBRT_TINYEXR_TARGET, optionally from
#                                    find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG). exr.h comes from the target, or
#                                    from TINYPBRT_TINYEXR_INCLUDE_DIR.
# The functions of tinyexr have C names (exr_*): a static tinypbrt with the built-in tinyexr cannot be linked with
# another tinyexr v3, use TINYPBRT_TINYEXR_EXTERNAL then (a shared tinypbrt hides it).

option(TINYPBRT_ENABLE_LOAD_IMAGES      "Read images of the scene with stb_image and tinyexr (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES)" OFF)
option(TINYPBRT_STB_IMAGE_EXTERNAL      "Use stb_image.h from the system or the parent project instead of downloading it"   OFF)
option(TINYPBRT_TINYEXR_EXTERNAL        "Use a tinyexr v3 target from the parent project instead of downloading tinyexr"   OFF)

set(TINYPBRT_STB_IMAGE_GIT_TAG  "6b5799bae8a1fe3792691ef4b72ae26434c3e799" CACHE STRING "Commit of nothings/stb downloaded for stb_image (v2.34)")
# not a cache variable: the glue is written for this version (the pure C11 library, 3.x)
set(TINYPBRT_TINYEXR_VERSION    "3.4.0")
set(TINYPBRT_TINYEXR_PACKAGE    "" CACHE STRING "Package of an external tinyexr (find_package CONFIG), empty when the target comes from the parent project")
set(TINYPBRT_TINYEXR_TARGET     "" CACHE STRING "Target of an external tinyexr v3")

# sources of src/src/tinypbrt/detail that read image files, src/CMakeLists.txt leaves them out of the library
set(TINYPBRT_LOAD_IMAGES_SOURCES_REGEX "/image_(load|decode[a-z_]*)\\.c$")

if (NOT TINYPBRT_ENABLE_LOAD_IMAGES)
    set(TINYPBRT_LOAD_IMAGES_LICENSES)
    function(tinypbrt_configure_load_images TARGET)
    endfunction()
    return()
endif()

# region STB_IMAGE
if (TINYPBRT_STB_IMAGE_EXTERNAL)
    find_path(TINYPBRT_STB_IMAGE_INCLUDE_DIR stb_image.h PATH_SUFFIXES stb REQUIRED)
else()
    CPMAddPackage(
            NAME stb
            GITHUB_REPOSITORY nothings/stb
            GIT_TAG ${TINYPBRT_STB_IMAGE_GIT_TAG}
            DOWNLOAD_ONLY YES
    )
    set(TINYPBRT_STB_IMAGE_INCLUDE_DIR ${stb_SOURCE_DIR} CACHE PATH "Directory of stb_image.h" FORCE)
endif()
# endregion

# region TINYEXR
if (TINYPBRT_TINYEXR_EXTERNAL)
    if (TINYPBRT_TINYEXR_PACKAGE)
        find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG REQUIRED)
    endif()
    if (NOT TINYPBRT_TINYEXR_TARGET OR NOT TARGET ${TINYPBRT_TINYEXR_TARGET})
        message(FATAL_ERROR "tinypbrt: TINYPBRT_TINYEXR_EXTERNAL is ON but TINYPBRT_TINYEXR_TARGET "
                            "('${TINYPBRT_TINYEXR_TARGET}') is not a target")
    endif()
    get_target_property(TINYPBRT_TINYEXR_TARGET_INCLUDES ${TINYPBRT_TINYEXR_TARGET} INTERFACE_INCLUDE_DIRECTORIES)
    if (NOT TINYPBRT_TINYEXR_TARGET_INCLUDES)
        find_path(TINYPBRT_TINYEXR_INCLUDE_DIR exr.h PATH_SUFFIXES include REQUIRED)
    endif()
    set(TINYPBRT_TINYEXR_SOURCES)
else()
    CPMAddPackage(
            NAME tinyexr
            GITHUB_REPOSITORY syoyo/tinyexr
            VERSION ${TINYPBRT_TINYEXR_VERSION}
            # a path without submodules: the optional ZFP submodule (not used here) is not cloned
            GIT_SUBMODULES "include"
            DOWNLOAD_ONLY YES
    )
    # the reading part of the library: no stdio (tinypbrt reads the files), no writer, tone mapping, spectral helpers,
    # GPU backends or libdeflate (the in-tree zlib uses the allocator); zstd is a compression of OpenEXR files
    file(GLOB TINYPBRT_TINYEXR_SOURCES CONFIGURE_DEPENDS ${tinyexr_SOURCE_DIR}/src/*.c)
    list(FILTER TINYPBRT_TINYEXR_SOURCES EXCLUDE REGEX
            "/exr_(stdio|freestanding|writer|tonemap|spectral|gpu_cuda|vk_vulkan|libdeflate)\\.c$")
    list(APPEND TINYPBRT_TINYEXR_SOURCES ${tinyexr_SOURCE_DIR}/deps/zstd/tinyexr_zstd.c)
    set(TINYPBRT_TINYEXR_INCLUDE_DIR ${tinyexr_SOURCE_DIR}/include)
    set(TINYPBRT_TINYEXR_PRIVATE_INCLUDE_DIRS ${tinyexr_SOURCE_DIR}/src ${tinyexr_SOURCE_DIR}/deps/zstd)
endif()
# endregion

# reading image files: left out of the glob of src/CMakeLists.txt (TINYPBRT_LOAD_IMAGES_SOURCES_REGEX) and added here
set(TINYPBRT_LOAD_IMAGES_DIR ${PROJECT_SOURCE_DIR}/src/src/tinypbrt/detail)
set(TINYPBRT_LOAD_IMAGES_SOURCES
        ${TINYPBRT_LOAD_IMAGES_DIR}/image_load.c
        ${TINYPBRT_LOAD_IMAGES_DIR}/image_decode.c
        ${TINYPBRT_LOAD_IMAGES_DIR}/image_decode_stb.c
        ${TINYPBRT_LOAD_IMAGES_DIR}/image_decode_exr.c
)

# stb_image is compiled by its decoder file, tinyexr from its own sources: not our code to lint or to warn about
set(TINYPBRT_LOAD_IMAGES_QUIET_SOURCES ${TINYPBRT_LOAD_IMAGES_DIR}/image_decode_stb.c ${TINYPBRT_TINYEXR_SOURCES})

# licenses of the code compiled into the library, installed next to the license of tinypbrt
set(TINYPBRT_LOAD_IMAGES_LICENSES ${PROJECT_SOURCE_DIR}/licenses/stb-LICENSE.txt)
if (NOT TINYPBRT_TINYEXR_EXTERNAL)
    list(APPEND TINYPBRT_LOAD_IMAGES_LICENSES
            ${PROJECT_SOURCE_DIR}/licenses/tinyexr-LICENSE.txt
            ${PROJECT_SOURCE_DIR}/licenses/tinyexr-NOTICE.txt
            ${PROJECT_SOURCE_DIR}/licenses/zstd-LICENSE.txt
    )
endif()

# Adds image loading to a tinypbrt library target (called for the library and its static copy used by the tests). Source
# file properties belong to a directory, so the function has to run in the directory of the target.
function(tinypbrt_configure_load_images TARGET)
    set_source_files_properties(${TINYPBRT_LOAD_IMAGES_QUIET_SOURCES} PROPERTIES
            SKIP_PRECOMPILE_HEADERS ON
            COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>"
    )
    if (TINYPBRT_TINYEXR_PRIVATE_INCLUDE_DIRS)
        set_source_files_properties(${TINYPBRT_TINYEXR_SOURCES} PROPERTIES
                INCLUDE_DIRECTORIES "${TINYPBRT_TINYEXR_PRIVATE_INCLUDE_DIRS}"
        )
        # the GCC builtins tinyexr calls without a guard, for MSVC (clang-cl has them)
        set_property(SOURCE ${TINYPBRT_TINYEXR_SOURCES} APPEND PROPERTY COMPILE_OPTIONS
                "$<$<C_COMPILER_ID:MSVC>:/FI${TINYPBRT_LOAD_IMAGES_DIR}/tinyexr_msvc.h>"
        )
    endif()
    if (TINYPBRT_ENABLE_CLANG_TIDY)
        foreach(QUIET_SOURCE ${TINYPBRT_LOAD_IMAGES_QUIET_SOURCES})
            tinypbrt_disable_clang_tidy_for_file(${QUIET_SOURCE})
        endforeach()
    endif()

    target_sources(${TARGET} PRIVATE ${TINYPBRT_LOAD_IMAGES_SOURCES} ${TINYPBRT_TINYEXR_SOURCES})
    target_compile_definitions(${TARGET} PRIVATE TPBRT_LOAD_IMAGES)
    target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_STB_IMAGE_INCLUDE_DIR})
    if (TINYPBRT_TINYEXR_INCLUDE_DIR)
        target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_TINYEXR_INCLUDE_DIR})
    endif()
    if (TINYPBRT_TINYEXR_EXTERNAL)
        target_link_libraries(${TARGET} PRIVATE ${TINYPBRT_TINYEXR_TARGET})
    endif()
endfunction()
