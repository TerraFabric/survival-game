# Architecture

There are two parts, built with CMake:

- `engine/` is a static library. It opens the window, draws, plays animations, reads files and sends bytes. It knows nothing about this game.
- `game/` builds `game.exe` on Windows and `game` on Linux. It uses the engine as an API: only the headers in `engine/include/engine`.

```
engine/include/engine/   the API          game/src/shared/   the rules, used by server and client
engine/src/              how it works     game/src/server/   runs the world
engine/shaders/          for the GPU      game/src/client/   the screen, keyboard and mouse
assets/data/             items and so on  tools/blender/     the sources of the models
assets/                  models, pictures docs/              these pages, and design.md
```

`game/src/main.cpp` loads the settings and data files, opens the window and starts a `MenuScene` or a `WorldScene`. The menu of a Debug build can also open an `EditorScene`, the map editor.

## Entities and components

We use EnTT. An entity is only a number in an `entt::registry`, and a component is a struct that you put on it.
There are three places for logic. Choose the first one that fits:

| Kind | For | Example |
| --- | --- | --- |
| A function that goes over all entities with a component (a system) | what exists in large numbers, what the server sends, and what server and client both calculate. The normal choice | `animate`, `moveTrees`, `stepPlayer` |
| A `Behavior`: a class with its own `update`, on one entity | one special thing, only on the client: something you see or hear, the players, the camera | `Windmill`, `PlayerMovement`, `PlayerLook`, `PlayerOutfit`, `PlayerCamera` |
| A `PlayerAction`: a class with the rules of one action | what a player does that takes time, on the server | `ChopAction` |

There are hundreds of zombies, so they are plain data with systems, and not behaviors: `moveZombies` on the server and `animateZombies` on the client.

## Server and client

There are always two registries, also when you play alone:

```
client registry (WorldScene)                     server registry (Server)
  a copy, plus what is only for the screen         the real world
        |                                                ^
        |  Commands, Item, Task, Build, ... ------------>  | checked first
        |  <--------------  World, Moves, Skills, Say, Arrived
```

- `MessageKind` in `shared/message.h` has all messages, and says who sends each.
- `Host` runs a `Server` inside the game of the player who hosts or plays alone. `Connection` hides from the client whether the server is
  in the same program or on another computer.
- `Server::tick` runs 20 times per second (`tickSeconds`).
- An entity has **different numbers** in the two registries. On the client, `ServerId` says which one it is on the server. `WorldScene::send`
  translates before sending, and `WorldCopy::find` translates back.
- **World** has what is new, different or gone around a player, and is made when `Server::changed` is true. So set `changed` when you change something other than where players are.
- **Moves** has the position and current `Task` of each player, and where each living zombie is and what it does, every tick. Only of those that the receiver knows. It may get lost.
- **Skills** has a player's own profession, skills, known recipes, needs and health, only for that player.

### Squares

The map is 20 x 20 km (`mapSize`), cut into squares of 64 x 64 units: `shared/squares.h`. Only the ones around the players are in the registry of the server.
The others are text in `WorldSquares`, and when one is loaded again, it makes up for the time that passed.
- A thing belongs to the square where its `Transform` is, and what is inside of it goes along.
- **Never expect that all of the world is there.** What walks or falls has to wait at the edge: ask `isAllLoadedAround`.
- Look for things around a place with `thingsNear` (`engine/physics/near.h`), and not by going over everything. A town has thousands of walls.
- Far from the middle, a float has steps of a millimeter. So calculate with the difference of two places, not with large numbers.

### Walking

The own player moves at once, before the server answers (prediction): `PlayerMovement` makes a `Command` from the keys, `Prediction` runs `stepPlayer` with it, and the server runs the same function with
the same `Command`. If the server ends up elsewhere, it is right, and the client replays the commands after that.
So `stepPlayer` and all it calls must depend only on the state and the command. No clock, no random numbers, no client data.

Other players are drawn a tenth of a second in the past, between two moments that we know (`other_players.cpp`).

### Things that take time

1. The client sends a `Task` or an `ItemAction`. The server checks it, and gives it to the `PlayerTasks` component of that player, which has the waiting list.
2. `PlayerTasks::startTask` asks the `PlayerAction` if it is possible. `nextStep` finds out what to do first: walk there, grab something, or do the work.
3. The `Task` component on the player says what happens now. It is sent to everyone, for the bar above the head and the animation.
4. The client does the walking itself (`AutoWalk`), and the server waits for it.
5. `continueTask` runs every tick and asks again if it is still possible. At the end, `finish` changes the world.
6. `PlayerTasks` sends nothing itself. It collects `News`, such as a text for the player, and `Server::tellNews` makes messages of it.

## One frame on the client

`Application::run` handles events, calls `Scene::update`, `Scene::render`, and then `Renderer::present`. In `WorldScene::update`:

1. `Connection::update` runs the server if it is ours, and the messages are read.
2. `Looks::add` gives a model to everything new.
3. `updateBehaviors`: our player looks and moves, and after that the camera follows. Special things such as the windmill move too.
4. `updateInterface` handles the windows from front to back, and the mouse in the world.
5. The systems for all players, trees, animations and particles.

## Which versions can play together

`cmake/version.cmake` makes a code from `game/src/shared`, `game/src/server` and `engine/include`, and the data files are added at the start.
A host only lets in games with the same code, so nobody has to handle old messages. Only `MessageKind::Hello` must stay as it is.
