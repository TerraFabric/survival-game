# The game

What the game should be is in [design.md](design.md). This page says where things are in the code.

## `shared/`: the rules

Functions about the world that the server uses to decide and the client uses to show. They get a registry, and know nothing about the screen.

| Files | What |
| --- | --- |
| `items` | item types, and the components `Item`, `Container`, `Wearable`, `Durability`, `Carrier`. What fits where, weight, reach |
| `work` | what recipes and buildings share: materials, tools, skill, time |
| `tool_care` | how tools wear out, sharpening and repairing, and the chances that it goes wrong. `Durability` in `items` says how worn they are |
| `crafting`, `building`, `trees`, `skills`, `knowledge` | one system each, with its data file |
| `professions` | what a survivor did before: the skills he starts with. Without a `Profession`, a player only waits, like someone who is dead |
| `storeys` | houses with several floors: what is below someone's feet (`groundUnder`), and what holds up what |
| `plants` | what you can pick from, such as a berry bush, and how it grows back |
| `day` | the hour, darkness, and who sleeps. The server counts the days |
| `lamps` | everything that gives light: the `light` of an item or building, its `Lamp`, fuel, and how bright it is somewhere (`lightAt`) |
| `needs` | hunger, tiredness, mood and so on: the `Condition` of a player, and what eating does. `partLeft` says how much weaker the player is |
| `appearance` | the skin, hair and beard of a player, zombie or body, and the clothes that anyone can start in |
| `health` | the body: `Health` with its `Wound`s and sicknesses, healing, infection, and what treating does. What a wound makes worse comes through `needs` and `partLeft` |
| `clothes` | what clothes do for the body: the wounds they stop, their `Clothing` (dirt and blood), and washing |
| `combat` | the `Attack` of a player who swings a weapon. It is part of `stepPlayer`, so it is predicted. What it hits is only decided on the server |
| `zombies` | the kinds of zombies from `zombies.json`, and the component `Zombie`. Its clothes and things are in its `Belongings`. A dead one keeps it, and is also a `Corpse` with a `Container` |
| `player`, `movement`, `vault`, `path` | walking. `stepPlayer` has to give the same result on server and client |
| `ground`, `grass` | the kinds of ground, the `PaintedGround` of each square, `RoadLine` for each white stroke, what is where and how it looks, and high grass |
| `placing`, `shape`, `components` | putting items down, boxes from data files, the other components |
| `squares` | the squares of the map, and which ones are loaded. See [architecture.md](architecture.md) |
| `commands` | what a player can ask for: `Command`, `Task`, `ItemAction`, `BuildAction` |
| `message`, `world_message` | how it is packed for the network |
| `data_file` | reads `assets/data` and explains mistakes with file and line |

Patterns you will meet:

- A function called `...Problem` returns why something is not possible, as text for the player, or an empty text. Ask it before you call the action.
- An item with a `Transform` lies in the world. Without one, it is inside a `Container`. Clothes and bags are items and containers at once.
- A height is always `position.y`. Floors are `storeyHeight` apart. Never put something at 0 because it "lies on the ground": ask `groundUnder` or `surfaceUnder`.
- `usable` is the list of items that a player can use from where they are, see `usableItems`.
- `ItemId`, `BuildingId`, `SkillId`, `WoundId` and the like are places in a list. They change when the file changes, so save the text `id` and not the number.

## `server/`

