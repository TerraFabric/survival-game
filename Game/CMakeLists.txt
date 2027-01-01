include(FetchContent)
FetchContent_Declare(json # reads our files in assets/data
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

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
target_link_libraries(game PRIVATE engine nlohmann_json::nlohmann_json)
target_compile_definitions(game PRIVATE ASSET_FOLDER="${CMAKE_SOURCE_DIR}/assets")

add_executable(server ${SERVER_SOURCES})
target_include_directories(server PRIVATE src)
target_link_libraries(server PRIVATE engine_core nlohmann_json::nlohmann_json) # without window and OpenGL
target_compile_definitions(server PRIVATE ASSET_FOLDER="${CMAKE_SOURCE_DIR}/assets")
