cmake_minimum_required(VERSION 3.20)
project(BrowserFUZZ VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows")
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows")
endif()

if(MSVC)
    add_compile_options(/W4 /permissive- /Zc:__cplusplus)
    add_compile_options(/O2 /Oi /Ot)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    add_compile_options(-O3)
endif()

find_package(fmt CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(cxxopts CONFIG REQUIRED)
find_package(Catch2 CONFIG REQUIRED)

file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(browserfuzz_lib STATIC ${LIB_SOURCES})
target_include_directories(browserfuzz_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(browserfuzz_lib
    PUBLIC
        fmt::fmt
        spdlog::spdlog
        nlohmann_json::nlohmann_json
)
if(WIN32)
    target_link_libraries(browserfuzz_lib PUBLIC psapi dbghelp)
endif()

add_executable(browserfuzz src/main.cpp)
target_link_libraries(browserfuzz PRIVATE browserfuzz_lib cxxopts::cxxopts)

enable_testing()
add_executable(tests
    tests/unit_tests/test_generators.cpp
    tests/unit_tests/test_deduplicator.cpp
    tests/unit_tests/test_domato.cpp
)
target_link_libraries(tests PRIVATE browserfuzz_lib Catch2::Catch2WithMain)
add_test(NAME unit_tests COMMAND tests)

install(TARGETS browserfuzz DESTINATION bin)
