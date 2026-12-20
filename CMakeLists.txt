cmake_minimum_required(VERSION 3.25)

project(stellar
    VERSION 0.2.0
    DESCRIPTION "Stellar Toolkit Extensions — header-only C++23 utilities (ste::)"
    LANGUAGES CXX
)

# -------- Options --------
option(STELLAR_BUILD_TESTS       "Build unit tests with GoogleTest" ${PROJECT_IS_TOP_LEVEL})
option(STELLAR_BUILD_BENCHMARKS  "Build micro-benchmarks with Google Benchmark" ${PROJECT_IS_TOP_LEVEL})
option(STELLAR_BUILD_EXAMPLES    "Build example programs" ${PROJECT_IS_TOP_LEVEL})
option(STELLAR_ENABLE_WARNINGS   "Enable strict warnings" ${PROJECT_IS_TOP_LEVEL})

# -------- Global settings --------
set(CMAKE_CXX_STANDARD           23)
set(CMAKE_CXX_STANDARD_REQUIRED  ON)
set(CMAKE_CXX_EXTENSIONS         OFF)

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)

# -------- Library target (INTERFACE / header-only) --------
add_library(stellar INTERFACE)
add_library(stellar::stellar ALIAS stellar)

target_include_directories(stellar INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(stellar INTERFACE cxx_std_23)

if(STELLAR_ENABLE_WARNINGS)
    if(MSVC)
        target_compile_options(stellar INTERFACE /W4 /permissive- /Zc:__cplusplus /Zc:preprocessor)
    else()
        target_compile_options(stellar INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
    endif()
endif()

# -------- Tests --------
if(STELLAR_BUILD_TESTS)
    enable_testing()
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        b514bdc898e2951020cbdca1304b75f5950d1f59 # v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF)
    set(BUILD_GMOCK OFF)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()

# -------- Benchmarks --------
if(STELLAR_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING  OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL  OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG        12235e24652fc7f809373e7c11a5f73c5763fc4c # v1.9.0
    )
    FetchContent_MakeAvailable(googlebenchmark)

    add_subdirectory(benchmarks)
endif()

# -------- Examples --------
if(STELLAR_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# -------- Install / export --------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(TARGETS stellar EXPORT stellarTargets)
install(EXPORT stellarTargets
    FILE stellarTargets.cmake
    NAMESPACE stellar::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/stellar
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stellarConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/stellarConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/stellar
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/stellarConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/stellarConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/stellarConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/stellar
)

# pkg-config (some consumers prefer it over CMake config)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stellar.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/stellar.pc"
    @ONLY
)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/stellar.pc"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")
