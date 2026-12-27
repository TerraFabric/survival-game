cmake_minimum_required(VERSION 3.25)

# Use the vcpkg that comes with Visual Studio. It downloads what vcpkg.json lists.
if(NOT CMAKE_TOOLCHAIN_FILE)
    file(GLOB CMAKE_TOOLCHAIN_FILE "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()
set(VCPKG_TARGET_TRIPLET x64-windows-static-md) # libraries go inside the .exe, no DLLs

project(survival_game LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

# Compile several files at the same time, one for each core. Without this, Visual Studio does them one by one.
if(MSVC)
    add_compile_options(/MP)
endif()

# Large headers that most files need. The compiler reads them once for each target, and not again for every file.
# Files still have to include what they use.
set(COMMON_HEADERS <algorithm> <format> <memory> <optional> <string> <vector> <entt/entt.hpp> <glm/glm.hpp>)

add_subdirectory(engine)
add_subdirectory(game)
include(cmake/share.cmake)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
