# The engine, built as a static library
find_package(SDL3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(unofficial-enet CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_path(ENTT_FOLDER entt/entt.hpp REQUIRED)
find_path(GLM_FOLDER glm/glm.hpp REQUIRED)
find_path(CGLTF_FOLDER cgltf.h REQUIRED)
find_path(IMGUI_FOLDER imgui.h REQUIRED)

add_library(engine STATIC
    src/application.cpp
    src/files.cpp
    src/gltf.cpp
    src/json.cpp
    src/animation/animated_model.cpp
    src/animation/animator.cpp
    src/network/network.cpp
    src/physics/collider.cpp
    src/physics/near.cpp
    src/platform/debug_ui.cpp
    src/platform/input.cpp
    src/platform/window.cpp
    src/renderer/camera.cpp
    src/renderer/diorama.cpp
    src/renderer/mesh.cpp
    src/renderer/mesh_file.cpp
    src/renderer/particles.cpp
    src/renderer/renderer.cpp
    src/renderer/shader.cpp
    src/renderer/image.cpp
    src/renderer/texture.cpp
    src/renderer/ui.cpp
    src/renderer/wind.cpp
    src/scene/behavior.cpp
    src/scene/scene.cpp
    src/scene/scene_manager.cpp)

# The API: what the game can include. EnTT, GLM and ImGui (for debug windows) are part of it, but they sit in the same folder as
# SDL3 and glad, so copy them out on their own to keep those two private.
file(COPY "${ENTT_FOLDER}/entt" "${GLM_FOLDER}/glm" DESTINATION "${CMAKE_BINARY_DIR}/api")
# The engine itself uses the original of this one, so only the game gets the copy.
file(COPY "${IMGUI_FOLDER}/imgui.h" "${IMGUI_FOLDER}/imconfig.h" DESTINATION "${CMAKE_BINARY_DIR}/api_imgui")
target_include_directories(engine SYSTEM INTERFACE "${CMAKE_BINARY_DIR}/api_imgui")
target_include_directories(engine PUBLIC include)
target_include_directories(engine SYSTEM PUBLIC "${CMAKE_BINARY_DIR}/api")

target_precompile_headers(engine PRIVATE ${COMMON_HEADERS})

target_link_libraries(engine PRIVATE SDL3::SDL3 glad::glad unofficial::enet::enet imgui::imgui) # only the engine can include these
if(WIN32)
    target_link_libraries(engine PRIVATE ws2_32 winmm)
endif()
target_include_directories(engine SYSTEM PRIVATE "${CGLTF_FOLDER}")
target_compile_definitions(engine PUBLIC ENTT_USE_ATOMIC) # so a second thread can have a registry of its own
target_compile_definitions(engine PRIVATE $<$<CONFIG:Debug>:PROJECT_FOLDER="${CMAKE_SOURCE_DIR}">) # see files.h
