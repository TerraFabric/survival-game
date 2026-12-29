# Game design

What has been decided about the game, what is wanted later, and what is still open.
This is about the game itself. How the code is organized is in the [README](../README.md).

Last updated: 2026-12-28

## Decided

**The game.** Survival in the style of Project Zomboid: looting, crafting and building. It runs on our own
C++ and OpenGL engine, in 3D with a pixelated look.

**First version.** Multiplayer, played with friends, without guilds.

**Playing together**
- Up to 8 players.
- One player hosts, and the others join with the address of the host.
- The host's game runs the server, and the server decides everything. The others send what they want to do, and get the state of the world back.
- Playing alone uses the same server, on your own computer.
- Someone who leaves takes their things out of the world, and gets them back at the same place when they join again.
  The host saves this too, so it also works after the game was closed.

**The saved world**
- You can have many worlds on your computer, each with a name. Playing alone and hosting show the same list, so friends can join what you built alone.
  The one you played last is chosen, and a new one only needs a name.
- It saves by itself: every two minutes, when you leave the game, and when you close it. There is no button for it.
- A world can be deleted in the menu, after a question. It is gone for good then.
- Everything is in it: what is built, placed and planted, trees, fires, the time of the day, and everyone's things, skills and needs. Only what someone was just doing is not.

**Story.** A virus broke out. It is really a biological weapon that got out of control, and the government hid it.

**Dangers.** Zombies, NPCs, the weather, hunger and mood.

**The cure**
- It can be found only once, and it is hard to find.
- Finding it doesn't end the game.
- Whoever owns it can trade it.

**Items**
- The list of items was emptied on 2026-12-28, and is filled again one by one. So far there are the bottle of water, the empty bottle, which is filled at a well,
  three kinds of canned food, the can opener, chocolate, cereal, chips, beef jerky, crackers, a small, a medium and a large backpack, and clothes: three kinds for the legs, four for the torso, four for the feet and three hats.
  For wood there are the stick, stone, rope, stone axe, axe, hammer, log, plank and nails. Sticks and stones lie in the forest.
  For metal there are scrap metal, the metal plate, the stone hammer and the saw. Scrap lies around the houses and in their crates, and does not come back.
  For wounds there are the rag, dirty rag, bandage, disinfectant, suture kit, splint and painkillers. Rags come from T-shirts, work shirts and jeans, and also make ropes.
  For light there are matches, the torch, the lantern and lamp oil. Matches can only be found for now.
  As weapons there are the knife, club, nailed club and baseball bat, and axes and hammers also work. A club is made from a log, and with 10 nails it becomes a nailed club.
  Bats can only be found for now. With a knife on you, tearing clothes into rags takes half the time.
  There are also uniforms for the police officer, firefighter, military, nurse and chef. For now they only lie in a crate at the start, until there are places such as a police station.
  Clothes differ in their pockets, weight and look. They protect against wounds, see Health, but not against cold or rain yet.
  Until the others are back, a survivor starts with only the clothes of his profession, a backpack, water and crackers. The rest of this file describes how it works with items.
- Worlds from before that don't matter: they lose their items when they are opened.

**Inventory**
- You carry things in your hands and in what you wear: one thing each on the head, torso, legs, feet and back.
  Wearing something where you already wear a piece swaps them. The old one keeps what is in it, and goes into what you carry, or on the ground if it doesn't fit.
- What you wear shows on the character, and so does what you hold: a tool in the right hand, something bulky on the shoulder.
- Items have a weight and a size. A log doesn't fit in a backpack.
- Every item can be placed at an exact spot in the world, turned as you like, on the ground or on top of something built.
  It is decoration and storage at once: anyone in reach can take it.
- A right click on an item in the world opens the same menu as in the inventory: take it, put it somewhere, wear, read, split or place it.
- A stack can be split: one, half, or any number with the mouse wheel. The new stack stays apart until it is joined, or moved to where there already is one.
- Walls, floors, stairs, roofs and fences only react to the mouse while the building window is open. What you can use always does, such as a door, a crate, a bed or a campfire.
- Taking apart is only in the right click menu. A left click opens things, and does nothing on a building that has nothing to open.
  On a door it opens and closes it.
