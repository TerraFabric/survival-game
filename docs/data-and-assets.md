# Data files and assets

## Data files: `assets/data`

One object for each entry, and its name is the id: small letters and `_`. The game checks everything at the start, and names the file, line and entry
of a mistake. A name that it doesn't know is also a mistake. Every player in a network game needs the same files.

**items.json** is being filled again since 2026-12-28, one item at a time. The old items are in git, before that day. Their models and pictures are still there.
- Needed: `name`, `category`, `weight` (kg), `size` (`small`, `medium`, `large`, `bulky`), `sprite`. It also needs a model with its id, see below. Without one, it is a pink cube.
- `sprite`: its 16 x 16 picture in the interface, by the name in `assets/ui/notebook.json`, such as `item_axe`. Until there is one, a question mark shows.
- `inHands`: for bulky ones, how many fill both hands. `seconds`: to take it, or else it depends on the size.
- `uses`: what it can do as a tool, such as `"cutting wood"`. Recipes, buildings and trees ask for these words, and not for an item.
  `"lighting fires"` is known to the code: lighting a lamp uses up one of such an item.
- `slow`: chopping, crafting and building take this many times as long with it, such as 2 for a stone axe.
- `durability`: how many times it can be used as a tool before it breaks and is gone. Each hit on a tree, thing made, building built or taken apart is one.
  Such items don't stack. Without it, it never breaks.
- `sharpness`: for a blade with `durability`, how many uses make it completely blunt. Then the work takes twice as long, until someone sharpens it.
  Its condition limits how sharp it can get.
- `head`: the id of the item that is its head, for a tool with a handle. Its `durability` is then only that of the handle. The head has its own `durability` and `sharpness`,
  or never wears out without them. When the handle breaks, the head is left. A recipe that makes the tool from a head keeps how worn that is.
- `repair`: for something with `durability`, the items that can repair it, such as `["duct_tape", "rag"]`. Without it, it can't be repaired.
- `mends`: for such an item: `count` it takes (1 if missing), `gives` (0.25 is a quarter of the condition, the first time), `fails` (the chance, for a beginner), `level` of Maintenance and `experience`.
- `sharpens`: blades can be sharpened with it: `seconds`, and `slips`, the chance that a beginner damages the blade. With `durability`, it wears out too.
- `weapon`: he can fight with it while it is in his hands. `way` is how he moves: `swing`, `chop`, `strike` or `stab`, each with its own clip. `skill` makes him hit harder, `damage` is for a beginner
  with a sharp one, `reach` and `push` are in units, and `seconds` is how long one swing takes. With `durability`, hits wear it out.
- `teaches`: ids of recipes and buildings that you learn by reading it.
- `wear`: `head`, `torso`, `legs`, `feet` or `back`. `holds`: `{ "weight": kg, "largest": size }`.
- `covers`: for clothes, the parts of the body below them, from `body.json`. Such clothes get dirty and bloody. `stops`: the chance from 0 to 1 that they stop each kind of wound there, such as `{ "scratch": 0.4 }`.
- `grip`: where the hand holds it, along x.
- `eat`, `drink` or `read` (for fun, and it stays): `{ "seconds": 3, "lowers": { "thirst": 50 }, "leaves": "empty_bottle" }`. A number below 0 makes that need worse, and `leaves` can be missing.
- `treats`: it helps against wounds: `kind` is `bandage`, `disinfect`, `stitch` or `splint`, with `seconds`, `skill` and `experience`. A bandage also has `minutes`, how long it stays clean.
  `leaves` is the item that is left, for a bandage when it comes off.
- `light`: it gives light, see below. Such items don't stack, because each burns on its own.

