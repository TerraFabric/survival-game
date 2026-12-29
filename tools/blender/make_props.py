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
from shapes import ASSETS, Shape, add_object, beam, hash_of, save, start_scene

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


def add_tier(shape, dice, middle, radius, height, kind):
    """One layer of branches of a spruce: a cone with a ragged rim that hangs down, covered with needles. middle: of its rim."""
    middle = Vector(middle)

    def add(turn, far, up):  # far: 0 at the trunk, 1 at the rim
        out = Vector((math.cos(turn), math.sin(turn), 0))
        point = shape.add_point(middle + out * radius * far + Vector((0, 0, up)))
        shape.normals[point] = (out + Vector((0, 0, 0.8))).normalized()
        return point

    count = 14
    shift = dice.uniform(0, 1)
    turns = [2 * math.pi * (i + shift) / count for i in range(count)]
    rim = [add(turn, dice.uniform(.94, 1.06) if i % 2 else dice.uniform(.70, .80), 0 if i % 2 else .10) for i, turn in enumerate(turns)]
    top = [add(turn, .12, height) for turn in turns]
    below = [add(turn, .10, .16) for turn in turns]
    for i in range(count):
        shape.add_face((rim[i - 1], rim[i], top[i], top[i - 1]), f"{kind} {dice.choice((1, 2, 2))}", True)
        shape.add_face((rim[i], rim[i - 1], below[i - 1], below[i]), f"{kind} 1", True)
    for _ in range(int(radius * radius * 62) + 14):
        turn, far = dice.uniform(0, 2 * math.pi), math.sqrt(dice.uniform(.03, 1.05))
        up = height * (1 - far) + .05
        long, wide = dice.uniform(.13, .24), dice.uniform(.05, .10) / radius
        corners = [add(turn, far - long / radius * .5, up + .07), add(turn + wide / max(far, .3), far, up), add(turn, far + long / radius, up - .12), add(turn - wide / max(far, .3), far, up)]
        place, sway = shape.points[corners[0]], dice.uniform(.4, 1.1)
        for corner in corners:
            shape.normals[corner] = shape.normals[corners[0]]
            shape.wind[corner] = (sway, place.x, place.y)
        shape.add_face(corners, f"{kind} {dice.choices((2, 3, 4, 5), (3, 4, 3, 1))[0]}", True)


def bark(p, kind="trunk"):
    return (f"{kind} dark", kind, kind, f"{kind} light")[int((math.atan2(p.y, p.x) * 2.3 + p.z * 0.8) % 4)]


def birch_bark(p):  # white, with short dark marks
    mark = hash_of((round(p.z * 7), round(math.atan2(p.y, p.x) * 1.2), 1)) < (3.5 if p.z < .35 else 1.3)
    return "birch trunk dark" if mark else "birch trunk light" if p.x > 0 else "birch trunk"


def branch(shape, path, color=bark, sides=7):
    """path: (x, y, z, radius)."""
    shape.add_tube([((x, y, z), (r, 0, 0), (0, r, 0)) for x, y, z, r in path], color, sides)


def add_roots(shape, color, size=1.0):
    for turn in (20, 135, 250):
        way = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0)) * size
        shape.add_tube([(way * .10 + Vector((0, 0, .16)), (.09 * size, 0, 0), (0, .09 * size, 0)), (way * .34 + Vector((0, 0, .01)), (.045 * size, 0, 0), (0, .045 * size, 0))], color, 6)


