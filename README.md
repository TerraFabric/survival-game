# Survival game

C++20, SDL3 and OpenGL 4.5. Right now it opens a window and runs the main loop.

## Build and run

Needs CMake and Visual Studio with the C++ workload. The first run downloads and compiles
the libraries, which takes a few minutes.

```powershell
cmake -S . -B build
cmake --build build --config Debug
.\build\game\Debug\game.exe
```

Use Debug while developing: it asks the driver to explain OpenGL mistakes in the console.
Use Release to measure speed. `game.exe --frames 180` quits by itself after 180 frames.

## Where things go

| Folder | Holds | May use |
| --- | --- | --- |
| `engine/platform` | window, OpenGL context, events, timing | SDL3 |
| `engine/gfx` | everything drawn | OpenGL, through glad |
| `game` | the game itself and the main loop | `engine` only |

`engine` never includes anything from `game`. SDL3 and glad are linked `PRIVATE` in
`engine/CMakeLists.txt`, so including them from `game` does not compile.

## Libraries

Listed in `vcpkg.json`. `builtin-baseline` is a fixed commit of the vcpkg catalog, so every
machine gets the same versions. To add a library, add it there and link it in
`engine/CMakeLists.txt`.

| Library | Version | Why |
| --- | --- | --- |
| SDL3 | 3.4.18 | Window, OpenGL context, keyboard, mouse and gamepad, on Windows and Linux |
| glad | 0.1.36 | Finds the OpenGL functions inside the graphics driver |

## The old demo

The painterly demo, with its light, fog and color grading shaders, is in Git under the tag
`painterly-demo`. For example: `git show painterly-demo:shaders/light.frag`.
