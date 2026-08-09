cmake_minimum_required(VERSION 4.2)
project(auranx)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wpedantic -march=native")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

add_library(auranx STATIC)
add_subdirectory(tests)

find_package(MbedTLS REQUIRED)

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported)

if(${CMAKE_BUILD_TYPE} STREQUAL "Release")
    set_property(TARGET auranx PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
else()
    target_link_libraries(auranx PRIVATE stdc++exp)
endif()

target_sources(auranx PRIVATE types.h application.cpp application.h ranges.h logger.cpp logger.h arbitrary_core.cpp arbitrary_core.h aes_cipher.cpp aes_cipher.h)

include_directories(".")
add_subdirectory(services)
add_subdirectory(loaders)
add_subdirectory(recompiler_layer)
add_subdirectory(kernel)
add_subdirectory(crypto)
add_subdirectory(hos)
add_subdirectory(gpu)
add_subdirectory(dbg)
add_subdirectory(fs)

target_link_libraries(auranx PRIVATE MbedTLS::mbedtls)
add_executable(auranx_tui main.cpp)
target_link_libraries(auranx_tui PRIVATE auranx)