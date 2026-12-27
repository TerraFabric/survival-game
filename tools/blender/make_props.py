# Builds assets/props/props.glb: things that belong to the map. Run it from the project folder:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_props.py
#
# They stand on the ground, which is at 0, and their front is at -y. The game finds them by name, see looks.cpp.
import math
import random
import sys
from pathlib import Path
from mathutils import Matrix, Vector
sys.path.insert(0, str(Path(__file__).parent))
from shapes import ASSETS, Shape, add_object, save, start_scene

HUB = Vector((0, -0.55, 4.9))  # where the wheel goes on the tower. The same as hub in client/world/windmill.cpp


def beam(shape, start, end, thick, color, wide=None):
    """A long box between two points."""
    start, end = Vector(start), Vector(end)
    along = (end - start).normalized()
    side = along.cross(Vector((0, 0, 1)) if abs(along.z) < 0.9 else Vector((0, 1, 0))).normalized()
    turn = Matrix((side, along.cross(side), along)).transposed()
    shape.add_box((start + end) / 2, (wide or thick, thick, (end - start).length), color, turn)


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
                shape.points.append(corner + side)
                shape.weights.append({})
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


material = start_scene()
add_object("windmill", windmill(), material)
add_object("windmill_wheel", windmill_wheel(), material)
save(ASSETS / "props" / "props.glb")
