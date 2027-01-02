# Building: the plan

**Steps 1 to 8 are built**, see [design.md](design.md#in-the-game-now). The first part here is decided by the owner, the rest is how it could work.
When a step is built, its rules move to [design.md](design.md). When all are, this page goes away.

## Decided

- Building starts with a **blueprint**. Nothing is stored in it: players lay the materials around it, and building uses what is close by.
- Everything can be placed **freely**, walls too. While he holds **Alt**, it snaps.
- A wall snaps to the **end of a wall** close by, built or still a blueprint. If there is none, it snaps to a **grid**.
- If the end of a second wall is not further than one wall from there, the new one snaps to **both**: it gets as long as the gap and turns with it. So every room can be closed.
- Everything can be turned in **8 directions**: along both sides of the world, and the diagonals between them.
- While he places something, an **icon** shows that Alt snaps, and if it does right now.
- What he can build is in the notebook of the recipes (C), behind a **tab at the top** next to Crafting.
- Each piece says which **tools** it needs, one or several. The player has to have them with him.
- On a **diagonal** a wall is longer, to fit the grid, and costs 10 % more materials.
- **Doors and windows** are placed on a wall that is already built, in its middle, and there can be one in each wall. The preview sticks to the wall under the mouse. The opening comes with them, so there is no wall with a doorway to choose.
  Nobody gets through a window.
- Nobody starts with tools or materials. Everything is found as loot, or made out of it, as in Project Zomboid. While we develop, things can lie at the start.
- Everything that was built can be **taken apart**. Each piece says itself how much of the materials comes back.

## How it would play

1. He opens the notebook, chooses Building at the top, and then a piece. The right page shows materials, tools and level, as for a recipe.
2. The notebook closes, and a preview follows the mouse. R turns it to the next of the 8 directions, and it moves freely until he holds Alt.
   A small paper at the edge of the screen has a magnet and "Alt", pale while it is free and bright while it snaps. R is on it too.
   It is green where it can stand and red where it can't, with the reason, such as "Something is in the way".
3. A left click places the blueprint. It costs nothing, and the preview stays for the next one, until a right click or Esc.
4. A blueprint is see-through and blocks nobody. Everyone sees it, and the mouse on it shows how much of each material is there, such as "Plank 4 / 6".
5. A left click on it builds it when nothing is missing: he walks there first. A right click has the same as a row, and Cancel. What isn't possible is pale and says why.
6. Building takes time, with a bar above him. If he stops, the blueprint stays as it was. At the end the piece is there, and the one who built it gets the experience.

**Why this fits our weights:** a wall needs 6 planks, and a weak player carries 4. So he walks twice, or two players walk once.

## Suggested, not confirmed

| What | Suggestion |
| --- | --- |
| Who may use a blueprint | anyone may build and cancel, also if it isn't his own |
| Materials | what he has in his hands and containers, and what lies on the ground up to 3 units from the blueprint. Not what is in a crate |
| Tools | they can be in his backpack. For a piece with several, all have to be with him. They don't go into his hands, so these can hold planks |
| The level | only the one who builds needs it, not who places it or brings materials |
| Someone stands in it | he is pushed out when it is finished |
| Grid | lines every 2 units, and the same for everyone. The first wall of a house goes from one crossing to another, and furniture snaps to half of that |
| The end of a wall | catches the new one from 1 unit away. The direction stays what he chose with R |
| A wall in a gap | at least 0.5 units long, for the same materials as a whole one |
| Walls that touch | the ends of two walls may overlap a bit, or nobody could make a corner without the grid. More than that is "Something is in the way" |
| Taking apart furniture | a container has to be empty first |

## The first pieces

Materials, times and levels are from `old-main`, and what comes back is a first guess. "Level" is carpentry, and the tool is always a hammer so far.

| What | Materials | Time | Level | Experience | Comes back |
| --- | --- | --- | --- | --- | --- |
| Fence, 4 units wide | 4 planks, 8 nails | 6 s | 0 | 20 | 75 % |
| Wall, 2 units wide | 6 planks, 12 nails | 10 s | 1 | 30 | 50 % |
| Window, in a wall | 2 planks, 4 nails | 5 s | 1 | 15 | 50 % |
| Door, in a wall | 3 planks, 6 nails | 6 s | 1 | 20 | 75 % |

A room of 3 x 3 walls with one door is 12 walls and a door: 75 planks, so 19 logs, and 150 nails. Nails can't be made yet, so these numbers may be too high.

## Steps

The game runs after each one.

1. **Placing a blueprint. Built.** The tab, the preview, free and snapped with Alt, the 8 directions, the icon, and a blueprint of a wall that everyone sees. It can be canceled.
2. **Materials. Built.** Seeing what is there and what is missing.
3. **Building the wall. Built.** Tools, time, level and experience, and then a wall that blocks the way. A stone hammer lies at the start.
4. **More pieces. Built.** The fence, the window, and the door, which was only an opening until step 6. A wall needs at least 1.6 units for one of them.
5. **Seeing inside a house. Built**, as in Project Zomboid, in four parts:
   - His own player shows as a shape behind walls and other things. **Built.**
   - Knowing that he is inside of a closed room. Walls stand anywhere, so the game fills the place around him on a fine grid, and if it doesn't run out, he is inside. A door counts as closed. **Built.**
   - The walls of that room that are in the way of the camera are cut off low. From outside, a house stays whole. **Built.**
   - What he can't see gets darker: what is behind him, and behind walls. First it was everything outside of his room. **Built.**
6. **Doors** that open and close, for everyone. **Built.** He opens them by himself only when he walks somewhere on his own. Locks come later.
7. **Taking apart**, in the menu of a right click. **Built.**
8. **Moving furniture**: taking it out of a house and into his own. He carries what is light and pushes what is heavy. **Built.**
9. **Building furniture**, such as a crate and a workbench. Only for someone who is good at it, and expensive: at first everyone moves what is there already.

Not in these steps: floors, roofs and upper floors, zombies that break walls, windows with glass, loot in houses, and saving. Until there is saving, everything that was built is gone when the server stops.

## How it would fit into the code

- A folder `Game/src/building/`, and `buildings.json` with the name, mesh, size, materials, tools, skill, time and what comes back. It works like `Recipes` and the other data files, and its hash is part of the version.
- A `Blueprint` component with its type and length, and a `Building` component with its type. Replication brings both to everyone. Only the building has a `Collider`, on both sides, so walking and `FindPath` go around it without a change.
- Placing and canceling take no time, so each is a message of its own. Building and taking apart are tasks.
- The server checks everything again: is the type real, is he near, is the place free and the length between 0.5 and 2, and at the end of a task also the materials, tools and level. It also needs a limit for blueprints, because they cost nothing and a cheater could send thousands.
- "Can it stand here?" is one function for both sides. The preview asks it in every frame.
- Snapping happens only in his game. What travels is the place, the angle and the length, so the server doesn't need to know about Alt.
- Walls can stand anywhere, so a closed room can't be read from the grid. `RoomClient.cpp` finds it, and roofs can use the same.
- `MeshRenderer::color` makes the preview and the blueprints see-through.