- Above a first weight limit you are slow and can't run. Above a second one you can't take more.
- Strength raises the limits.

**Skills**
- There are 28, in three groups: the body, combat and work. Each goes from level 0 to 7, and progress is very slow.
- These grow and do something now: strength, perception, fitness, running, nimble, woodcutting, carpentry, metallurgy, blacksmithing
  first aid, and for fighting axe, long blunt, short blunt and short blade. The others wait for their system, such as farming.
- You get better at something by doing it, as in Zomboid. There are no points to spend. Strength grows by walking with a heavy load,
  and up to level 3 also by chopping trees. Perception grows by walking, and faster while looking around, but not by running.
- Fitness and running grow by running. With fitness you get out of breath later and catch it sooner, and with running you are faster.
- Nimble grows by walking while you look around with the right mouse button, and makes you faster at that.

**Professions**
- A new survivor first chooses what he did before the virus. There are 15, from lumberjack to unemployed.
- A profession is only a head start: it gives the first levels of some skills and its clothes, and locks nothing. Anyone can wear any uniform.
- On the same page he types his name, which shows above his head for everyone, also when he plays alone. Without one, he is "Player 1" and so on.
  The name belongs to this survivor, so it is saved with him in that world.
- There he also chooses his skin, hair, hair color, beard and first clothes, and sees himself next to it. A uniform is only there for who had that job.
- You choose when you join a world for the first time, and again after you died. Time stands still for you until then.
- Who already played in a world from before there were professions also chooses once, and keeps the levels that are higher.

**Doing things**
- Every action first grabs what it needs, one thing after the other, and then does the work. How long grabbing, moving and placing take depends on the size and weight of the item, and an item can have its own time.
- What is too far away is no problem: the player walks there first, around what is in the way. Tools and materials that lie close
  are grabbed before walking. If it would not work over there either, such as without an axe, the player says so and stays.
- Tools and things to read go to the hands, also out of a bag, and stay there. Materials only have to be somewhere on you.
- Only bulky things fill the hands. What is in the way there goes in a bag if it fits, or on the ground.
- To place an item, the player takes it in the hands, walks to the spot around what is in the way, and puts it down there.
  Dragging an item out of the inventory to a spot in the world does the same.
- Moving an item yourself takes the same time as grabbing it.
- What you ask for while you are busy waits, and is done one after the other. If one is not possible any more, the next one starts.
- Walking, jumping or Escape stops all of it. What you already grabbed stays with you.
- A bar above your head shows the current step, without the name of the item.

**Day and night**
- A day takes an hour, and it is the same time for everyone. The night is blue and dark, but you can still see.
- You sleep in a bed until you are no longer tired. When all players sleep, time goes 30 times as fast. While someone is awake, it doesn't.
- Moving wakes you up.

**Light**
- Torches, lanterns and campfires light up what is around them, and everyone sees each other's. In the day you hardly notice it.
- You light them and put them out in the right click menu. You hold a torch or a lantern in the left hand. With a log on the shoulder, it goes in the right hand and the tool doesn't show.
- They burn on the ground and in the hands. In a bag or a crate they go out.
- A torch burns for 10 minutes, and is gone then. A lantern burns for 40 minutes on one bottle of oil, and leaves the empty bottle. The oil is made from berries.
- A campfire is built from 4 stones and 2 logs, and first burns for 30 minutes. A log, plank, stick or rag keeps it going. When it is out, it stays and can be lit again with new fuel.
- A furnace always glows.
- Street lamps go on by themselves when it gets dark, and off in the morning. The power still works for now.
- Close to a light, the dark causes no stress.
- Lighting one uses up a match. With an open fire in reach, such as a campfire or a burning torch, it needs none.
- These lights make no shadows for now.

**Breath, tiredness and the mind**
- Running, fighting, hard work and walking with too much cost breath. When you are exhausted, you can't run until you have rested.
- You get tired in about a day. Tired players work slower, see less and lose their breath sooner.
- Standing around is boring, and that makes you sad. Doing something helps, and so does a comic, which you can read again and again.
- The dark causes stress when there is no light near you, and so do hunger, thirst and too little sleep. A lot of stress turns into panic, and then you see less. A zombie close by that is after you causes panic too.
- Whiskey helps against stress, but drunk players are slow and see less.

