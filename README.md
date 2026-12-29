# Survival game

C++20, SDL3 and OpenGL 4.5. The engine is a static library, and the game is a program that uses it.

## Linux

Use CMake 3.25 or newer, a C++20 compiler with `<format>` support and an OpenGL 4.5 driver.
On Ubuntu 24.04, install the build tools and headers once. The second line adds X11 support.
The last line adds native Wayland support and is optional on X11.

```bash
sudo apt install build-essential cmake git curl zip unzip tar pkg-config python3 \
    libgl-dev libx11-dev libxext-dev libxft-dev
sudo apt install libegl-dev libwayland-dev libxkbcommon-dev
```

From the project folder, set up vcpkg once. If you already have it, skip the first two commands and use its path below.

```bash
git clone https://github.com/microsoft/vcpkg.git build/vcpkg
./build/vcpkg/bootstrap-vcpkg.sh -disableMetrics
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$PWD/build/vcpkg/scripts/buildsystems/vcpkg.cmake"
```

Build and run in Debug. The same options as on Windows work here, including `--alone`, `--host` and `--join 127.0.0.1 --player 2`.

```bash
cmake --build build -j2
./build/game/game
```

To share a Release build with friends on a compatible Linux system, use a separate build folder.

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$PWD/build/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build/release -j2 --target share
./share/survival-game/game
```

## Windows

Use Git and Visual Studio with "Desktop development with C++".

```powershell
cmake -S . -B build
cmake --build build
.\build\game\Debug\game.exe                    # starts with the menu
.\build\game\Debug\game.exe --alone            # these three skip it. The first two go on in the last world
.\build\game\Debug\game.exe --host             # others can join
.\build\game\Debug\game.exe --join 127.0.0.1   # join the game at this address
.\build\game\Debug\game.exe --join 127.0.0.1 --player 2   # the same as another player, for a second window on one computer
```

In a Debug build, F1 opens a window for testing while you play alone or host: get any item, change the profession, skills, needs and health,
make wounds and zombies, go anywhere, and set the time.

A Debug build also has a map editor in the main menu, for the map that new worlds start with. Choose something in its window and click in the world to place it,
or click something that is there to move, turn or remove it. The keys for walking move the camera, the wheel zooms, and the middle mouse button turns it.
For the ground, choose the kind "Ground" and paint with the mouse button held.
For a road, choose "Road", click its points, and build it with a right click.
For a building that you want more than once, choose "Saved buildings", drag over it and give it a name. Then choose it in the list and click where it goes.
For trees and bushes, choose "Forest" and one of the forests, and paint with the mouse button held. To get far, type a place and press "Go there". It saves to `assets/data/map/`. In worlds that exist, the change only shows where nobody has been yet.

To play with friends, make a folder that runs without this project, and a zip of it to send:

```powershell
cmake --build build --config Release --target share
```

## Playing together

On both platforms, `share/` contains the folder and zip for that platform. Everyone needs the same version, which the menu shows. It changes when
the rules, the server or the engine's API change, see `cmake/version.cmake`.
The host's computer and router have to let UDP port 7777 through. Messages, and the password, are not encrypted.

The game makes a random player ID the first time. It stays in `%APPDATA%\Survival game` on Windows or
`~/.local/share/Survival game` on Linux (under `$XDG_DATA_HOME` if set). With it, a host gives you
your things back when you join again. Don't share the file: with it, anyone can join as you.
The same folder has your worlds, in `worlds`. Don't share those either, because they have the IDs of everyone who played in them.

## Project files

The sources of the models are in `tools/blender`. Each new item is a file of its own in `tools/blender/items`, made by hand in Blender.
Buildings, props, the survivor and the older items are made by Python scripts, which Blender runs without opening its window.
Never change a `.glb` itself. [docs/data-and-assets.md](docs/data-and-assets.md) explains both ways.

To build only the engine: `cmake --build build --target engine`

- `engine/include/engine/` is the engine's API, the only part the game can include.
- `engine/src/` is how it works inside. SDL3 and OpenGL stay in here.
  `renderer/` is everything OpenGL draws, `platform/` is the window and keyboard,
  `network/` sends messages to other computers, `animation/` is characters with bones, `physics/` is what you can bump into, `scene/` is scenes, entities and components.
- `engine/shaders/` holds the programs that run on the graphics card.
- `game/src/` is the game, in three parts, so it can be played over a network:
  - `shared/` is the rules: walking, vaulting, items, and the commands that players send, and the messages.
  - `server/` runs the world with those rules, 20 times per second, builds the map, and saves the world. `Host` runs it inside the game.
  - `client/` is everything on your screen: input, drawing and the interface. It has a copy of the server's world,
    and `network/` is its way to the server.

  `shared/` and `server/` never include anything from `client/`.
- `assets/data/` holds the items, skills, professions, buildings, recipes and trees, as text. To add one, copy an entry, change it and start the game again.
  The game tells you the file and line of a mistake. Everyone in a network game needs the same files.
- `assets/` holds the images and models. `assets/matt/license.txt` says where the character is from.

Libraries are listed in `vcpkg.json`: SDL3 opens the window and reads PNG files, glad loads the
OpenGL functions, EnTT stores the entities, GLM does the vector and matrix math, cgltf reads models,
ENet sends messages between computers, Dear ImGui makes the debug window and the map editor. The game can include EnTT, GLM and ImGui, but none of the others.

`docs/` explains how the code works, and `docs/design.md` is what has been decided about the game.

If an AI helps you: `AGENTS.md` is where it should start. It leads to `docs/`, and to the steps for common jobs in `.claude/skills/`.
Claude Code, Cursor, Codex and Copilot find `AGENTS.md` by themselves. For a chat that can't open this folder, such as ChatGPT in the browser, give it `AGENTS.md`,
the file from `docs/` that fits your question, and the code it is about.

The old painterly demo is in Git under the tag `painterly-demo`.
