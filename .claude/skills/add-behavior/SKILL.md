---
name: add-behavior
description: Give one special thing in the world of the survival game its own logic on the client, with a Behavior class, such as a windmill that turns, a radio or a flag. Not for zombies, rules or anything the server decides.
---

# Give a thing its own behavior

First check that a `Behavior` fits: it is only for the client, and for few things: what you see or hear, our own player, or the camera. Rules belong on the server, and hordes need a system.
See the table in `context/architecture.md`. The example is `game/src/client/world/windmill.h` and `.cpp`.

1. Make `game/src/client/world/<name>.h` and `.cpp`, with a class from `Behavior` (`engine/scene/behavior.h`). Add the .cpp to `game/CMakeLists.txt`.
2. `start` runs once: create extra entities here, such as a part that turns. `update` runs every frame. Multiply movement by `seconds`.
   What follows something else, such as the camera, belongs in `lateUpdate`. Read keys with `input()`.
3. What it needs from outside, such as a `Mesh`, comes in through the constructor. `Looks` owns the meshes.
4. Put it on the entity in `Looks::add`, where that kind of entity gets its model, with `addBehavior<Name>(registry, entity, ...)`.
   That happens once for each entity, because it then has a `Model`.

Take care:
- Read what the server says, such as "it is switched on", from the components of the entity every frame. Don't keep a copy.
- Don't keep references to components, and don't destroy your own entity in `update`.
- Entities that you create are only on the client, and nobody removes them for you. The windmill never disappears, so there it is no problem.
  For something that can, such as a building, `Behavior` first needs a function that runs at the end.
