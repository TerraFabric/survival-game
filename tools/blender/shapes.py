# What the other scripts here share: building shapes out of tubes and boxes, and saving them as a .glb.
#
# In Blender, x is the left side, -y is the front and z is up. One unit is a meter.
# The export turns that into the engine's directions, where y is up and z is the front.
import bpy
import json
import math
import random
import struct
from pathlib import Path
from mathutils import Matrix, Vector

ASSETS = Path(__file__).resolve().parents[2] / "assets"

COLORS = {
    # the person
    "skin": (0.80, 0.57, 0.44), "stubble": (0.62, 0.44, 0.36), "hair": (0.27, 0.17, 0.13), "eye": (0.12, 0.09, 0.10), "underwear": (0.56, 0.57, 0.60),
    "plain": (0.90, 0.90, 0.90), # skin, hair and beards. The game gives them their color, see person_look.cpp
    # clothes and bags
    "shirt": (0.22, 0.38, 0.56), "shirt dark": (0.15, 0.27, 0.42), "undershirt": (0.76, 0.71, 0.62),
    "jacket": (0.62, 0.23, 0.18), "jacket dark": (0.42, 0.15, 0.14), "zipper": (0.70, 0.66, 0.58),
    "jeans": (0.25, 0.32, 0.50), "jeans dark": (0.18, 0.24, 0.39), "cargo": (0.55, 0.48, 0.34), "cargo dark": (0.42, 0.36, 0.25),
    "boots": (0.42, 0.26, 0.17), "sole": (0.16, 0.13, 0.13), "cap": (0.80, 0.44, 0.18), "cap dark": (0.60, 0.31, 0.13),
    "t-shirt": (0.82, 0.64, 0.28), "t-shirt dark": (0.66, 0.49, 0.20), "shorts": (0.35, 0.50, 0.50), "shorts dark": (0.25, 0.37, 0.38),
    "coat": (0.33, 0.35, 0.29), "coat dark": (0.23, 0.25, 0.21), "fur": (0.78, 0.70, 0.58), "beanie": (0.55, 0.24, 0.28), "beanie dark": (0.41, 0.17, 0.22),
    "straw": (0.86, 0.72, 0.43), "straw dark": (0.70, 0.55, 0.31), "leather": (0.30, 0.18, 0.13), "sneaker": (0.72, 0.24, 0.22), "sneaker white": (0.88, 0.86, 0.80),
    "slipper": (0.24, 0.30, 0.42), "slipper dark": (0.17, 0.21, 0.31),
    # uniforms
    "police": (0.18, 0.23, 0.38), "police dark": (0.12, 0.15, 0.25), "badge": (0.92, 0.76, 0.32), "turnout": (0.31, 0.28, 0.29), "turnout dark": (0.21, 0.19, 0.21),
    "stripe": (0.86, 0.88, 0.36), "helmet": (0.74, 0.20, 0.16), "helmet dark": (0.53, 0.14, 0.13),
    "camo": (0.41, 0.44, 0.28), "camo dark": (0.27, 0.30, 0.20), "camo light": (0.56, 0.52, 0.36), "scrubs": (0.50, 0.75, 0.70), "scrubs dark": (0.37, 0.59, 0.56),
    "chef": (0.92, 0.90, 0.85), "chef dark": (0.75, 0.73, 0.69),
    "pack": (0.44, 0.50, 0.31), "pack dark": (0.32, 0.37, 0.23), "strap": (0.36, 0.24, 0.16), "blanket": (0.76, 0.71, 0.62),
    # materials
    "bark": (0.42, 0.30, 0.22), "bark dark": (0.32, 0.22, 0.17), "wood": (0.72, 0.55, 0.36), "wood dark": (0.60, 0.43, 0.27), "wood light": (0.80, 0.65, 0.45),
    "metal": (0.60, 0.62, 0.67), "metal dark": (0.42, 0.44, 0.49), "metal light": (0.78, 0.80, 0.84), "rust": (0.55, 0.36, 0.26),
    "red": (0.75, 0.30, 0.24), "red dark": (0.56, 0.21, 0.18), "green": (0.45, 0.62, 0.30), "blue": (0.34, 0.47, 0.70), "paper": (0.88, 0.86, 0.80),
    "plastic": (0.74, 0.82, 0.85), "plastic light": (0.93, 0.97, 0.98), "plastic dark": (0.58, 0.68, 0.73),
    "water": (0.32, 0.55, 0.80), "water light": (0.62, 0.80, 0.94), "water dark": (0.22, 0.42, 0.66),
    "chocolate": (0.33, 0.20, 0.13), "chocolate light": (0.45, 0.28, 0.18), "foil": (0.80, 0.80, 0.82),
    "berry": (0.80, 0.13, 0.17), "berry light": (0.95, 0.34, 0.32), "berry dark": (0.56, 0.08, 0.15),
    "yellow": (0.93, 0.76, 0.27), "ink": (0.16, 0.14, 0.20), "whiskey": (0.45, 0.24, 0.11), "whiskey light": (0.70, 0.42, 0.20), "whiskey dark": (0.30, 0.15, 0.08),
    "blanket red": (0.58, 0.24, 0.22), "blanket dark": (0.40, 0.17, 0.19), "sheet": (0.82, 0.80, 0.74), "sheet dark": (0.68, 0.66, 0.62),
    "glass": (0.80, 0.80, 0.66), "glass light": (0.94, 0.93, 0.82), "oil": (0.84, 0.62, 0.22), "oil light": (0.95, 0.80, 0.42),
    "ash": (0.34, 0.32, 0.33), "burnt": (0.17, 0.14, 0.14),
    "dirt": (0.58, 0.50, 0.38), "dirt dark": (0.45, 0.38, 0.29), "blood": (0.48, 0.12, 0.11), "blood dark": (0.34, 0.09, 0.09),
    "bandage": (0.93, 0.90, 0.83), "bandage dark": (0.76, 0.72, 0.65), "case": (0.27, 0.45, 0.43), "case dark": (0.19, 0.33, 0.33),
    "pills": (0.90, 0.47, 0.14), "pills light": (0.98, 0.68, 0.34),
    # the map
    "leaf 1": (0.216, 0.336, 0.240), "leaf 2": (0.243, 0.378, 0.270), "leaf 3": (0.270, 0.420, 0.300), "leaf 4": (0.292, 0.454, 0.324), "leaf 5": (0.335, 0.500, 0.305),
    "bush 1": (0.288, 0.400, 0.216), "bush 2": (0.324, 0.450, 0.243), "bush 3": (0.360, 0.500, 0.270), "bush 4": (0.389, 0.540, 0.292), "bush 5": (0.450, 0.590, 0.275),
    "dark 1": (0.136, 0.232, 0.224), "dark 2": (0.153, 0.261, 0.252), "dark 3": (0.170, 0.290, 0.280), "dark 4": (0.184, 0.313, 0.302), "dark 5": (0.204, 0.336, 0.280),
    "pine 1": (0.235, 0.330, 0.215), "pine 2": (0.268, 0.372, 0.238), "pine 3": (0.302, 0.415, 0.262), "pine 4": (0.335, 0.450, 0.280), "pine 5": (0.385, 0.500, 0.300),
    "spruce 1": (0.120, 0.230, 0.215), "spruce 2": (0.140, 0.265, 0.245), "spruce 3": (0.162, 0.300, 0.272), "spruce 4": (0.188, 0.335, 0.298), "spruce 5": (0.235, 0.385, 0.330),
    "birch 1": (0.375, 0.470, 0.200), "birch 2": (0.425, 0.525, 0.225), "birch 3": (0.475, 0.580, 0.250), "birch 4": (0.530, 0.625, 0.275), "birch 5": (0.605, 0.680, 0.315),
    "maple 1": (0.430, 0.165, 0.125), "maple 2": (0.520, 0.205, 0.135), "maple 3": (0.610, 0.260, 0.145), "maple 4": (0.690, 0.330, 0.160), "maple 5": (0.770, 0.420, 0.190),
    "pine trunk": (0.50, 0.32, 0.23), "pine trunk dark": (0.39, 0.25, 0.20), "pine trunk light": (0.60, 0.40, 0.28),
    "birch trunk": (0.80, 0.78, 0.73), "birch trunk dark": (0.24, 0.21, 0.22), "birch trunk light": (0.88, 0.86, 0.81),
    "dead trunk": (0.45, 0.41, 0.39), "dead trunk dark": (0.34, 0.30, 0.30), "dead trunk light": (0.56, 0.52, 0.48),
    "trunk": (0.31, 0.24, 0.23), "trunk dark": (0.24, 0.18, 0.18), "trunk light": (0.38, 0.30, 0.27),
    "fence": (0.50, 0.42, 0.34), "fence dark": (0.41, 0.34, 0.28), "fence light": (0.59, 0.50, 0.40),
    "board": (0.57, 0.43, 0.29), "board dark": (0.44, 0.33, 0.24), "board light": (0.65, 0.50, 0.33), "gap": (0.22, 0.16, 0.13),
    "shingle": (0.47, 0.29, 0.25), "shingle dark": (0.38, 0.23, 0.21), "shingle light": (0.55, 0.36, 0.29), "felt": (0.31, 0.31, 0.35), "felt dark": (0.25, 0.25, 0.29),
    "plate": (0.48, 0.44, 0.43), "plate dark": (0.36, 0.33, 0.33), "soot": (0.15, 0.12, 0.12), "fire": (0.95, 0.50, 0.18), "fire light": (1.0, 0.78, 0.35),
    "timber": (0.37, 0.30, 0.31), "timber dark": (0.29, 0.23, 0.26), "timber light": (0.48, 0.39, 0.36), "stone": (0.50, 0.50, 0.52), "stone dark": (0.40, 0.40, 0.43), "stone light": (0.60, 0.59, 0.58), "moss": (0.38, 0.45, 0.27),
    "iron": (0.21, 0.20, 0.26), "iron light": (0.36, 0.36, 0.42), "vane": (0.80, 0.38, 0.22), "vane light": (0.88, 0.50, 0.29), "vane worn": (0.64, 0.31, 0.21),
    "sail": (0.84, 0.80, 0.70), "sail worn": (0.70, 0.62, 0.52),
    "cloth": (0.80, 0.77, 0.70), "cloth dark": (0.66, 0.63, 0.56),
    # the city
    "brick": (0.55, 0.30, 0.25), "brick light": (0.62, 0.36, 0.29), "brick dark": (0.46, 0.25, 0.22),
    "paint": (0.80, 0.76, 0.66), "paint light": (0.85, 0.81, 0.72), "paint dark": (0.66, 0.62, 0.54), "trim": (0.43, 0.50, 0.50),
    "concrete": (0.57, 0.56, 0.55), "concrete light": (0.63, 0.62, 0.60), "concrete dark": (0.46, 0.45, 0.46),
    "tile": (0.72, 0.70, 0.65), "tile dark": (0.50, 0.53, 0.53), "enamel": (0.84, 0.84, 0.80), "enamel dark": (0.68, 0.69, 0.68),
    "sofa": (0.40, 0.46, 0.38), "sofa dark": (0.31, 0.36, 0.31), "dumpster": (0.25, 0.40, 0.34), "dumpster dark": (0.18, 0.30, 0.27),
    "car red": (0.60, 0.22, 0.19), "car blue": (0.29, 0.40, 0.54), "car white": (0.76, 0.75, 0.71), "car glass": (0.20, 0.25, 0.30), "tire": (0.15, 0.14, 0.16),
    "pane": (0.58, 0.74, 0.82), "pane light": (1.0, 1.0, 1.0), "lamp glass": (1.0, 0.95, 0.80),
}
SHADES = [0.93, 1.0, 1.0, 1.07]  # every triangle gets one of these, so a surface is not one flat color

