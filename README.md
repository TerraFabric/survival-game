# Painterly low-res demo (C++ / OpenGL 3.3)

![screenshot](docs/screenshot.png)

A small scene that shows six techniques behind the "painted pixels" look. Each one can be
switched off while it runs, so you can see what it contributes. All art is placeholder,
painted by code at startup. There are no dependencies beyond Windows and OpenGL.

## Build and run

Needs CMake and Visual Studio with the C++ workload.

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\painterly_demo.exe
```

You can also open `build\painterly_demo.slnx` (or `.sln`) in Visual Studio and press F5.

| Key | Action |
| --- | --- |
| WASD / arrows, Shift | walk, run |
| Space / J | swing (the scarecrow is there to be hit) |
| 1 to 6 | switch a technique off or on |
| 0 | everything back on |
| R | reload the shaders from `shaders/`, without restarting |
| F11, Esc | fullscreen, quit |

## Where each technique lives

| Key | Technique | Code |
| --- | --- | --- |
| 1 | Draw at 480x270, then scale up by a whole number. Camera and sprites snap to whole pixels. | `Renderer::beginScene`, `Renderer::present`, `Demo::snap` |
| 2 | Parallax: the far field moves at 0.5x the camera, the foreground bushes at 1.35x. | `Demo::layerCamera`, `Demo::render` |
| 3 | Sort by the y of the feet. Walk around a bush or the windmill to see it. | `Demo::render` (`stable_sort`) |
| 4 | Multiply by a small light map (cool shade, warm clearings, cloud shadows), then add blue fog. | `shaders/light.frag`, `shaders/composite.frag` |
| 5 | Wind sway in the vertex shader, single-pixel particles, the turning wheel. | `shaders/sprite.vert`, `Demo::update` |
| 6 | Color grading with a 16x16x16 lookup table, plus a vignette. | `gradeColor` in `src/renderer.cpp`, `shaders/grade.frag` |

One frame: scene (480x270) -> light map (120x67) -> composite -> grade -> scale to the window.

Two details that are easy to miss:

- Sprites are never blended, so the scene's alpha channel is free. It stores how much fog each pixel gets.
- Foreground bushes dissolve with a dither pattern when the player walks behind them.

## Good first things to change

- `COOL` and `WARM` in `shaders/light.frag`, then press R. This changes the mood the most.
- The color ramps at the top of `src/art.cpp`. Few colors per material is what makes it look painted.
- `kViewW` / `kViewH` in `src/renderer.h` for bigger or smaller pixels.

## Using real art

Replace `paintArt()` in `src/art.cpp`: load a far layer, a ground layer and sprites from PNGs
(for example with stb_image) and fill the same `Art` struct. Nothing else has to change.
Paint at the final low resolution rather than shrinking large paintings.

`src/gl_api.*` and `src/platform_win32.*` are minimal stand-ins for glad and GLFW. Swap them in
if you want Linux or macOS support.

## Screenshots from the command line

`painterly_demo.exe --shot out.bmp [--time 3] [--at x y] [--off 46] [--hold D] [--hit]`
renders without showing a window. `--off 46` turns off techniques 4 and 6.
