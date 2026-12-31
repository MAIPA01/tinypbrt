include_guard(GLOBAL)

# stb_image.h for reading images (load_images.cmake) and for its zlib (load_gzip.cmake), downloaded with CPM or, with
# TINYPBRT_STB_IMAGE_EXTERNAL, found with find_path (hint: TINYPBRT_STB_IMAGE_INCLUDE_DIR). tinypbrt compiles it with
# STB_IMAGE_STATIC, so another copy in the program does not clash.
set(TINYPBRT_STB_IMAGE_GIT_TAG  "6b5799bae8a1fe3792691ef4b72ae26434c3e799" CACHE STRING "Commit of nothings/stb downloaded for stb_image (v2.34)")
set(TINYPBRT_STB_IMAGE_LICENSES)

if (TINYPBRT_ENABLE_LOAD_IMAGES OR TINYPBRT_ENABLE_LOAD_GZIP)
    # installed next to the license of tinypbrt
    set(TINYPBRT_STB_IMAGE_LICENSES ${PROJECT_SOURCE_DIR}/licenses/stb-LICENSE.txt)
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
endif()
