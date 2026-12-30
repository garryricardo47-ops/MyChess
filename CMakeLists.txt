cmake_minimum_required(VERSION 3.20)
project(MyChess VERSION 0.4.0 DESCRIPTION "An open-source chess engine and desktop application" LANGUAGES CXX)

option(MYCHESS_BUILD_TESTS "Build MyChess tests" ON)
option(MYCHESS_BUILD_GUI "Build the Qt 6 desktop application when Qt is available" ON)
option(MYCHESS_ENABLE_LTO "Enable link-time optimization in Release builds when supported" ON)

add_library(mychess_options INTERFACE)
target_compile_features(mychess_options INTERFACE cxx_std_20)
if(MSVC)
    target_compile_options(mychess_options INTERFACE /W4 /permissive-)
else()
    target_compile_options(mychess_options INTERFACE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        $<$<CONFIG:Release>:-O3>
    )
endif()

add_library(mychess_core src/core/board.cpp src/core/position.cpp)
target_include_directories(mychess_core PUBLIC src)
target_link_libraries(mychess_core PUBLIC mychess_options)

add_library(imperion_search src/engine/search.cpp src/engine/game_review.cpp)
target_include_directories(imperion_search PUBLIC src)
target_link_libraries(imperion_search PUBLIC mychess_core mychess_options)

add_executable(MyChessEngine src/engine/main.cpp)
target_link_libraries(MyChessEngine PRIVATE imperion_search mychess_core mychess_options)
add_custom_command(TARGET MyChessEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:MyChessEngine>/assets
    COMMENT "Copying IMPERION opening data and assets")

if(MYCHESS_BUILD_GUI)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if(Qt6_FOUND)
        add_executable(MyChess
            src/gui/main.cpp
            src/gui/main_window.cpp
            src/gui/main_window.h
            src/gui/uci_chess_engine.cpp
            src/gui/uci_chess_engine.h
            src/gui/chess_board_widget.cpp
            src/gui/chess_board_widget.h
        )
        target_link_libraries(MyChess PRIVATE imperion_search mychess_core mychess_options Qt6::Widgets)
        add_custom_command(TARGET MyChess POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:MyChess>/assets
            COMMENT "Copying MyChess Neo piece artwork")
        set_target_properties(MyChess PROPERTIES WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE)
        message(STATUS "MyChess desktop GUI enabled (Qt 6 Widgets found).")
    else()
        message(STATUS "Qt 6 Widgets not found; skipping MyChess desktop GUI. Engine and tests remain available.")
    endif()
endif()

if(MYCHESS_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT MYCHESS_IPO_SUPPORTED OUTPUT MYCHESS_IPO_ERROR)
    if(MYCHESS_IPO_SUPPORTED)
        set_property(TARGET mychess_core imperion_search MyChessEngine PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    endif()
endif()

if(MYCHESS_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(mychess_core_tests tests/core/board_tests.cpp)
        target_link_libraries(mychess_core_tests PRIVATE mychess_core mychess_options)
        add_test(NAME mychess.core.board COMMAND mychess_core_tests)

        add_executable(mychess_bitboard_tests tests/core/bitboard_tests.cpp)
        target_link_libraries(mychess_bitboard_tests PRIVATE mychess_core mychess_options)
        add_test(NAME mychess.core.bitboard COMMAND mychess_bitboard_tests)

        add_executable(mychess_perft_tests tests/core/perft_tests.cpp)
        target_link_libraries(mychess_perft_tests PRIVATE mychess_core mychess_options)
        add_test(NAME mychess.core.perft COMMAND mychess_perft_tests)

        add_executable(imperion_search_tests tests/engine/search_tests.cpp)
        target_link_libraries(imperion_search_tests PRIVATE imperion_search mychess_core mychess_options)
        add_test(NAME imperion.search COMMAND imperion_search_tests)

        add_executable(imperion_game_review_tests tests/engine/game_review_tests.cpp)
        target_link_libraries(imperion_game_review_tests PRIVATE imperion_search mychess_core mychess_options)
        target_compile_definitions(imperion_game_review_tests PRIVATE
            "IMPERION_TEST_OPENINGS_DIR=\"${CMAKE_SOURCE_DIR}/assets/openings\"")
        add_test(NAME imperion.game_review COMMAND imperion_game_review_tests)
    endif()
endif()
