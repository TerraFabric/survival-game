# Builds assets/props/props.glb: things that belong to the map. Run it from the project folder:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_props.py
#
# They stand on the ground, which is at 0, and their front is at -y. The game finds them by name, see looks.cpp.
import math
import random
import sys
from pathlib import Path
from mathutils import Vector
sys.path.insert(0, str(Path(__file__).parent))
from shapes import ASSETS, Shape, add_object, beam, save, start_scene

HUB = Vector((0, -0.55, 4.9))  # where the wheel goes on the tower. The same as hub in client/world/windmill.cpp


def windmill():
    shape = Shape()
    dice = random.Random(7)
    top = HUB.z - 0.25
    corners = [(-1, -1), (1, -1), (1, 1), (-1, 1)]

    def leg(corner, up):  # up: 0 at the ground, 1 at the top
        x, y = corners[corner % 4]
        wide = 1.25 + (0.26 - 1.25) * up
        return Vector((x * wide, y * wide, up * top))

    levels = [0.0, 0.30, 0.56, 0.79, 1.0]
    for i in range(4):
        beam(shape, leg(i, 0), leg(i, 1), .15, "timber")
        x, y = corners[i]
        shape.add_box((x * 1.25, y * 1.25, .06), (.34, .34, .12), "stone", top=.8)  # a foot of stone
        for low, high in zip(levels, levels[1:]):
            beam(shape, leg(i, high), leg(i + 1, high), .085, "timber")
            beam(shape, leg(i, low + .02), leg(i + 1, high - .01), .05, "timber dark")
            beam(shape, leg(i + 1, low + .02), leg(i, high - .01), .05, "timber dark")

    # A platform to stand on when it needs a repair, with a gap between its boards.
    for i in range(7):
        y = -.48 + i * .16
        shape.add_box((dice.uniform(-.03, .03), y, levels[3] * top + .06), (1.08 + dice.uniform(-.06, .06), .135, .05), dice.choice(["timber", "timber light", "timber"]))
    for step in range(13):  # the ladder, on the back
        at = .04 + step * .058
        a, b = leg(2, at), leg(3, at)
        middle = (a + b) / 2 + Vector((0, .07, 0))
        beam(shape, middle - Vector((.17, 0, 0)), middle + Vector((.17, 0, 0)), .04, "timber light")
    for x in (-.17, .17):
        ends = [(leg(2, at) + leg(3, at)) / 2 + Vector((x, .07, 0)) for at in (0, .77)]
        beam(shape, *ends, .05, "timber")

    # The machine on top: a pole, the gears in their case, the axle, and the tail that turns it into the wind.
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((top - .15, .30), (top - .02, .30), (top, .10), (HUB.z - .1, .09))], ["timber", "timber", "iron"], 8, smooth=False)
    shape.add_tube([((0, y, HUB.z), (r, 0, 0), (0, 0, r)) for y, r in ((-.26, .12), (-.20, .19), (.24, .19), (.34, .10))], ["iron"], 8)
    shape.add_tube([((0, y, HUB.z), (.05, 0, 0), (0, 0, .05)) for y in (HUB.y, -.2)], ["iron light"], 8)
    beam(shape, (0, .3, HUB.z), (0, 1.45, HUB.z + .04), .07, "iron")
    tail = [(1.10, -.10, .16), (1.32, -.26, .34), (1.98, -.40, .46), (1.98, .02, .06)]  # y, and how far down and up
    for (y0, low0, high0), (y1, low1, high1), color in zip(tail, tail[1:3], ("vane", "vane light")):
        shape.add_tube([((0, y, HUB.z + (low + high) / 2), (.025, 0, 0), (0, 0, (high - low) / 2)) for y, low, high in ((y0, low0, high0), (y1, low1, high1))], [color], 4, .2, smooth=False)
    return shape


