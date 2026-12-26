cmake_minimum_required(VERSION 3.20)
project(painterly_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(painterly_demo
    src/main.cpp
    src/art.cpp
    src/gl_api.cpp
    src/paint.cpp
    src/platform_win32.cpp
    src/renderer.cpp)

# Shaders are read from the source folder, so pressing R picks up your edits.
target_compile_definitions(painterly_demo PRIVATE
    DEMO_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")
target_link_libraries(painterly_demo PRIVATE opengl32 gdi32 user32)
if(MSVC)
    target_compile_options(painterly_demo PRIVATE /W4 /utf-8)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT painterly_demo)
endif()
