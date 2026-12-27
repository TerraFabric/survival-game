# Builds assets/survivor/survivor.glb: a person with a skeleton and the clips that the game plays.
# Run it from the project folder. Blender does everything without opening its window:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_survivor.py
#
# The person is as tall as a real one, but the game should draw it 1.15 times larger (the scale of AnimatedModel):
# the camera looks down on people, which makes them look short.
#
# In Blender, x is the left side of the person, -y is the front and z is up. One unit is a meter.
# The export turns that into the engine's directions, where y is up and z is the front.
import bpy
import json
import math
import random
import struct
from pathlib import Path
from mathutils import Matrix, Quaternion, Vector

OUTPUT = Path(__file__).resolve().parents[2] / "assets" / "survivor" / "survivor.glb"
BACKPACK = True
random.seed(4)

COLORS = {
    "skin": (0.80, 0.57, 0.44), "stubble": (0.62, 0.44, 0.36), "hair": (0.27, 0.17, 0.13), "eye": (0.12, 0.09, 0.10),
    "jacket": (0.22, 0.38, 0.56), "seam": (0.15, 0.27, 0.42), "shirt": (0.76, 0.71, 0.62),
    "trousers": (0.27, 0.26, 0.32), "boots": (0.42, 0.26, 0.17), "sole": (0.16, 0.13, 0.13),
    "pack": (0.78, 0.42, 0.19), "flap": (0.62, 0.30, 0.15), "strap": (0.36, 0.22, 0.15),
}
SHADES = [0.93, 1.0, 1.0, 1.07]  # every triangle gets one of these, so a surface is not one flat color

# --- The skeleton: where each bone starts and ends, and the bone it hangs on

BONES = {
    "Root": (None, (0, 0, 0), (0, 0, 0.2)),
    "Hips": ("Root", (0, 0, 0.97), (0, 0, 1.08)),
    "Spine": ("Hips", (0, 0, 1.08), (0, 0, 1.26)),
    "Chest": ("Spine", (0, 0, 1.26), (0, 0.01, 1.52)),
    "Neck": ("Chest", (0, 0.01, 1.52), (0, 0, 1.61)),
    "Head": ("Neck", (0, 0, 1.61), (0, 0, 1.87)),
}
for side, x in (("L", 1), ("R", -1)):
    shoulder, elbow, wrist = Vector((x * 0.185, 0.01, 1.465)), Vector((x * 0.370, 0.02, 1.245)), Vector((x * 0.530, 0.0, 1.040))
    BONES[f"Clavicle.{side}"] = ("Chest", (x * 0.03, 0, 1.47), shoulder)
    BONES[f"UpperArm.{side}"] = (f"Clavicle.{side}", shoulder, elbow)
    BONES[f"LowerArm.{side}"] = (f"UpperArm.{side}", elbow, wrist)
    BONES[f"Hand.{side}"] = (f"LowerArm.{side}", wrist, wrist + (wrist - elbow).normalized() * 0.17)
    BONES[f"Thigh.{side}"] = ("Hips", (x * 0.095, 0, 0.94), (x * 0.105, -0.012, 0.51))
    BONES[f"Shin.{side}"] = (f"Thigh.{side}", (x * 0.105, -0.012, 0.51), (x * 0.110, 0.015, 0.09))
    BONES[f"Foot.{side}"] = (f"Shin.{side}", (x * 0.110, 0.015, 0.09), (x * 0.118, -0.115, 0.03))
    BONES[f"Toe.{side}"] = (f"Foot.{side}", (x * 0.118, -0.115, 0.03), (x * 0.120, -0.19, 0.03))
HEAD = {name: Vector(start) for name, (_, start, _) in BONES.items()}
TAIL = {name: Vector(end) for name, (_, _, end) in BONES.items()}

# --- The shape. It is made of tubes: rings of corners, connected to the ring before

points, weights, faces, face_colors = [], [], [], []


def add_tube(rings, colors, sides=12, square=1.0):
    """rings: (middle, right, forward, bone weights). right and forward are the two radii, as vectors.
    colors: one for each gap between two rings, or a function of the middle of a face.
    square below 1 makes the round shape more like a box."""
    start = len(points)
    for middle, right, forward, bones in rings:
        for i in range(sides):
            a = 2 * math.pi * (i + 0.5) / sides
            c, s = math.cos(a), math.sin(a)
            c, s = math.copysign(abs(c) ** square, c), math.copysign(abs(s) ** square, s)
            points.append(Vector(middle) + Vector(right) * c + Vector(forward) * s)
            weights.append(bones)

    def add_face(corners, gap):
        middle = sum((points[c] for c in corners), Vector()) / len(corners)
        color = colors(middle) if callable(colors) else colors[min(gap, len(colors) - 1)]
        for i in range(1, len(corners) - 1):  # as triangles
            faces.append((corners[0], corners[i], corners[i + 1]))
            face_colors.append(color)

    for ring in range(len(rings) - 1):
        a, b = start + ring * sides, start + (ring + 1) * sides
        for i in range(sides):
            j = (i + 1) % sides
            add_face((a + i, a + j, b + j, b + i), ring)
    for ring, gap in ((0, 0), (len(rings) - 1, len(rings) - 2)):  # close both ends
        first = start + ring * sides
        add_face(range(first, first + sides), gap)


