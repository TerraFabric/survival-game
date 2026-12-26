# Survival game

C++20, SDL3 and OpenGL 4.5. Right now it opens a window and runs the main loop.

```powershell
cmake -S . -B build
cmake --build build
.\build\Debug\game.exe
```

- `game/main.cpp` is the game: it fills in `update` and `render`.
- `engine/application.cpp` is the main loop: events, update, render.
- `engine/window.cpp` opens the window and OpenGL.

The game uses the engine, never the other way round.

Libraries are listed in `vcpkg.json`: SDL3 opens the window, glad loads the OpenGL functions.

The old painterly demo is in Git under the tag `painterly-demo`.
