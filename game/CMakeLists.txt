# The game, built as a program: game.exe
add_executable(game
    src/main.cpp
    src/client/inventory/inventory_screen.cpp
    src/client/inventory/world_pointer.cpp
    src/client/network/connection.cpp
    src/client/player/animation.cpp
    src/client/player/camera.cpp
    src/client/player/other_players.cpp
    src/client/player/own_player.cpp
    src/client/scenes/world_scene.cpp
    src/client/ui/hud.cpp
    src/client/ui/icons.cpp
    src/client/ui/style.cpp
    src/client/world/grass.cpp
    src/client/world/looks.cpp
    src/client/world/props.cpp
    src/server/host.cpp
    src/server/map.cpp
    src/server/server.cpp
    src/shared/items.cpp
    src/shared/movement.cpp
    src/shared/player.cpp
    src/shared/vault.cpp
    src/shared/world_message.cpp)
target_include_directories(game PRIVATE src) # so includes start at src, such as "client/world/grass.h"
target_link_libraries(game PRIVATE engine)
target_compile_definitions(game PRIVATE ASSETS="${CMAKE_SOURCE_DIR}/assets/") # read straight from the project folder
