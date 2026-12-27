# The game, built as a program: game.exe
add_executable(game main.cpp grass.cpp inventory_screen.cpp items.cpp props.cpp world_scene.cpp)
target_link_libraries(game PRIVATE engine)
target_compile_definitions(game PRIVATE ASSETS="${CMAKE_SOURCE_DIR}/assets/") # read straight from the project folder
