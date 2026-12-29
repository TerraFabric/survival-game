---
name: build-game
description: Build the survival game and its engine with CMake on Windows or Linux, run it, and solve common build problems. Use when compiling, setting up a new computer, or when a build or the start of the game fails.
---

# Build the game

## Linux

Follow `README.md` for packages, vcpkg and the first configure. Then run `cmake --build build -j2` and `./build/game/game`.
For a release, configure a separate build folder with `-DCMAKE_BUILD_TYPE=Release` and build the `share` target.

## Windows

Needs Git and Visual Studio with "Desktop development with C++". That brings CMake and vcpkg.
If `cmake` is not found, use the "Developer PowerShell" of Visual Studio.

1. Once, and after a change in `vcpkg.json`: `cmake -S . -B build`. The first time downloads and builds the libraries, so it takes some minutes.
2. `cmake --build build`
3. `.\build\game\Debug\game.exe`. More ways to start it, also with two players on one computer, are in `README.md`.

A Release build is for playing with friends: `cmake --build build --config Release --target share`.

## When it fails

- **unresolved external symbol** after you added a file: add the .cpp to `engine/CMakeLists.txt` or `game/CMakeLists.txt`.
- **LNK1168, cannot open game.exe for writing**: the game still runs. Ask the person to close it.
- **SDL or glad header not found** in `game/`: the game may not use them. Add what you need to the engine's API.
- **The game shows an error at the start**: a mistake in a data file, with its line, or in a shader. The build can't find those.
- **The debugger skips lines or can't show a variable**: Debug is optimized too, because the city was far too slow without that. Change `/O2` to `/Od` in `CMakeLists.txt` for a while.
- **An asset or shader change does nothing**: restart the game. Debug reads them from the project folder, but Release from next to the executable,
  where only the `share` target puts them.
- **"Other version" when joining**: both need the same `shared/`, `server/`, engine API and data files.

Read the first error, not the last. The build must have no warnings.
