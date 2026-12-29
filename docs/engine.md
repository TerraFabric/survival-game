# The engine

The API is in `engine/include/engine`, and its headers explain each function. This page says what is where, and what is easy to get wrong.

| Folder | What |
| --- | --- |
| root | `Application` (window and main loop), `files.h` (paths, reading and writing), `json.h`, `graphics.h` (graphics options) |
| `scene/` | `Scene`, `SceneManager`, the basic components, `Behavior` |
| `renderer/` | `Renderer`, `Mesh`, `Texture`, `Image`, `Camera`, `Sun`, `Fog`, `Wind`, `Sight`, `Particles`, `Ui`. `Diorama` draws a small 3D scene with perspective into a picture for the `Ui`, such as the map |
| `animation/` | `AnimatedModel` (a `.glb` with bones and clips), `Animator`, `Attached` (something that follows a bone) |
| `physics/` | `Collider`: boxes and circles seen from above. `Blocks` gives one a height, holes or steps, such as a wall with a door in it. `near.h` finds what is around a place. Move such a thing with `registry.replace<Transform>`, or it is still found at its old place |
| `platform/` | `Input`. Inside the engine also the window, and `DebugUi`, which connects Dear ImGui to it |
| `network/` | `Network`: messages over UDP, with ENet |

## Directions and sizes

- One unit is about a meter. x is right, y is up, z is towards the camera. Angles are in radians, and with all 0 a thing faces +z.
- The camera has no perspective (orthographic): things far away are as large as close ones.
- 18 pixels of the picture are one unit (`Camera::pixelsPerUnit`).

## How a frame is drawn

The draw functions only make a list. `Renderer::present` draws it:

1. The shadow map, from the sun.
2. Meshes, ground, sprites and particles into a **small picture**: colors, normals and depth.
   Glass (`Model::glass`) comes after them, half see-through. It writes no depth, so it gets no edge lines of its own.
3. `finish.frag` adds the edge lines, the fog, and the fog over what the player can't see.
4. `enlarge.frag` makes it as large as the window. Every pixel becomes a whole block: that is the pixelated look.
5. The interface comes last, at the window's own size.

What is off the screen is skipped, unless its shadow falls into it. That is decided from the box of its `Mesh`, so a shader must not move something further than that.

`Scene::render` already draws every entity that has a `Transform` and a `Model`, `Animator`, `Preview` or `Sprite`. Usually you only add components.

- Surfaces should look pixelated, and not be one flat color. A model gets its colors from the images in its `.glb`, times the color of its corners.
  Shapes made in code only have colors in their corners. A shape has one `Surface` for each texture.
- Meshes and textures live on the graphics card. They can't be copied, and the scene has to own them longer than the entities that point to them.
- `Renderer::drawLight` lights up a place for one frame, such as around a fire. It falls off in rings, like the steps of the sunlight. It makes no shadows, and shines
  through things. Only the 16 closest to the camera's target count. Three shaders have the same `lampLight` function, so change it in all of them.
- `Burst::glows` is for flames: particles that are as bright at night as in the day.
- Shaders are compiled when the game starts, so a build doesn't find mistakes in them. The game shows the error in a window. A Debug build reads
  shaders and assets from the project folder, so a change in them needs no new build, only a restart.
- Some structs are also written in a shader, with a comment that says "Must match". Change both.

## Interface

`Ui` draws boxes, pictures and text in **UI pixels**. One is always a whole number of window pixels, and depends on the window's size.
Use `Ui::toUi` for the mouse and `Ui::size` for the screen. Never use window pixels for the interface. The looks are part of the game: see `client/ui` in [game.md](game.md).

Windows for ourselves, such as the debug window and the map editor, use Dear ImGui instead: `#include <imgui.h>`, and call `ImGui::Begin` and so on in `Scene::update`. `Application` starts and
draws its frame. The scene gets the `Input` without the mouse while that is over such a window, and without the keyboard while someone types in one.

## Behaviors

```cpp
class Flag : public Behavior {
    void start() override;               // once
    void update(float seconds) override; // every frame. lateUpdate comes after the update of all others
};
addBehavior<Flag>(registry, entity);
```

Inside, `get<T>()` is another component of the same entity, and `registry()`, `entity()`, `input()` and `particles()` are there too.
`findBehavior<Name>(registry, entity)` gets another behavior. One entity updates its behaviors in the order in which they were added.
Don't keep a reference to a component, because EnTT moves them in memory. Don't destroy your own entity in `update`.

## Animations

`Animator::play` plays a clip on the whole body. `Animator::playOnTop` plays another one on a bone and all that hangs on it, such as an arm that carries something.
`Attached` lets a model follow a bone, and `pointOf` says where a point of it is in the world, such as the flame of a torch.

## Input

Ask `Input` for the frame: `isDown`, `wasPressed`, `wheel`, `mouse`, and `typing` for text. A key is its place on the keyboard, not its letter.
In the game, ask for an action instead of a key: `input.isDown(keyOf(Action::Run))`, because players can change their keys.
