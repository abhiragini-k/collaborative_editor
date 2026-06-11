cmake_minimum_required(VERSION 3.16)
project(TwoUserCollaborativeTextEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(collaborative_editor main.cpp)

if(MSVC)
    target_compile_options(collaborative_editor PRIVATE /W4)
else()
    target_compile_options(collaborative_editor PRIVATE -Wall -Wextra -Wpedantic)
endif()
