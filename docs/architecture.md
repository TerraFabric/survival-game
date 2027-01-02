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
| `engine_core` | scenes, network, collision, pathfinding | both |
| `engine` | window, input, pictures, assets, `vox::Ui`, and `engine_core` | only the game |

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

The game is divided by what it is about, such as `player/`, `items/` and `task/`, and not into client, server and shared.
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
    Movement movement;
    std::uint32_t lastInput = 0;
    void Fields(auto& fields) { fields(movement, lastInput); }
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

### What only one player may know

Replication goes to everyone, so a component may only list in `Fields` what everyone may see. `GroundItem` sends its type and count, `Storage` only its type,
and neither sends what is inside. The rest goes to one player with a message of its own:

| Message | Who gets it |
| --- | --- |
| `EquipmentMessage` | each player, what he has himself. Others only see his hands, `HeldItem` |
| `ContainerMessage` | everyone who can reach that container. Nobody has to ask for it |

Both work the same: a system on the server compares the bytes with the last ones it sent, and sends them when they are different.
Before the first message the game doesn't know what is inside, and `FindContainer` returns nullptr, as for a container that is too far away.

### Prediction: our own player doesn't wait

With only replication, our own player would move after the way to the server and back. So the game moves it at once, and corrects it later:

1. A key becomes an `Action`, see `Controls`.
2. `ReadPlayerIntent` turns that into `PlayerIntent`. The direction is already turned by the camera, so the server never needs to know about it.
3. In each tick, `SendInput` makes a numbered `PlayerInput` from it, moves our player with `MovePlayer`, and sends all inputs that are not confirmed.
4. The server puts them into the `InputQueue`, uses them with the same `MovePlayer`, and answers with `PlayerCorrectionMessage`.
5. `CorrectPrediction` starts from that `Movement`, and does the inputs again that the server didn't know yet.

`PlayerIntent` is what we want now: there is one, it changes every frame, and it never leaves the computer.
`PlayerInput` is what we did in one tick: it has a number, waits for the answer, and travels.

`MovePlayer` may only use what both sides know, or our player is pulled back all the time. There are two kinds of that:

- `Movement` changes with every input: his position and his `Breath`. So it is predicted, and travels in every `PlayerCorrectionMessage`.
- `MoveLimits` changes seldom: his speed, his load and how long he can run. Both sides make it with `GetMoveLimits` from his `Equipment`, `Moods` and `Skills`, which the game has already from other messages.

Something new that changes how he moves belongs into one of them. Only movement is predicted. For most other things, waiting for the answer is simpler and not noticeable.

## Items and containers

Three types, all in `items/Item.h` and `items/Equipment.h`:

| Type | What |
| --- | --- |
| `Item` | a type, a count, and a `Container` if it has one, such as a backpack. Only data |
| `Container` | a list of items and the most weight that fits |
| `Equipment` | what is on the body of a player: his hands, and one item for each `WearSlot` |

An item that lies in the world is an entity with a `GroundItem`, and furniture is an entity with a `Storage`. What all items of one type have in common is in
`assets/data/items.json`, read into `ItemTypes`. Items travel with the number of their type, so both sides need the same file. The same is true for
`StorageTypes` from `storages.json`, which has the furniture, for `SkillTypes` from `skills.json`, for `NeedTypes` from `needs.json`, and for `Recipes` from `recipes.json`. All are in `GameData`, and their hashes are part of the version, see `GetFullVersion`.
`ReadDataFile` in `data/DataFile.h` reads such a file: a block for each id.

New furniture is a block in `storages.json` and a model in `assets/storages`. Without `holds` it is no container, such as the well, and then it has to be a `station` or have a `drink`. Furniture with a `drink` is a water source: he can drink there, and as the station "water source" he can also fill bottles. So a new one, such as a sink, needs no code. With a `weight` players can carry it away: `storage/Carry.h` draws the way. It stays the same entity and gets a `CarriedBy`, also while someone pushes it. Then `MovePlayer` moves both of them, with `PushFurniture`, so the prediction knows where the furniture stops. Its `size` has to be there too, because the server doesn't load models.

An `ItemPlace` says where an item is: in the hands, worn, in the container of what he wears, or in one of the world. `FindItem`, `TakeOut` and `PutInto`
in `items/ItemPlaces.h` work with all of them, so a new kind of container needs no new rules. The place also has the type that the player saw there,
so the server notices when someone else was faster.

