# Image loading (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES): stb_image for PNG, JPEG, TGA, BMP, HDR, ... and tinyexr for EXR.
# PFM is read by tinypbrt itself. Both libraries are downloaded with CPM by default, or taken from the parent project:
#   TINYPBRT_USE_EXTERNAL_STB_IMAGE  stb_image.h found with find_path (hint: TINYPBRT_STB_IMAGE_INCLUDE_DIR); tinypbrt
#                                    compiles it with STB_IMAGE_STATIC, so another copy in the program does not clash.
#   TINYPBRT_USE_EXTERNAL_TINYEXR    a tinyexr library target that brings the implementation: TINYPBRT_TINYEXR_TARGET, or
#                                    the target of find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG) (tinyexr::tinyexr,
#                                    unofficial::tinyexr::tinyexr). tinyexr.h comes from the target, or from
#                                    TINYPBRT_TINYEXR_INCLUDE_DIR (found next to the sources of the target).
# The built-in tinyexr decodes ZIP with the zlib of stb_image, so miniz is not needed. tinyexr is C++, so with image
# loading the C library needs the C++ runtime (CMake links it automatically). Its API has C names: a static tinypbrt
# with the built-in tinyexr cannot be linked with another tinyexr, use TINYPBRT_USE_EXTERNAL_TINYEXR then (a shared
# tinypbrt hides it).

option(TINYPBRT_ENABLE_LOAD_IMAGES      "Read images of the scene with stb_image and tinyexr (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES)" OFF)
option(TINYPBRT_USE_EXTERNAL_STB_IMAGE  "Use stb_image.h from the system or the parent project instead of downloading it"   OFF)
option(TINYPBRT_USE_EXTERNAL_TINYEXR    "Use a tinyexr target from the parent project instead of downloading tinyexr"      OFF)

set(TINYPBRT_STB_IMAGE_GIT_TAG  "6b5799bae8a1fe3792691ef4b72ae26434c3e799" CACHE STRING "Commit of nothings/stb downloaded for stb_image (v2.34)")
set(TINYPBRT_TINYEXR_VERSION    "1.0.12" CACHE STRING "Version of syoyo/tinyexr downloaded")
set(TINYPBRT_TINYEXR_PACKAGE    "tinyexr" CACHE STRING "Package name of an external tinyexr (find_package CONFIG)")
set(TINYPBRT_TINYEXR_TARGET     "" CACHE STRING "Target of an external tinyexr (empty: tinyexr::tinyexr or unofficial::tinyexr::tinyexr)")

if (NOT TINYPBRT_ENABLE_LOAD_IMAGES)
    set(TINYPBRT_LOAD_IMAGES_LICENSES)
    function(tinypbrt_configure_load_images TARGET)
    endfunction()
    return()
endif()

enable_language(CXX)

# region STB_IMAGE
if (TINYPBRT_USE_EXTERNAL_STB_IMAGE)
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
if (TINYPBRT_USE_EXTERNAL_TINYEXR)
    if (NOT TINYPBRT_TINYEXR_TARGET)
        find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG QUIET)
        foreach(CANDIDATE tinyexr::tinyexr unofficial::tinyexr::tinyexr tinyexr)
            if (TARGET ${CANDIDATE})
                set(TINYPBRT_TINYEXR_TARGET ${CANDIDATE} CACHE STRING "Target of an external tinyexr" FORCE)
                break()
            endif()
        endforeach()
    endif()
    if (NOT TINYPBRT_TINYEXR_TARGET OR NOT TARGET ${TINYPBRT_TINYEXR_TARGET})
        message(FATAL_ERROR "tinypbrt: TINYPBRT_USE_EXTERNAL_TINYEXR is ON but no tinyexr target was found "
                            "(set TINYPBRT_TINYEXR_TARGET or provide find_package(${TINYPBRT_TINYEXR_PACKAGE} CONFIG))")
    endif()
    # the target of the tinyexr repository does not publish its include directory
    get_target_property(TINYPBRT_TINYEXR_TARGET_INCLUDES ${TINYPBRT_TINYEXR_TARGET} INTERFACE_INCLUDE_DIRECTORIES)
    if (NOT TINYPBRT_TINYEXR_TARGET_INCLUDES)
        get_target_property(TINYPBRT_TINYEXR_TARGET_SOURCE_DIR ${TINYPBRT_TINYEXR_TARGET} SOURCE_DIR)
        find_path(TINYPBRT_TINYEXR_INCLUDE_DIR tinyexr.h HINTS ${TINYPBRT_TINYEXR_TARGET_SOURCE_DIR} REQUIRED)
    endif()
else()
    CPMAddPackage(
            NAME tinyexr
            GITHUB_REPOSITORY syoyo/tinyexr
            VERSION ${TINYPBRT_TINYEXR_VERSION}
            DOWNLOAD_ONLY YES
    )
    set(TINYPBRT_TINYEXR_INCLUDE_DIR ${tinyexr_SOURCE_DIR})
endif()
# endregion

set(TINYPBRT_LOAD_IMAGES_GLUE
        ${PROJECT_SOURCE_DIR}/src/images/image_stb.c
        ${PROJECT_SOURCE_DIR}/src/images/image_exr.cpp
)

# the glue compiles the implementations of the libraries, which are not ours to lint or to warn about
set(TINYPBRT_LOAD_IMAGES_QUIET_SOURCES ${TINYPBRT_LOAD_IMAGES_GLUE})

# licenses of the code compiled into the library, installed next to the license of tinypbrt
set(TINYPBRT_LOAD_IMAGES_LICENSES ${PROJECT_SOURCE_DIR}/licenses/stb-LICENSE.txt)
if (NOT TINYPBRT_USE_EXTERNAL_TINYEXR)
    list(APPEND TINYPBRT_LOAD_IMAGES_LICENSES ${PROJECT_SOURCE_DIR}/licenses/tinyexr-LICENSE.txt)
endif()

# Adds image loading to a tinypbrt library target (called for the library and its static copy used by the tests). Source
# file properties belong to a directory, so the function has to run in the directory of the target.
function(tinypbrt_configure_load_images TARGET)
    set_source_files_properties(${TINYPBRT_LOAD_IMAGES_QUIET_SOURCES} PROPERTIES
            SKIP_PRECOMPILE_HEADERS ON
            COMPILE_OPTIONS "$<IF:$<OR:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,/w,-w>"
    )
    if (TINYPBRT_ENABLE_CLANG_TIDY)
        foreach(QUIET_SOURCE ${TINYPBRT_LOAD_IMAGES_QUIET_SOURCES})
            disable_clang_tidy_for_file(${QUIET_SOURCE})
        endforeach()
    endif()

    target_sources(${TARGET} PRIVATE ${TINYPBRT_LOAD_IMAGES_QUIET_SOURCES})
    target_compile_definitions(${TARGET} PRIVATE TINYPBRT_LOAD_IMAGES)
    target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_STB_IMAGE_INCLUDE_DIR})
    set_target_properties(${TARGET} PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_VISIBILITY_PRESET hidden)

    if (TINYPBRT_USE_EXTERNAL_TINYEXR)
        target_link_libraries(${TARGET} PRIVATE ${TINYPBRT_TINYEXR_TARGET})
        if (TINYPBRT_TINYEXR_INCLUDE_DIR)
            target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_TINYEXR_INCLUDE_DIR})
        endif()
    else()
        target_compile_definitions(${TARGET} PRIVATE TINYPBRT_TINYEXR_IMPLEMENTATION)
        target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_TINYEXR_INCLUDE_DIR})
    endif()
endfunction()