def tree():  # the oak
    shape, dice = Shape(), random.Random(5)
    branch(shape, [(0, 0, -.05, .27), (0, 0, .10, .215), (.02, 0, .45, .175), (.05, .02, 1.2, .160), (.12, .02, 2.0, .145), (.15, 0, 2.9, .10), (.12, 0, 3.6, .05)])
    add_roots(shape, bark)
    branch(shape, [(.10, 0, 1.75, .09), (-.35, -.18, 2.25, .06), (-.75, -.35, 2.7, .035)])
    branch(shape, [(.12, 0, 1.95, .08), (.55, -.12, 2.35, .055), (.95, -.28, 2.75, .03)])
    for middle, radius, dark in (((.1, 0, 3.25), (1.40, 1.30, 1.05), 0), ((-.85, -.40, 2.72), (.90, .85, .68), 1), ((1.0, -.30, 2.78), (.85, .85, .68), 0),
                                 ((.15, .70, 2.75), (.95, .75, .70), 1), ((.18, .10, 4.25), (.85, .80, .75), 0), ((-.55, .15, 3.85), (.65, .65, .55), 0)):
        add_clump(shape, dice, middle, radius, "leaf", dark)
    return shape


def pine():
    """A long bare trunk, with flat clumps of needles at the top."""
    shape, dice, color = Shape(), random.Random(11), lambda p: bark(p, "pine trunk" if p.z > 1.1 else "trunk")
    branch(shape, [(0, 0, -.05, .25), (0, 0, .12, .20), (.03, 0, 1.1, .165), (-.02, .02, 2.2, .145), (.06, .02, 3.4, .115), (.10, 0, 4.6, .075), (.08, 0, 5.5, .04)], color)
    add_roots(shape, bark, .9)
    branch(shape, [(.02, 0, 2.5, .035), (.32, -.10, 2.62, .025), (.50, -.16, 2.60, .012)], color, 5)  # a dry one
    for middle, radius, dark in (((-.85, -.20, 3.75), (.80, .70, .34), 1), ((.95, -.05, 4.05), (.85, .75, .36), 0), ((.05, .60, 4.20), (.85, .65, .36), 1),
                                 ((-.55, .05, 4.75), (.80, .75, .38), 0), ((.45, -.15, 5.15), (.78, .72, .38), 0), ((.02, .05, 5.70), (.58, .55, .36), 0)):
        x, y, z = middle
        branch(shape, [(.07, 0, z - .55, .06), (x * .5, y * .5, z - .28, .045), (x * .9, y * .9, z - .05, .02)], color, 5)
        add_clump(shape, dice, middle, radius, "pine", dark, leaves=30)
    return shape


def spruce():
    """A cone down to the ground."""
    shape, dice = Shape(), random.Random(12)
    branch(shape, [(0, 0, -.05, .23), (0, 0, .12, .18), (0, 0, 1.5, .14), (0, 0, 3.5, .08), (0, 0, 5.5, .03)])
    add_roots(shape, bark, .85)
    tiers = 8
    for i in range(tiers):
        up = i / (tiers - 1)
        add_tier(shape, dice, (dice.uniform(-.05, .05), dice.uniform(-.05, .05), .55 + 4.55 * up ** .92), 1.42 - 1.12 * up, 1.15 - .40 * up, "spruce")
    return shape


def birch():
    """Thin and white, with a light and narrow crown."""
    shape, dice = Shape(), random.Random(13)
    branch(shape, [(0, 0, -.05, .17), (0, 0, .10, .135)] + [(.05 * math.sin(z * 1.3), .02, z, .125 - .019 * z) for z in (.3, .5, .7, .9, 1.1, 1.3, 1.5, 1.7, 1.9, 2.1, 2.4, 2.7, 3.1, 3.6, 4.2, 4.9)], birch_bark, 8)
    add_roots(shape, lambda p: "birch trunk dark", .6)
    for path in ([(.04, 0, 2.0, .05), (.40, -.15, 2.5, .035), (.62, -.22, 3.0, .02)], [(.02, 0, 2.3, .05), (-.36, -.10, 2.8, .035), (-.55, -.12, 3.3, .02)]):
        branch(shape, path, birch_bark, 6)
    for middle, radius, dark in (((.55, -.20, 2.95), (.55, .50, .62), 0), ((-.50, -.12, 3.20), (.55, .50, .65), 0), ((.05, .38, 3.15), (.60, .48, .70), 1),
                                 ((.10, -.05, 3.95), (.72, .66, .78), 0), ((-.05, .02, 4.90), (.48, .45, .68), 0)):
        add_clump(shape, dice, middle, radius, "birch", dark, leaves=30)
    return shape


