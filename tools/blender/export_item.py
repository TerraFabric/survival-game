# Saves the item that is open in Blender for the game: tools/blender/items/axe.blend becomes assets/items/axe.glb.
# Everything in the file that is visible belongs to the item, whatever the objects are called.
#
# In Blender: open this file in the Scripting tab and press Run. Or without a window, from the project folder:
#   blender -b tools/blender/items/axe.blend --python tools/blender/export_item.py
import bpy
from pathlib import Path

source = Path(bpy.data.filepath)
if source.parent.name != "items":
    raise RuntimeError("Save the item in tools/blender/items first")
target = source.parents[3] / "assets" / "items" / (source.stem + ".glb")
bpy.ops.export_scene.gltf(filepath=str(target), export_format="GLB", export_yup=True, export_apply=True, use_visible=True,
                          export_animations=False)
print(f"Made {target}")
