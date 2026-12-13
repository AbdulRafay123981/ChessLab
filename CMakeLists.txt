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

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Widgets Svg)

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

add_library(chesslab_match
    src/match/time_control.cpp
    src/match/chess_clock.cpp
)
target_include_directories(chesslab_match
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(chesslab_games
    src/games/game_record.cpp
    src/games/pgn_codec.cpp
)
target_include_directories(chesslab_games
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(chesslab_games
    PUBLIC
        chesslab_chess
)

add_library(chesslab_uci
    include/chesslab/uci/engine_process.hpp
    src/uci/engine_process.cpp
    src/uci/protocol.cpp
)
target_include_directories(chesslab_uci
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(chesslab_uci
    PUBLIC
        Qt6::Core
)

add_library(chesslab_match_controller
    include/chesslab/match/engine_match_controller.hpp
    src/match/engine_match_controller.cpp
)
target_include_directories(chesslab_match_controller
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(chesslab_match_controller
    PUBLIC
        Qt6::Core
        chesslab_chess
        chesslab_match
        chesslab_uci
)

add_executable(chesslab
    include/chesslab/engines/engine_registry.hpp
    src/engines/engine_registry.cpp
    include/chesslab/ui/engine_library_widget.hpp
    include/chesslab/ui/database_widget.hpp
    src/ui/engine_library_widget.cpp
    src/ui/database_widget.cpp
    src/main.cpp
    include/chesslab/ui/main_window.hpp
    include/chesslab/ui/match_session_widget.hpp
    include/chesslab/ui/analysis_session_widget.hpp
    include/chesslab/ui/chess_board_widget.hpp
    include/chesslab/ui/board_stage_widget.hpp
    include/chesslab/ui/workspace_layout.hpp
    include/chesslab/ui/workspace_style.hpp
    src/ui/main_window.cpp
    src/ui/match_session_widget.cpp
    src/ui/analysis_session_widget.cpp
    src/ui/chess_board_widget.cpp
    src/ui/board_stage_widget.cpp
    src/ui/workspace_layout.cpp
    src/ui/workspace_style.cpp
    resources/chesslab.qrc
)
target_link_libraries(chesslab
    PRIVATE
        Qt6::Widgets
        Qt6::Svg
        chesslab_chess
        chesslab_match
        chesslab_games
        chesslab_uci
        chesslab_match_controller
)

if(WIN32)
    target_link_libraries(chesslab PRIVATE dwmapi)
endif()

if(MSVC)
    target_compile_options(chesslab_chess PRIVATE /W4 /permissive-)
    target_compile_options(chesslab_match PRIVATE /W4 /permissive-)
    target_compile_options(chesslab_games PRIVATE /W4 /permissive-)
    target_compile_options(chesslab_uci PRIVATE /W4 /permissive-)
    target_compile_options(chesslab_match_controller PRIVATE /W4 /permissive-)
    target_compile_options(chesslab PRIVATE /W4 /permissive-)
else()
    target_compile_options(chesslab_chess PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab_match PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab_games PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab_uci PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab_match_controller PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chesslab PRIVATE -Wall -Wextra -Wpedantic)
endif()


# Optional real-engine compatibility check. Run it with a path to any UCI engine.
add_executable(chesslab_uci_smoke
    tests/uci/engine_smoke.cpp
)
target_link_libraries(chesslab_uci_smoke
    PRIVATE
        Qt6::Core
        chesslab_uci
)

if(MSVC)
    target_compile_options(chesslab_uci_smoke PRIVATE /W4 /permissive-)
else()
    target_compile_options(chesslab_uci_smoke PRIVATE -Wall -Wextra -Wpedantic)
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

    add_executable(chesslab_match_tests
        tests/match/chess_clock_tests.cpp
    )
    target_link_libraries(chesslab_match_tests
        PRIVATE
            chesslab_match
    )

    add_executable(chesslab_uci_tests
        tests/uci/protocol_tests.cpp
        src/uci/protocol.cpp
    )
    target_include_directories(chesslab_uci_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    add_executable(chesslab_match_controller_tests
        tests/match/engine_match_controller_tests.cpp
    )
    target_link_libraries(chesslab_match_controller_tests
        PRIVATE
            Qt6::Core
            chesslab_match_controller
    )

    if(MSVC)
        target_compile_options(chesslab_chess_tests PRIVATE /W4 /permissive-)
        target_compile_options(chesslab_match_tests PRIVATE /W4 /permissive-)
        target_compile_options(chesslab_uci_tests PRIVATE /W4 /permissive-)
        target_compile_options(chesslab_match_controller_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_chess_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(chesslab_match_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(chesslab_uci_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(chesslab_match_controller_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_executable(chesslab_game_record_tests
        tests/games/game_record_tests.cpp
    )
    target_link_libraries(chesslab_game_record_tests
        PRIVATE
            chesslab_games
    )

    if(MSVC)
        target_compile_options(chesslab_game_record_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_game_record_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME chesslab_game_record_tests COMMAND chesslab_game_record_tests)

    add_executable(chesslab_pgn_codec_tests
        tests/games/pgn_codec_tests.cpp
    )
    target_link_libraries(chesslab_pgn_codec_tests
        PRIVATE
            chesslab_games
    )
    if(MSVC)
        target_compile_options(chesslab_pgn_codec_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_pgn_codec_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME chesslab_pgn_codec_tests COMMAND chesslab_pgn_codec_tests)

    add_executable(chesslab_engine_registry_tests
        include/chesslab/engines/engine_registry.hpp
        tests/engines/engine_registry_tests.cpp
        src/engines/engine_registry.cpp
    )
    target_include_directories(chesslab_engine_registry_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(chesslab_engine_registry_tests
        PRIVATE
            Qt6::Core
    )

    if(MSVC)
        target_compile_options(chesslab_engine_registry_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_engine_registry_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME chesslab_engine_registry_tests COMMAND chesslab_engine_registry_tests)
    add_test(NAME chesslab_chess_tests COMMAND chesslab_chess_tests)
    add_test(NAME chesslab_match_tests COMMAND chesslab_match_tests)
    add_executable(chesslab_uci_process_tests
        tests/uci/engine_process_tests.cpp
    )
    target_link_libraries(chesslab_uci_process_tests
        PRIVATE
            Qt6::Core
            chesslab_uci
    )

    if(MSVC)
        target_compile_options(chesslab_uci_process_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chesslab_uci_process_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME chesslab_uci_tests COMMAND chesslab_uci_tests)
    add_test(NAME chesslab_uci_process_tests COMMAND chesslab_uci_process_tests)
    add_test(NAME chesslab_match_controller_tests COMMAND chesslab_match_controller_tests)
endif()
