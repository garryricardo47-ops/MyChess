cmake_minimum_required(VERSION 3.20)
project(MyChess VERSION 0.1.0 DESCRIPTION "An open-source chess engine and desktop application" LANGUAGES CXX)

option(MYCHESS_BUILD_TESTS "Build MyChess tests" ON)

add_library(mychess_options INTERFACE)
target_compile_features(mychess_options INTERFACE cxx_std_20)
if(MSVC)
    target_compile_options(mychess_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(mychess_options INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(mychess_core src/core/board.cpp)
target_include_directories(mychess_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(mychess_core PUBLIC mychess_options)

add_executable(MyChessEngine src/engine/main.cpp)
target_link_libraries(MyChessEngine PRIVATE mychess_core mychess_options)

if(MYCHESS_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(mychess_core_tests tests/core/board_tests.cpp)
        target_link_libraries(mychess_core_tests PRIVATE mychess_core mychess_options)
        add_test(NAME mychess.core.board COMMAND mychess_core_tests)
    endif()
endif()
