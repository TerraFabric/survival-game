# Game design

What is there, what was decided, and what is only an idea. Don't call a suggestion decided.
The design of the older game is on the branch `old-main`, in `docs/design.md`. Which of it still counts here is open, so ask.

## In the game now

**Walking and looking**
- Players walk on one flat map with one wall, alone or on a server. They are boxes, without a model.
- The camera follows from above. The middle mouse button turns and tilts it, a click puts it back, and the wheel zooms.
- W always walks up on the screen, however the camera is turned.
- He looks where he walks. While the right mouse button is held he looks towards the mouse: then he walks slowly, 2.5 units per second, in any direction, and can't run. A pale box is his face, until there is a real model.
- With the mouse near an edge of the window, the camera then goes up to 9 units that way, to see what is further ahead.
- On an item, furniture or a blueprint, and while he places something, the right button opens a menu or cancels instead. On a building only a short click opens one.
- Where a wall or something else hides his own player, his shape shows in a pale blue, with what he holds. Other players stay hidden.

**Running and breath**
- He runs while Shift is held. That costs breath, and walking or standing gives it back, standing faster.
- Without any breath he only walks, until he has enough of it again.
- A load in his hands costs more breath, the heavier the more. With more than half of what he can carry he only walks, and says "Too heavy to run". A tool is no load.
- What he can carry depends on his strength and on hunger, so a stronger player can run with a log, and a hungry one sooner can't.
- A small paper at the lower right edge, like the one for hunger, shows when less than half of his breath is left, in three levels.

**Items and containers**
- There are axes, a stone hammer, a backpack, jeans, nails and materials such as logs, sticks and stones. A crate, a wardrobe and a workbench stand there to try containers.
- A player is no container. He has hands and wears things, and some of those hold items: a backpack, or trousers with pockets. So does furniture.
- Everyone starts with jeans, or he couldn't take a single nail. A container is full by weight.
- The hands hold a tool that he uses, or something bulky that he carries. Small things such as nails never go into the hands.
- Bulky things, such as planks, only go into the hands, never into a container.
- Nobody sees what is in a container before he opens it and is near.

**Taking and using**
- An item or furniture under the mouse gets a bright outline, and a weaker one when it is too far away to take. Its name is not shown.
- A right click opens a menu, in the world and in the inventory: Grab, Wear, Open, Equip, Stow, Drop, Take off. What isn't possible is pale and says why. There is no key to pick things up. A row that is too long ends with "..." and rolls by while the mouse is on it.
- A left click on furniture: he walks there, and the inventory opens with what is inside. A right click opens a menu with Open, which does the same.
- Grab puts a tool or something bulky into the free hands, and anything else into the first container with room, the backpack before the pockets.
- Grab on something bulky with a tool in the hands stows the tool first. If it fits nowhere, Grab is pale.
- Equip frees the hands first: a tool is stowed, and a load goes to the ground.
- Wear puts what he wore there before on the ground, with everything that is inside. Take off does the same without something new.
- What he drops lands around his feet, a bit spread out.

**Crafting**
- The menu of an item lists what can be made with it as a material. What isn't possible is pale and says what is missing.
- Some recipes are made by hand. Others need a station that he is near, such as the workbench. Its own menu lists them too, and he walks there.
- He can use what he has, and what is in the furniture and bags around him or lies there. He doesn't have to open them.
  First what he has is used up, then what is in furniture, then in bags, then what lies there.
  If he has to walk first, only what he takes along and the material that he goes to count.
- A recipe can need a tool for a use, such as cutting wood, so any axe is fine. He takes it into his hands by himself. It isn't used up.
- Nothing is used up before the time is over.
- What he made goes to the same places as with Grab, and to the ground at his feet if it has no room.
- C, or the round button next to the one of the inventory, opens a notebook with all recipes. The left page is the list, with what he can make first. The right page has the materials of the chosen one with a picture and how many he has. Below them are the place, the tool and the level as a note. What is missing is red,
  and the mouse on another one shows that one. Tabs choose all recipes, those by hand, or those of one station.
