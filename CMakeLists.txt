cmake_minimum_required(VERSION 3.25)

project(survival_game LANGUAGES C CXX) # GLFW is written in C
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Download GLFW the first time, and build it together with our code.
include(FetchContent)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw)

# The engine is a library: every .cpp in the Engine folder. New files are found by themselves.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS Engine/*.cpp Engine/*.h)
add_library(engine STATIC ${ENGINE_SOURCES})

# PUBLIC: whoever uses the engine gets this too. So the game can write #include <vox/core/Application.h>.
target_include_directories(engine PUBLIC Engine/include)
target_link_libraries(engine PUBLIC glfw)

# The game is the program that uses the engine. Remove the # when Game/main.cpp exists.
# add_executable(game Game/main.cpp)
# target_link_libraries(game PRIVATE engine)