def windmill_wheel():
    """Its middle is at 0. The front is at -y, and it turns around y."""
    shape = Shape()
    dice = random.Random(3)
    blades = 12

    def at(turn, radius, forward):  # turn: in blades
        angle = 2 * math.pi * turn / blades
        return Vector((math.cos(angle) * radius, -forward, math.sin(angle) * radius))

    for i in range(blades):
        color = "sail" if i % 2 else "vane"
        if i in (3, 8):
            color += " worn"
        long = 1.68 + dice.uniform(-.05, .04)
        if i == 7:
            long = 1.38  # this one broke off
        # Sheets of metal that get wider to the outside, each turned a bit to catch the wind. The turn grows with the
        # radius, which keeps a sheet flat, so all of it has the same brightness.
        corners = [at(i, .42, 0), at(i + .76, .42, .062), at(i + .76, long, .062 * long / .42), at(i + .02, long, 0)]
        out = (corners[1] - corners[0]).cross(corners[3] - corners[0]).normalized() * .012
        start = len(shape.points)
        for side in (out, -out):
            for corner in corners:
                shape.add_point(corner + side)
        shape.add_face((start + c for c in (0, 1, 2, 3)), color, False)
        shape.add_face((start + c for c in (4, 5, 6, 7)), color, False)
        for a in range(4):
            b = (a + 1) % 4
            shape.add_face((start + a, start + b, start + 4 + b, start + 4 + a), color, False)
        beam(shape, at(i + .38, .10, .02), at(i + .38, 1.55, .02), .035, "iron")  # the spoke behind it
        for radius, forward in ((.62, .10), (1.18, .19)):  # two rings hold the blades together
            beam(shape, at(i, radius, forward), at(i + 1, radius, forward), .045, "iron")
    shape.add_tube([((0, -y, 0), (r, 0, 0), (0, 0, r)) for y, r in ((-.16, .15), (-.10, .21), (.10, .21), (.18, .15), (.24, .05))], ["iron", "vane", "vane", "vane light"], 10)
    return shape


def add_clump(shape, dice, middle, radius, kind, dark=0, leaves=22):
    """Leaves: a dark lumpy ball, covered with small sheets that stick out here and there, which makes the outline ragged.
    All share the normal of a round ball, so the light falls on the clump as a whole and not on every leaf.
    kind: a color with 5 shades. dark: how many shades darker."""
    middle, radius = Vector(middle), Vector(radius)

    def add(place):
        ball = Vector(((place[k] - middle[k]) / radius[k] for k in range(3))).normalized()
        point = shape.add_point(place)
        shape.normals[point] = (ball + Vector((0, 0, 0.7))).normalized()  # a bit up too
        return point

    def around(ring, side):
        down, turn = math.pi * ring / 5, 2 * math.pi * side / 8
        size = dice.uniform(0.80, 1.02)
        return add(middle + Vector((radius.x * math.sin(down) * math.cos(turn), radius.y * math.sin(down) * math.sin(turn), radius.z * math.cos(down))) * size)

    shade = lambda i: f"{kind} {min(max(i - dark, 1), 5)}"
    rings = [[around(ring, side) for side in range(8)] for ring in range(6)]
    for a, b in zip(rings, rings[1:]):
        for i in range(8):
            shape.add_face((a[i], a[i - 1], b[i - 1], b[i]), shade(dice.choice((1, 1, 2))), True)

    direction = lambda: Vector([dice.gauss(0, 1) for _ in range(3)]).normalized()
    area = 4 * math.pi * (radius.x * radius.y + radius.y * radius.z + radius.x * radius.z) / 3
    for _ in range(int(area * leaves)):
        out = direction()
        place = middle + Vector((radius[k] * out[k] for k in range(3))) * dice.uniform(0.90, 1.20)
        a = direction()
        b = a.cross(direction()).normalized() * dice.uniform(0.07, 0.17)
        a = a * dice.uniform(0.10, 0.22)
        corners = [add(place + side) for side in (-a, b * 0.9, a, -b * 0.9)]  # pointed at two ends
        sway = dice.uniform(0.6, 1.8)  # not all the same, or the whole clump jumps at once
        light = 1 if out.z > 0.4 and dice.random() < 0.6 else 0  # lighter at the top
        for corner in corners:
            shape.normals[corner] = shape.normals[corners[0]]  # the same light on the whole leaf
            shape.wind[corner] = (sway, place.x, place.y)
        shape.add_face(corners, shade(dice.choices((1, 2, 3, 4, 5), (3, 4, 4, 3, 1))[0] + light), True)


def bark(p):
    return ("trunk dark", "trunk", "trunk", "trunk light")[int((math.atan2(p.y, p.x) * 2.3 + p.z * 0.8) % 4)]


def branch(shape, path):
    """path: (x, y, z, radius)."""
    shape.add_tube([((x, y, z), (r, 0, 0), (0, r, 0)) for x, y, z, r in path], bark, 7)