**Hunger, thirst and mood**
- Hunger and thirst grow with time, and thirst grows faster. Both have four levels, and each one is worse: you carry less, work slower and walk slower.
- Being hungry or thirsty makes you sad. Sadness goes away by itself when you are fine, and sweets help. Being sad makes you work slower.
- Starving or dying of thirst costs health. Without any food and water, you are dead after a bit more than a day.
- A sign at the right edge of the screen shows each one that you should do something about. The worse it is, the redder the paper and the more marks. It shakes for a moment when it gets worse, like in Zomboid. There are no numbers.
- Canned food has to be opened before it can be eaten, and that needs a can opener. It is not used up.
- Dry food, such as chips and crackers, can be eaten right away, but makes you thirsty.
- Eating and drinking are actions: you take it in your hands first. An empty bottle stays, and you fill it at a well.
- Time stands still for someone who left the game.
- Berry bushes always give something to eat, but little. A picked bush has no berries, and they grow back after a while.
- All numbers are in needs.json, and what each food does is in items.json.

**Health**
- As in Zomboid, the body has 17 parts, each with its own health and its own wounds: bruises, scratches, cuts, deep wounds and broken bones.
- A wound also costs health of the whole body, on the head much more than on a hand. At 0 you die. Health comes back by itself while you eat and drink: faster when you rest, fastest in your sleep, and slowly while you run.
- What you can do depends on where it is: a bad leg makes you slow, a bad arm makes you work slower and carry less.
- Open wounds bleed until they have a bandage. Bandages get dirty when the wound doesn't heal soon enough, and a dirty one gets the wound infected twice as fast as no bandage. So change it in time. Once infected, it costs health and doesn't heal. A clean bandage doesn't cure that: only disinfectant does, twice for a bad one.
- The game never says that a wound is infected or what makes you sick. You only notice pain, fever and nausea, and have to find out why.
- There are several sicknesses, and they feel alike, which Zomboid doesn't have: from the blood on your clothes (dangerous, and slow to go), from their dirt (a rash), from too little sleep, and from a bite.
  The first three go away when you wash or sleep. The numbers are only a start, and are in sicknesses.json.
- A rag is a simple bandage. Disinfectant cleans a wound, deep wounds need stitches, and broken bones a splint. Painkillers only help against the pain.
- The same wound on the same part again opens the old one, which keeps its dirt and infection. Running on a hurt leg opens its wounds again too.
- Clothes can stop a wound on the parts they cover: thick ones often, a T-shirt almost never.
- Clothes get dirty from wearing them, sooner while you sweat, and bloody from your own wounds and from hitting zombies. Filthy ones get an open wound infected up to three times as fast. A clean bandage keeps that out.
  You wash them at a well. The clothes of a zombie are always filthy. The stains show on the character, more of them the worse it is.
- Taking care of wounds gives experience in first aid, which makes you faster. For now, everyone can only do it for themselves.
- For now, you get hurt by zombies, falling trees, thorns, accidents while working or jumping over a fence, hunger and thirst. Accidents happen more often when you are tired or hurt,
  and less with a high skill. Getting hurt stops what you are doing.
- The health window shows the body, each part in the color of its health. A click on a part shows what you can do for it. Pain, bleeding, fever, nausea and weakness are signs at the right edge.

**Fighting**

This is a first version, to try how it feels. The numbers are only a start, and are in items.json and zombies.json.
- As in Zomboid: hold the right mouse button to aim, and the left one hits. Holding both keeps hitting. While you aim, a click does nothing else, such as chop a tree.
- The weapon has to be in the hands. With empty hands you shove, which does almost no damage but makes room.
- You stand still during a swing, and it hits the closest zombie in front of you, not behind a wall. Weapons differ in damage, reach and speed.
- Every hit makes the zombie stagger and pushes it back. That stops its attack, so good timing keeps you safe.
- The skill for the weapon makes you hit up to half harder, and grows with the damage you do. Each hit can wear out the weapon, and a blunt blade does half the damage.
- Fighting costs breath. Exhausted players swing slower.
- Players can't hurt each other for now.