- So far: a log becomes 4 planks (5 s), and a stick, a stone and a rope become a stone axe (6 s). At the workbench, a plank and 10 nails become a nailed club (8 s), with carpentry 1.

**Building**
- So far there are a wooden wall, a fence, which needs no level, a window and a door. What comes next is in [building.md](building.md).
- The notebook of the recipes has two tabs above it, Crafting and Building. PLACE closes it, and a preview follows the mouse.
- The preview is green where it can stand. Where it can't it is red, with the reason. A click places a blueprint, and the preview stays for the next one until a right click or Esc.
- R turns it by 45 degrees. It moves freely, and snaps while Alt is held: to the end of a wall close by, to two ends if there is a gap between them, or else to a grid.
  In a gap the wall gets as long as the gap. On a diagonal it is longer, so there too it reaches from one crossing of the grid to the next. Two small papers at the lower edge show both keys, and the magnet is bright while it snaps.
- A blueprint is pale blue, costs nothing and blocks nobody, and everyone sees it. A right click opens a menu to build or cancel it, which anyone can do.
- Nothing is stored in a blueprint. Players lay the materials around it, and the mouse on it shows how much is there, such as "Plank 4 / 6".
  What he has in his hands and containers counts, and what lies on the ground near the blueprint, but not what is in a crate. His own is used up first.
- A left click on it: he walks there and builds. If something is missing, he says what, such as "I need Plank x2". Nothing is used up before the time is over.
- The tool, a hammer for the wall, only has to be with him, also in his backpack. So his hands can hold planks. It isn't used up.
- Only the one who builds needs the level, and he gets the experience.
- A window or a door goes into a wall that is already built, in its middle, and there can be one in each wall. The preview sticks to the wall under the mouse, so R and Alt do nothing. The wall stays whole until it is built.
  A window has no glass yet. One can see through it, but nobody gets through.
- A door is closed when it is new. A left click on it opens or closes it, and from further away he walks there first. E does it with the nearest one, also while he walks.
  While it is closed nobody gets through or sees through. While someone or furniture stands in it, it doesn't close. It has no lock yet.
- With the walking keys a closed door stops him. Only when he walks somewhere by himself, after an order, he opens the doors on his way. They stay open: a door closes only when someone closes it.
- While he is in a closed room, its walls on the side of the camera are low, 0.5 units, so he sees all of it. Of a door the opening is left with the lower part of the door in it, and of a window nothing. It is only in his own picture: the wall still blocks the way, and its shadow stays whole. From outside a house is whole.
- A room is closed when walls stand all around it, with doors and windows. It can reach up to 30 units away from him.
- Everything that was built can be taken apart: a short right click on it, and Take apart. Who holds the button looks around instead. A window or a door comes out first, and then the wall.
  It needs the same tool as building, but no level, and gives no experience. He only gets a part of the materials back. Nothing happens before the time is over. Anyone can do it, also to what others built.
- Until there are real houses, one with two rooms stands at the start.
- A built wall blocks the way for everyone. Who stands in its place is pushed out.
- The ends of two walls may overlap, but nothing else may be in the way, such as furniture or the middle of another wall. What lies on the ground doesn't matter.

**Moving furniture**
- He can take a crate, a wardrobe or a workbench to another place, such as out of a house into his own: Pick up in its menu. His hands get free first, and are full while he carries it. It needs no tool and no level. A well stays where it is.
- It never becomes an item, so he can't drop it, only put it down. Nobody can open or use it while someone carries it.
- Everything inside comes along and counts with its weight. So it is better to empty it first. With an effort he can carry up to twice what he carries easily. That is slower and costs breath while he walks, the heavier the more. Without any breath he only creeps, and he has to stand still to get it back. He never drops it. This is only for furniture, not for planks and logs.
- Anything can be pushed, however heavy, and that costs no breath: Push in the same menu. He walks to the closest side and takes hold of it. Then it moves over the ground with him, also sideways and when he pulls it, and keeps its angle. It stops at walls and furniture, so it has to fit through a door.
  He is at most half as fast, and slower with more weight. R turns it by 45 degrees if there is room, and E lets go. So does any other order, such as grabbing something.
  What he pushes doesn't block his own view.