# Boxes in these colors get a texture of wood, with the grain along their longest side.
WOODEN = ["board", "board light", "board dark", "fence", "fence light"]
WOOD_SIZE = (64, 16)  # pixels
WOOD_PIXELS = 20      # for each unit. The game shows 18 for each unit, so one of these is about one on the screen


def hash_of(vector):
    """A number that looks random, but is the same every time."""
    return math.sin(sum(value * k for value, k in zip(vector, (12.99, 78.23, 37.72)))) * 43.7 % 7


class Shape:
    def __init__(self):
        self.points = []
        self.weights = []  # for each point: the bones that it follows, and how much
        self.faces = []    # triangles: (corners, color, smooth)
        self.uvs = {}      # for the triangles with a texture, by their number: the places of the corners in it
        self.normals = {}  # for the points where Blender shouldn't find them itself: the direction for the light
        self.wind = {}     # for the points that move in the wind: (how many pixels, x and y of the place where it feels the wind)

    def add_point(self, place, bones=None):
        self.points.append(Vector(place))
        self.weights.append(bones or {})
        return len(self.points) - 1

    def add_face(self, corners, color, smooth):
        corners = list(corners)
        for i in range(1, len(corners) - 1):
            self.faces.append(((corners[0], corners[i], corners[i + 1]), color, smooth))

    def add_tube(self, rings, colors, sides=12, square=1.0, smooth=True):
        """Rings of corners, each connected to the one before, and closed at both ends.
        rings: (middle, right, forward, bones). right and forward are the two radii, as vectors. bones can be left out.
        colors: one for each gap between two rings (the last one goes on), or a function of the middle of a face.
        square below 1 makes the round shape more like a box."""
        start = len(self.points)
        for middle, right, forward, *bones in rings:
            for i in range(sides):
                a = 2 * math.pi * (i + 0.5) / sides
                c, s = math.cos(a), math.sin(a)
                c, s = math.copysign(abs(c) ** square, c), math.copysign(abs(s) ** square, s)
                self.add_point(Vector(middle) + Vector(right) * c + Vector(forward) * s, bones[0] if bones else None)

        def color(corners, gap):
            if callable(colors):
                return colors(sum((self.points[c] for c in corners), Vector()) / len(corners))
            return colors[min(gap, len(colors) - 1)]

        for gap in range(len(rings) - 1):
            a, b = start + gap * sides, start + (gap + 1) * sides
            for i in range(sides):
                j = (i + 1) % sides
                corners = (a + i, a + j, b + j, b + i)
                self.add_face(corners, color(corners, gap), smooth)
        for ring, gap in ((0, 0), (len(rings) - 1, len(rings) - 2)):
            corners = range(start + ring * sides, start + (ring + 1) * sides)
            self.add_face(corners, color(corners, gap), smooth)

    def add_box(self, middle, size, color, turned=None, top=1.0):
        """turned: a rotation around the middle. top: how large the upper side is, compared to the lower one."""
        start = len(self.points)
        for x, y, z in ((-1, -1, -1), (1, -1, -1), (1, 1, -1), (-1, 1, -1), (-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)):
            scale = top if z > 0 else 1
            corner = Vector((x * size[0] * scale, y * size[1] * scale, z * size[2])) / 2
            self.add_point(Vector(middle) + (turned @ corner if turned else corner))
        along, *others = sorted(range(3), key=lambda axis: -size[axis])  # the grain follows the longest side
        shift = (hash_of(middle), hash_of(size) + hash_of(middle) * 3)  # not every box gets the same piece of wood
        for corners in ((0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
            if color in WOODEN:
                sides = [Vector([(1 if c in (1, 2, 5, 6) else -1) * size[0], (1 if c in (2, 3, 6, 7) else -1) * size[1], (1 if c > 3 else -1) * size[2]]) / 2
                         for c in corners]
                across = next((axis for axis in others if sides[0][axis] != sides[1][axis] or sides[1][axis] != sides[2][axis]), others[0])
                places = [((p[along] + shift[0]) * WOOD_PIXELS / WOOD_SIZE[0], (p[across] + shift[1]) * WOOD_PIXELS / WOOD_SIZE[1]) for p in sides]
                self.uvs[len(self.faces)] = (places[0], places[1], places[2])  # add_face makes these two triangles
                self.uvs[len(self.faces) + 1] = (places[0], places[2], places[3])
            self.add_face((start + c for c in corners), color, False)

    def add_berry(self, middle, radius):
        """Lighter at the top. Returns the numbers of its points."""
        start = len(self.points)
        rings = [(math.cos(math.radians(down)), math.sin(math.radians(down))) for down in (172, 125, 90, 50, 12)]
        self.add_tube([(Vector(middle) + Vector((0, 0, z * radius)), (r * radius, 0, 0), (0, r * radius, 0)) for z, r in rings],
                      ["berry dark", "berry", "berry", "berry light"], 7)
        return range(start, len(self.points))

    def move(self, change):
        """change: a function from the old place of a point to the new one."""
        self.points = [change(p) for p in self.points]
        return self


def beam(shape, start, end, thick, color, wide=None):
    """A long box between two points."""
    start, end = Vector(start), Vector(end)
    along = (end - start).normalized()
    side = along.cross(Vector((0, 0, 1)) if abs(along.z) < 0.9 else Vector((0, 1, 0))).normalized()
    turn = Matrix((side, along.cross(side), along)).transposed()
    shape.add_box((start + end) / 2, (wide or thick, thick, (end - start).length), color, turn)


def start_scene():
    """An empty scene, and the material for everything without a texture: an image with one pixel for each color and shade."""
    random.seed(4)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    image = bpy.data.images.new("Colors", len(COLORS), len(SHADES))
    image.pixels = [value for shade in SHADES for color in COLORS.values() for value in (*(min(c * shade, 1) for c in color), 1)]
    return make_material(image)


def make_material(image):
    image.pack()
    material = bpy.data.materials.new(image.name)
    material.use_nodes = True
    texture = material.node_tree.nodes.new("ShaderNodeTexImage")
    texture.image = image
    texture.interpolation = "Closest"
    surface = next(node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    surface.inputs["Roughness"].default_value = 1
    material.node_tree.links.new(texture.outputs["Color"], surface.inputs["Base Color"])
    return material


def wood(color):
    """The material for boxes of wood in this color: long streaks, a few dark cracks and a knot."""
    if color in bpy.data.materials:
        return bpy.data.materials[color]
    dice = random.Random(color)
    width, height = WOOD_SIZE
    light = [[1 + dice.uniform(-.02, .02) for _ in range(width)] for _ in range(height)]
    for row in light:
        x, shade = 0, dice.uniform(.92, 1.06)
        while x < width:
            long = dice.randrange(8, 30)
            for i in range(x, min(x + long, width)):
                row[i] *= shade
            x, shade = x + long, min(max(shade + dice.uniform(-.09, .09), .86), 1.10)
    for _ in range(7):
        row, x = dice.choice(light), dice.randrange(width)
        for i in range(dice.randrange(5, 16)):
            row[(x + i) % width] *= .72
    x, y = dice.randrange(width), dice.randrange(height)
    for dx, dy, shade in ((0, 0, .60), (1, 0, .66), (-1, 0, .84), (2, 0, .84), (0, 1, .82), (1, 1, .86), (0, -1, .86), (1, -1, .82)):
        light[(y + dy) % height][(x + dx) % width] *= shade
    image = bpy.data.images.new(color, width, height)
    image.pixels = [value for row in light for shade in row for value in (*(min(c * shade, 1) for c in COLORS[color]), 1)]
    return make_material(image)


def add_object(name, shape, material):
    """Gives a shape to Blender. The game finds it by this name."""
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(shape.points, [], [corners for corners, _, _ in shape.faces])
    names = list(COLORS)
    uvs = mesh.uv_layers.new(name="UVMap")
    mesh.materials.append(material)
    textured = sorted({shape.faces[i][1] for i in shape.uvs})
    for color in textured:
        mesh.materials.append(wood(color))
    for i, (polygon, (_, color, smooth)) in enumerate(zip(mesh.polygons, shape.faces)):
        place = ((names.index(color) + 0.5) / len(names), (random.randrange(len(SHADES)) + 0.5) / len(SHADES))
        for loop, uv in zip(polygon.loop_indices, shape.uvs.get(i, [place] * 3)):
            uvs.data[loop].uv = uv
        if i in shape.uvs:
            polygon.material_index = 1 + textured.index(color)
        polygon.use_smooth = smooth

    thing = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(thing)
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = thing
    thing.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)  # all triangles face outwards
    bpy.ops.object.mode_set(mode="OBJECT")
    if shape.normals:
        mesh.normals_split_custom_set_from_vertices([shape.normals.get(i) or vertex.normal for i, vertex in enumerate(mesh.vertices)])
    if shape.wind:  # loadShapes in mesh_file.cpp reads this, with y turned into the z of the engine
        winds = mesh.attributes.new("_WIND", "FLOAT_VECTOR", "POINT")
        for i, (sway, x, y) in shape.wind.items():
            winds.data[i].vector = (sway, x, -y)
    return thing


def save(path):
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", export_yup=True, export_apply=False,
                              export_animation_mode="ACTIONS", export_force_sampling=True, export_attributes=True)

    # Blender writes values that never change as "STEP" keyframes, and the engine only reads linear ones.
    # With two equal keyframes both mean the same, so only the name has to change. A .glb is 12 bytes, then
    # the length of a JSON text, its type and the text itself, and then the numbers.
    data = path.read_bytes()
    end = 20 + struct.unpack("<I", data[12:16])[0]
    content = json.loads(data[20:end])
    for clip in content.get("animations", []):
        for sampler in clip["samplers"]:
            sampler["interpolation"] = "LINEAR"
    text = json.dumps(content, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    path.write_bytes(data[:8] + struct.pack("<II", 20 + len(text) + len(data) - end, len(text)) + data[16:20] + text + data[end:])
    print(f"Made {path}")
