# Survival game

C++20, SDL3 and OpenGL 4.5. The engine is a static library, and the game is a program that uses it.

```powershell
cmake -S . -B build
cmake --build build
.\build\game\Debug\game.exe
```

To build only the engine: `cmake --build build --target engine`

- `engine/include/engine/` is the engine's API, the only part the game can include.
- `engine/src/` is how it works inside. SDL3 and OpenGL stay in here.
  `renderer/` is everything OpenGL draws, `platform/` is the window and keyboard,
  `scene/` is scenes, entities and components.
- `engine/shaders/` holds the programs that run on the graphics card.
- `game/` is the game.
- `assets/` holds the images.

Libraries are listed in `vcpkg.json`: SDL3 opens the window and reads PNG files, glad loads the
OpenGL functions, EnTT stores the entities, GLM does the vector and matrix math.
The game can include EnTT and GLM, but not SDL3 or glad.

The old painterly demo is in Git under the tag `painterly-demo`.
