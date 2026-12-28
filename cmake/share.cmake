# Makes a folder that runs on any PC with Windows 10 or later, and a zip of it to send:
#   cmake --build build --config Release --target share
set(SHARE_FOLDER "${CMAKE_SOURCE_DIR}/share")

install(TARGETS game CONFIGURATIONS Release RUNTIME DESTINATION .)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/engine/shaders/" DESTINATION shaders)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/assets/" DESTINATION assets
    PATTERN "*.blend*" EXCLUDE
    PATTERN "target-look.png" EXCLUDE PATTERN "main-menu-*.png" EXCLUDE) # these two only show how it should look
install(FILES "${CMAKE_SOURCE_DIR}/cmake/how to play.txt" DESTINATION .)

# Microsoft's C++ libraries, or every friend would have to install them.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
set(CMAKE_INSTALL_UCRT_LIBRARIES FALSE) # these come with Windows
include(InstallRequiredSystemLibraries)

# The licenses ask us to include them.
foreach(library sdl3 glad entt glm cgltf enet imgui)
    install(FILES "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/${library}/copyright" DESTINATION licenses RENAME "${library}.txt")
endforeach()

add_custom_target(share
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${SHARE_FOLDER}/survival-game" "${SHARE_FOLDER}/survival-game.zip"
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}" --config $<CONFIG> --prefix "${SHARE_FOLDER}/survival-game"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${SHARE_FOLDER}" "${CMAKE_COMMAND}" -E tar cf survival-game.zip --format=zip survival-game
    VERBATIM)
add_dependencies(share game)
