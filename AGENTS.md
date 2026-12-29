# Survival game: start here

A multiplayer survival game in the style of Project Zomboid, on its own engine: C++20, SDL3, OpenGL 4.5, EnTT, GLM.
It runs on Windows and Linux. This file is for every AI tool that works in this repo, and the details are in `docs/`.

## Read this first

| When you | Read |
| --- | --- |
| do anything here | [docs/architecture.md](docs/architecture.md) |
| write or change code | [docs/code-style.md](docs/code-style.md) |
| change drawing, input, scenes, network or animation. There is no sound yet | [docs/engine.md](docs/engine.md) |
| change rules, the server, windows on the screen, the player, the debug window or the map editor | [docs/game.md](docs/game.md) |
| add or change items, recipes, buildings, zombies, wounds, the map, models or pictures | [docs/data-and-assets.md](docs/data-and-assets.md) |
| add a feature, or wonder how something should play | [docs/design.md](docs/design.md): what has been decided about the game |
| want to run or share the game | [README.md](README.md) |

## Skills: steps for common jobs

Claude Code, Cursor and Copilot find these by themselves. With any other tool, open the file before you start such a job.

| Job | Steps |
| --- | --- |
| Build, and find out why it fails | [build-game](.claude/skills/build-game/SKILL.md) |
| Add an item, recipe, building, tree or skill | [add-data-entry](.claude/skills/add-data-entry/SKILL.md) |
| Make or change a 3D model | [make-blender-model](.claude/skills/make-blender-model/SKILL.md) |
| Let the player do something new that takes time | [add-player-action](.claude/skills/add-player-action/SKILL.md) |
| Give one thing in the world its own logic, such as a windmill that turns | [add-behavior](.claude/skills/add-behavior/SKILL.md) |
| Send something new from the server to the players | [add-synced-component](.claude/skills/add-synced-component/SKILL.md) |
| Add a window to the interface | [add-ui-window](.claude/skills/add-ui-window/SKILL.md) |

## Build

For Linux setup, see [README.md](README.md). After setup, run `cmake --build build -j2` and `./build/game/game`.

On Windows with Visual Studio

```powershell
cmake -S . -B build
cmake --build build
.\build\game\Debug\game.exe
```

## Rules that are easy to break

1. **The server decides everything.** The client asks with a message, and shows what comes back. Never change the world only on the client.
   Playing alone uses the same server. Only the map editor has none, because nobody plays there.
2. **`game/src/shared` and `game/src/server` never include anything from `client/`.**
3. **The game only includes `<engine/...>`, EnTT and GLM**, and ImGui only in `client/debug` and `client/editor`. SDL3, OpenGL, cgltf and ENet stay inside `engine/src`.
4. **Items, recipes, buildings, trees, plants, needs, wounds, sicknesses, looks, skills and professions are data**, in `assets/data`. Don't write code that knows a particular one, such as `if (item == "axe")`.
   Code asks what a thing can do, such as "is there a tool for cutting wood".
5. **Everything from the network can be wrong or evil.** Check it before you use it.
6. **A new .cpp file has to be added** to `engine/CMakeLists.txt` or `game/CMakeLists.txt`.
7. **Don't edit a `.glb`.** It is made from a source in `tools/blender`: a `.blend` in `items/` for each new item, and a script for everything else.
8. **Keep it simple.** Add a file, class or option only when something needs it now.
9. **It has to build on Windows and on Linux.** So no code for only one of them, and `#include` paths with the exact capital letters of the file.
10. **The world is large.** It has thousands of walls and hundreds of zombies, and only a part of it is loaded. Read "Squares" in [docs/architecture.md](docs/architecture.md) before you go over all of something.

## How to work here

- **Look before you write.** Search for what already does something like it, and extend that. Don't make a second system next to it.
- **Do what was asked, and no more.** If you notice something else, tell the person instead of changing it along the way.
- **How the game should play is not yours to decide.** If [docs/design.md](docs/design.md) doesn't say it, ask. If you have to choose something small, such as a number, say that you chose it.
- **There are no automated tests.** Build it, without warnings, and tell the person what you did and did not try, and what to look at in the game. Never say that something works when you only built it.
- **Others work on this too.** Get the newest `main` before you start, make a branch of your own, and commit only your own changes. Push or merge only when the person asks.
- **Saved worlds must still open** after your change. See "A new component" in [docs/game.md](docs/game.md).
- **If you can't open the files of this project**, such as in a chat, ask for the ones you need. Don't guess what a function is called.

## Keep this up to date

If your change makes something in `AGENTS.md`, `docs/` or a skill wrong, correct it in the same commit. What was decided about the game goes in `docs/design.md`, and how the code works in the other files.
Write these files short, and point to the code instead of copying it.
