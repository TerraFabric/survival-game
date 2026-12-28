---
name: add-player-action
description: Add something new that a player can do in the survival game and that takes time, such as eating, fishing or repairing. Covers the Task, its PlayerAction class on the server, and the menu or key that starts it.
---

# Add an action of a player

Read "Things that take time" in `context/architecture.md`, and `game/src/server/actions/player_action.h`. `chop_action.cpp` is a good example.

1. **shared/commands.h**: add a kind to `Task`. `Server::receive` accepts the kinds from `None` to `Cancel`, so a kind that the client sends as a `Task`
   goes before `Cancel`. The ones after it come from an `ItemAction`.
2. **Rules**: put what is about the world in `shared/`: a `...Problem` function that returns why it is not possible, and the function that does it.
   The client uses the first one too, to show a gray line in a menu.
3. **server/actions/**: make a class from `PlayerAction`.
   - `isThere`: does the target still exist, with the right components? The client can send any number, so check it here.
   - `problem`, `seconds` and `finish`. In the `Outcome`, say what the player learned, if the world changed, and if it goes on by itself.
   - `needs`: tools, materials or an item. Then the server makes the player grab them first.
   - Walking to the target already works for everything with a `Transform`.
4. Add a function for it to `player_action.h`, a line to `actionOf`, and a new .cpp to `game/CMakeLists.txt`.
5. **Client**: start it with a line in a right click menu (`client/building/building_menu.cpp`, or `inventory_screen.cpp` for items), or from
   `client/inventory/world_pointer.cpp`. Return the `Task`, and `WorldScene` sends it.
6. Choose its movement in `clipFor` in `client/player/animation.cpp`, or he just stands there, and particles in `client/world/effects.cpp`.

Don't put rules in the client, and don't change the world there. Don't add an `if` for your kind to `player_tasks.cpp`, unless no function of `PlayerAction` fits.
Add what was decided about it to `docs/design.md`.

To try: near and far away, without the tool, with full hands, stopping halfway by walking, and two players with the same target.
