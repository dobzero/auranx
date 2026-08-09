cmake_minimum_required(VERSION 4.2)
enable_testing()

include_directories("..")

function(compiler_add_test target_name)
    add_executable(${target_name} compiler/arm64.h compiler/just_in_time_default.cpp compiler/just_in_time_default.h ${ARGN})
    target_link_libraries(${target_name} PRIVATE auranx)

    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

compiler_add_test(compiler_suite compiler/compiler_suite.cpp)
compiler_add_test(fibo compiler/fibo.cpp)