def limb_ring(start, end, amount, radius, bones, flat=1.0):
    """A ring around the line from start to end."""
    along = (end - start).normalized()
    right = along.cross(Vector((0, 1, 0))).normalized()
    forward = right.cross(along)
    return (start.lerp(end, amount), right * radius, forward * radius * flat, bones)


def blend(value, stops):
    """Bone weights along a line. stops: (value, bone), and between two stops it goes from one to the other."""
    for (low, a), (high, b) in zip(stops, stops[1:]):
        if value < high:
            amount = min(max((value - low) / (high - low), 0), 1)
            return {a: 1 - amount, b: amount} if a != b else {a: 1}
    return {stops[-1][1]: 1}


def body_weights(z):
    return blend(z, [(1.00, "Hips"), (1.14, "Spine"), (1.22, "Spine"), (1.34, "Chest")])


def make_torso():
    def color(p):
        if p.y < -0.05 and abs(p.x) < 0.028 + max(0, p.z - 1.30) * 0.25 and p.z > 1.02:
            return "shirt"  # the jacket is open
        return "seam" if p.z < 0.93 else "jacket"
    shape = [(0.89, .172, .126, 0), (0.93, .173, .127, 0), (1.00, .168, .122, 0), (1.08, .154, .110, 0), (1.16, .154, .110, -.003),
             (1.24, .164, .117, -.006), (1.32, .177, .125, -.006), (1.39, .186, .125, -.002), (1.445, .182, .115, .003),
             (1.49, .150, .095, .008), (1.52, .098, .078, .010), (1.555, .072, .070, .008)]
    add_tube([((0, y, z), (rx, 0, 0), (0, ry, 0), body_weights(z)) for z, rx, ry, y in shape], color, 20, 0.88)
    # The trousers under the jacket, and the belt.
    add_tube([((0, 0, z), (rx, 0, 0), (0, ry, 0), {"Hips": 1}) for z, rx, ry in
              [(0.80, .06, .07), (0.84, .150, .108), (0.92, .162, .116), (0.96, .160, .114)]], ["trousers"], 16, 0.9)
    # The collar.
    add_tube([((0, .008 + y, z), (r, 0, 0), (0, r, 0), {"Chest": 1}) for z, r, y in
              [(1.51, .088, 0), (1.555, .084, .004), (1.575, .080, .010), (1.55, .062, .006)]],
             lambda p: "shirt" if p.y < -0.06 and abs(p.x) < 0.035 else "seam", 14)


def make_head():
    def hairline(p):  # the hair starts higher at the front than at the back
        front = -p.y / max(p.xy.length, 0.001)  # 1 at the front, -1 at the back
        return 1.795 if front > 0.55 else 1.735 if front > -0.05 else 1.625

    def color(p):
        if p.z > hairline(p):
            return "hair"
        if p.y < -0.02 and p.z < 1.672 and p.z > 1.59:
            return "stubble"
        return "skin"

    # height, half the width, the front and the back
    shape = [(1.520, .056, -.050, .062), (1.575, .055, -.050, .060), (1.590, .052, -.088, .056), (1.605, .056, -.104, .060), (1.630, .066, -.110, .074),
             (1.660, .073, -.108, .088), (1.690, .077, -.106, .097), (1.720, .079, -.102, .102), (1.750, .081, -.108, .104),
             (1.780, .081, -.108, .103), (1.810, .077, -.100, .097), (1.838, .064, -.080, .080), (1.856, .042, -.050, .052), (1.862, .012, -.012, .015)]
    size = 1.07  # slightly larger than life, because it is only a few pixels in the game
    rings = []
    for z, wide, front, back in shape:
        bones = {"Neck": 1} if z < 1.58 else {"Head": 1}
        grow = size if z > 1.58 else 1
        z = 1.60 + (z - 1.60) * grow
        rings.append(((0, (front + back) / 2 * grow, z), (wide * grow, 0, 0), (0, (back - front) / 2 * grow, 0), bones))
    first = len(points)
    add_tube(rings, color, 18)
    for p in points[first:]:  # hair has a thickness, and is a bit messy
        if p.z > hairline(p) + 0.005:
            out = (p - Vector((0, 0, 1.73))).normalized()
            p += out * random.uniform(0.012, 0.028)

    head = {"Head": 1}
    add_tube([((0, -.104, 1.735), (.008, 0, 0), (0, .010, 0), head), ((0, -.128, 1.690), (.014, 0, 0), (0, .018, 0), head),
              ((0, -.112, 1.678), (.010, 0, 0), (0, .010, 0), head)], ["skin"], 6)  # the nose
    for x in (-1, 1):
        add_tube([((x * .034, -.104, 1.722), (.013, 0, 0), (0, .009, 0), head), ((x * .034, -.106, 1.736), (.013, 0, 0), (0, .009, 0), head)], ["eye"], 6)
        add_tube([((x * .036, -.108, 1.752), (.019, 0, 0), (0, .010, 0), head), ((x * .036, -.108, 1.762), (.019, 0, 0), (0, .010, 0), head)], ["hair"], 6)
        add_tube([((x * .084, .008, 1.685), (.008, 0, 0), (0, .012, 0), head), ((x * .092, .012, 1.725), (.010, 0, 0), (0, .020, 0), head),
                  ((x * .088, .012, 1.742), (.006, 0, 0), (0, .012, 0), head)], ["skin"], 6)  # the ears


