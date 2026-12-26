cmake_minimum_required(VERSION 3.25)
include(cmake/vcpkg.cmake)
project(survival_game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
endif()

add_subdirectory(engine)
add_subdirectory(game)
