# Exports the pieces of walls, fences, windows and doors to assets/buildings, one file for each: wall_post goes into wall.glb. Save the .blend first, then run this from the project folder:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b tools/blender/building_pieces.blend --python tools/blender/export_building_pieces.py
#
# The game finds the pieces by their names and puts them together, see Game/src/building/BuildingMeshClient.cpp. So keep the names. They lie next to each
# other to look at, and here each one goes back to the middle: so edit a piece in edit mode, its origin has to stay where it is.
# Boards, beams and rails are 1 unit long, and the game makes them longer or shorter. Their wood has its grain along u, so that it isn't stretched.
import bpy
from pathlib import Path

folder = Path(__file__).resolve().parents[2] / "assets" / "buildings"
for building in sorted({thing.name.split("_")[0] for thing in bpy.data.objects}):
    for thing in bpy.data.objects:
        thing.location = (0, 0, 0)
        thing.select_set(thing.name.split("_")[0] == building)
    path = folder / f"{building}.glb"
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", export_yup=True, export_animations=False, use_selection=True)
    print(f"Made {path}")