**Zombies**
- There is one kind so far, slow, and one of it in a new world. Later they come in hordes.
- It sees who is in front of it, and notices who is very close. It walks around what is in the way. It forgets who is gone for a while.
- It can't open doors. It knocks on a closed door or window that is in its way until that breaks, and climbs in through windows, slowly.
  Alone it needs about 8 seconds for a window, 13 for the window of a shop and 40 for a door. Several do it faster together. It gives up a minute after it last saw you.
  Doors shake and lose splinters, and the mouse tells when one won't hold much longer. Nothing is left of a broken door. To mend a damaged one, take it apart and build a new one.
- Its attack can scratch, bruise, cut or bite, or miss. A bite makes you sick for good, as in Zomboid: nothing helps, and you die after about two days. Only bites do that.
  You only notice it when you start to feel queasy.
- Who dies while he has that sickness, of whatever cause, gets up again half a minute later as a zombie, with his own looks, clothes and everything he carried. To get it back, someone has to kill him again.
- A dead one is a body with its clothes, which you can take.

**Dying**
- Your body stays where you died, with everything you carried and wore. It is a container that anyone can open, also right away, and it stays in the world.
  It wears its clothes until someone takes them. A backpack has to be taken off the body before you can look inside.
- You start again as someone new when you want to. What you built stays.
- The new survivor starts with no skills and only knows the basic recipes. He chooses a name, a profession and his looks again.

**Tools that wear out**
- It works like in Project Zomboid. The numbers are in items.json and buildings.json.
- Each use of a tool can wear it out a bit: one hit on a tree, one thing made, or one thing built or taken apart. In the end it breaks.
  Stone tools break early: a stone axe lasts for about 6 trees. The tooltip shows how worn a tool is, and a message tells you when it breaks.
- The axe and hammer are a head on a wooden handle, and each part wears by itself. When the handle breaks, you keep the head.
  Carve a new handle from a plank with a knife or stone axe, and put them together. The head stays as worn and as sharp as it was.
  The head of an axe only wears when you work with a blunt one or slip while sharpening, and can't be repaired. The head of a hammer never wears.
- The can opener never breaks, because it can't be made yet.
- The blades (both axes, the saw and the knife) also get blunt. A completely blunt one takes twice as long, and a blunt knife no longer helps with cloth.
  Below a third of its sharpness, a blade also wears out twice as fast.
- Sharpening is in the right click menu of the blade, or of a grindstone. You can slip, which damages the blade:
  a stone is slow and risky, a whetstone safer, a metal file fast but risky, and a grindstone the best. Whetstones and files wear out.
- A worn blade can't get as sharp as a new one: with a condition of 60%, it gets 60% sharp. For an axe, that is the condition of its head.
- Repairing is in the same menu, with a choice of what to use. Rags are the weakest, then duct tape, wood glue and epoxy. Knives and saws take scrap metal.
  It can fail, which still uses up the material. Each repair gives back a fifth less than the one before, so in the end you need a new one.
- Maintenance grows with sharpening, repairing and putting tools together. It makes tools wear out more slowly, repairs stronger, and mistakes rarer. Glue needs level 1 and epoxy level 2.

**Crafting**
- The lists of recipes and of what players can build were emptied on 2026-12-28, and are filled again with the new items. So far there are filling a bottle, opening cans, the stone axe, planks, rags, rope, bandages, splints, torches, lamp oil, clubs, and everything from metal below. The rest here still works like this.
  Players can build everything again. No magazines teach anything yet, so the crate and workbench come with level 1 of carpentry, and the furnace, anvil, plates and nails are known from the start. The old lists are in git, before that day.
- Some things are made by hand, and others need a station, such as an anvil.
- Metal goes in steps. Scrap becomes plates at a furnace (metallurgy), and plates become nails and tools at an anvil (blacksmithing).
  So a metalworker and a blacksmith go well together, but anyone can learn both. A furnace needs 10 stones and 4 scrap, so nothing that comes out of a furnace.
  At level 1 of blacksmithing come the hammer head, knife and lantern, and at level 2 the axe head and saw. The heads still need a handle. A saw gets 6 planks out of a log, and an axe only 4.