The game can use the same rules because it has copies: `Equipment` is data of its scene, and `ContainerMessage` fills the container of its copy of the entity.
It uses them only to show what is possible. The server checks again.

## Tasks: what takes time

Everything that a player does with items is a task, and `task/Task.h` draws the way of one. The game has the whole `TaskQueue`. The server only knows the `CurrentTask`,
because what comes next is only a plan, and the player may change it.

- `WalkToTask` is done by the game. It writes into `PlayerIntent` as if someone pressed keys, so prediction and server need nothing new.
  `OpenTask`, which shows what is in furniture or a backpack on the ground, is done by the game too.
- For all others the game sends a `StartTaskMessage`. The server lets the time run, checks everything **at the end**, and answers with a `TaskEndedMessage`. At the start a check
  would be worth little: until the end others can take the item.
- A walking key drops the whole queue.

A new kind of task for the server is a struct in `Task.h`, a place in the lists `Task` and `ServerTask`, an `AllowTask` in `TaskServer.cpp`, a `FinishTask` on the server and a text in `ProgressClient.cpp`.

### Crafting

`CraftTask` only says which recipe. `FindUsableItems` and `FindMissing` in `crafting/Recipes.h` are the rule for both sides: the menu shows with them
what is missing, and the server asks them again before `FinishTask` uses anything up. `OrderCraft` puts what comes before it into the queue: walk, free the hands, take the tool.
A station is furniture whose `StorageType` has a `station`, and a recipe asks for it by that name.

`RecipeBookClient.cpp` is the window with all recipes. It asks the same `FindMissingParts` and calls the same `OrderCraft` as the menu, so it has no rules of its own.
On its right page only what gets used up has a picture and an amount. What only has to be true, such as the station, the tool and the level, is a note below it, see `GetConditions`.

### Skills

A skill is a block in `skills.json`, and a recipe can name one, with the level that it needs and the experience that it gives. `skills/Skills.h` draws the way:
`FinishTask` calls `AddExperience`, and `SendSkills` tells only that player. `TrainByMoving` looks at how far each player really walked or ran, for strength, fitness and perception, and writes `Equipment::maxWeightInHands`. `FindMissing` and `GetSeconds` get the `Skills` too, so both sides agree on what he can make and how long it takes.

What a level changes is written in C++, such as `GetWorkTime` and `GetSecondsOfRunning`. A new effect needs code, but another recipe for a skill only needs the file.
`SkillPaperClient.cpp` shows all skills, so a new block in `skills.json` appears there by itself.

## Needs

Hunger, thirst and sadness are blocks in `needs.json`: how fast each one grows, and its moods, such as "Hungry" from 50. A mood can make him weaker (`carrying`, `working`, `walking`: the part that is left), and let another need grow with `adds`. `needs/Needs.h` draws the way.
The server keeps a number from 0 to 100 for each need of a player. The mood is never stored as a rule of its own, it is calculated from that number with `GetMoodLevel`.
Only this level is sent, only to that player, and only when it changes. So the game can't show the exact number, and nobody can read it out of the messages.
The levels are enough for what moods do: `GetEffects` multiplies all of them, and both sides get the same result. `GetSeconds` and `GetMoveLimits` use it, and `TrainByMoving` for `Equipment::maxWeightInHands`. A new kind of effect needs code, its numbers are in the file.
Food and drinks are items with `eat` or `drink` in `items.json`: how long it takes, which needs it `lowers`, and what it `leaves`, such as an empty bottle. The menu offers it by itself, and `EatTask` is the task for both. Drinking out of a water source is a `DrinkTask`.
Opening a can and filling a bottle are only recipes, with a text of their own for the menu (`order`) and above the player (`doing`).
`NeedSignsClient.cpp` shows a sign for each need, so a new block in `needs.json` appears there by itself.

### Building

