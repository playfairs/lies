cmake_minimum_required(VERSION 3.20)
project(lies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(liesc
    src/compiler/main.cpp
    src/compiler/lexer.cpp
    src/compiler/parser.cpp
    src/compiler/ast.cpp
    src/compiler/semantic.cpp
)

target_include_directories(liesc PRIVATE src/compiler)

option(BUILD_TESTS "Build LIES compiler tests" ON)
if(BUILD_TESTS)
    add_executable(liesc_tests
        tests/test_basic.cpp
    )
    target_include_directories(liesc_tests PRIVATE src/compiler)
    target_compile_definitions(liesc_tests PRIVATE TESTING=1)
    add_test(NAME liesc_basic COMMAND liesc_tests)
endif()