- A stone hammer is made by hand, for when there is no hammer. Everything takes twice as long with it.
- What you can make depends on your level in the skill for it. Making it gives experience in that skill.
- A right click on a station lists what you can make there, and the player walks to it. The Craft window does the same with more details.
- A right click on an item lists what you can make with it, as a material or as a tool. Only what you know is in these lists.
  Everything built has such a menu, for example to open or take it apart, and so do blueprints.
- When an action needs a choice, its line opens a second menu, such as which material to add to a blueprint, or all of them.
- You can make one, or all that the materials are enough for. That goes on until something runs out or gets too heavy.
- It takes time. Walking away stops it, and nothing is used up until it is finished.
- Items and recipes can be added later without changing the code.

**The look of the interface**
- A survivor's notebook: torn paper, tape, handwriting and red pencil. The main menu is the notebook on a desk.
  Its first page only has the choices. Playing, hosting and joining turn the page: your worlds are on the left, and what it needs to know is on the right.
- The art is in assets/ui, and its README says how to use it. Every item names its 16 x 16 picture there as its "sprite" in items.json.
  Until one is painted, a question mark shows.
- The inventory, crafting and building windows have a field to search their list. It finds names and categories, and for crafting and
  building also materials. It never finds anything that the player hasn't discovered.
- Every text field works like in other programs: Ctrl+A, selecting with Shift or the mouse, and copy, cut and paste. A password can't be copied.
- The options are in the main menu, and behind Escape while playing: graphics and keys. Audio comes when there is sound.
  While playing, they also have the button to leave the game, back to the main menu. It asks once more, because friends in your game have to stop too.

**The map**
- M opens a map with the look of the one in Project Zomboid: roads, forests, and buildings in the color of what they are, such as a home or a shop, and where you are. The whole world is on it from the start.
- It shows the world from before the outbreak. So what players build, and what was destroyed, isn't on it.
- Friends are on it only while they are close.

**Moving**
- High grass slows everyone down, the higher the more. Paths and short grass don't.
  It grows in patches with a clear border: dense, dark, with pale seeds, and on darker ground, so you can see it from every angle.

**The camera**
- It turns around the player and tilts with the middle mouse button. It starts at 45 degrees, and goes from 25 to 75.
- The player is always in the middle of the screen. So at the edge of the map you see past it. The ground goes on there, but nobody can walk on it.

**Looking**
- You see what is in front of you. Fog covers what is behind you and far to the sides, except very close to you.
  Perception makes the view wider and the fog thinner.
- Holding the right mouse button turns you towards the cursor. You walk slower then, in any direction, and can't run.
  It starts at once. Only where a right click does something else, such as on an item, a building or a blueprint, it does that instead.
- While you do something that takes time, you look at your work, also while you grab something from the ground. Each kind of work has its own movement.

**Trees**
- You chop a tree in hits, with a tool that cuts wood. The tree remembers the hits, and several players can chop the same one.
  Nothing shows how far it is: you judge that by your own hits.
- There are oaks, pines, spruces, birches, maples and dead trees. They need a different number of hits and give different amounts of wood, but a log is a log.
- It falls away from you, and leaves logs and a stump. A falling tree can break your bones, so don't stand where it falls.
- Each level of woodcutting makes you faster. A stone axe takes twice as long as an axe, also for planks. The player takes the best tool in reach, unless he already holds one.

**Discovering recipes**
- You don't know every recipe and building at the start. A few basics are known, and the rest is discovered.
- Some come by themselves at a level of their skill. Others are taught by books and magazines, and some by either.
- Knowing something doesn't make you good enough for it: the level it needs is separate.
- Each player knows their own things. Reading doesn't use up the magazine, so friends can share it.
- Anyone can help with a blueprint, also without knowing that building.