- While he carries it, a sign shows R: then a preview follows the mouse, as for a blueprint. R turns it, and Alt snaps it to a grid that is fine enough to stand at a wall. A click: he walks there and puts it down. A right click or Esc ends the preview, and he still carries it.
- If he leaves the game, it stays where he was.

**What he sees**
- He sees what is in front of his face, and nothing behind him, however near. He himself is never dark. The rest of the world stays in the picture, but darker. So he can't watch his back and the way ahead at the same time.
- Walls and everything as tall as him hide what is behind them, such as a wardrobe. He sees over a fence and furniture, and through windows, open doors and the well.
- Other players disappear where he can't see them, with what they hold, and fade in and out in 0.15 s. Who looks out behind a wall with a part of himself is seen. Zombies will follow the same rule.
- It is only in his own picture. A changed game could still show where everyone is.

**Skills**
- He gets better at something by doing it, from level 0 to 10, and slowly. Only he knows his own levels.
- A skill is added when the game has a use for it. So far there are four.
- For skills of the body, such as strength, fitness and perception, level 5 is normal. Below it is a weakness, and above it an advantage. Skills of a profession or an action, such as carpentry, start at 0. All go up to 10.
- Carpentry: making planks and the nailed club, and building, give experience.
- Strength: how many bulky things he can carry. It grows when he walks with a heavy load, and a little when he runs. The paper of the hands shows how much he has and can carry.
- Fitness: how long he can run. It grows when he runs.
- Perception: how far to the sides he sees. It grows when he walks, and faster while he looks around with the right mouse button. Not when he runs.
- A higher level of carpentry makes the work faster. Some recipes need a level, and are pale without it: "needs Carpentry 1". The notebook shows it too.
- A new level is a short text above him, or at the lower edge of the window if a paper is there.
- K, or the third round button, opens a paper with his skills: one box for each level, and the next one fills up while he gets better.
- Nothing is saved yet, so he loses his skills when he leaves.

**Hunger, thirst and sadness**
- Hunger and thirst grow with time, thirst faster. Each has four levels, such as peckish, hungry, very hungry and starving.
- A small paper at the lower right edge shows each one that he should do something about. The worse it is, the redder it is and the more marks it has, and it shakes for a moment when it gets worse. The mouse on it shows its name and what helps. There are no numbers.
- Eat and Drink are in the menu of a right click, and take time. It works with what he has, what is in a container near him, and what lies on the ground.
- Chips can be eaten right away, but make him thirsty. Canned beans have to be opened first, and that needs a can opener in his hands, which is not used up.
- An empty bottle stays, and he fills it at a well. A left click on the well shows what he can do there.
- He can also drink straight from a well or any other water source, until he isn't thirsty at all.
- Being hungry makes him carry less in his hands, and later also work and walk slower. Being thirsty makes him work slower, and later also walk slower. One bulky thing, such as a log, he can always carry.
- Being hungry or thirsty makes him sad, and being sad makes him work slower. Sadness goes away by itself when he is fine, and food helps, chips more than beans.
- He can't die of hunger or thirst yet, because there is no health.

**Actions take time**
- They are a queue, as in Project Zomboid. He walks there by himself. A walking key stops everything, and a new order replaces the old ones.
- A bar above him shows the progress of the current action, not of the whole queue, with a general text such as "Grabbing".
- What went wrong is a short text above him, such as "No room". Only he sees it.

