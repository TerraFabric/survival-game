# Architecture

The engine, `Engine/`, is made for any game, in the way Unity is. The game, `Game/`, is one user of it.
We keep them apart because the engine stays small and clear when it can't lean on the rules of one game.

## Scene, components, systems

| What | How it is written | Example |
| --- | --- | --- |
| A thing in the world | an entity, `scene.CreateEntity()`. It always has a `vox::Transform` | a player, a wall |
| What a thing has | a component: a struct with only data | `Player`, `vox::Collider` |
| What happens all the time | a system: a function `void(vox::Scene&, float seconds)` | `InterpolatePlayer` |
| What a scene has once | scene data: `scene.Add<T>()`, `scene.Get<T>()` | `Controls`, `vox::Client`, `vox::Environment` |
| Something single that hides a complicated thing | a class | `vox::Window`, `vox::Renderer`, `vox::Server` |

**Why not a class for each kind of thing?** A zombie walks like a player but has no keyboard. A barrel has health but doesn't walk. With classes that
inherit from each other there is no good place for the barrel. With components you give it what it needs.

A system goes over everything that has certain components:

```cpp
void ReadPlayerIntent(vox::Scene& scene, float)
{
    for (auto [entity, intent] : scene.Each<PlayerIntent>())
        intent.direction = ReadDirection(scene);
}
```

Good to know:

- `Destroy` and `Remove` are safe inside of `Each`. The loops skip the thing at once, and it is deleted at the end of `Scene::Update`.
- Don't keep a reference to a component. Components move in memory. Keep the `vox::Entity`.
- A component without any data is not in the list that `Each` gives.
- An entity can have a parent. `localPosition` is relative to it, and `GetWorldPosition()` is the place in the world.

**Is it an entity or only data?** What needs a place in the world is an entity. What only stands in a list is data.

## Two programs

`game` has a window. `server` has none, and must run on a computer without a graphics card. So the engine is two libraries from one folder:

| Library | What | Used by |
| --- | --- | --- |
| `engine_core` | scenes, network, collision | both |
| `engine` | window, input, pictures, assets, and `engine_core` | only the game |

A header that is only for the game includes `vox/core/ClientOnly.h`. If the server includes it by mistake, the build stops and says so.
New files in `Engine/src/network` and `Engine/src/physics` go into `engine_core` by themselves. Any other file for it has to be added to `CORE_SOURCES` in `Engine/CMakeLists.txt`.

In the game, the file name decides:

| File | `game` | `server` |
| --- | --- | --- |
| `...Client.cpp` | yes | no |
| `Main.cpp` | yes | no |
| `ServerMain.cpp` | no | yes |
| everything else, also `...Server.cpp` | yes | yes |

The game has the server code too, because playing alone runs a `ServerWorld` inside of it.

## One folder for each subject

The game is divided by what it is about, such as `player/`, `map/` and `camera/`, and not into client, server and shared.
What belongs together changes together, so it should be close together. Each subject adds itself with one function for each side, and that function
reads like an index of the subject. See [adding-a-subject.md](adding-a-subject.md).

What is the same on both sides is written once: `BuildMap` makes the walls for the server and the game, and `AddMapMeshes` adds the looks only in the game.

## The network

The server has the real world, `ServerWorld`. A game has a copy, and asks for changes.

A message is a struct with a `name` and `Fields`. `Fields` lists what travels, and is used to write and to read:

```cpp
struct PlayerCorrectionMessage
{
    static constexpr const char* name = "PlayerCorrectionMessage";
    glm::vec3 position{0};
    std::uint32_t lastInput = 0;
    void Fields(auto& fields) { fields(position, lastInput); }
};
```

Send it with `Client::Send`, `Server::Send` or `Server::SendToAll`, and receive it with `On<T>`.

| How | When |
| --- | --- |
| `vox::Send::Reliable`, the normal one | it has to arrive: something was taken, opened, destroyed |
| `vox::Send::Fast` | it is soon out of date, and the next one makes up for a lost one: inputs, positions |

### Replication: how the copy stays right

The server adds `vox::Networked` to an entity, and then every game has it too, with the same `vox::NetworkId`. Transforms travel by themselves.
Any other component needs a `name` and `Fields`, and `Register<T>()` once on **each side**. After that only changes are sent. Nobody writes messages for it.

The looks never travel. The game sees a new `Player` and gives it a mesh itself, in `PreparePlayers`.

Positions arrive 20 times per second, but the game draws more often. So it shows things a little in the past (`delay` in `Replication.cpp`) and glides between two known places.

### Prediction: our own player doesn't wait

With only replication, our own player would move after the way to the server and back. So the game moves it at once, and corrects it later:

1. A key becomes an `Action`, see `Controls`.
2. `ReadPlayerIntent` turns that into `PlayerIntent`. The direction is already turned by the camera, so the server never needs to know about it.
3. In each tick, `SendInput` makes a numbered `PlayerInput` from it, moves our player with `MovePlayer`, and sends all inputs that are not confirmed.
4. The server puts them into the `InputQueue`, uses them with the same `MovePlayer`, and answers with `PlayerCorrectionMessage`.
5. `CorrectPrediction` starts from that place, and does the inputs again that the server didn't know yet.

`PlayerIntent` is what we want now: there is one, it changes every frame, and it never leaves the computer.
`PlayerInput` is what we did in one tick: it has a number, waits for the answer, and travels.

`MovePlayer` may only use what both sides know, or our player is pulled back all the time. Only movement is predicted. For most other things, waiting for the answer is simpler and not noticeable.

## Who runs when

**A tick of the server**, in `ServerWorld::Update`, every `tickSeconds`:

1. `server.Update()`: what the players want
2. `scene.Update()`: what happens
3. `replication.Update()`: tell everyone what is different

**A frame of the game**, in the order in which `BuildWorld` in `Main.cpp` adds the parts:

1. The network: the own server if we play alone, the `Client`, and the `ClientReplication`
2. The player: `PreparePlayers`, `ReadPlayerIntent`, `SendInput`, `InterpolatePlayer`
3. The camera, last, because it follows where our player is now

Then the engine draws the scene.

## The picture

The camera is an entity too, and `vox::Environment` says which one is the main one. The world is drawn into a small picture, gets its edge lines and fog,
and is made larger for the window. That gives the pixelated look. `Camera::zoom` makes those pixels larger or smaller.
Colliders are circles and boxes seen from above, with a height. There is no physics engine, because a game seen from above doesn't need one.

## Known gaps

- **Everyone gets everything.** Replication has no private components and doesn't leave out what is far away. Don't register anything that a player must not know.
- **A player can stay for a while after leaving** when the connection is bad. The goodbye is sent once, and if it is lost, the server waits until ENet gives up. The client has a shorter limit (`EnetConnection.cpp`), the server doesn't yet.
- **Catching up is visible.** When inputs pile up, the server uses two in one tick, and the others see that player move double for a moment. That is on purpose.
- **There is no text or interface yet**, no sound, no saving, and only one map.
- **Nobody has built it on Linux yet.** It should work there, so don't use anything that only Windows has.
