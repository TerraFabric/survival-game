# The game, built as a program: game.exe
add_executable(game
    src/main.cpp
    src/client/building/blueprint_signs.cpp
    src/client/building/build_screen.cpp
    src/client/building/building_menu.cpp
    src/client/building/placer.cpp
    src/client/building/site_screen.cpp
    src/client/crafting/craft_screen.cpp
    src/client/crafting/recipe_text.cpp
    src/client/debug/debug_window.cpp
    src/client/health/death_screen.cpp
    src/client/health/health_screen.cpp
    src/client/inventory/inventory_screen.cpp
    src/client/inventory/item_placer.cpp
    src/client/inventory/world_pointer.cpp
    src/client/network/connection.cpp
    src/client/network/player_id.cpp
    src/client/player/animation.cpp
    src/client/player/auto_walk.cpp
    src/client/player/task_bar.cpp
    src/client/player/other_players.cpp
    src/client/player/player_camera.cpp
    src/client/player/player_look.cpp
    src/client/player/player_movement.cpp
    src/client/player/player_outfit.cpp
    src/client/player/prediction.cpp
    src/client/scenes/menu_scene.cpp
    src/client/scenes/world_scene.cpp
    src/client/settings/options_screen.cpp
    src/client/settings/settings.cpp
    src/client/skills/profession_screen.cpp
    src/client/skills/skills_screen.cpp
    src/client/ui/art.cpp
    src/client/ui/hud.cpp
    src/client/ui/icons.cpp
    src/client/ui/menu.cpp
    src/client/ui/panel.cpp
    src/client/ui/search_field.cpp
    src/client/ui/style.cpp
    src/client/ui/text_editor.cpp
    src/client/ui/work_details.cpp
    src/client/world/cutaway.cpp
    src/client/world/daylight.cpp
    src/client/world/door_leaf.cpp
    src/client/world/effects.cpp
    src/client/world/grass.cpp
    src/client/world/lamp_glow.cpp
    src/client/world/looks.cpp
    src/client/world/mouse_ray.cpp
    src/client/world/person_look.cpp
    src/client/world/tree_motion.cpp
    src/client/world/windmill.cpp
    src/client/world/zombie_motion.cpp
    src/server/accidents.cpp
    src/server/combat.cpp
    src/server/actions/building_actions.cpp
    src/server/actions/chop_action.cpp
    src/server/actions/craft_action.cpp
    src/server/actions/item_actions.cpp
    src/server/actions/lamp_actions.cpp
    src/server/actions/pick_action.cpp
    src/server/actions/player_action.cpp
    src/server/actions/sleep_action.cpp
    src/server/debug_actions.cpp
    src/server/falling_trees.cpp
    src/server/grabbing.cpp
    src/server/host.cpp
    src/server/houses.cpp
    src/server/map.cpp
    src/server/player_tasks.cpp
    src/server/saved_player.cpp
    src/server/saved_world.cpp
    src/server/server.cpp
    src/server/world_files.cpp
    src/server/zombies.cpp
    src/shared/appearance.cpp
    src/shared/building.cpp
    src/shared/clothes.cpp
    src/shared/combat.cpp
    src/shared/crafting.cpp
    src/shared/day.cpp
    src/shared/data_file.cpp
    src/shared/grass.cpp
    src/shared/health.cpp
    src/shared/items.cpp
    src/shared/knowledge.cpp
    src/shared/lamps.cpp
    src/shared/movement.cpp
    src/shared/needs.cpp
    src/shared/path.cpp
    src/shared/plants.cpp
    src/shared/placing.cpp
    src/shared/player.cpp
    src/shared/professions.cpp
    src/shared/shape.cpp
    src/shared/skills.cpp
    src/shared/storeys.cpp
    src/shared/tool_care.cpp
    src/shared/trees.cpp
    src/shared/vault.cpp
    src/shared/version.cpp
    src/shared/work.cpp
    src/shared/world_message.cpp
    src/shared/zombies.cpp)
add_custom_target(game_version
    COMMAND "${CMAKE_COMMAND}" -D "SOURCE=${CMAKE_SOURCE_DIR}" -D "OUTPUT=${CMAKE_BINARY_DIR}/generated/game_version.h"
            -P "${CMAKE_SOURCE_DIR}/cmake/version.cmake"
    BYPRODUCTS "${CMAKE_BINARY_DIR}/generated/game_version.h")
add_dependencies(game game_version)
target_include_directories(game PRIVATE "${CMAKE_BINARY_DIR}/generated")
target_include_directories(game PRIVATE src) # so includes start at src, such as "client/world/grass.h"
target_link_libraries(game PRIVATE engine)
target_precompile_headers(game PRIVATE ${COMMON_HEADERS})
# No black console window next to the game in a Release build.
target_link_options(game PRIVATE $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS> $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
