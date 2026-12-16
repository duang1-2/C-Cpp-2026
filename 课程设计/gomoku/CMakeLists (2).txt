cmake_minimum_required(VERSION 3.26)
project(gomoku)

set(CMAKE_CXX_STANDARD 17)
add_executable(gomoku main.cpp
        game.h
        game.cpp
        ui.h
        ui.cpp
        ai.h
        ai.cpp
        ai_eval.h
        ai_eval.cpp
        ai_search.h
        ai_search.cpp
        ai_kill.h
        ai_kill.cpp
        zobrist.h
        zobrist.cpp)

find_package(raylib CONFIG REQUIRED)
target_link_libraries(gomoku PRIVATE raylib)