find_package(SDL3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_library(engine STATIC
    gfx/device.cpp
    gfx/device.h
    platform/clock.h
    platform/window.cpp
    platform/window.h)

# Headers are included as "engine/platform/window.h".
target_include_directories(engine PUBLIC "${PROJECT_SOURCE_DIR}")

# PRIVATE: the game links against the engine, but never sees SDL or OpenGL headers.
target_link_libraries(engine PRIVATE SDL3::SDL3 glad::glad)
