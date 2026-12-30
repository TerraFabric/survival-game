# Start here

A multiplayer survival game seen from above, in the style of Project Zomboid, on its own engine, **vox**. C++20, OpenGL 4.5.
The older game, with SDL3, is on the branch `old-main`: use it as a reference for looks and rules, not as code to copy.

This file is for people and for every AI tool. The details are in `docs/`.

| When you | Read |
| --- | --- |
| do anything here | [docs/architecture.md](docs/architecture.md) |
| write or change code | [docs/code-style.md](docs/code-style.md) |
| add something new to the game, such as zombies | [docs/adding-a-subject.md](docs/adding-a-subject.md) |
| wonder how something should play, or what comes next | [docs/design.md](docs/design.md) |

[.claude/agents/docs-writer.md](.claude/agents/docs-writer.md) is an agent that keeps these files true.

## Build and run

```
cmake -S . -B build
cmake --build build --config Release
```

The first time it downloads the libraries. With Visual Studio the programs are in `build/Game/Release`, else in `build/Game`.

| Command | What |
| --- | --- |
| `game` | play alone |
| `game address [port]` | play on a server, such as `game 127.0.0.1` |
| `server [port] [address]` | a server without a window. With `127.0.0.1` as the address, only this computer can join |

## Rules that are easy to break

1. **The engine knows nothing about the game.** No player, item or zombie in `Engine/`. If another game couldn't use it, it belongs in `Game/`.
2. **The game never names a library of the engine**: no EnTT, ENet, GLFW or OpenGL in `Game/`. GLM is the exception, it is our math.
3. **The server decides.** The client asks with a message and shows what comes back. Playing alone uses the same server.
4. **Everything from the network can be wrong or a lie.** The server checks it: does it exist, is it near, is it allowed?
5. **The end of a file name decides which program it is in.** `...Client.cpp` is not in the server. See [architecture](docs/architecture.md#two-programs).
6. **Systems run in the order in which they were added.** A new one in the wrong place works with values of the last frame.
7. **Change `gameVersion`** in `Game/src/GameConfig.h` when messages or replicated components change.
8. **Nothing for later.** Add a file, class or option when something needs it now.

## How to work here

The owner writes much of this code by hand, to understand it. So the way to a change matters as much as the change.

- **Explain a new idea before you write it into the project.** First the concept and a small example, then the code. Small changes to something already explained can go straight in.
- **Small steps.** One idea at a time, and the game still runs after each one.
- **Show whole files when you hand over code**, or the whole block around a change. A line that you leave out can get lost.
- **Compile and try code before you hand it over.** Say what you tried and what you did not, such as a real keyboard or Linux. Building is not trying.
- **Look at the newest files first.** The owner edits at the same time. Keep those names and choices.
- **How the game plays is not yours to decide.** If [docs/design.md](docs/design.md) doesn't say it, ask. If you choose a number, say that you chose it.
- **Commit and push only when asked.** Never straight to `main`: make a branch, and it gets into `main` with a pull request.

There are no automated tests in the project.
