set(C_TARGET_TEST ${PROJECT_NAME}-tests)

# source files
set(C_TARGET_TEST_SOURCES ${C_TARGET_TEST}_TEST_SOURCES)
# tests of the C library (c/), the tests of the C++ wrapper (cpp/) have their own target with C++20
file(GLOB ${C_TARGET_TEST_SOURCES} CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/c/*.cpp)

# region INSTALL_TESTING
if (TINYPBRT_INSTALL_TEST)
    message(STATUS TESTING_INSTALL)

    find_package(tinypbrt REQUIRED
            HINTS "${PROJECT_SOURCE_DIR}/dist"
    )

    add_library(tinypbrt::all INTERFACE IMPORTED)
    target_link_libraries(tinypbrt::all INTERFACE tinypbrt::tinypbrt)
endif()
# endregion

# make exec
add_executable(${C_TARGET_TEST} ${${C_TARGET_TEST_SOURCES}})
add_test(NAME ${C_TARGET_TEST}_TEST COMMAND ${C_TARGET_TEST})

# gtest 1.17 i testy (std::filesystem) wymagają C++17
target_compile_features(${C_TARGET_TEST} PRIVATE cxx_std_17)

tinypbrt_enable_sanitizers(${C_TARGET_TEST})
tinypbrt_set_sanitizers_test_environment(${C_TARGET_TEST}_TEST)

# region C_API_TEST
set(C_TARGET_C_API_TEST ${PROJECT_NAME}-c-api-tests)
add_executable(${C_TARGET_C_API_TEST} ${CMAKE_CURRENT_SOURCE_DIR}/c_api/c_api_tests.c)
add_test(NAME ${C_TARGET_C_API_TEST}_TEST COMMAND ${C_TARGET_C_API_TEST})
set_target_properties(${C_TARGET_C_API_TEST} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_definitions(${C_TARGET_C_API_TEST} PRIVATE TINYPBRT_PROJECT_VERSION="${PROJECT_VERSION}")
target_link_libraries(${C_TARGET_C_API_TEST} PRIVATE $<IF:$<BOOL:${TINYPBRT_INSTALL_TEST}>, tinypbrt::all, tinypbrt::tinypbrt>)
target_compile_options(${C_TARGET_C_API_TEST} PRIVATE
    $<$<OR:$<C_COMPILER_ID:MSVC>,$<AND:$<C_COMPILER_ID:Clang>,$<C_COMPILER_FRONTEND_VARIANT:MSVC>>>:/W4 /WX>
    $<$<OR:$<C_COMPILER_ID:GNU>,$<AND:$<C_COMPILER_ID:Clang>,$<C_COMPILER_FRONTEND_VARIANT:GNU>>>:-Wall -Wextra -Wpedantic -Werror>
)
tinypbrt_enable_sanitizers(${C_TARGET_C_API_TEST})
tinypbrt_set_sanitizers_test_environment(${C_TARGET_C_API_TEST}_TEST)
# endregion

if (TARGET tinypbrt_static)
    set(C_TARGET_TEST_TINYPBRT tinypbrt_static)
elseif (TINYPBRT_INSTALL_TEST)
    set(C_TARGET_TEST_TINYPBRT tinypbrt::all)
else()
    set(C_TARGET_TEST_TINYPBRT tinypbrt::tinypbrt)
endif()
target_link_libraries(${C_TARGET_TEST} PRIVATE ${C_TARGET_TEST_TINYPBRT} gtest_main)

if (WIN32)
    set(C_TARGET_TESTS_WITH_DLLS)
    if (TINYPBRT_BUILD_SHARED)
        list(APPEND C_TARGET_TESTS_WITH_DLLS ${C_TARGET_C_API_TEST})
    endif()
    if (BUILD_SHARED_LIBS)
        list(APPEND C_TARGET_TESTS_WITH_DLLS ${C_TARGET_TEST})
    endif()
    foreach(TEST_EXE ${C_TARGET_TESTS_WITH_DLLS})
        add_custom_command(TARGET ${TEST_EXE} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${TEST_EXE}> $<TARGET_FILE_DIR:${TEST_EXE}>
            COMMAND_EXPAND_LISTS
        )
    endforeach()
endif()

if(TINYPBRT_INSTALL_TEST)
    get_target_property(TINYPBRT_SOURCE_DIR tinypbrt::all SOURCE_DIR)
else()
    get_target_property(TINYPBRT_SOURCE_DIR tinypbrt::tinypbrt SOURCE_DIR)
endif()

target_include_directories(${C_TARGET_TEST} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} "${TINYPBRT_SOURCE_DIR}/src")

# Konfiguracja PCH
# clang-tidy cannot read a PCH of another clang version (e.g. clang-tidy 23 and Clang 18), so not with clang-tidy
if (NOT TINYPBRT_ENABLE_CLANG_TIDY)
    target_precompile_headers(${C_TARGET_TEST} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp")
endif()

# Optimizations
target_compile_options(${C_TARGET_TEST} PRIVATE
    # MSVC/clang with MSVC frontend
    $<$<OR:$<CXX_COMPILER_ID:MSVC>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>:
        $<$<CONFIG:Release>:
            /O2
            # link-time code generation of MSVC (clang-cl does not use it)
            $<$<CXX_COMPILER_ID:MSVC>:/GL>
        >
        $<$<CONFIG:Debug>:
            $<$<NOT:$<BOOL:${TINYPBRT_ENABLE_SANITIZERS}>>:/RTC1>
            /Zi
        >
        # clang-cl always has a conforming preprocessor (the option is unused there, an error with /WX)
        $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
        /Zc:__cplusplus
        /W4
        /WX
    >
    # GCC/clang with GNU frontend
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:GNU>>>:
        $<$<CONFIG:Release>:
            -O3
            -flto
        >
        -Wall
        -Wextra
        -Werror
        -fno-strict-aliasing
    >
)

target_link_options(${C_TARGET_TEST} PRIVATE
    # MSVC/clang with MSVC frontend
    $<$<OR:$<CXX_COMPILER_ID:MSVC>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>:
        $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:MSVC>>:/LTCG>
        $<$<CONFIG:Debug>:/DEBUG>>
    # GCC/clang with GNU frontend
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:GNU>>>:
        $<$<CONFIG:Release>:-flto>
        $<$<NOT:$<OR:$<BOOL:${TINYPBRT_ENABLE_SANITIZERS}>,$<BOOL:${BUILD_SHARED_LIBS}>,$<PLATFORM_ID:Darwin>>>:-static>
    >
)

tinypbrt_enable_coverage(${C_TARGET_TEST})
tinypbrt_enable_coverage(${C_TARGET_C_API_TEST})

# region CPP_TESTS
# Testy wrappera C++ (C++20). Przy bibliotece współdzielonej linkują statyczną kopię (tinypbrt_static), bo test enumów
# porównuje to_string() z wewnętrznymi parserami C, a nagłówki C bez TPBRT_SHARED_LIBS nie używają dllimport.
if (TINYPBRT_BUILD_CPP_WRAPPER AND TARGET tinypbrt_cpp AND NOT TINYPBRT_INSTALL_TEST)
    set(CPP_TARGET_TEST ${PROJECT_NAME}-cpp-tests)

    file(GLOB CPP_TARGET_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cpp/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/cpp/*.hpp)
    add_executable(${CPP_TARGET_TEST} ${CPP_TARGET_TEST_SOURCES})
    add_test(NAME ${CPP_TARGET_TEST}_TEST COMMAND ${CPP_TARGET_TEST})

    if (TARGET tinypbrt_static)
        target_link_libraries(${CPP_TARGET_TEST} PRIVATE tinypbrt_static mstd::mstd gtest_main)
    else()
        target_link_libraries(${CPP_TARGET_TEST} PRIVATE tinypbrt::tinypbrt_cpp gtest_main)
    endif()
    target_compile_features(${CPP_TARGET_TEST} PRIVATE cxx_std_20)
    target_include_directories(${CPP_TARGET_TEST} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cpp "${TINYPBRT_SOURCE_DIR}/src")
    target_compile_definitions(${CPP_TARGET_TEST} PRIVATE TINYPBRT_EXAMPLE_SCENES_DIR="${PROJECT_SOURCE_DIR}/examples/scenes"
                                                          TINYPBRT_PROJECT_VERSION="${PROJECT_VERSION}")
    tinypbrt_configure_cpp_compile_options(${CPP_TARGET_TEST})

    tinypbrt_enable_sanitizers(${CPP_TARGET_TEST})
    tinypbrt_set_sanitizers_test_environment(${CPP_TARGET_TEST}_TEST)
    tinypbrt_enable_coverage(${CPP_TARGET_TEST})

    if (WIN32 AND BUILD_SHARED_LIBS)
        add_custom_command(TARGET ${CPP_TARGET_TEST} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${CPP_TARGET_TEST}> $<TARGET_FILE_DIR:${CPP_TARGET_TEST}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()
# endregion

# region MODULE_TESTS
# the wrapper through import tinypbrt; (TINYPBRT_BUILD_MODULES)
if (TARGET tinypbrt::modules AND NOT TINYPBRT_INSTALL_TEST)
    set(MODULE_TARGET_TEST ${PROJECT_NAME}-module-tests)
    add_executable(${MODULE_TARGET_TEST} ${CMAKE_CURRENT_SOURCE_DIR}/modules/module_tests.cpp)
    add_test(NAME ${MODULE_TARGET_TEST}_TEST COMMAND ${MODULE_TARGET_TEST})
    target_link_libraries(${MODULE_TARGET_TEST} PRIVATE tinypbrt::modules gtest_main)
    set_target_properties(${MODULE_TARGET_TEST} PROPERTIES CXX_SCAN_FOR_MODULES ON) # import tinypbrt;
    tinypbrt_configure_cpp_compile_options(${MODULE_TARGET_TEST})
    tinypbrt_enable_sanitizers(${MODULE_TARGET_TEST})
    tinypbrt_set_sanitizers_test_environment(${MODULE_TARGET_TEST}_TEST)

    if (WIN32 AND BUILD_SHARED_LIBS)
        add_custom_command(TARGET ${MODULE_TARGET_TEST} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${MODULE_TARGET_TEST}> $<TARGET_FILE_DIR:${MODULE_TARGET_TEST}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()
# endregion

# region CLANG_TIDY
if (TINYPBRT_ENABLE_CLANG_TIDY)
    set(CLANG_TIDY_CPP_STANDARD c++17)
    set(CLANG_TIDY_C_STANDARD c11)

    tinypbrt_enable_clang_tidy(
            TARGET ${C_TARGET_TEST}
            CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/.clang-tidy"
            CXX_STANDARD ${CLANG_TIDY_CPP_STANDARD}
            HEADER_FILTER "^${CMAKE_CURRENT_SOURCE_DIR}[\\\\\/\\\\].*"
            EXCLUDE_HEADER_FILTER "^${PROJECT_SOURCE_DIR}[\\\\\/\\\\]third_party[\\\\\/\\\\].*"
    )

    tinypbrt_enable_clang_tidy(
            TARGET ${C_TARGET_C_API_TEST}
            CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/c_api/.clang-tidy"
            CXX_STANDARD ${CLANG_TIDY_C_STANDARD}
            HEADER_FILTER "^${CMAKE_CURRENT_SOURCE_DIR}[\\\\\/\\\\].*"
            EXCLUDE_HEADER_FILTER "^${PROJECT_SOURCE_DIR}[\\\\\/\\\\]third_party[\\\\\/\\\\].*"
    )

    if (TARGET ${PROJECT_NAME}-cpp-tests)
        tinypbrt_enable_clang_tidy(
                TARGET ${PROJECT_NAME}-cpp-tests
                CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/cpp/.clang-tidy"
                CXX_STANDARD c++20
                HEADER_FILTER "^${CMAKE_CURRENT_SOURCE_DIR}[\\\\\/\\\\].*"
                EXCLUDE_HEADER_FILTER "^${PROJECT_SOURCE_DIR}[\\\\\/\\\\]third_party[\\\\\/\\\\].*"
        )
    endif()
endif()
# endregion