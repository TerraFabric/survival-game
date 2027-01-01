include(FetchContent)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    GIT_SHALLOW TRUE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE)
FetchContent_Declare(entt
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG v3.16.0
    GIT_SHALLOW TRUE)
FetchContent_Declare(cgltf # reads .glb files. A single header, without a library to link
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.15
    GIT_SHALLOW TRUE)
FetchContent_Declare(stb # reads images. It has no versions, so this is the commit of a day that worked
    URL https://github.com/nothings/stb/archive/21866938dc8288aec83f31bb02e655a0d3847cd7.tar.gz)
FetchContent_Declare(enet # messages to other computers, over UDP
    GIT_REPOSITORY https://github.com/lsalzman/enet.git
    GIT_TAG v1.3.18
    GIT_SHALLOW TRUE)
FetchContent_Declare(imgui # the debug menu. It has no CMake, so its files are compiled together with ours
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.9b
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw glm entt cgltf stb enet imgui)

# engine_core is what a server needs too: scenes, entities and the network, without window and OpenGL.
# A new file for it has to be added here, except for the network.
file(GLOB NETWORK_SOURCES CONFIGURE_DEPENDS src/network/*.cpp)
file(GLOB PHYSICS_SOURCES CONFIGURE_DEPENDS src/physics/*.cpp)
set(CORE_SOURCES
    ${NETWORK_SOURCES}
    ${PHYSICS_SOURCES}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/debug/Profiler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/scene/Hierarchy.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/scene/Scene.cpp)
add_library(engine_core STATIC ${CORE_SOURCES})
target_include_directories(engine_core PUBLIC include)
target_include_directories(engine_core SYSTEM PRIVATE ${enet_SOURCE_DIR}/include)
target_link_libraries(engine_core PUBLIC glm::glm EnTT::EnTT PRIVATE enet)
if(WIN32)
    target_link_libraries(engine_core PRIVATE ws2_32 winmm) # the network and the clock of Windows, for ENet
endif()

# engine is everything else, only for the game: window, input and pictures. New files are found by themselves.
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS src/*.cpp include/*.h)
list(REMOVE_ITEM ENGINE_SOURCES ${CORE_SOURCES})
file(GLOB IMGUI_SOURCES ${imgui_SOURCE_DIR}/*.cpp)
list(APPEND IMGUI_SOURCES ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
add_library(engine STATIC ${ENGINE_SOURCES} ${IMGUI_SOURCES} vendor/glad/src/gl.c)

target_include_directories(engine PRIVATE vendor/glad/include)
target_include_directories(engine SYSTEM PRIVATE ${cgltf_SOURCE_DIR} ${stb_SOURCE_DIR} ${imgui_SOURCE_DIR})
target_link_libraries(engine PUBLIC engine_core glfw)
target_compile_definitions(engine PUBLIC VOX_CLIENT) # see ClientOnly.h
target_compile_definitions(engine PUBLIC GLFW_INCLUDE_NONE) # glad brings the OpenGL functions, not GLFW
target_compile_definitions(engine PRIVATE SHADER_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/shaders/")
