# Building: the plan

**Nothing here is built yet.** The first part is decided by the owner, the rest is how it could work.
When a step is built, its rules move to [design.md](design.md). When all are, this page goes away.

## Decided

- Building starts with a **blueprint**. Players bring the materials to it, and when all are there, someone builds it.
- Walls stand on a **grid**. Furniture can snap to the grid or be placed freely, and he switches between the two.
- What he can build is in the notebook of the recipes (C), behind a **tab at the top** next to Crafting.
- Each piece says which **tools** it needs, one or several. The player has to have them with him.
- Nobody starts with tools or materials. Everything is found as loot, or made out of it, as in Project Zomboid. While we develop, things can lie at the start.
- Everything that was built can be **taken apart**. Each piece says itself how much of the materials comes back.

## How it would play

1. He opens the notebook, chooses Building at the top, and then a piece. The right page shows materials, tools and level, as for a recipe.
2. The notebook closes, and a preview follows the mouse. R turns it by a quarter. For furniture, a key switches between snapping and free.
   It is green where it can stand and red where it can't, with the reason, such as "Something is in the way".
3. A left click places the blueprint. It costs nothing, and the preview stays for the next one, until a right click or Esc.
4. A blueprint is see-through and blocks nobody. Everyone sees it, and the mouse on it shows what is still missing, such as "planks 4 / 6".
5. A left click on it does the next thing that is possible: he walks there and adds what he has for it, or builds it when nothing is missing.
   A right click has both as rows, and Cancel. What isn't possible is pale and says why.
6. Building takes time, with a bar above him. If he stops, the blueprint stays as it was. At the end the piece is there, and the one who built it gets the experience.

**Why this fits our weights:** a wall needs 6 planks, and a weak player carries 4. So he walks twice, or two players walk once.

## Suggested, not confirmed

| What | Suggestion |
| --- | --- |
| Who may use a blueprint | anyone may add materials, build and cancel, also if it isn't his own |
| Canceling one | all that was added falls to the ground there |
| Materials | adding takes what he has in his hands and containers, and also what lies next to the blueprint |
| Tools | they can be in his backpack. For a piece with several, all have to be with him, and the first one goes into his hands |
| The level | only the one who builds needs it, not who places it or brings materials |
| Someone stands in it | then it can't be finished |
| Grid | lines every 2 units, and quarter turns. Corners always fit, and a closed room is easy to recognize later |
| Taking apart | needs time and the same tools. What comes back is rounded down, and a container has to be empty first |

## The first pieces

Materials, times and levels are from `old-main`, and what comes back is a first guess. "Level" is carpentry, and the tool is always a hammer so far.

| What | Materials | Time | Level | Experience | Comes back |
| --- | --- | --- | --- | --- | --- |
| Fence, 4 units wide | 4 planks, 8 nails | 6 s | 0 | 20 | 75 % |
| Wall, 2 units wide | 6 planks, 12 nails | 10 s | 1 | 30 | 50 % |
| Wall with a doorway | 5 planks, 10 nails | 10 s | 1 | 25 | 50 % |
| Wall with an opening for a window | 6 planks, 12 nails | 12 s | 1 | 30 | 50 % |
| Door | 3 planks, 6 nails | 6 s | 1 | 20 | 75 % |

A room of 3 x 3 walls with one door is 11 walls, a doorway and a door: 74 planks, so 19 logs, and 148 nails. Nails can't be made yet, so these numbers may be too high.

## Steps

The game runs after each one.

1. **Placing a blueprint.** The tab, the preview on the grid, and a blueprint of a wall that everyone sees. It can be canceled.
2. **Materials.** Adding them, and seeing what is missing.
3. **Building the wall.** Tools, time, level and experience, and then a wall that blocks the way. A hammer lies at the start.
4. **More pieces.** The fence, the doorway and the opening for a window. Mostly data and models.
5. **Walls in the way of the camera** are cut off low, or he can't be seen inside his own room.
6. **Doors** that open and close, for everyone. He opens them by himself when he walks somewhere.
7. **Taking apart**, in the menu of a right click.
8. **Furniture**, such as a crate and a workbench, snapped or free.

Not in these steps: floors, roofs and upper floors, zombies that break walls, windows with glass, loot in houses, and saving. Until there is saving, everything that was built is gone when the server stops.

## How it would fit into the code

- A folder `Game/src/building/`, and `buildings.json` with the name, mesh, size, materials, tools, skill, time and what comes back. It works like `Recipes` and the other data files, and its hash is part of the version.
- A `Blueprint` component with its type and the materials that are in it, and a `Building` component with its type. Replication brings both to everyone. Only the building has a `Collider`, on both sides, so walking and `FindPath` go around it without a change.
- Placing and canceling take no time, so each is a message of its own. Adding, building and taking apart are tasks.
- The server checks everything again: is the type real, is he near, is the place on the grid and free, and at the end of a task also the materials, tools and level. It also needs a limit for blueprints, because they cost nothing and a cheater could send thousands.
- "Can it stand here?" is one function for both sides. The preview asks it in every frame.
- A recipe has only one tool now, and it goes into his hands. Here a list of tools has to be found in all that he has with him.
- The engine can't draw anything see-through yet. The preview and the blueprints need a small addition there.