**The inventory**
- Tab or the round button at the bottom left opens it. He can walk while it is open.
- It is loose papers with tape, and each place has a paper of its own: a lined page for the backpack, crumpled paper for trousers, cardboard for the hands. The menu is a yellow note,
  and a red pencil goes around what the mouse is on. New windows should follow this look.
- Items can be dragged between all papers, and to and from the world.
- The inventory and the recipes can be open at the same time. Each paper can be moved and resized on its own, so everyone arranges them as he likes, and the game remembers it.
- A magnifying glass next to the title searches in each container and in the recipes. He writes in the place of the title. A recipe is also found by what it needs.
- The sheet on the left is shared by the ground and all containers around him. Tabs at its edge choose one, and the chosen tab is yellow.
- A right click on a tab opens the menu of that thing at its place in the world. So he can put on a backpack without looking for it between many items.

## Chosen while building, not confirmed

Nobody has decided these, they were needed to go on. Change them if they don't feel right. The numbers are in the code, in kg, units and seconds.

| What | Now |
| --- | --- |
| The most that he carries in his hands | 29 kg at strength 5, where everyone starts: 8 planks or 2 logs. Each level is 3 kg, about a plank: 14 kg at level 0, 44 kg at level 10 |
| Strength grows | from half of what he can carry. Walking one unit with as much as he can carry gives 0.125, so from level 5 to 6 takes long, 5500 experience. Running one unit gives 0.02 |
| Walking and running | 4 and 6.5 units per second |
| Breath | lasts for 45 s of running at fitness 5, where everyone starts. Each level is 3 s: 30 s at level 0, 60 s at level 10. All of it comes back in 30 s of standing or 60 s of walking. Without any he can run again from 30 % |
| Running with a load | up to half of what he can carry, and there it costs twice the breath. So a log stops him below strength 5, and there he runs about 22 s with it |
| Fitness grows | 0.15 for running one unit, so from level 5 to 6 takes about an hour and a half of running |
| What he sees | at perception 5: 160 degrees in front of him, and the rest is 80 % as bright. At level 0: 130 degrees, 75 %. At level 10: 190 degrees, 85 %. It gets dark over the last 35 degrees at each side, or the picture would flicker when he turns. |
| Perception grows | 0.1 for walking one unit, and 0.3 while he looks around. So from level 5 to 6 takes about four hours of walking, or two of looking around |
| Hunger and thirst | 1.5 and 2.5 per minute, as on `old-main`. The levels start at 30, 50, 75 and 95 of 100, so the first sign comes after 20 minutes for hunger and 12 for thirst |
| Food and drinks | chips: hunger 15 better, thirst 10 worse, 4 s. Beans: hunger 40 better, 5 s. Water: thirst 50 better, 3 s. All as on `old-main`. Out of the backpack it takes 1.5 s more |
| Opening a can, filling a bottle | 3 s each |
| Drinking from a well | 5 s, and all thirst is gone |
| Hungry, very hungry, starving | carries 90, 75, 60 %. Works at 100, 85, 70 %, and walks at 85 % only when starving |
| Thirsty, very thirsty, parched | works at 90, 80, 65 %, walks at 100, 90, 80 %, and carries 80 % only when parched |
| Sadness | 3, 4 or 6 more per minute for each of hunger and thirst, and 2 less by itself. Levels at 25, 50 and 80: works at 95, 85, 70 %. Chips take 12 away, beans 5 |
| Placing a blueprint | up to 12 units away from him, also to cancel it. 100 for each player at most |
| A wall | 2 units long, 2.5 high, 6 planks and 12 nails, 10 s, carpentry 1, 30 experience. In a gap at least 0.5 units, for the same materials |
| A fence | 4 units long, 1.1 high, 4 planks and 8 nails, 6 s, 20 experience. On a diagonal 5.66 units, for 4 planks and 9 nails |
| A window | 1 unit wide and high, 1 above the ground, in a wall of at least 1.6 units. 2 planks and 4 nails, 5 s, carpentry 1, 15 experience |
| A door | 1.3 units wide and 2 high, in a wall of at least 1.6 units. 3 planks and 6 nails, 6 s, carpentry 1, 20 experience |
| A wall on a diagonal | 2.83 units long, for 10 % more materials: 7 planks and 13 nails. What counts is the length, so a short one in a gap costs as much as a straight one |
| Taking apart | half the time of building. Of a fence and a door 75 % comes back, of a wall and a window 50 %, rounded down. It lies where the wall was, or at his feet if only a window or a door is gone |
| A short right click on a building | up to 0.25 s |
| Materials around a blueprint | on the ground, up to 3 units from its middle |
| Snapping | an end catches from 1 unit away, and the grid has lines every 2 units. In a gap he has to turn the wall at least roughly that way, by less than 30 degrees |
| Crate, wardrobe, workbench | hold 40, 60, 20 kg. Weigh 12, 35, 25 kg when they are empty, and picking them up takes 2, 4, 3 s. Putting down takes 1 s |
| More than he can carry | twice as much makes him half as fast, and 40 % of the speed is always left. That counts for pushing, and for a log when he is weak |
| Carrying furniture with an effort | up to twice what he can carry. A full breath lasts 45 s just above what is easy and 15 s at twice as much, at fitness 5. Without breath, 30 % of the speed is left |
| Pushing | half the speed, and with more than he can carry even less: a full wardrobe moves at 0.8 units per second |
| Grid for furniture | 0.5 units |
| Reach | 1.5 for items, 2 for furniture, blueprints and doors |
| Opening a door | at once, and it turns in 0.25 s. When he walks by himself he asks for it from 1.5 units away |
| Grab, stow, equip | 0.5 s, and 1.5 s for something out of the backpack on his back |
| Wear and take off, drop | 1.5 s, 0.3 s |
| Dropped things | join a pile of the same type close by, bulky ones up to 8. Tools and things with a container stay apart |
| Dragging | moves the whole pile, or as many as fit |
| Arranging papers | the tape moves a paper, and so does any free part of it. One end of the tape comes off under the mouse, and further while the paper moves. The lower right corner resizes it, in whole rows. A right click on the tape or the corner puts it back. A click brings it to the front |
| Searching | the letters can be anywhere in the name, large or small. Enter or a click elsewhere ends writing, Esc or the cross ends the search. It is forgotten when its paper closes or another tab is chosen. He can't walk with WASD while he writes |
| Experience for the next level | 300, 600, 1200, 2100, 3500, 5500, 8000, 11000, 14000, 17100. All together that is as much as on `old-main`, which had 7 levels. A log into planks gives 25, a nailed club 40 |
| Faster with a level | the same step for each level, up to half the time at level 10 |
| Tabs | at most 10: the ground, furniture, backpacks, then trousers. The inventory always opens on the ground |

## Decided, not built yet

- Multiplayer survival, seen from above at an angle, with the same pixelated look as the game on `old-main`.
- Dedicated servers: a program of its own. Playing alone works too.
- Later the server chooses the map, and a list of servers shows which map each one plays.
- Building walls, doors and furniture, with blueprints that use the materials around them. What is decided and what isn't is in [building.md](building.md).
- Nobody starts with tools or materials. Everything is found as loot, or made out of it, as in Project Zomboid. What lies at the start now is only for trying things.
- Strength will also grow in other ways, as in Project Zomboid, each one when its system exists: cutting trees, hitting zombies, and exercises. Exercises come after hunger and tiredness, so that they cost something. Food and tiredness may change how fast it grows.
- Containers in more things, such as fridges, and cars with several.

## Suggested, not confirmed

- Dear ImGui only for tools.

## Order that was suggested

1. Building

Zombies can come in at any point.