What can be built is a block in `buildings.json`. `building/Building.h` draws the way from the preview to the `Blueprint`, which replication brings to everyone.
`FindPlaceProblem` says why something can't be there: the game asks in every frame, and the server when it is placed. Snapping is only in `BuildModeClient.cpp`, because the server just gets a place.
A wall can have any length, so it has no finished model. `GetBuildingMesh` in `BuildingMeshClient.cpp` puts it together from boards, posts and nails, with the `MeshBuilder` of the engine. Each type has a file with its pieces, such as `assets/buildings/wall.glb`, and their names start with its id, such as `wall_post`. All pieces are made in `tools/blender/building_pieces.blend`. After a change there, save it and run `tools/blender/export_building_pieces.py`. Blueprints have no `Collider`, so `FindPlaceProblem` looks for them itself.
`UpdateRoom` in `RoomClient.cpp` finds the room of our player in every frame. `PrepareBuildings` gives its walls in front of the camera a low mesh. The server knows nothing about rooms.
A `BuildTask` ends in `BuildingServer.cpp`: it destroys the `Blueprint` and creates a `Building`. Both sides give that one a `Collider`, or the prediction would walk through it.
A window or a door has no entity of its own when it is built: its blueprint knows the `wall`, and the `Building` of that wall gets an `opening`. An entity has only one `Collider`, so a wall with a door has one child for each side of it and a `ClosedDoor` in the middle while it is closed, see `UpdateColliders`. `IsOpening` tells the two kinds of types apart.
`building/Door.h` draws the way of opening a door. `Building::isOpen` is all that travels. The part that turns is only in the game, see `ShowDoors`. A `WalkToTask` looks for its way through closed doors too, with `PathRequest::canPass`, and asks the server to open them when it gets near.
`GetTypeToTakeApart` says what goes first, the opening or the wall. A `TakeApartTask` has this type with it, so the server notices when someone else was faster.
`FindMissingToBuild` says what is missing, for the menu and for the server, and `GetNeeds` how much a wall of some length costs. Ask these, and not `BuildingType::needs`.

### What he sees

`UpdateSight` in `sight/SightClient.cpp` sends rays from our player to all sides. Each `Collider` of at least 1.8 units stops them, but not in the window of a wall. `Environment::fieldOfView` gets how far each one came, and the shader makes every pixel darker that they don't reach, or that isn't in front of him.
`HideUnseenPlayers` asks the same rays for each other player, and switches off his meshes if none reaches him.
How far to the sides he sees is in `GetSight`, from his perception. The server knows nothing about it, and still sends the places of all players. To stop cheaters it would have to leave out those that a player can't see.

## The interface

`vox::Ui` is data of the scene and empty at the start of each frame. Systems draw boxes, images and text into it, in pixels of its own, and what comes later is in front.
There are no buttons or windows that stay: a function draws something and asks in the same moment if the mouse is on it.

The engine knows nothing about our look. That is in `ui/ArtClient.h`: papers, pictures and handwriting from `assets/ui/notebook.png`, where `notebook.json` says what is where. A text that may be too long for its place is written with `WriteTextInRoom`: it ends with "...", or rolls by.
The middle of a paper continues without a seam where it starts again, and `fade` is how much of its right and lower edge has gaps, so the middle is seen through them. A new paper needs both, or a resized one shows a line.

Parts that several windows have, such as tabs, round buttons and scrolling, are in `ui/WidgetsClient.h`.

The pages of the notebook share `crafting/BookPagesClient.h`: a list on the left, and a title and a button on the right.

A paper that the player can move and resize is a `PaperWindow` in `ui/PaperWindowsClient.h`. Each frame its system calls `ShowPaper` with a name, a usual place and size, and a function that draws it.
`UpdatePaperWindows` draws them all after that, from the back to the front, at the place that the player chose. Only the paper in front gets the mouse, so the function just asks where the mouse is.
If a press on the paper means something, such as the start of a drag, call `ClaimMouse`, or the paper moves with it.
What the player arranged is saved on his computer, in `papers.json` in `%APPDATA%/survival-game`, or in `~/.config/survival-game` on Linux.

A list gets a search with `DrawSearch` and `IsFound` from `ui/SearchClient.h`. What he types comes from `Input::GetTypedText`: letters, as the keyboard and Shift make them. A `Key` is only a place on the keyboard.
While he types, `Controls::typing` is true and an `Action` with a key that makes a letter does nothing. So ask for an `Action`, never for the key, or writing "wood" makes him walk.

