cmake_minimum_required(VERSION 3.25)

if(CMAKE_HOST_WIN32)
    # Use the vcpkg that comes with Visual Studio.
    if(NOT CMAKE_TOOLCHAIN_FILE)
        file(GLOB CMAKE_TOOLCHAIN_FILE "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/vcpkg/scripts/buildsystems/vcpkg.cmake")
    endif()
    set(VCPKG_TARGET_TRIPLET x64-windows-static-md) # libraries go inside the .exe, no DLLs
endif()

project(survival_game LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

# Debug reads assets and shaders from the project folder.
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Compile several files at the same time, one for each core. Without this, Visual Studio does them one by one.
if(MSVC)
    add_compile_options(/MP)
    # A Debug build is optimized too, and without the checks in every std::vector, or the city runs at 8 frames per second.
    # Asserts and the debug tools stay. To step through the code line by line, change /O2 to /Od for a while.
    set(CMAKE_CXX_FLAGS_DEBUG "/MDd /Zi /O2 /Ob1 /D_ITERATOR_DEBUG_LEVEL=0")
endif()

# Large headers that most files need. The compiler reads them once for each target, and not again for every file.
# Files still have to include what they use.
set(COMMON_HEADERS <algorithm> <format> <memory> <optional> <string> <vector> <entt/entt.hpp> <glm/glm.hpp>)

add_subdirectory(engine)
add_subdirectory(game)
include(cmake/share.cmake)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT game)
