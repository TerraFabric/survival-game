---
name: add-data-entry
description: Add or change an item, recipe, building, tree, skill or profession of the survival game in assets/data. Use for new tools, clothes, bags, materials, food, magazines, crafting recipes, stations and things to build.
---

# Add an item, recipe, building, tree, skill or profession

Read `context/data-and-assets.md` first: it lists every field. Then copy the entry that is most like yours. No C++ should be needed.

1. Add the entry to its file in `assets/data`. The id can't be changed easily later: other files use it, and saved worlds lose what has an id that is gone.
2. Make it possible to get:
   - An item: from a recipe in `makes`, from a tree in `drops`, from a plant in `gives`, in a crate with `inside` in `houses.json`, or on the map: with the map editor if there is an `assets/data/map`, and else in `game/src/server/map.cpp`. The last two only show where nobody has been yet.
     What a survivor starts with is in `newPlayer` in `game/src/server/saved_player.cpp`.
   - A recipe or building: with `learn`. For `"reading": true`, add its id to the `teaches` of an item.
   - A skill needs something that gives experience in it, and that a beginner can do. If that comes later, say so in its `about`.
3. If it is a tool, use a word in `uses` that already exists, if it fits. Search the data files for `"tools"`.
4. Give it a model with the same id, see the skill `make-blender-model`. Until then an item is a pink cube, and a building the boxes of its `shape`. A door also needs a model `<id>_leaf`.
   Something to wear needs two: lying on the ground, and on the body in `person.py`.
5. For an item, `sprite` names its picture in `assets/ui/notebook.json`. Without one there, a question mark shows. Draw a new one in
   `tools/blender/add_icons.py`, and run it.
6. Start the game. It checks all files, and says what is wrong and where.

If the entry needs something that no entry can do yet, such as a door that opens, that part is code: a new field that is read in
`game/src/shared`, and a rule that asks for it. Don't check for the id of the entry in the code.

Tell the person how to get the new thing in the game, so they can try it.
