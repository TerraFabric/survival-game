# Adding a subject

A subject is a part of the game with its own folder, such as `player/`. This page shows the way with the player as the example.
A new one can be much smaller. A zombie needs no keys, no intent and no prediction: the server moves it, and replication shows it.

## Before you start

Answer these. They decide which files you need.

| Question | If yes |
| --- | --- |
| Do others see it? | a component with `name` and `Fields`, and `Register` on both sides |
| Does the player ask for it? | a message from the client, and a check on the server |
| Does it take time? | a task instead of a message of its own, see [architecture](architecture.md#tasks-what-takes-time) |
| May only one player know it? | not in `Fields` of the component, but a message to him, see [architecture](architecture.md#what-only-one-player-may-know) |
| Does it only change how things look? | only a `...Client.cpp` |
| Is it the same on both sides, such as walls? | a `.cpp` without an ending, used by both. See `BuildMap` |
| Could another game use it? | then it is part of the engine |

## 1. The header: what both sides know

`player/Player.h` has the component, the messages, the rules that both sides use, and one function for each side:

```cpp
struct Player
{
    vox::ClientId id = 0;

    static constexpr const char* name = "Player";
    void Fields(auto& fields) { fields(id); }
};

void AddPlayersToServer(ServerWorld& world);
void AddPlayersToClient(vox::Scene& scene); // the scene needs a vox::Client
```

If the way of something is longer than two steps, draw it in a comment at the top, as that file does.

Rules for both sides, such as `MovePlayer`, go into `Player.cpp`.

## 2. The server file: what really happens

`player/PlayerServer.cpp` makes the entity. `vox::Networked` is all it needs to appear in every game:

```cpp
auto entity = scene.CreateEntity();
entity.Add<Player>(id);
entity.Add<vox::Networked>();
```

At the end, `AddPlayersToServer` lists everything: `world.replication.Register<Player>()`, what to do in `OnJoin` and `OnLeave`, which messages it gets, and its systems.

A component that only the server needs, such as `InputQueue`, stays in this file and is not registered.

**Check every message.** Is there such an entity? Is the player near enough? Is it allowed now? Two players can ask for the same thing in the same tick, and only the first may get it.

## 3. The client file: what we see

`player/PlayerClient.cpp` has a system that finds new entities and gives them a mesh:

```cpp
if (entity.Has<vox::MeshRenderer>()) continue; // done
```

`AddPlayersToClient` registers the same component as the server, `scene.Get<vox::ClientReplication>().Register<Player>()`, and adds the systems in the order in which they have to run.

For something that a key does, add an `Action` and its key in `controls/Controls.h`, both at the same place in their list. Ask with `IsDown` or `WasPressed`, never for a `vox::Key`.

## 4. Connect it

| Where | What |
| --- | --- |
| `ServerWorld.cpp`, the constructor | `AddPlayersToServer(*this);` |
| `Main.cpp`, `BuildWorld` | `AddPlayersToClient(scene);` after `AddNetwork`. Think about the order: the camera comes last |
| `GameConfig.h` | a new `gameVersion`, so an old game can't join a new server |

CMake finds new files by itself. The end of the name decides who gets them, see [architecture](architecture.md#two-programs).

## 5. Try it

- Alone: `game`.
- With a server and two games on one computer: `server 7777 127.0.0.1`, and twice `game 127.0.0.1`.
- Does someone who joins later see it too? What happens when a player leaves?
- In Debug as well. It finds mistakes that Release hides.

Does it work, but something in `docs/` is no longer true? Correct it in the same change.