**Building**
- You place a blueprint in the world, then bring the materials to it. A blueprint blocks nobody.
- A small hammer floats above every blueprint. Your own ones also show at the edge of the screen when they are out of view.
- Several players can bring materials to the same one. Cancelling it drops them on the ground.
- Building needs tools, a skill level and time, like crafting. It can't finish while someone stands in it.
- A finished building can be taken apart, which gives back half of the materials. A container has to be empty first.
- What a building can do comes from its entry in the data file: be jumped over, hold things, or be a crafting station.
  Buildings can be added later without changing the code.

**Houses**
- We make the map ourselves, with a map editor in the main menu of a Debug build. A new world starts with that map. An existing world keeps the places where someone has been.
- The map is 20 x 20 km. What is far from all players stands still, and catches up when someone comes back.
- The ground is painted in the editor: wild grass, lawn, dirt, mud, sand, gravel, asphalt, concrete and puddles. High grass only grows on wild grass.
- Roads are painted along a straight or curved line, with sidewalks and a white line. At a crossing, the lines stop.
- A whole building can be saved in the editor and placed again, turned in quarters, with everything in it. Forests are painted with a brush, and only grow on grass.
  There are several kinds, such as pine, birch or dead forest, each with its own mix of trees.
  Wanted later: skyscrapers.
- A new world starts at a small camp in the forest. A dirt road goes east from there to a first city of about 1 x 1 km, with houses, shops, apartments, warehouses, a clinic and a police station.
- The city is made of parts, like what players build, so nearly everything can be taken apart, also furniture and wrecked cars. Brick, concrete and the furniture of the city can't be built.
- There is food, clothes, tools and medicine in the shelves, fridges and wardrobes, each where you would expect it. Every floor of the apartments can be entered.
- A house is built from walls, doors, windows, floors, stairs and roofs, up to 4 floors. You build on the floor where you stand.
- Everything upstairs needs something that holds it up: a floor needs a wall or stairs below, close to it, so a room can be about 8 units wide.
  What holds something up can't be taken apart.
- Doors open and close with a click or a key, for everyone. Who walks somewhere automatically opens the doors on the way. There are no locks yet.
- You can jump through a window. He climbs over the sill with his head down, which takes a bit longer than jumping over a fence. Falling down one floor hurts, and can break a leg.
- Doors and windows are things of their own, that go into the opening of a wall. Players can build both, from planks and nails, and glass panes for a window.
  Panes come from taking windows apart, which gives back half of them. The pane of a broken window is lost. A wall can't be taken apart while one of them is in it.
- You can see through the glass of a window, and so can zombies, but nobody can hit or grab through it while it is closed and whole.
  Windows open and close like doors, only the large ones of shops don't. Jumping through an open one is safe.
  A closed one breaks when someone jumps through it, hits it, or picks that in the right click menu. Jumping and bare hands can cut or scratch the hands and forearms, a weapon keeps them safe.
  Broken glass stays broken, and can scratch whoever jumps through it. To mend a window, take it apart and build a new one.
- Inside a house, its roof and the floors above you are hidden, and the walls between you and the camera are cut off low. You don't see what is upstairs.
- There is no grass below a floor.

**How the code is split**
- One special thing with its own logic is a `Behavior`: a class on one entity, such as `Windmill`, or `PlayerMovement` on our own player.
  It is only for the client: what you see and hear, and what the keys and mouse do to the player and the camera.
- Things that exist in large numbers, such as zombies, are plain data with one function that goes over all of them. So is everything that
  the server sends or that both the server and the client calculate, such as walking.
- Everything that a player can do and that takes time has a class with its rules in `game/src/server/actions`.

**Guilds, after the first version**
- They are optional.
- Both players and NPCs can be members.
- The leader manages the guild from a special view. It opens only at a certain place in the guild's base, such as a table.
- The leader can be attacked while using it.

## Wanted, not planned yet

Ideas we like, without a design or a place in the order of work.

- Voice and text chat
- Vehicles
- Farming and hunting
- A currency
- Relationships with NPCs, and betrayal
- Guilds with only NPCs
- Ragdolls: bodies that fall by physics

## Open

- **What happens to a guild while its leader is offline?** To be figured out before guilds are built.
- **What is the game called?**
