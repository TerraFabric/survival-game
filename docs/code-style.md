# Code style

The code should be easy to follow for someone who reads it for the first time. Look at a file next to yours, and write like it.

## Names

| What | How | Example |
| --- | --- | --- |
| Types and functions | `LikeThis` | `PlayerIntent`, `MovePlayer` |
| Variables, constants, fields of a struct | `likeThis` | `walkSpeed`, `lastInput` |
| Private members of a class | `m_LikeThis` | `m_Waiting` |
| Files | like what is inside | `PlayerCamera.h` |

- **Use the common word of games**, such as input, tick, prediction, interpolation. A reader can look it up. A name that you made up has to be explained.
- **Say what it does**, with a verb for functions: `ResolveCollision`, `FindPlayer`. A system is named after what it does too.
- **What travels over the network ends with `Message`.** So you see at once what comes from outside and can't be trusted.
- **Engine names are general**: `ClientId`, not `PlayerId`. The engine doesn't know what a player is.
- Whole words: `position`, not `pos`.

## Files

- A header says what others may use. Everything else is `static` in the `.cpp`.
- When several `.cpp` files of one subject share something, it gets its own header. `PlayerClient.h` is for the Client files of the player.
- One file has one job. When it answers two questions, such as "what does a key do" and "how does it move", split it.
- Two `.cpp` files must never define different structs with the same name. The linker mixes them up without a warning. So write `PlayerMeshes`, not `Meshes`.

## Functions

- Small functions with a name instead of long lambdas. A lambda that only calls one of them is fine.
- The `Add...` function comes last in the file and only lists what the subject has. It should read like an index.
- Leave early instead of nesting: `if (!entity.IsValid()) return;`
- Ask a question in one function and change something in another. A function that changes nothing is easy to use on both sides.

## Data

- A component is a struct with values that make sense from the start. No logic, except `Fields`.
- Don't store what you can calculate from something else. Two values that say the same will differ one day.
- Use a class only when it protects or cleans up something.
- Numbers that someone may want to change get a name and a unit, close to where they are used: `static constexpr float walkSpeed = 4; // units per second`

## Units

One unit is about a meter. x is right, y is up, z is towards the camera. Angles are in radians, so write `glm::radians(45.0f)`. Time is in seconds.
Multiply by `seconds`, so it is the same at every frame rate. On the server that is always one tick.

## Comments

- Simple English, short sentences. The reader may not know the topic.
- Say why, or what is surprising. Don't repeat the line.
- Start with what it is, if that is not clear: `// Component, on both sides: ...`, `// Data of the scene: ...`, `// System: ...`
- Correct the comment when you change the code next to it.

## Mistakes

- A mistake in our code or in a file throws an exception with a text that helps. `main` shows it.
- `assert` is for what can only happen when the code is wrong.
- What a player does wrong is no error. The server ignores it.

## Layout

`.clang-format` in the root formats everything when you save, so don't do it by hand. `Scene& scene`, not `Scene &scene`. It doesn't break long lines, do that yourself.

4 spaces, and braces on their own line. An `if` with one short statement needs none. In `#include`, use the exact capital letters of the file: Linux cares.