def make_arm(side):
    x = 1 if side == "L" else -1
    clavicle, upper, lower, hand = (f"{bone}.{side}" for bone in ("Clavicle", "UpperArm", "LowerArm", "Hand"))
    shoulder, elbow, wrist, tip = HEAD[upper], HEAD[lower], HEAD[hand], TAIL[hand]

    # The sleeve is rolled up below the elbow. Around the elbow the rings follow both bones.
    sleeve = [((x * 0.10, .008, 1.450), (0, 0, .062), (0, .070, 0), {"Chest": 0.7, clavicle: 0.3}),
              ((x * 0.155, .009, 1.462), (x * .030, 0, .066), (0, .074, 0), {clavicle: 0.8, upper: 0.2})]
    sleeve += [limb_ring(shoulder, elbow, a, r, b) for a, r, b in
               [(0.08, .074, {clavicle: 0.35, upper: 0.65}), (0.25, .070, {upper: 1}), (0.55, .063, {upper: 1}), (0.85, .057, {upper: 0.85, lower: 0.15})]]
    sleeve += [limb_ring(elbow, wrist, a, r, b) for a, r, b in
               [(0.0, .057, {upper: 0.5, lower: 0.5}), (0.14, .055, {upper: 0.15, lower: 0.85}), (0.22, .058, {lower: 1}), (0.34, .058, {lower: 1})]]
    # The first two rings go around the other way, so turn them like the rest.
    for i in (0, 1):
        middle, right, forward, bones = sleeve[i]
        sleeve[i] = (middle, limb_ring(shoulder, elbow, 0, Vector(right).length, bones)[1], forward, bones)
    add_tube(sleeve, ["jacket"] * 8 + ["seam"], 12)
    add_tube([limb_ring(elbow, wrist, a, r, b, f) for a, r, b, f in
              [(0.25, .043, {lower: 1}, 1), (0.45, .042, {lower: 1}, 1), (0.75, .034, {lower: 1}, 1), (1.0, .028, {lower: 0.5, hand: 0.5}, 1.1)]], ["skin"], 10)

    # A loose fist: the palm, then the fingers curling towards the body.
    curl = Vector((-x * 0.035, -0.01, 0.0))
    fingers = [limb_ring(wrist, tip, a, r, {hand: 1}, f) for a, r, f in
               [(0.0, .026, 1.1), (0.25, .029, 1.45), (0.55, .030, 1.5), (0.78, .026, 1.45), (0.92, .017, 1.3)]]
    fingers[3] = (fingers[3][0] + curl * 0.5, *fingers[3][1:])
    fingers[4] = (fingers[4][0] + curl, *fingers[4][1:])
    add_tube(fingers, ["skin"], 8)
    thumb = wrist.lerp(tip, 0.2) + Vector((0, -0.035, 0))
    end = wrist.lerp(tip, 0.65) + Vector((-x * 0.02, -0.055, 0))
    add_tube([limb_ring(thumb, end, a, r, {hand: 1}) for a, r in [(0, .014), (0.6, .013), (1, .008)]], ["skin"], 6)


