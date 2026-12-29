---
name: make-blender-model
description: Make or change a 3D model, piece of clothing or character animation of the survival game, by hand in Blender for items or with the Python scripts in tools/blender. Use for how items, buildings, trees, props and the player look in 3D.
---

# Make a model

Never edit a `.glb`: change its source and make it again.

## A new item: by hand

1. Open or make `tools/blender/items/<id>.blend`, with the id from `items.json`. Copy one that is there to start. With Blender MCP, an AI can do this in the open Blender.
2. Everything visible in the file belongs to the item, and the names of the objects don't matter. Give each color its own material, and only set its Base Color.
   No glass that you can see through.
   Something to wear also needs how it looks on the body, in `make_parts` in `person.py`. The two should look alike.
   Hair and beards are only there, in `make_hair` and `make_beards`, in the color `plain`.
3. Save it and run `tools/blender/export_item.py`, in the Scripting tab or as its first lines say. It makes `assets/items/<id>.glb`.
4. Start the game again to see it. Commit the `.blend` and the `.glb` together.

## Everything else: with a script

1. Choose the script: `make_items.py`, `make_buildings.py`, `make_props.py`, or `person.py` with `make_survivor.py` for the body, clothes and clips.
2. Read `shapes.py` and one shape that is like yours. Write a function that returns a `Shape`, from tubes and boxes with the names in `COLORS`.
3. Add it to the list at the end of the script, with the id from the data file. Clothes go in `make_parts` in `person.py`, and also in `make_items.py` for
   when they lie on the ground.
4. Run it from the project folder. The path depends on the version of Blender:

   ```powershell
   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_items.py
   ```

   It ends with "Made ..." and the path. Blender can end without an error code after a mistake in Python, so read what it prints.
5. After a change in `shapes.py`, run every script that uses it. After one in `person.py`, run `make_survivor.py` and `make_items.py`.
6. Start the game again to see it. Commit the script and the `.glb` together.

Keep in mind:
- z is up and the front is -y. Things stand on the ground at 0, with their middle at 0 in x and y.
- Long items lie along x, with the end that hits at +x. `grip` in `items.json` says where the hand is.
- A building is as large as the boxes of its `shape` in buildings.json. The tops must be equally high, because items lie on those boxes.
- Boxes in the colors of `WOODEN` in `shapes.py` get a texture of wood. Everything else gets one flat color for each triangle.
- A model from somewhere else can have its own textures. They have to be PNG images inside the `.glb`, and small ones are enough: 20 pixels for each unit.
- It is seen from above, and a unit is only 18 pixels. Clear shapes and a few colors work better than small details.
- A new prop also needs a line in `client/world/looks.cpp`, and a new clip needs code that plays it in `client/player/animation.cpp`.
- A new tree only needs its id as the name of its model. Add it at the end of the list in `make_props.py`, so the others stay the same.