def tree():
    shape, dice = Shape(), random.Random(5)
    branch(shape, [(0, 0, -.05, .27), (0, 0, .10, .215), (.02, 0, .45, .175), (.05, .02, 1.2, .160), (.12, .02, 2.0, .145), (.15, 0, 2.9, .10), (.12, 0, 3.6, .05)])
    for turn in (20, 135, 250):  # the roots
        way = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0))
        shape.add_tube([(way * .10 + Vector((0, 0, .16)), (.09, 0, 0), (0, .09, 0)), (way * .34 + Vector((0, 0, .01)), (.045, 0, 0), (0, .045, 0))], bark, 6)
    branch(shape, [(.10, 0, 1.75, .09), (-.35, -.18, 2.25, .06), (-.75, -.35, 2.7, .035)])
    branch(shape, [(.12, 0, 1.95, .08), (.55, -.12, 2.35, .055), (.95, -.28, 2.75, .03)])
    for middle, radius, dark in (((.1, 0, 3.25), (1.40, 1.30, 1.05), 0), ((-.85, -.40, 2.72), (.90, .85, .68), 1), ((1.0, -.30, 2.78), (.85, .85, .68), 0),
                                 ((.15, .70, 2.75), (.95, .75, .70), 1), ((.18, .10, 4.25), (.85, .80, .75), 0), ((-.55, .15, 3.85), (.65, .65, .55), 0)):
        add_clump(shape, dice, middle, radius, "leaf", dark)
    return shape


def stump():
    shape = Shape()
    shape.add_tube([((x, 0, z), (r, 0, 0), (0, r, 0)) for x, z, r in ((0, -.05, .27), (0, .10, .215), (.02, .34, .180))], bark, 9)
    for r, z, color in ((.165, .352, "wood"), (.115, .358, "wood dark"), (.095, .362, "wood"), (.040, .366, "wood dark")):  # the cut, with its rings
        shape.add_tube([((.02, 0, .33), (r, 0, 0), (0, r, 0)), ((.02, 0, z), (r, 0, 0), (0, r, 0))], [color], 9, smooth=False)
    shape.add_tube([((.15, .06, .33), (.05, .01, 0), (-.01, .02, 0)), ((.17, .07, .47), (.012, 0, 0), (0, .008, 0))], ["wood light"], 5, smooth=False)  # a splinter
    for turn in (20, 135, 250):
        way = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0))
        shape.add_tube([(way * .10 + Vector((0, 0, .16)), (.09, 0, 0), (0, .09, 0)), (way * .34 + Vector((0, 0, .01)), (.045, 0, 0), (0, .045, 0))], bark, 6)
    return shape


def bush(kind, berries=False):
    shape, dice = Shape(), random.Random(8)
    clumps = (((0, 0, .45), (.80, .66, .60), 0), ((-.70, -.20, .30), (.55, .50, .43), 1), ((.70, -.15, .32), (.58, .50, .46), 0),
              ((.15, .40, .36), (.55, .42, .46), 1))
    for middle, radius, dark in clumps:
        add_clump(shape, dice, middle, radius, kind, dark, leaves=26)
    for _ in range(9):  # sprigs that stick out at the top
        turn, far = dice.uniform(0, 2 * math.pi), dice.uniform(.1, .75)
        x, y = math.cos(turn) * far, math.sin(turn) * far * .6
        add_clump(shape, dice, (x * 1.15, y * 1.15, 1.02 - far * .45 + dice.uniform(-.05, .1)), (.09, .09, .16), kind, 0, leaves=60)
    if berries:  # last, so the leaves are the same as without them
        add_berries(shape, clumps)
    return shape


def add_berries(shape, clumps):
    """Bunches of three, all around on the outside of the leaves. Each berry is about two pixels wide in the game."""
    dice, bunches = random.Random(3), []
    while len(bunches) < 22:
        middle, radius, _ = dice.choice(clumps)
        out = Vector((dice.gauss(0, 1), dice.gauss(0, 1), abs(dice.gauss(0, 1)) * .9)).normalized()
        place = Vector([middle[k] + radius[k] * out[k] * 1.12 for k in range(3)])
        inside = any(sum(((place[k] - m[k]) / r[k]) ** 2 for k in range(3)) < 1.15 for m, r, _ in clumps)
        if inside or place.z < .15 or any((place - other).length < .24 for other in bunches):
            continue
        bunches.append(place)
        for turn in (0, 120, 240):
            way = Vector((math.cos(math.radians(turn + 40)) * .055, math.sin(math.radians(turn + 40)) * .055, -.03 if turn else .035))
            for point in shape.add_berry(place + way, dice.uniform(.048, .060)):
                shape.wind[point] = (1.0, place.x, place.y)  # a bunch moves as one


material = start_scene()
for name, shape in {"windmill": windmill(), "windmill_wheel": windmill_wheel(), "tree": tree(), "stump": stump(),
                    "bush": bush("bush"), "berry_bush": bush("bush", berries=True), "dark_bush": bush("dark")}.items():
    add_object(name, shape, material)
save(ASSETS / "props" / "props.glb")