The state is in the scene too: `Inventory`, `RecipeBook`, `PaperWindows`, `SkillPaper`, `Searches` and `ItemMenu`. While `IsMouseOnPaper` is true the world and the zoom don't react to the mouse.
For a left click ask `WasClicked`, which leaves the click to the menu while it is open.

What is under the mouse in the world comes from `vox::MouseRay` and `vox::Raycast`. While he places something, `IsPlacing` is true and nothing else in the world is under it.

## Who runs when

**A tick of the server**, in `ServerWorld::Update`, every `tickSeconds`:

1. `server.Update()`: what the players want
2. `scene.Update()`: what happens
3. `replication.Update()`: tell everyone what is different

**A frame of the game**, in the order in which `BuildWorld` in `Main.cpp` adds the parts:

1. The network: the own server if we play alone, the `Client`, and the `ClientReplication`
2. The player: `PreparePlayers`, `ReadPlayerIntent`, `UpdateTasks`, `UpdateLooking`, `SendInput`, `InterpolatePlayer`. The tasks are between the keys and the input, because they also walk
3. The recipe book, the skills and the inventory say which papers they show, and `UpdatePaperWindows` draws them. Then `UpdateSearches`, what he drags, `UpdateBuildMode` and the menu, which are in front of them. Furniture after them: they know if the mouse is on the world
4. `UpdateSight`, after everything that can hide something from him
5. The camera, because it follows where our player is now
6. What is drawn above our player, such as the progress of a task and notices. Before the camera it would shake while he walks. If a paper is there, `MoveOffPapers` puts it at the lower edge of the window

Then the engine draws the scene.

## The picture

The camera is an entity too, and `vox::Environment` says which one is the main one. The world is drawn into a small picture, gets its edge lines and fog,
and is made larger for the window. That gives the pixelated look. `Camera::zoom` makes those pixels larger or smaller.
Colliders are circles and boxes seen from above, with a height. There is no physics engine, because a game seen from above doesn't need one.

`MeshRenderer::color` is multiplied with the colors of a mesh. If its last number is below 1 it is see-through: `DrawSeeThrough` draws these after all others, the furthest one first, and mixes them with what is behind.

`MeshRenderer::shadowMesh` puts another shadow than the mesh would. A wall that is cut off low keeps the shadow of the whole one.

`Environment::fieldOfView` is what someone sees from his place. The shader that adds the edge lines looks up where in the world a pixel is, and makes it darker if he can't see it. So it works for everything that stands there. What has `MeshRenderer::keepsBrightness` stays as it is, such as our own player.

`MeshRenderer::hiddenColor` shows the shape of a thing in one color where something is in front of it. Our own player has one, and what he holds. `DrawHidden` draws these after everything that can hide them, and before the things themselves.

## What takes the time

F1 opens the `DebugMenu`, a window over the game that is drawn with ImGui. Only `DebugMenu.cpp` in the engine knows ImGui. It shows the numbers of the `Profiler`, in milliseconds for each frame.

- Every system is measured by itself, that is why `AddSystem` wants its name. When we play alone, those of the server are below `UpdateNetwork`.
- To look into one of them, put `vox::ProfileScope scope("Find a path");` at the start of a block.
- The graphics card works at the same time as the processor, so it has a list of its own, from `GraphicsTimer`.
- With VSync a frame always lasts as long as the screen needs, and the waiting can show up in "Draw" too. Switch it off in the menu to see how long it really takes.
- A Debug build is many times slower, mostly in loops over many things. Work for every pixel or every place on the ground belongs in a shader.

## Known gaps

- **Replication goes to everyone.** It doesn't leave out what is far away. Don't list anything in `Fields` that a player must not know, see [above](#what-only-one-player-may-know).
- **A player can stay for a while after leaving** when the connection is bad. The goodbye is sent once, and if it is lost, the server waits until ENet gives up. The client has a shorter limit (`EnetConnection.cpp`), the server doesn't yet.
- **Catching up is visible.** When inputs pile up, the server uses two in one tick, and the others see that player move double for a moment. That is on purpose.
- **There is no sound and no saving**, and only one map. Items and furniture are put there by `AddItemsToServer` and `AddStorageToServer`, until there are houses with loot.
- **Tasks were not tried with a slow connection**, only on one computer.
- **Nobody has built it on Linux yet.** It should work there, so don't use anything that only Windows has.