- `server` has the players and the messages, and moves the world each tick.
- `player_tasks` is a component on each player: what they do now and what comes next. It also wears out the tools of each action that is done. `actions/` has the rules, with a class for each kind of `Task`.
- `grabbing` finds out what a player has to take first, and takes it.
- `falling_trees` lets a felled tree fall before it leaves its logs.
- `accidents` throws the dice when something can go wrong, such as with each hit of an axe. `Server::passBody` lets time pass for a player, and notices when he dies. His body is then an entity with a `Corpse` and a `Container`, and he himself is hidden until he starts again.
- `combat` finds the zombie or window glass that a swing hits, at the moment it lands, with damage, experience and wear. `zombies` is what they see, where they walk, and how they attack and die, and which bodies rise (`riseBodies`). What only the server knows about one, such as who it is after, is in its `ZombieMind`. They use the same `findPath` as players, but with `climbs`: also through windows and closed doors, which they break (`Strength`).
- `world_squares` loads the squares around the players and puts the others away as text. One where nobody has been comes from the map.
- `map` is that map: the files in `assets/data/map`, which the map editor saves. Without them it is the first map, which is code. `houses` is part of that one: it reads the plans in `houses.json` and builds them from the same buildings that players use. `saved_player` keeps a player who left. `saved_world` turns squares and the whole world into text and back, and `Host` decides when.
- `debug_actions` does what the debug window asks for. `Server::receive` only takes it from the player who runs the world.
- `host` lets players in: version, password, at most 8.

Each world has a file named after it in the player's `worlds` folder. See `world_files` and [README.md](../README.md) for the paths.
A new component that belongs to the world has to be written and read in `saved_world.cpp`, or it is lost when
the game closes. What is missing in an older file gets a usual value. A change to the map only shows where nobody has been yet, and one to `firstMorning` only in a new world. There is an `assets/data/map`, so `map.cpp` and `houses.json` only matter for "Start from the first map" in the editor.

## `client/`

| Folder | What |
| --- | --- |
| `scenes/` | `MenuScene` and `WorldScene`, which puts everything else together |
| `world/` | `Looks` gives every entity its model. Effects, grass, moving trees, `zombie_motion` (clips and blood of zombies), `person_look` (the parts, colors and stains of anyone), `lamp_glow` (light, flames and smoke), `Windmill`, `DoorLeaf`, `cutaway` (hides the roof and the floors above our player), `GrassField` (the ground and its grass), and `mouse_ray` for what is under the mouse |
| `player/` | the components of our own player and the camera: `PlayerMovement`, `PlayerLook`, `PlayerCamera` (zooming and turning are in `CameraControl`, which the map editor uses too). `PlayerOutfit` shows what each player wears and holds. Also prediction, automatic walking, other players, animations, the bar above the head |
| `inventory/`, `crafting/`, `building/`, `skills/`, `health/` | the windows, what you see after you died, and placing things in the world. `WorldPointer` handles clicks in the world |
| `map/` | the map on M. `MapPicture` makes it from the files of the map editor, one square after another on a second thread, and draws it with a `Diorama`, `map_buildings` says which color a building has, and `MapScreen` is the window |
| `debug/` | `DebugWindow`: F1 opens it, only in a Debug build and for who plays alone or hosts. A new button needs a kind in `DebugAction` (`shared/commands.h`), a check in `isValid` and a case in `carryOut` (`server/debug_actions.cpp`) |
| `editor/` | the map editor, only in a Debug build. `EditorScene` is its window, camera and mouse, and `map_things` is what it can do with the map, `roads` paints a road along a line of points, `saved_buildings` copies whole buildings through the text of `saved_world`, and `forest` is the forest brush. It has its own world and no server, and uses `WorldSquares` like the server does. Before a change, call `remember` with its place, so it can be undone and is saved |
| `ui/` | what the windows are made of: `Panel`, `Menu` (right click), `SearchField`, `TextEditor`, `Hud` (what is always on the screen: the button column and the signs of needs), `style` (colors and paper), `art` (pictures and fonts) |
| `settings/` | options and keys |
| `network/` | `Connection`, and the player ID |

- `Looks::add` runs every frame and gives a model to everything that has none. The rules only say "this is a fence".
- Windows are updated from front to back in `WorldScene::updateInterface`. Each gets `covered`: is another window in front of it at the mouse?
- While someone types, `WorldScene::typingIn` finds the field, and everything else gets input without the keyboard.
- The interface looks like a survivor's notebook: small, dense, handwritten, on torn paper. Use the colors and functions of `ui/style.h`.

## The player ID

The game keeps a random ID in the user folder. It lets a player get their things back from a host. Anyone who has it can join as that player.
Never log it, show it, send it to other clients or commit it. The file of a world has the IDs of everyone who played in it, so the same goes for that file.