def make_leg(side):
    x = 1 if side == "L" else -1
    thigh, shin, foot, toe = (f"{bone}.{side}" for bone in ("Thigh", "Shin", "Foot", "Toe"))
    hip, knee, ankle = HEAD[thigh], HEAD[shin], HEAD[foot]
    trousers = [limb_ring(hip, knee, a, r, b, f) for a, r, b, f in
                [(-0.06, .078, {"Hips": 0.7, thigh: 0.3}, 1.25), (0.08, .088, {"Hips": 0.35, thigh: 0.65}, 1.18), (0.25, .088, {thigh: 1}, 1.1),
                 (0.55, .077, {thigh: 1}, 1.08), (0.85, .066, {thigh: 0.85, shin: 0.15}, 1.05)]]
    trousers += [limb_ring(knee, ankle, a, r, b, f) for a, r, b, f in
                 [(0.0, .064, {thigh: 0.5, shin: 0.5}, 1.08), (0.15, .062, {thigh: 0.15, shin: 0.85}, 1.05), (0.35, .064, {shin: 1}, 1.1),
                  (0.60, .061, {shin: 1}, 1.05), (0.68, .050, {shin: 1}, 1)]]
    add_tube(trousers, ["trousers"], 12)

    add_tube([limb_ring(knee, ankle, a, r, b, 1.1) for a, r, b in
              [(0.58, .052, {shin: 1}), (0.62, .057, {shin: 1}), (0.85, .050, {shin: 1}), (1.0, .047, {shin: 0.4, foot: 0.6}), (1.10, .046, {foot: 1})]],
             ["strap", "boots"], 12)
    # The foot goes from the heel to the toes: how far to the front, the height of the top, and half the width.
    def rings(shape, bottom):
        return [((x * (.110 + max(0, -y) * 0.05), y, (top + bottom) / 2), (wide, 0, 0), (0, 0, (top - bottom) / 2),
                 blend(-y, [(0.095, foot), (0.135, toe)])) for y, top, wide in shape]
    shoe = [(.082, .085, .034), (.070, .110, .042), (.020, .125, .046), (-.040, .112, .045), (-.095, .085, .050), (-.140, .070, .050), (-.180, .055, .040), (-.198, .042, .026)]
    add_tube(rings(shoe, .018), ["boots"], 10, 0.8)
    add_tube(rings([(y * 1.03, .026, wide * 1.06) for y, _, wide in shoe], 0), ["sole"], 10, 0.8)


def make_backpack():
    def box(shape, colors, sides=16):  # height, half the width, half the depth, how far to the back
        add_tube([((0, y, z), (rx, 0, 0), (0, ry, 0), blend(z, [(1.05, "Spine"), (1.30, "Chest")])) for z, rx, ry, y in shape], colors, sides, 0.55)
    box([(1.03, .105, .050, .175), (1.05, .130, .070, .182), (1.20, .138, .078, .190), (1.36, .132, .070, .185), (1.42, .118, .058, .178)], ["pack"])
    box([(1.36, .140, .078, .186), (1.42, .134, .072, .184), (1.465, .100, .050, .176), (1.475, .05, .025, .172)], ["flap"])
    box([(1.07, .085, .030, .262), (1.09, .098, .040, .264), (1.20, .096, .038, .264), (1.23, .080, .026, .256)], ["pack", "pack", "flap"], 12)
    # A rolled up blanket on top.
    add_tube([((x, .185, 1.505), (0, .046 * r, 0), (0, 0, .046 * r), {"Chest": 1}) for x, r in
              [(-.170, .8), (-.160, 1), (-.09, 1), (-.075, 1.06), (-.055, 1), (.055, 1), (.075, 1.06), (.09, 1), (.160, 1), (.170, .8)]],
             ["shirt", "shirt", "strap", "strap", "shirt", "strap", "strap", "shirt"], 10)
    for x in (-1, 1):  # the straps go over the shoulders and back under the arms
        path = [Vector((x * a, b, c)) for a, b, c in
                [(.085, .125, 1.45), (.098, .06, 1.512), (.105, .0, 1.518), (.110, -.07, 1.485), (.112, -.118, 1.42), (.114, -.130, 1.33), (.125, -.118, 1.22), (.150, -.05, 1.13), (.145, .06, 1.09), (.11, .12, 1.08)]]
        rings = []
        for i, p in enumerate(path):
            along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
            out = (p - Vector((x * 0.05, 0, 1.30))).normalized()
            right = along.cross(out).normalized()
            rings.append((p, right * 0.022, right.cross(along) * 0.011, body_weights(p.z)))
        add_tube(rings, ["strap"], 6)


make_torso()
make_head()
for side in "LR":
    make_arm(side)
    make_leg(side)
if BACKPACK:
    make_backpack()

# --- Give it to Blender

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
FPS = scene.render.fps = 30

