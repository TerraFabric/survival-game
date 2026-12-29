# Download GLFW the first time, and build it together with our code.
include(FetchContent)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw)

# The engine is a library: every .cpp in this folder. New files are found by themselves.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS *.cpp *.h)
add_library(engine STATIC ${ENGINE_SOURCES})

# PUBLIC: whoever uses the engine gets this too. So the game can write #include <vox/core/Application.h>.
target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC glfw)
