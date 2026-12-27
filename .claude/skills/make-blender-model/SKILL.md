---
name: make-blender-model
description: Make or change a 3D model, piece of clothing or character animation of the survival game with the Python scripts in tools/blender. Use for how items, buildings, trees, props and the player look in 3D.
---

# Make a model

The models are made by scripts, so change the script and run it. Never edit the `.glb`.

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
- Keep it as large as the boxes of `shape` in the data file. The tops of buildings must be equally high, because items lie on those boxes.
- Boxes in the colors of `WOODEN` in `shapes.py` get a texture of wood. Everything else gets one flat color for each triangle.
- A model from somewhere else can have its own textures. They have to be PNG images inside the `.glb`, and small ones are enough: 20 pixels for each unit.
- It is seen from above, and a unit is only 18 pixels. Clear shapes and a few colors work better than small details.
- A new prop also needs a line in `client/world/looks.cpp`, and a new clip needs code that plays it in `client/player/animation.cpp`.
