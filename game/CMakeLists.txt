# The game, built as a program: game.exe
add_executable(game
    src/main.cpp
    src/inventory/inventory_screen.cpp
    src/inventory/items.cpp
    src/inventory/world_pointer.cpp
    src/player/camera.cpp
    src/player/movement.cpp
    src/player/vault.cpp
    src/scenes/world_scene.cpp
    src/ui/hud.cpp
    src/ui/icons.cpp
    src/ui/style.cpp
    src/world/grass.cpp
    src/world/props.cpp)
target_include_directories(game PRIVATE src) # so includes start at src, such as "world/grass.h"
target_link_libraries(game PRIVATE engine)
target_compile_definitions(game PRIVATE ASSETS="${CMAKE_SOURCE_DIR}/assets/") # read straight from the project folder
