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

add_executable(chesslab
    src/main.cpp
)

target_link_libraries(chesslab
    PRIVATE
        Qt6::Widgets
)

if(MSVC)
    target_compile_options(chesslab PRIVATE /W4 /permissive-)
else()
    target_compile_options(chesslab PRIVATE -Wall -Wextra -Wpedantic)
endif()
