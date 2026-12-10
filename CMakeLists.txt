cmake_minimum_required(VERSION 3.21)

project(ChessLab
    VERSION 0.1.0
    DESCRIPTION "A desktop chess analysis and engine match application"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

add_library(chesslab_chess_rules INTERFACE)
target_include_directories(chesslab_chess_rules
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/chess-library/include
)

add_library(chesslab_chess
    src/chess/position.cpp
)
target_include_directories(chesslab_chess
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(chesslab_chess
    PRIVATE
        chesslab_chess_rules
)

add_executable(chesslab
    src/main.cpp
)
target_link_libraries(chesslab
    PRIVATE
        Qt6::Widgets
        chesslab_chess
)

if(MSVC)
    target_compile_options(chesslab_chess PRIVATE /W4 /permissive-)
    target_compile_options(chesslab PRIVATE /W4 /permissive-)
else()
    target_compile_options(chesslab_chess PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(chesslab_chess_tests
        tests/chess/position_tests.cpp
    )
    target_link_libraries(chesslab_chess_tests
        PRIVATE
            chesslab_chess
    )
    if(MSVC)
        target_compile_options(chesslab_chess_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_chess_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME chesslab_chess_tests COMMAND chesslab_chess_tests)
endif()