def maple():
    """Wide and red."""
    shape, dice = Shape(), random.Random(14)
    branch(shape, [(0, 0, -.05, .25), (0, 0, .10, .20), (-.02, 0, .6, .165), (0, .02, 1.4, .150), (.03, .02, 2.2, .120), (0, 0, 3.2, .07), (0, 0, 3.9, .04)])
    add_roots(shape, bark, .95)
    for x, y in ((-.95, -.15), (.90, -.25), (.10, .70)):
        branch(shape, [(0, 0, 1.45, .08), (x * .5, y * .5, 2.0, .06), (x, y, 2.6, .03)])
    for middle, radius, dark in (((-1.0, -.15, 2.75), (.85, .80, .72), 1), ((.95, -.28, 2.80), (.90, .80, .72), 0), ((.10, .75, 2.90), (1.0, .72, .75), 1),
                                 ((-.45, -.05, 3.65), (.95, .88, .80), 0), ((.55, .05, 3.75), (.88, .85, .75), 0), ((.05, .05, 4.40), (.72, .70, .58), 0)):
        add_clump(shape, dice, middle, radius, "maple", dark)
    return shape


def dead_tree():
    """Gray, without any leaves."""
    shape, dice, color = Shape(), random.Random(15), lambda p: bark(p, "dead trunk")
    branch(shape, [(0, 0, -.05, .26), (0, 0, .10, .20), (.03, 0, .7, .165), (-.03, .02, 1.5, .145), (.05, 0, 2.4, .11), (.16, .02, 3.2, .075), (.12, 0, 4.0, .045), (.22, 0, 4.6, .015)], color)
    add_roots(shape, color)
    for start, turn, long in ((1.5, 200, 1.35), (1.9, -25, 1.45), (2.3, 110, 1.15), (2.7, 165, 1.10), (3.0, -60, 1.0), (3.4, 25, .85), (3.6, 220, .70)):
        out = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0))
        side = Vector((-out.y, out.x, 0))
        at = lambda far, up, beside=0: out * long * far + side * beside * long + Vector((.05, 0, start + up * long))
        thick = .035 + .025 * long
        knee, end = at(.5, .32, dice.uniform(-.08, .08)), at(1, .85, dice.uniform(-.15, .15))
        branch(shape, [(*at(0, 0), thick), (*knee, thick * .7), (*end, .012)], color, 6)
        for beside in (-.30, .28):
            branch(shape, [(*knee, thick * .5), (*at(.85, .50 + dice.uniform(-.1, .15), beside), .010)], color, 5)
    return shape


def stump():
    shape = Shape()
    shape.add_tube([((x, 0, z), (r, 0, 0), (0, r, 0)) for x, z, r in ((0, -.05, .27), (0, .10, .215), (.02, .34, .180))], bark, 9)
    for r, z, color in ((.165, .352, "wood"), (.115, .358, "wood dark"), (.095, .362, "wood"), (.040, .366, "wood dark")):  # the cut, with its rings
        shape.add_tube([((.02, 0, .33), (r, 0, 0), (0, r, 0)), ((.02, 0, z), (r, 0, 0), (0, r, 0))], [color], 9, smooth=False)
    shape.add_tube([((.15, .06, .33), (.05, .01, 0), (-.01, .02, 0)), ((.17, .07, .47), (.012, 0, 0), (0, .008, 0))], ["wood light"], 5, smooth=False)  # a splinter
    add_roots(shape, bark)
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
                    "bush": bush("bush"), "berry_bush": bush("bush", berries=True), "dark_bush": bush("dark"),
                    "pine": pine(), "spruce": spruce(), "birch": birch(), "maple": maple(), "dead_tree": dead_tree()}.items():
    add_object(name, shape, material)
save(ASSETS / "props" / "props.glb")
