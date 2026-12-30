# Two programs from the same folder. The end of a file name says where it belongs:
#     ...Client.cpp   only the game: keyboard and picture
#     Main.cpp        the start of the game
#     ServerMain.cpp  the start of the server
#     everything else is in both, because the game has a server inside of it to play alone
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS *.cpp *.h)
set(SERVER_SOURCES ${GAME_SOURCES})
list(FILTER GAME_SOURCES EXCLUDE REGEX "/ServerMain\\.cpp$")
list(FILTER SERVER_SOURCES EXCLUDE REGEX "/Main\\.cpp$|Client\\.cpp$")

add_executable(game ${GAME_SOURCES})
target_include_directories(game PRIVATE src)
target_link_libraries(game PRIVATE engine)
target_compile_definitions(game PRIVATE ASSET_FOLDER="${CMAKE_SOURCE_DIR}/assets")

add_executable(server ${SERVER_SOURCES})
target_include_directories(server PRIVATE src)
target_link_libraries(server PRIVATE engine_core) # without window and OpenGL