**recipes.json** and **buildings.json** share: `name`, `category`, `learn`, `tools`, `skill`, `level`, `experience`, `seconds`, and maybe `accidents`.
- `learn` is `"start"`, or an object with `"level"`, `"reading": true`, or both. A level needs a `skill`. For reading, some item has to have it in its `teaches`.
- `tools` can ask for a use that no item has yet. Then nobody can do it.
- Without `learn`, nobody can make it, such as the brick walls and furniture of the city. It can still be taken apart.
- `level` and `experience` only make sense with a `skill`.
- An id can't be both a recipe and a building.
- Recipes also have `ingredients` and `makes`, such as `{ "plank": 4 }`, and `station`, or none to make it by hand.
  `fasterWith` is a use, such as `"cutting cloth"`: carrying something with it halves the time, unless it is blunt, but it also works without.
- Buildings also have `shape`, and maybe `materials`. They can also have `collider` (width and depth), `vaultable`, `jumpAccidents` (for who jumps over it), `holds`, `station`, `bed` (someone can sleep in it), `sharpens` (as for an item), `washes` (seconds to wash clothes at it) and `light`.

For houses, buildings can also have:
- `opening`: the kind of hole in a wall, such as `"door"` or `"window"`, and `fits`: goes only into a wall with that `opening`, at the same place. `snapToOpening` puts it there.
- `glass`: `at` and `size` of the pane in a window. `glassItem` is the material that is lost when it breaks. It needs two more models, `<id>_glass` and `<id>_broken`. `glassAccidents`: for who breaks it with the body.
  `brokenAccidents`: for who jumps through it after that. `glassOpens`: it opens like a door. Then `<id>_leaf` is the frame that turns, and all three models start at the hinge.
- `strength`: how often zombies have to knock on its door or glass until it breaks. Without it they never can.
- `floor`: players stand on it. `stairs`: up to the next floor, from its front (+z) to its back. `fallAccidents`: for who falls off it.
- `holdsUp`: floors and roofs can lie on it. `overhead`: it goes on top of the walls, one floor above who builds it.
- `blocks`: what is in the way, as boxes with `at` and `size`. Without it, it is one box as large as the `collider` and as high as the `shape`.
- `door`: one more such box, which is only there while the door is closed. Its model is called `<id>_leaf`, and starts at the hinge, on the left.