mesh = bpy.data.meshes.new("Survivor")
mesh.from_pydata(points, [], faces)

# The image is one row of pixels for each shade, with one pixel for each color.
names = list(COLORS)
image = bpy.data.images.new("Survivor", len(names), len(SHADES))
image.pixels = [value for shade in SHADES for name in names for value in (*(min(c * shade, 1) for c in COLORS[name]), 1)]
image.pack()
uvs = mesh.uv_layers.new(name="UVMap")
for polygon, color in zip(mesh.polygons, face_colors):
    place = ((names.index(color) + 0.5) / len(names), (random.randrange(len(SHADES)) + 0.5) / len(SHADES))
    for loop in polygon.loop_indices:
        uvs.data[loop].uv = place
    polygon.use_smooth = True

material = bpy.data.materials.new("Survivor")
material.use_nodes = True
texture = material.node_tree.nodes.new("ShaderNodeTexImage")
texture.image = image
texture.interpolation = "Closest"
surface = next(node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
surface.inputs["Roughness"].default_value = 1
material.node_tree.links.new(texture.outputs["Color"], surface.inputs["Base Color"])
mesh.materials.append(material)

body = bpy.data.objects.new("Survivor", mesh)
scene.collection.objects.link(body)
bpy.context.view_layer.objects.active = body
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.mesh.normals_make_consistent(inside=False)  # all triangles face outwards
bpy.ops.object.mode_set(mode="OBJECT")

skeleton = bpy.data.objects.new("Skeleton", bpy.data.armatures.new("Skeleton"))
scene.collection.objects.link(skeleton)
bpy.context.view_layer.objects.active = skeleton
bpy.ops.object.mode_set(mode="EDIT")
for name, (parent, start, end) in BONES.items():
    bone = skeleton.data.edit_bones.new(name)
    bone.head, bone.tail = start, end
    if parent:
        bone.parent = skeleton.data.edit_bones[parent]
bpy.ops.object.mode_set(mode="OBJECT")

for name in BONES:
    body.vertex_groups.new(name=name)
for i, bones in enumerate(weights):
    for name, weight in bones.items():
        if weight > 0:
            body.vertex_groups[name].add([i], weight, "REPLACE")
body.parent = skeleton
body.modifiers.new("Skeleton", "ARMATURE").object = skeleton

# --- The clips. A pose says how far each bone is turned from the rest pose, seen from outside the body
# (not from its parent). Bones that are not in it turn along with their parent.

X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))


def turn(axis, degrees):
    return Quaternion(axis, math.radians(degrees))


