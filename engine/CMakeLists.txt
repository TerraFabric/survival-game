# The engine, built as a static library: engine.lib
find_package(SDL3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_library(engine STATIC
    src/application.cpp
    src/renderer/renderer.cpp
    src/renderer/shader.cpp
    src/renderer/texture.cpp
    src/platform/input.cpp
    src/platform/window.cpp)

target_include_directories(engine PUBLIC include)                 # the API: what the game can include
target_link_libraries(engine PRIVATE SDL3::SDL3 glad::glad)       # only the engine can include these
target_compile_definitions(engine PRIVATE SHADERS="${CMAKE_CURRENT_SOURCE_DIR}/shaders/") # read straight from the project folder