**map/** is the map that new worlds start with: a file for each square of 64 x 64 units with something on it, such as `-1_0.json`, written like a saved world. Change it with the map editor, in the main menu of a Debug build, and not by hand.
**saved_buildings/** has the buildings that the map editor can copy, each in a file with its name, written like a saved world with its middle at 0, 0. A change to such a file doesn't change the copies on the map.
The first city in map/ was laid out by a program that isn't in the repo, because running it again would undo what was changed in the editor. So the files are the source. What no longer exists in the other data files is left out of the map.

**grounds.json** is what the ground can be made of. The first one is everywhere where the map says nothing else.
- `colors` go from dark to light, `streaks` is how many pixels long one stroke of color is, and `specks` are single pixels. The picture itself is worked out in `shared/ground.cpp`, so it never repeats.
- `mapColor`: its color on the map on M. Without it, it isn't on there.
- `grass`: blades grow on it. `high`: also high grass, in patches. `soft`: a frayed border with other soft ones. Without it, the border is clean, as for a road.

**map_buildings.json** has the kinds of buildings that get their own color on the map on M. The first one fits whose `has` is all in the building: ids of buildings and items, also in its shelves.
So a new building from the editor gets its color by itself. The last kind is for everything else.

**houses.json** has the houses of the first map, which is only used by "Start from" in the editor now. `at` is the corner with the lowest x and z, in whole units. Each storey is drawn with letters, and a tile is 2 x 2 units:
- `-` and `|` are walls, `D` a wall with a door in it, `W` one with a window, `.` a tile of floor, `+` a corner, and a space is nothing, such as above stairs.
- `roof` is `flat` or `pitched`. A pitched one needs a house that is 4 tiles deep.
- `things` are other buildings in it, by `type`: `at` from the corner of the house, `storey` (0 is on the ground), `turns` (quarters), and `inside`, such as `{ "nails": 60 }`.

Leave at least 4 units between two houses, or the game takes them for one when it hides the roof.

**`light`**, of an item or a building:
- `color`, `radius` (units) and `at`: where the light comes from, in the space of the model.
- `minutes`: how long it burns when it is full, in real minutes. A new one is full. Without `minutes` it always burns, such as the furnace.
- `atNight`: it goes on and off by itself with the dark, such as a street lamp. Not together with `minutes`.
- `fuel`: `{ "log": 10 }`, items and the minutes that each adds. Without fuel, an item is gone when it has burned up. `leaves` is the item that stays of a fuel, such as an empty bottle.
- `fire`: how wide its open flames are. They also make sparks and smoke. Leave it out for something behind glass.
- `hangs`: a hand holds it by its top, and not at its `grip`.

**needs.json**: hunger, tiredness, sadness and so on. Each goes from 0 (fine) to 100.
- `sprite`: the 24 x 24 picture of its sign on the screen, also from `notebook.json`.
- `perMinute`: how fast it grows by itself. Below 0, it gets better by itself.
- `when`: what comes on top of that while he is `running`, `heavy` (walks with too much), `working` (hard, such as chopping), `busy`, `idle`, `sleeping`,
  while it is `dark`, while he is `fighting` (during a swing), or in `danger` (a zombie close by is after him). A new situation is code: `Situation` in `shared/needs.h`, and `Server::situationOf`.
- `skill`: a skill that helps against it. At its highest level, the need grows `growing` and shrinks `shrinking` times as fast.
- `levels`: from the mildest to the worst. `from` is where it starts, and below `until` it ends. `walking`, `running`, `carrying`, `working` and `seeing` are the part that is left, so 0.8 is a fifth less.
  `adds` is what it adds to other needs per minute.

- `health` in a level: what it adds to his health per minute, so -3 costs 3. Everyone gets some back by themselves, see `recovery` in `shared/health.cpp`.
- `measures`, instead of `perMinute`: it doesn't grow, but shows his `harm`, `bleeding`, `pain`, `fever` or `nausea`. The last three come from his wounds and sicknesses. `easedBy` is another need that is taken away from it.
- Without any `levels`, the player never sees it, such as `relief` from painkillers.

**body.json**: the parts of the body. `vital` is how much of a wound there also costs his whole health, and `lowers` how much he loses of `walking`, `working` and so on
when that part is ruined, both from 0 to 1. `sprite`, `at` and `size` are its place in the picture of the health window.

**wounds.json**: `harm` (to the part) and `pain` from 0 to 100, `bleeds` (health per minute), `infects` (minutes until dirt gets an open wound infected),
`heals` (minutes, with care), `needs`: `stitches` or `splint`, and `sickens`: the sickness from sicknesses.json that comes with it.

**sicknesses.json**: `from` is what gives it to him: a `bite` (or another wound that `sickens`), the `blood` or `dirt` on his worst piece of clothing, or a need such as `tiredness`.
It starts when that is above `starts` (from 0 to 1), takes `grows` minutes to be at its worst, and `fades` minutes to go away. Without `fades` it never does.
At its worst, it costs `harms` health per minute and gives `fever`, `nausea` and `pain` from 0 to 100. `turnsInto` is the zombie he becomes when he dies with it. The player never sees a name.

**zombies.json**: the kinds of zombies. `speed`, `sees` (how far) and `reach` are in units, and `seconds` is how long one attack takes. `attack` is a list of `accidents`, see below, that its hit can cause.
`wears` has the ids of its clothes. You can take them off its body.

**`accidents`**, of a tree (each hit), plant, recipe or building: a list of `{ "wound": "cut", "chance": 0.01, "parts": ["hand_r", "hand_l"] }`. The chance is from 0 to 1.
Tired or hurt players have more of them, and a high skill level gives fewer. `fallsOn` of a tree has the ones for who stands under it.

Only `tiredness` is known to the code by name. How long a day is, and how fast a night goes by, is in `shared/day.h`.

**plants.json**: what you can pick from again and again. `gives` is what you get, `minutes` how long until it is ripe again, and `ripeModel` and
`pickedModel` are names in `props.glb`.

**trees.json**: `hits` until it falls, `seconds` for each, and `drops`: what it leaves. `experience` is for each `hit` and for when it is `felled`, `alsoTrains` a second skill, up to `belowLevel`. In `fallsOn`, `length` is how far it reaches. Its model in `props.glb` has the same name as its id, and `leafColor` is for the leaves that fly around. Without it, there are none.

**forests.json**: the forests that the map editor can paint. `amounts` is how many of each stand on 10 x 10 units: ids from trees.json and plants.json, `dark_bush` and `stump`.
Only the editor reads it.

**skills.json**: `group` is its column in the skills window. The code only knows `strength`, `perception`, `fitness`, `running` and `nimble` by name.
The experience for each level is the same for all of them: `levelExperience` in `shared/skills.h`.

**professions.json**: `about` is one line, and `skills` has the levels to start with, such as `{ "carpentry": 3 }`. Without it, there is no head start.
`wears` has the ids of the clothes to start with.

**appearance.json**: what a new survivor can choose. `skin` and `hair_color` have a `color`. Each `hair` and `beard` needs a part with its id in `person.py`: `hair_<id>` and `beard_<id>`.
`faint` is for hair so short that the skin shows through. `clothes` are the ones that everyone can start in, besides those of his profession.

The `shape` of a building is a list of boxes: `at` is the middle, `size`, and `color` from 0 to 1. It is not only a picture:
- For a building, it says how high things lie on top of it, and what ground it takes up if there is no `collider`.

So keep the boxes about as large as the model.

## Models: `tools/blender`

New items are made by hand in Blender, each in its own file: `tools/blender/items/<id>.blend` is the source, and `export_item.py` turns it into
`assets/items/<id>.glb`. That file goes before a model with the same id in `items.glb`. Commit both.

Everything else is made by Python scripts that Blender runs without a window. The scripts are the source, and the `.glb` files their result. Commit both.

| Script | Makes | Names of the shapes |
| --- | --- | --- |
| `make_items.py` | `assets/items/items.glb`, the older items | ids in `items.json` |
| `make_buildings.py` | `assets/buildings/buildings.glb` | ids in `buildings.json` |
| `make_props.py` | `assets/props/props.glb` | used by name in `client/world/looks.cpp` |
| `make_survivor.py`, `person.py` | `assets/survivor/survivor.glb` | body, hair and beards, and clothes with the ids of the items. Skin and hair are `plain`, and `person_look.cpp` gives them a color. Also the skeleton and clips |

- `shapes.py` has what they share: the `Shape` class (tubes and boxes), the list of `COLORS`, and saving.
- In Blender z is up and the front is -y. The export turns that into the engine's y up and front +z.
- The clips are Idle, Walk, Run, Run_Tool (with something in the right hand), eight that start with Step_ (slow steps in each direction), Vault and Vault_Window, Slash, the work clips (Craft, Hammer, Gather, Reach_Down, Rummage, Eat, Read, Treat), Carry and Hold_Light (only for the left arm), and Sleep (on his back), the ways to hit (Swing, Strike, Stab, Shove, and Slash for axes), and those that start with Zombie_ (Idle, Walk, Attack, Hit, Fall). Playing one that isn't there throws an error.
- A walking clip is made for one speed, and `animation.cpp` has the same number. The vault clips have the same times as `vault.cpp`. The hits land at the part of the clip that `attackLands` and `zombieAttackLands` say. Change both together, or the feet slide.

## Interface art: `assets/ui`

`notebook.png` has all pictures and handwriting, and `notebook.json` says where each one is. See `assets/ui/README.md`.
The `sprite` of an item is the name of a 16 x 16 picture there.
The older pictures were made outside this repo. New pictures of items are drawn in `tools/blender/add_icons.py`, which adds them at the bottom.

## Other files

Something from elsewhere needs a license that allows it, and that license next to it.
