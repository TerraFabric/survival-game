cmake_minimum_required(VERSION 3.25)

# Use the vcpkg that comes with Visual Studio. It downloads what vcpkg.json lists.
if(NOT CMAKE_TOOLCHAIN_FILE)
    file(GLOB CMAKE_TOOLCHAIN_FILE "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()
set(VCPKG_TARGET_TRIPLET x64-windows-static-md) # libraries go inside the .exe, no DLLs

project(survival_game LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

add_subdirectory(engine)
add_subdirectory(game)
include(cmake/share.cmake)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
