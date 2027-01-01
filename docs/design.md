# Game design

What is there, what was decided, and what is only an idea. Don't call a suggestion decided.
The design of the older game is on the branch `old-main`, in `docs/design.md`. Which of it still counts here is open, so ask.

## In the game now

- Players walk on one flat map with one wall, alone or on a server. They are boxes, without a model.
- The camera follows from above. The middle mouse button turns and tilts it, a click puts it back, and the wheel zooms.
- W always walks up on the screen, however the camera is turned.

Everything below does not exist in the code yet.

## Decided

**The game**
- Multiplayer survival, seen from above at an angle, with the same pixelated look as the game on `old-main`.
- Dedicated servers: a program of its own. Playing alone works too.
- Later the server chooses the map, and a list of servers shows which map each one plays.

**What it needs**: items, an inventory with containers and a capacity, crafting with those items, skills that get better and change crafting, actions
that take time, building houses, and moods as in Project Zomboid (moodles).

**Taking items**
- A right click on an item in the world opens a menu. The first and only option for now is **Grab**. There is no key to pick things up.
- An item under the mouse gets a bright outline, and a weaker one when it is too far away to take. Its name is not shown.
- Grab on something that can be equipped, such as an axe, puts it into the hand and equips it.
- Grab puts anything else into the first container that has room, and prefers things made for storing, such as a backpack.
- The goal is a window with the containers, as in Project Zomboid.
- Large things, such as a plank, can be carried in the hands too.
- Small loose things always go into a container. Nobody holds 50 nails in the hand.

**How items are stored**
- An item is data in the list of its container, not an entity. Only an item that lies in the world has an entity, which carries that data.

## Suggested, not confirmed

- The player is no container. He has slots, such as hands, back and legs, and the things in them store the rest: a backpack, or trousers with pockets.
  Players start with such trousers, or they couldn't take a single nail.
- What is in a backpack counts only for the backpack's own limit.
- A backpack on the ground gets its own option, "Wear". Grab only stores.
- An option that is not possible is gray and says why, such as "No room".
- All weights, limits and distances.
- One component, `Task`, for everything that takes time: taking, crafting, eating, building. The server checks at the start and again at the end.
- Moods are calculated from needs such as hunger, and not stored.
- An interface of our own in the engine, with boxes and pixelated text. Dear ImGui only for tools.

## Order that was suggested

1. Boxes and text on the screen, in the engine
2. What is under the mouse: a line from the camera into the world
3. The right click menu with Grab, and the server part of it
4. The window with containers. This needs replication that only goes to one player
5. Actions that take time
6. Crafting, then skills
7. Hunger, thirst and moods
8. Building

Zombies can come in at any point. They were next before the inventory moved ahead.

## Open

- Does Grab put a large thing that is no tool into the hands first, or only when no container has room? Suggested: only then.
- What does Grab do with something for the hand when the hand is full? Suggested: it goes into a container.
- Are items, recipes and skills read from files, as on `old-main`, or written in C++ at first?
