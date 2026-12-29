# Code style

The code should be easy to read for someone who is learning. Look at a file next to yours, and write like it.

## Simple first

- Add a class, file, option or layer only when something needs it now. No wrappers around EnTT, and no code for later.
- One file has one responsibility. If a file mixes two, split it.
- Prefer plain functions and structs. Use a class when it has something to protect or to clean up.
- Prefer data over code: a new item, recipe or building should need no C++.
- Don't make something faster at the cost of simple code, unless it is slow. What exists in hundreds, such as walls and zombies, is the exception.

## Names and layout

- Types are `LikeThis`. Functions and variables are `likeThis`, also constants. Files are `like_this.cpp`.
- Whole words: `position`, not `pos`. Say what a number means in a comment: units, seconds, radians, UI pixels, kg.
- Private members have no prefix or suffix. A `struct` is plain data, and a `class` has private parts.
- 4 spaces. Lines can be long, up to about 150 characters. An `if` with one short statement has no braces.
- Numbers that someone may want to tune get a name, close to where they are used: `const float perSecond = 1.4f;`.

## Comments

- In simple English, for someone who doesn't know the topic. Say why, or what is surprising, and not what the line already says.
- A comment above a class or a function in the header says what it is for. Explain a technical word the first time.

## C++

- C++20. Include what you use. `COMMON_HEADERS` in the root `CMakeLists.txt` only makes builds faster.
- Mistakes in files or in our own code throw a `std::runtime_error` with a text that a person can act on. `main` shows it.
- What a player can't do is no error: return the reason as text (`...Problem`).
- An owner deletes in its destructor. Classes that own something on the graphics card can't be copied.
- Pointers and references to components are only good until another component of that type is added or removed.
- Movement is multiplied by `seconds`, so it is the same at every frame rate.
- The build has to stay free of warnings, with Visual Studio and with GCC. Use the standard library or the engine, and nothing that only one system has.
- Two files must never define a different `struct` or `class` with the same name, also not in two `.cpp` files. The linker mixes up their
  `std::vector` functions without a warning, and the game crashes. So a type in a `.cpp` needs a name of its own, such as `HousePiece` and not `Piece`.

## Text in the game

Short, in simple English, and from the player's view: "That doesn't fit in your hands".
Show the player what they need to decide, and not every number that exists.

## Commits

One change each, with a short sentence that says what is different now, such as "Zoom the camera with the mouse wheel".
Don't commit `build/` or `share/`.
