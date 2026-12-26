cmake_minimum_required(VERSION 3.25)

# Use the vcpkg that comes with Visual Studio. It downloads what vcpkg.json lists.
if(NOT CMAKE_TOOLCHAIN_FILE)
    file(GLOB CMAKE_TOOLCHAIN_FILE "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()
set(VCPKG_TARGET_TRIPLET x64-windows-static-md) # libraries go inside the .exe, no DLLs

project(survival_game LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

find_package(SDL3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

# The engine knows nothing about the game.
add_library(engine STATIC
    engine/application.cpp
    engine/application.h
    engine/window.cpp
    engine/window.h)
target_include_directories(engine PUBLIC .)
target_link_libraries(engine PUBLIC SDL3::SDL3 PRIVATE glad::glad)

# The game uses the engine.
add_executable(game game/main.cpp)
target_link_libraries(game PRIVATE engine)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
