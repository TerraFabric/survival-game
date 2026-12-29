# The game is the program: every .cpp in this folder. It uses the engine.
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS *.cpp *.h)
add_executable(game ${GAME_SOURCES})
target_link_libraries(game PRIVATE engine)