class PoseMaker:
    def __init__(self):
        self.turns = {"Root": Quaternion()}
        self.hips = HEAD["Hips"].copy()

    def turned(self, bone):
        while bone not in self.turns:
            bone = BONES[bone][0]
        return self.turns[bone]

    def place(self, bone):
        """Where a bone starts in this pose."""
        if bone in ("Root", "Hips"):
            return HEAD[bone] if bone == "Root" else self.hips
        parent = BONES[bone][0]
        return self.place(parent) + self.turned(parent) @ (HEAD[bone] - HEAD[parent])

    def torso(self, lean=0, twist=0, side=0, hip_twist=0, hip_side=0, look=0):
        """lean: to the front. twist: the chest to the left. side: the chest to the left side."""
        self.turns["Hips"] = turn(Z, hip_twist) @ turn(Y, hip_side) @ turn(X, lean * 0.4)
        self.turns["Spine"] = turn(Z, (hip_twist + twist) / 2) @ turn(Y, side / 2) @ turn(X, lean * 0.7)
        self.turns["Chest"] = turn(Z, twist) @ turn(Y, side) @ turn(X, lean)
        self.turns["Neck"] = turn(Z, twist * 0.5) @ turn(X, lean * 0.7 + 4)
        self.turns["Head"] = turn(Z, twist * 0.15) @ turn(X, lean * 0.25 + look)

    def point(self, upper, lower, target, bend):
        """Two bones that have to reach a place: an arm or a leg. bend: the direction of the elbow or knee."""
        end = {"LowerArm": "Hand", "Shin": "Foot"}[lower.split(".")[0]] + lower[-2:]
        start = self.place(upper)
        a, b = (HEAD[lower] - HEAD[upper]).length, (HEAD[end] - HEAD[lower]).length
        way = target - start
        far = min(max(way.length, abs(a - b) + 0.01), (a + b) * 0.999)
        way.normalize()
        bend = (bend - way * bend.dot(way)).normalized()
        along = (a * a - b * b + far * far) / (2 * far)  # the law of cosines
        middle = start + way * along + bend * math.sqrt(max(a * a - along * along, 0))
        for bone, direction, rest in ((upper, middle - start, HEAD[lower] - HEAD[upper]), (lower, start + way * far - middle, HEAD[end] - HEAD[lower])):
            self.turns[bone] = facing(direction, bend) @ facing(rest, Y if "Arm" in bone else -Y).inverted()

    def arm(self, side, swing, bend, out=7):
        """swing: the upper arm to the front. bend: the elbow. out: away from the body. All in degrees."""
        x = 1 if side == "L" else -1
        chest = self.turned("Chest")
        down = turn(X, -swing) @ turn(Y, -x * out) @ Vector((0, 0, -1))
        elbow = turn(X, -swing) @ Vector((0, 1, 0))
        lower = turn(X, -swing - bend) @ turn(Y, x * bend * 0.12) @ turn(Y, -x * out) @ Vector((0, 0, -1))
        half = turn(Z, twist_only(chest))
        for bone, direction, rest in ((f"UpperArm.{side}", down, HEAD[f"LowerArm.{side}"] - HEAD[f"UpperArm.{side}"]),
                                      (f"LowerArm.{side}", lower, HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"])):
            self.turns[bone] = half @ facing(direction, elbow) @ facing(rest, Y).inverted()

    def leg(self, side, ankle, pitch=0, toe=0, out=5):
        """ankle: where it goes. pitch: the heel up, in degrees. toe: how far the toes bend back up."""
        x = 1 if side == "L" else -1
        self.point(f"Thigh.{side}", f"Shin.{side}", ankle, turn(Z, x * out) @ Vector((0, -1, 0.05)))
        self.turns[f"Foot.{side}"] = turn(Z, x * out) @ turn(X, pitch)
        self.turns[f"Toe.{side}"] = turn(Z, x * out) @ turn(X, pitch - toe)


def twist_only(rotation):
    front = rotation @ Vector((0, -1, 0))
    return math.degrees(math.atan2(front.x, -front.y))


def facing(direction, side):
    """The rotation that has its z along the direction, and its y as close to side as possible."""
    z = direction.normalized()
    x = side.cross(z).normalized()
    return Matrix((x, z.cross(x), z)).transposed().to_quaternion()


ANKLE = 0.09                                     # its height when the foot is flat on the ground
LEG = (HEAD["Shin.L"] - HEAD["Thigh.L"]).length + (HEAD["Foot.L"] - HEAD["Shin.L"]).length


def smooth(amount):
    amount = min(max(amount, 0), 1)
    return amount * amount * (3 - 2 * amount)


def curve(keys, at):
    """A value that goes smoothly through keys: (moment, value)."""
    for (t0, a), (t1, b) in zip(keys, keys[1:]):
        if at <= t1:
            return a + (b - a) * smooth((at - t0) / (t1 - t0))
    return keys[-1][1]


def step(phase, stance, length, lift, strike, push):
    """One foot during a step. phase 0 is when the heel lands. For the part "stance" it is on the ground and moves
    back with exactly the speed of the walk, so it doesn't slide. Then it swings to the front again.
    Returns how far to the front the ankle is, its height, and how much the heel is up."""
    travel = length * stance
    if phase < stance:
        t = phase / stance
        pitch = -strike * (1 - smooth(t / 0.2)) + push * smooth((t - 0.55) / 0.45) ** 1.5
        front = travel * (0.52 - t)
    else:
        t = (phase - stance) / (1 - stance)
        pitch = push * (1 - smooth(t / 0.45)) - strike * smooth((t - 0.6) / 0.4)
        front = travel * (-0.48 + smooth(t) * 0.7 + t * 0.3)
    angle = math.radians(abs(pitch))
    pivot = 0.12 if pitch > 0 else -0.06  # turn around the ball of the foot, or around the heel
    height = ANKLE * math.cos(angle) + abs(pivot) * math.sin(angle)
    front += (pivot * (1 - math.cos(angle)) + ANKLE * math.sin(angle)) if pitch > 0 else -ANKLE * math.sin(angle)
    if phase >= stance:
        height += lift * math.sin(math.pi * t) ** 1.2
    return front, height, pitch


def walk(at):
    pose, speed, seconds = PoseMaker(), 1.6, CLIPS["Walk"][0]
    swing = math.cos(2 * math.pi * at)  # 1 when the left foot lands
    pose.torso(lean=4, twist=-6 * -swing, hip_twist=-6 * swing, hip_side=2.5 * math.sin(2 * math.pi * at), look=2)
    feet = {"L": step(at % 1, 0.60, speed * seconds, 0.05, 18, 42), "R": step((at + 0.5) % 1, 0.60, speed * seconds, 0.05, 18, 42)}
    pose.hips = Vector((0.018 * math.sin(2 * math.pi * at), 0, 0.945 - 0.018 * math.cos(4 * math.pi * at)))
    for side, (front, height, pitch) in feet.items():
        x = 1 if side == "L" else -1
        pose.leg(side, Vector((x * 0.085, -front, height)), pitch, max(pitch, 0) * 0.8 if height < 0.2 else 0)
    pose.arm("L", -2 - 22 * swing, 16 - 8 * swing)
    pose.arm("R", -2 + 22 * swing, 16 + 8 * swing)
    return pose


def run(at):
    pose, speed, seconds = PoseMaker(), 5.0, CLIPS["Run"][0]
    swing = math.cos(2 * math.pi * (at - 0.04))
    pose.torso(lean=14, twist=11 * swing, hip_twist=-9 * swing, look=2)
    pose.hips = Vector((0, 0.02, 0.925 - 0.035 * math.cos(4 * math.pi * (at - 0.16))))
    for side, shift in (("L", 0), ("R", 0.5)):
        x = 1 if side == "L" else -1
        front, height, pitch = step((at + shift) % 1, 0.32, speed * seconds, 0.27, 5, 58)
        phase = (at + shift) % 1
        if phase > 0.32:  # the heel comes up behind him, then the knee goes to the front
            pitch += 45 * math.sin(math.pi * min((phase - 0.32) / 0.45, 1))
        pose.leg(side, Vector((x * 0.07, -front, height)), pitch, max(pitch, 0) * 0.5 if phase < 0.36 else 0)
    pose.arm("L", -8 - 42 * swing, 88 - 14 * swing, 12)
    pose.arm("R", -8 + 42 * swing, 88 + 14 * swing, 12)
    return pose


def stand(pose, crouch=0.0, wide=0.115):
    pose.hips += Vector((0, 0, -crouch))
    for side, x, y in (("L", 1, -0.03), ("R", -1, 0.05)):
        pose.leg(side, Vector((x * wide, y + 0.015, ANKLE)), out=10)


def idle(at):
    pose = PoseMaker()
    breath = math.sin(2 * math.pi * at)
    pose.torso(lean=3 + 0.8 * breath, twist=2, side=1.0 * math.sin(2 * math.pi * at + 1), look=3)
    pose.hips += Vector((0.012, 0, 0))
    stand(pose, 0.007 + 0.002 * breath)
    pose.arm("L", 2 + breath, 16, 9)
    pose.arm("R", 4 + breath, 20, 9)
    return pose


def slash(at):
    """Chops with both hands: up over the right shoulder, then down to the front. It hits at 0.45."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.28, -1), (0.45, 1), (0.58, 0.9), (1, 0)], at)  # -1 is raised, 1 is the hit
    pose.torso(lean=10 + 13 * power, twist=4 + 34 * power, hip_twist=14 * power, look=4)
    pose.hips += Vector((0.03 * power, -0.05 * power, 0))
    stand(pose, 0.07 + 0.03 * max(power, 0), 0.17)
    # The way of the hands: in front of him, over the right shoulder, the hit.
    ready, raised, hit = Vector((-0.02, -0.40, 1.12)), Vector((-0.27, -0.03, 1.74)), Vector((0.06, -0.56, 1.10))
    if at < 0.28: hands = ready.lerp(raised, smooth(at / 0.28)) + Vector((0, -0.10, 0)) * math.sin(math.pi * at / 0.28)
    elif at < 0.45: hands = raised.lerp(hit, ((at - 0.28) / 0.17) ** 1.5) + Vector((0, -0.18, 0.08)) * math.sin(math.pi * (at - 0.28) / 0.17)
    elif at < 0.58: hands = hit
    else: hands = hit.lerp(ready, smooth((at - 0.58) / 0.42))
    pose.point("UpperArm.L", "LowerArm.L", hands + Vector((0.04, 0.02, -0.06)), Vector((0.8, 0.3, -0.7)))
    pose.point("UpperArm.R", "LowerArm.R", hands + Vector((-0.04, -0.02, 0.06)), Vector((-0.8, 0.3, -0.5)))
    return pose


def over_fence(seconds):
    """Jump and Jump_Land together: over a fence, with the left hand on it and the legs to the right.
    0.33 is the highest point. The game moves him to the other side between 0.16 and 0.50, and 0.25 up in the middle."""
    pose = PoseMaker()
    air = curve([(0.12, 0), (0.29, 1), (0.37, 1), (0.52, 0)], seconds)
    crouch = curve([(0, 0.007), (0.11, 0.16), (0.18, 0.0), (0.46, 0.0), (0.55, 0.17), (0.66, 0.007)], seconds)
    pose.torso(lean=3 + 60 * crouch + 16 * air, twist=2 - 8 * air, side=34 * air, hip_twist=-6 * air, hip_side=38 * air, look=4)
    pose.hips += Vector((-0.05 * air, 0, 0.05 * air - crouch))
    for side, x, y, late in (("L", 1, -0.03, 0.01), ("R", -1, 0.05, 0.0)):
        up = curve([(0.13 + late, 0), (0.28 + late, 1), (0.37 + late, 1), (0.51, 0)], seconds)
        ground = Vector((x * 0.115, y + 0.015, ANKLE))
        aside = Vector((-0.50, 0.02, 0.80)) if side == "L" else Vector((-0.62, 0.05, 0.93))
        pose.leg(side, ground.lerp(aside, up), 30 * up, out=10)
        pose.turns[f"Foot.{side}"] = turn(Y, 50 * up) @ pose.turns[f"Foot.{side}"]
        pose.turns[f"Toe.{side}"] = turn(Y, 50 * up) @ pose.turns[f"Toe.{side}"]
    pose.arm("L", 2, 16, 9)
    pose.arm("R", 4 - 30 * math.sin(math.pi * min(seconds / 0.16, 1)) + 25 * air, 20 + 45 * air, 9 + 50 * air)
    reach = curve([(0.05, 0), (0.18, 1), (0.42, 1), (0.60, 0)], seconds)
    if reach > 0:  # the left hand goes from hanging down to the top of the fence, and stays there while he moves over it
        moved = (min(max((seconds - 0.16) / 0.34, 0), 1) - 0.5) * 1.0
        fence = Vector((0.42, min(max(moved, -0.40), 0.30), 0.93 - 0.22 * air))
        pose.point("UpperArm.L", "LowerArm.L", pose.place("Hand.L").lerp(fence, reach), Vector((0.6, 0.8, 0)))
    return pose


CLIPS = {  # how long it takes in seconds, and the pose at each moment from 0 to 1
    "Idle": (3.0, idle),
    "Walk": (0.9, walk),
    "Run": (0.6, run),
    "Slash": (0.8, slash),
    "Jump": (0.3333, lambda at: over_fence(at * 0.33)),
    "Jump_Land": (0.3333, lambda at: over_fence(0.33 + at * 0.33)),
}

skeleton.animation_data_create()
rest = {name: skeleton.data.bones[name].matrix_local.to_quaternion() for name in BONES}
for clip, (seconds, make_pose) in CLIPS.items():
    action = bpy.data.actions.new(clip)
    action.use_fake_user = True
    skeleton.animation_data.action = action
    frames = round(seconds * FPS)
    before = {}
    for frame in range(frames + 1):
        pose = make_pose(frame / frames)
        for name, (parent, _, _) in BONES.items():
            bone = skeleton.pose.bones[name]
            bone.rotation_mode = "QUATERNION"
            # From turned as seen from outside, to turned compared to the parent, in the bone's own directions.
            local = pose.turned(parent).inverted() @ pose.turned(name) if parent else pose.turned(name)
            rotation = rest[name].inverted() @ local @ rest[name]
            if name in before and rotation.dot(before[name]) < 0:
                rotation.negate()  # the same rotation, but the short way from the one before
            before[name] = bone.rotation_quaternion = rotation
            bone.keyframe_insert("rotation_quaternion", frame=frame)
        hips = skeleton.pose.bones["Hips"]
        hips.location = rest["Hips"].inverted() @ (pose.hips - HEAD["Hips"])
        hips.keyframe_insert("location", frame=frame)

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=str(OUTPUT), export_format="GLB", export_yup=True, export_apply=False,
                          export_animation_mode="ACTIONS", export_force_sampling=True)
# Blender writes values that never change as "STEP" keyframes, and the engine only reads linear ones.
# With two equal keyframes both mean the same, so only the name has to change. A .glb is 12 bytes, then
# the length of a JSON text, its type and the text itself, and then the numbers.
data = OUTPUT.read_bytes()
end = 20 + struct.unpack("<I", data[12:16])[0]
content = json.loads(data[20:end])
for clip in content["animations"]:
    for sampler in clip["samplers"]:
        sampler["interpolation"] = "LINEAR"
text = json.dumps(content, separators=(",", ":")).encode()
text += b" " * (-len(text) % 4)
OUTPUT.write_bytes(data[:8] + struct.pack("<II", 20 + len(text) + len(data) - end, len(text)) + data[16:20] + text + data[end:])

print(f"Made {OUTPUT}: {len(faces)} triangles, {len(BONES)} bones, {len(CLIPS)} clips")
