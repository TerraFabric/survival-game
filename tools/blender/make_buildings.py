# Builds assets/buildings/buildings.glb: what the player can build. Every shape has the id of its building in buildings.json.
# Run it from the project folder:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_buildings.py
#
# Keep the tops as high as those of the "shape" boxes in buildings.json: items are placed on those.
# The front is at -y, which is z in the boxes.
import math
import random
import sys
from pathlib import Path
from mathutils import Euler, Vector
sys.path.insert(0, str(Path(__file__).parent))
from shapes import ASSETS, Shape, add_object, beam, save, start_scene

BED_LENGTH = 2.4

# The parts of a house fit together: a storey is 2.8 high, a wall 2 long and a floor 2 x 2. Their sides end flat,
# and a wall is a bit lower than a storey, because a floor or a roof lies on it.
WALL_HIGH, WALL_DEEP = 2.78, .20
ROOF_SLOPE = 1.95 / 4  # how much higher for each unit to the back


def turned(x=0, y=0, z=0):
    return Euler((math.radians(x), math.radians(y), math.radians(z))).to_matrix()


def nail(shape, x, y, z):
    shape.add_box((x, y, z), (.028, .02, .028), "metal dark")


def round_ring(x, y, z, radius):
    return ((x, y, z), (radius, 0, 0), (0, radius, 0))


def fence():
    shape = Shape()
    dice = random.Random(4)
    for x in (-2, 0, 2):  # posts with a cut top, not all perfectly straight
        lean = dice.uniform(-.02, .02)
        shape.add_tube([((x + lean * z, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((-.02, .092), (.98, .084), (1.03, .078), (1.10, .035))],
                       ["fence", "fence light"], 6, smooth=False)
    for z, tilt in ((.45, .012), (.85, -.010)):  # rails, each of two boards that meet at the middle post
        for side in (-1, 1):
            start, end = (side * 2.0, -.105, z - side * tilt), (side * .01, -.105, z + side * tilt * dice.uniform(0, 1.5))
            beam(shape, start, end, .14 + dice.uniform(-.012, .012), "fence light" if side > 0 else "fence", wide=.055)
            beam(shape, Vector(start) + Vector((-side * .3, -.029, .02)), Vector(start) + Vector((-side * dice.uniform(1.0, 1.5), -.029, .025)), .014, "fence dark", wide=.006)
        for x in (-1.95, -.06, .06, 1.95):
            nail(shape, x, -.14, z)
    return shape


def boards(shape, dice, left, right, low, high):
    """A piece of wall: upright boards, a bit different in depth and color, and what is dark between them."""
    count = round((right - left) / .25)
    wide = (right - left) / count
    for i in range(count):
        color = ("board", "board light", "board", "board dark")[dice.randrange(4)]
        shape.add_box((left + (i + .5) * wide, dice.uniform(-.006, .006), (low + high) / 2), (wide - .012, .110, high - low), color)
    shape.add_box(((left + right) / 2, 0, (low + high) / 2), (right - left - .004, .080, high - low - .01), "gap")


def rail(shape, left, right, z):
    """On both sides of a wall."""
    for y in (-.076, .076):
        shape.add_box(((left + right) / 2, y, z), (right - left, .034, .14), "board dark")
        for i in range(round((right - left) / .25)):
            nail(shape, left + .125 + i * .25, y * 1.18, z + .02 * (-1) ** i)


def wall():
    shape = Shape()
    boards(shape, random.Random(6), -1, 1, 0, WALL_HIGH - .08)
    rail(shape, -1, 1, .30)
    rail(shape, -1, 1, WALL_HIGH - .26)
    shape.add_box((0, 0, WALL_HIGH - .06), (2, WALL_DEEP, .12), "board dark")
    return shape


def door():
    """A wall with an opening of 1.2 x 2.6. The player is 2.2 tall."""
    shape = Shape()
    dice = random.Random(13)
    for left, right in ((-1, -.65), (.65, 1)):
        boards(shape, dice, left, right, 0, WALL_HIGH - .08)
        rail(shape, left, right, .30)
        rail(shape, left, right, WALL_HIGH - .26)
    shape.add_box((0, 0, WALL_HIGH - .06), (2, WALL_DEEP, .12), "board dark")
    for x in (-.625, .625):
        shape.add_box((x, 0, 1.33), (.05, WALL_DEEP, 2.66), "board light")
    shape.add_box((0, 0, 2.63), (1.2, WALL_DEEP, .06), "board light")
    return shape


def window():
    """A wall with an opening of 1 x 1.3, and a frame around it."""
    shape = Shape()
    dice = random.Random(14)
    low, high = .90, 2.20
    for left, right in ((-1, -.55), (.55, 1)):
        boards(shape, dice, left, right, 0, WALL_HIGH - .08)
        rail(shape, left, right, .30)
    boards(shape, dice, -.55, .55, high + .05, WALL_HIGH - .08)
    boards(shape, dice, -.55, .55, 0, low - .04)
    rail(shape, -.55, .55, .30)
    rail(shape, -1, 1, WALL_HIGH - .26)
    shape.add_box((0, 0, WALL_HIGH - .06), (2, WALL_DEEP, .12), "board dark")
    for x in (-.55, .55):
        shape.add_box((x, 0, (low + high) / 2), (.10, WALL_DEEP, high - low), "board light")
    for z, high_edge in ((high + .045, .09), (low - .04, .08)):
        shape.add_box((0, 0, z), (1.2, WALL_DEEP, high_edge), "board light")
    return shape


def door_leaf():
    """It turns around x = 0."""
    shape = Shape()
    wide, high, handle = 1.16, 2.56, 1.06
    for i in range(5):
        shape.add_box(((i + .5) * wide / 5, 0, high / 2), (wide / 5 - .008 * (0 < i < 4), .050, high), ("fence", "fence light")[i % 2])
    shape.add_box((wide / 2, 0, high / 2), (wide - .02, .034, high - .02), "gap")
    for y in (-.032, .032):
        for z in (.28, 1.28, 2.28):
            shape.add_box((wide / 2, y, z), (wide - .04, .016, .15), "board dark")
        for z in (.28, 2.28):  # hinges
            shape.add_box((.20, y * 1.25, z), (.40, .012, .05), "iron")
        shape.add_box((handle, y * 1.2, 1.0), (.07, .012, .22), "iron")
        side = 1 if y > 0 else -1
        for z in (.94, 1.06):
            shape.add_box((handle, side * .058, z), (.025, .04, .025), "metal dark")
        shape.add_box((handle, side * .080, 1.0), (.028, .022, .16), "metal")
    return shape


def floor():
    """Each row begins and ends in the same color, so it goes on in the next floor. No gaps between the boards: they flicker in the game."""
    shape = Shape()
    dice = random.Random(15)
    for i in range(8):
        y = -.875 + i * .25
        a, b = dice.uniform(-.75, -.2), dice.uniform(.2, .75)
        ends, middle = dice.sample(("board", "board light", "board", "board dark"), 2)
        for left, right, color in ((-1, a, ends), (a, b, middle), (b, 1, ends)):
            shape.add_box(((left + right) / 2, y, .04), (right - left, .25, .08), color)
    return shape


def stairs():
    """Up to the back. Solid below, so nobody looks under them."""
    shape = Shape()
    dice = random.Random(16)
    for i in range(10):
        front, top = -2 + i * .4, (i + 1) * .28
        shape.add_box((0, front + .2, (top - .04) / 2), (1.94, .398, top - .04), dice.choice(("board", "board dark")))
        nose = .03 if i else 0  # it sticks out over the step below
        shape.add_box((0, front + (.4 - nose) / 2, top - .022), (2, .4 + nose, .044), "board light" if i % 2 else "board")
    for x in (-.985, .985):  # a long board along each side
        beam(shape, (x, -1.45, .175), (x, 1.90, 2.52), .20, "board dark", wide=.03)
    return shape


def roof():
    """Half of a pitched roof, from the eaves at the front to the ridge at the back. Made flat, and then bent up."""
    shape = Shape()
    dice = random.Random(17)
    front, rows = -2.25, 8  # with smaller shingles, the lines around them flicker in the game
    shape.add_box((0, (front + 2) / 2, -.005), (2, 2 - front, .05), "board dark")
    deep = (2 - front) / rows
    for row in range(rows):
        edges = [-1]
        while edges[-1] < .4:
            edges.append(edges[-1] + dice.uniform(.32, .55))
        edges.append(1)
        for left, right in zip(edges, edges[1:]):
            y = front + row * deep
            color = dice.choice(("shingle", "shingle", "shingle light", "shingle dark"))
            shape.add_box(((left + right) / 2, y + deep * .6, .050), (right - left, deep * 1.2, .05), color, turned(x=-4))
    shape.add_box((0, front + .01, -.01), (2, .04, .10), "board")
    shape.add_box((0, 1.93, .095), (2, .14, .03), "shingle dark")  # half of what covers the ridge
    return shape.move(lambda p: Vector((p.x, min(p.y, 2), p.z + (min(p.y, 2) + 2) * ROOF_SLOPE)))


def gable():
    """The triangle below one roof piece. The low end is at -x."""
    shape = Shape()
    boards(shape, random.Random(18), -2, 2, 0, 1.95)
    for y in (-.076, .076):
        beam(shape, (-2.2, y, -.2 * ROOF_SLOPE - .08), (2.2, y, 4.2 * ROOF_SLOPE - .08), .16, "board dark", wide=.034)
    shape.add_box((0, 0, .06), (4, WALL_DEEP, .12), "board dark")
    return shape.move(lambda p: Vector((min(max(p.x, -2), 2), p.y, max(min(p.z, (min(max(p.x, -2), 2) + 2) * ROOF_SLOPE), 0))))


def flat_roof():
    shape = Shape()
    for i in range(8):
        shape.add_box((0, -.875 + i * .25, .04), (2, .246, .08), ("board", "board dark")[i % 2])
    for i in range(2):  # strips of felt, each over the edge of the one before
        for k in range(4):
            shape.add_box((-.75 + k * .5, -.5 + i, .095), (.5, 1, .034), "felt")
        shape.add_box((0, -.965 + i, .115), (2, .07, .010), "felt dark")
    return shape


def crate():
    shape = Shape()
    dice = random.Random(2)
    shape.add_box((0, 0, .34), (.93, .63, .64), "gap")
    for i, z in enumerate((.12, .345, .57)):  # boards around it
        for y in (-.325, .325):
            shape.add_box((0, y, z), (.97, .035, .20), dice.choice(("board", "board light")), turned(y=dice.uniform(-.5, .5)))
        for x in (-.475, .475):
            shape.add_box((x, 0, z), (.035, .62, .20), dice.choice(("board", "board light")))
    for x in (-.455, .455):  # stronger ones at the corners
        for y in (-.345, .345):
            shape.add_box((x, y, .335), (.09, .03, .67), "board dark")
            for z in (.12, .345, .57):
                nail(shape, x, y * 1.045, z)
    for i in range(4):  # the lid
        shape.add_box((0, -.255 + i * .17, .665), (1.0, .160, .03), ("board light", "board", "board light", "board")[i])
    for x in (-.32, .32):
        shape.add_box((x, 0, .672), (.08, .68, .022), "board dark")
    for side in (-1, 1):  # handles of rope
        path = [(-.12, .47), (-.08, .41), (0, .385), (.08, .41), (.12, .47)]
        for (y0, z0), (y1, z1) in zip(path, path[1:]):
            beam(shape, (side * .515, y0, z0), (side * .515, y1, z1), .03, "cloth dark")
    return shape


def workbench():
    shape = Shape()
    dice = random.Random(5)
    for i in range(4):  # the top
        shape.add_box((0, -.2625 + i * .175, .80), (1.6, .168, .10), ("wood", "wood light", "wood", "wood dark")[i])
    for _ in range(9):  # cuts and scratches
        shape.add_box((dice.uniform(-.65, .3), dice.uniform(-.28, .28), .8505), (dice.uniform(.05, .2), .01, .003), "board dark", turned(z=dice.uniform(-50, 50)))
    for x in (-.7, .7):
        for y in (-.27, .27):
            shape.add_box((x, y, .375), (.115, .115, .75), "board")
        beam(shape, (x, -.27, .15), (x, .27, .15), .08, "board dark")
        beam(shape, (x, -.27, .69), (x, .27, .69), .09, "board dark")
    beam(shape, (-.66, .30, .20), (.66, .30, .68), .07, "board dark", wide=.04)  # the brace on the back
    for i in range(3):  # a shelf, with some wood on it
        shape.add_box((0, -.17 + i * .17, .30), (1.32, .160, .05), ("board", "board light", "board")[i])
    for x, y, z, turn in ((-.25, -.05, .355, 4), (-.18, .08, .355, -3), (-.22, .02, .415, 7)):
        shape.add_box((x, y, z), (.75, .13, .055), "wood light", turned(z=turn))
    # The vise: two jaws, a screw and its handle.
    shape.add_box((.50, -.10, .88), (.22, .18, .06), "metal dark")
    shape.add_box((.50, -.06, .945), (.22, .045, .09), "metal")
    shape.add_box((.50, -.17, .945), (.22, .045, .09), "metal")
    shape.add_tube([((.50, y, .90), (.022, 0, 0), (0, 0, .022)) for y in (-.18, -.36)], ["metal light"], 6)
    shape.add_tube([((x, -.35, .90), (0, .014, 0), (0, 0, .014)) for x in (.40, .60)], ["metal dark"], 6)
    return shape


def furnace():
    shape = Shape()
    dice = random.Random(8)
    for x in (-.45, .45):
        for y in (-.35, .35):
            shape.add_box((x, y, .05), (.14, .14, .10), "soot")
    shape.add_box((0, 0, .59), (1.04, .84, 1.02), "plate dark")
    # Plates of scrap, riveted on, with none quite like the next.
    for side in (-1, 1):
        for y, z, wide, high in ((-.20, .34, .42, .48), (.21, .34, .40, .48), (-.10, .84, .62, .48), (.32, .84, .19, .48)):
            shape.add_box((side * .53, y, z), (.03, wide, high), dice.choice(("plate", "rust", "plate")))
            for a in (-1, 1):
                for b in (-1, 1):
                    shape.add_box((side * .55, y + a * (wide / 2 - .04), z + b * (high / 2 - .04)), (.02, .03, .03), "metal light")
    for x, z, wide, high, color in ((-.42, .42, .22, .64, "plate"), (.42, .42, .22, .64, "rust"), (0, .92, 1.06, .34, "plate")):
        shape.add_box((x, -.435, z), (wide, .03, high), color)
        for a in (-1, 1):
            for b in (-1, 1):
                shape.add_box((x + a * (wide / 2 - .04), -.455, z + b * (high / 2 - .04)), (.03, .02, .03), "metal light")
    shape.add_box((0, .435, .59), (1.04, .03, .98), "plate")
    shape.add_box((0, 0, 1.095), (1.10, .90, .03), "plate dark")
    shape.add_box((0, 0, 1.18), (.80, .70, .16), "plate", top=.72)
    # The opening, with the fire in it.
    shape.add_box((0, -.43, .40), (.58, .02, .48), "soot")
    for _ in range(14):
        x, size = dice.uniform(-.22, .22), dice.uniform(.05, .10)
        shape.add_box((x, -.445, .215 + size / 2 + dice.uniform(0, .05)), (size, .03, size), dice.choice(("fire", "fire", "fire light", "soot")), turned(y=dice.uniform(0, 80)))
    for x, high in ((-.13, .15), (-.03, .24), (.06, .17), (.15, .11)):  # flames
        shape.add_tube([((x, -.447, .24), (.05, 0, 0), (0, .008, 0)), ((x + .01, -.447, .24 + high), (.008, 0, 0), (0, .004, 0))], ["fire"], 4, smooth=False)
        shape.add_tube([((x, -.456, .24), (.025, 0, 0), (0, .006, 0)), ((x, -.456, .24 + high * .6), (.005, 0, 0), (0, .003, 0))], ["fire light"], 4, smooth=False)
    shape.add_box((0, -.47, .17), (.64, .10, .04), "metal dark")  # the edge below it
    beam(shape, (-.31, -.46, .66), (.31, -.46, .66), .05, "metal dark")
    # The chimney is an old pipe.
    shape.add_tube([round_ring(.15, .10, z, r) for z, r in ((1.18, .19), (1.27, .19), (1.28, .150), (1.62, .150), (1.63, .172), (1.70, .172), (1.71, .148), (2.03, .148), (2.04, .170), (2.10, .170))],
                   ["plate dark", "plate dark", "rust", "metal dark", "metal dark", "metal dark", "plate", "soot", "soot"], 10)
    shape.add_tube([round_ring(.15, .10, z, .13) for z in (2.05, 2.105)], ["gap"], 10, smooth=False)
    return shape


def anvil():
    shape = Shape()
    bark = lambda p: "bark dark" if math.sin(math.atan2(p.y, p.x) * 7 + p.z * 4) > .4 else "bark"
    shape.add_tube([round_ring(0, 0, z, r) for z, r in ((0, .262), (.08, .245), (.36, .238), (.425, .240))], bark, 14)
    for r, z, color in ((.215, .432, "wood"), (.165, .435, "wood dark"), (.150, .438, "wood")):
        shape.add_tube([round_ring(0, 0, .40, r), round_ring(0, 0, z, r)], [color], 14, smooth=False)
    shape.add_tube([round_ring(0, 0, z, .252) for z in (.30, .35)], ["metal dark"], 14)  # an iron band
    # The anvil: a wide foot, a narrow waist and a flat top, that is .76 high.
    outline = [(.435, .19, .135), (.475, .185, .13), (.52, .11, .075), (.58, .10, .07), (.63, .20, .105), (.65, .27, .12), (.76, .27, .12)]
    shape.add_tube([((-.06, 0, z), (rx, 0, 0), (0, ry, 0)) for z, rx, ry in outline], ["metal dark", "metal dark", "metal dark", "metal dark", "metal", "metal"], 12, .35, smooth=False)
    shape.add_box((-.06, 0, .7585), (.50, .20, .004), "metal light")
    shape.add_tube([((x, 0, z), (0, ry, 0), (0, 0, rz)) for x, z, ry, rz in ((.18, .70, .105, .052), (.30, .705, .080, .045), (.42, .718, .045, .028), (.52, .735, .012, .010))], ["metal"], 9)  # the horn
    shape.add_box((-.25, .04, .761), (.035, .035, .004), "soot")  # a hole for tools
    return shape


def grindstone():
    """The wheel turns around x, and its top is 1.02 high."""
    shape = Shape()
    for x in (-.22, .22):
        for y in (-.34, .34):  # two pairs of legs that lean against each other
            beam(shape, (x, y, 0), (x, y * .16, .74), .075, "board", wide=.06)
        beam(shape, (x, -.27, .20), (x, .27, .20), .06, "board dark", wide=.05)
        shape.add_box((x, 0, .72), (.085, .16, .11), "board light")
    for y in (-.27, .27):
        beam(shape, (-.27, y, .20), (.27, y, .20), .06, "board dark", wide=.05)
    wheel = [((x, 0, .72), (0, r, 0), (0, 0, r)) for x, r in ((-.075, .275), (-.055, .30), (.055, .30), (.075, .275))]
    shape.add_tube(wheel, ["stone", "stone light", "stone"], 18, smooth=False)
    shape.add_tube([((x, 0, .72), (0, .07, 0), (0, 0, .07)) for x in (-.085, .085)], ["stone dark"], 8, smooth=False)
    shape.add_tube([((x, 0, .72), (0, .022, 0), (0, 0, .022)) for x in (-.29, .36)], ["metal dark"], 6)
    beam(shape, (.35, 0, .72), (.35, -.16, .62), .035, "iron")  # the crank
    shape.add_tube([((x, -.16, .62), (0, .024, 0), (0, 0, .024)) for x in (.34, .47)], ["wood"], 6)
    return shape


def well():
    shape = Shape()
    dice = random.Random(9)
    stones = ("stone", "stone", "stone light", "stone dark")
    shape.add_box((0, 0, .30), (1.0, 1.0, .59), "water dark")
    for x, y, wide in ((-.18, -.22, .34), (.20, .05, .26), (-.10, .27, .30)):  # light on the water
        shape.add_box((x, y, .596), (wide, .035, .006), "water light")
    for side in range(4):  # rows of stones around it. Every second row starts at the other corner
        way = turned(z=90 * side)
        for row in range(4):
            start, end = (-.65, .45) if row % 2 else (-.45, .65)
            edges = [start, start + .36 + dice.uniform(-.06, .06), start + .74 + dice.uniform(-.06, .06), end]
            for a, b in zip(edges, edges[1:]):
                color = "moss" if row == 0 and dice.random() < .4 else dice.choice(stones)
                deep = .20 - dice.uniform(0, .015)
                shape.add_box(way @ Vector(((a + b) / 2, -.65 + deep / 2, .10 + row * .2)), (b - a - .012, deep, .190 if row < 3 else .200), color, way)
        shape.add_box(way @ Vector((0, -.55, .395)), (1.24, .15, .78), "gap", way)  # what is dark between them
    for x in (-.55, .55):
        shape.add_box((x, 0, 1.20), (.12, .12, 1.0), "board dark")
        beam(shape, (x, 0, 1.32), (x * .62, 0, 1.60), .06, "board dark")
    shape.add_box((0, 0, 1.65), (1.34, .14, .12), "board")
    # The rope goes around the beam and down to the bucket, that hangs over the water.
    for x in (-.05, 0, .05):
        shape.add_box((x, 0, 1.65), (.04, .165, .145), "cloth dark")
    shape.add_tube([((.05, -.07, z), (.014, 0, 0), (0, .014, 0)) for z in (1.62, 1.13)], ["cloth dark"], 5)
    for a, b in (((-.07, 1.00), (-.02, 1.12)), ((-.02, 1.12), (.12, 1.12)), ((.12, 1.12), (.17, 1.00))):  # its handle
        beam(shape, (a[0], -.07, a[1]), (b[0], -.07, b[1]), .018, "metal dark")
    bucket = [round_ring(.05, -.07, z, r) for z, r in ((.78, .095), (.82, .100), (.84, .103), (.95, .118), (.97, .121), (1.01, .125))]
    shape.add_tube(bucket, ["wood dark", "metal dark", "wood", "metal dark", "wood dark"], 10)
    shape.add_tube([round_ring(.05, -.07, z, .105) for z in (1.0, 1.013)], ["gap"], 10, smooth=False)
    return shape


def bed():
    """The head is at the back, which is +y. Long enough for the person, who is almost 2.2 in the game."""
    shape = Shape()
    dice = random.Random(12)
    half = BED_LENGTH / 2
    for x in (-.455, .455):
        shape.add_box((x, half - .045, .45), (.09, .09, .90), "board dark")
        shape.add_box((x, -half + .045, .26), (.09, .09, .52), "board dark")
        shape.add_box((x, 0, .235), (.06, BED_LENGTH - .16, .17), "board")
    for z, color in ((.42, "board"), (.58, "board light"), (.74, "board")):  # the head board
        shape.add_box((0, half - .045, z), (.84, .045, .150), color, turned(y=dice.uniform(-.5, .5)))
    shape.add_box((0, half - .045, .855), (.98, .075, .07), "board dark")
    shape.add_box((0, -half + .045, .30), (.84, .045, .26), "board")
    long = BED_LENGTH - .18
    shape.add_box((0, 0, .345), (.88, long, .19), "sheet", top=.985)
    for x in (-.442, .442):  # the seam of the mattress
        shape.add_box((x, 0, .35), (.006, long, .016), "sheet dark")
    # The pillow is lower in the middle, where the head lies.
    top = half - .28
    for x, wide, high in ((-.235, .15, .085), (-.10, .14, .060), (.03, .14, .055), (.16, .14, .065), (.27, .10, .080)):
        shape.add_box((x, top, .44 + high / 2), (wide, .36, high), "cloth", top=.97)
    # The blanket covers the lower part, and hangs over the sides.
    low, high = -half + .10, half - 1.02
    middle, size = (low + high) / 2, high - low
    shape.add_box((0, middle, .452), (.94, size, .022), "blanket red")
    for x in (-.472, .472):
        shape.add_box((x, middle, .37), (.018, size, .185), "blanket red", turned(y=2 if x < 0 else -2))
    shape.add_box((0, high - .06, .467), (.95, .17, .016), "sheet")  # folded back at the top
    for k in range(4):  # stripes
        y = low + .12 + k * (size - .36) / 3
        shape.add_box((0, y, .4635), (.945, .055, .004), "blanket dark")
        for x in (-.483, .483):
            shape.add_box((x, y, .37), (.006, .055, .180), "blanket dark", turned(y=2 if x < 0 else -2))
    return shape


def campfire():
    """Not burning: the game adds the flames."""
    shape = Shape()
    dice = random.Random(21)
    shape.add_tube([round_ring(0, 0, z, r) for z, r in ((0, .36), (.022, .33), (.034, .16))], ["burnt", "ash"], 12, smooth=False)
    for i in range(11):  # the stones
        turn = 2 * math.pi * i / 11
        x, y = math.cos(turn) * .405, math.sin(turn) * .405
        long, deep, high = dice.uniform(.105, .125), dice.uniform(.078, .092), dice.uniform(.11, .15)
        way = Vector((-math.sin(turn), math.cos(turn), 0))
        out = Vector((math.cos(turn), math.sin(turn), 0))
        color = dice.choice(("stone", "stone", "stone light", "stone dark"))
        shape.add_tube([((x, y, z * high), way * long * r, out * deep * r) for z, r in ((0, .85), (.35, 1.0), (.75, .85), (1, .45))], [color], 6, smooth=False)
    # Logs that lean on each other over the middle. Their upper ends are black from older fires.
    for i, turn in enumerate((15, 88, 160, 232, 305)):
        way = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0))
        start, end = way * .30 + Vector((0, 0, .045)), way * -.055 + Vector((0, 0, .240 + .008 * i))
        along = (end - start).normalized()
        side = along.cross(Vector((0, 0, 1))).normalized()
        up = side.cross(along)
        rings = [(start.lerp(end, at), side * r, up * r) for at, r in ((0, .044), (.02, .048), (.45, .045), (.75, .042), (1, .034))]
        shape.add_tube(rings, ["wood light", "bark", "bark dark", "burnt"], 7)
    return shape


# --- The city. Its walls are as large as the wooden ones, so all of them fit together.

def bricks(shape, dice, left, right, low, high):
    """Rows of bricks that go through the whole wall. Every second row is shifted."""
    rows = max(round((high - low) / .2), 1)
    for row in range(rows):
        x = left - (.25 if row % 2 else 0)
        while x < right - .001:
            start, end = max(x, left), min(x + .5, right)
            x += .5
            if end - start > .01:
                color = ("brick", "brick", "brick light", "brick dark")[dice.randrange(4)]
                shape.add_box(((start + end) / 2, 0, low + (row + .5) * (high - low) / rows), (end - start, WALL_DEEP - .02 * dice.random(), (high - low) / rows), color)


def siding(shape, dice, left, right, low, high):
    """Painted boards, one above the other. Each hangs over the one below."""
    rows = max(round((high - low) / .28), 1)
    for row in range(rows):
        color = ("paint", "paint light", "paint", "paint dark")[dice.randrange(4)]
        shape.add_box(((left + right) / 2, 0, low + (row + .5) * (high - low) / rows), (right - left, .15, (high - low) / rows), color)
        shape.add_box(((left + right) / 2, 0, low + row * (high - low) / rows + .03), (right - left, .19, .06), color)


def slabs(shape, dice, left, right, low, high):
    """Concrete, with a dark line where two pieces meet."""
    shape.add_box(((left + right) / 2, 0, (low + high) / 2), (right - left, WALL_DEEP - .02, high - low), "concrete")
    for z in (.93, 1.86):
        if low < z < high:
            shape.add_box(((left + right) / 2, 0, z), (right - left, WALL_DEEP - .01, .03), "concrete dark")
    for i in range(3):  # stains
        wide, tall = dice.uniform(.15, .4) * min(right - left, 1), dice.uniform(.2, .5) * min(high - low, 1)
        shape.add_box((dice.uniform(left + wide / 2, right - wide / 2), 0, dice.uniform(low + tall / 2, high - tall / 2)), (wide, WALL_DEEP - .008, tall), dice.choice(("concrete light", "concrete dark")))


def city_wall(fill, top, frame, opening=None):
    """opening: left, right, low and high. The same places as in buildings.json."""
    shape = Shape()
    dice = random.Random(21)
    if opening is None:
        fill(shape, dice, -1, 1, 0, WALL_HIGH - .12)
    else:
        left, right, low, high = opening
        fill(shape, dice, -1, left - .05, 0, WALL_HIGH - .12)
        fill(shape, dice, right + .05, 1, 0, WALL_HIGH - .12)
        fill(shape, dice, left - .05, right + .05, high + .05, WALL_HIGH - .12)
        if low > 0:
            fill(shape, dice, left - .05, right + .05, 0, low - .05)
            shape.add_box(((left + right) / 2, 0, low - .025), (right - left + .1, WALL_DEEP + .05, .05), frame)
        for x in (left - .025, right + .025):
            shape.add_box((x, 0, (low + high) / 2), (.05, WALL_DEEP, high - low), frame)
        shape.add_box(((left + right) / 2, 0, high + .025), (right - left + .1, WALL_DEEP, .05), frame)
    shape.add_box((0, 0, WALL_HIGH - .06), (2, WALL_DEEP, .12), top)
    return shape


DOOR, WINDOW, SHOP_WINDOW = (-.6, .6, 0, 2.6), (-.5, .5, .9, 2.2), (-.85, .85, .5, 2.4)
OPENING_WINDOW = (0, 1, .9, 2.2)  # the part of a window that opens. It turns around x = 0


def pillar():
    shape = Shape()
    shape.add_box((0, 0, WALL_HIGH / 2), (.36, .36, WALL_HIGH), "concrete")
    shape.add_box((0, 0, .1), (.42, .42, .2), "concrete dark")
    shape.add_box((0, 0, WALL_HIGH - .08), (.46, .46, .16), "concrete light")
    return shape


def tile_floor():
    shape = Shape()
    shape.add_box((0, 0, .03), (2, 2, .06), "tile dark")
    for x in range(4):
        for y in range(4):
            shape.add_box((-.75 + x * .5, -.75 + y * .5, .04), (.5, .5, .08), ("tile", "tile dark")[(x + y) % 2])
    return shape


def shelf():
    """High, with four boards."""
    shape = Shape()
    for x in (-.88, .88):
        for y in (-.2, .2):
            shape.add_box((x, y, .9), (.05, .05, 1.8), "metal dark")
    shape.add_box((0, .21, .95), (1.74, .02, 1.6), "enamel dark")
    for z in (.18, .68, 1.18, 1.72):
        shape.add_box((0, 0, z), (1.8, .46, .05), "enamel")
        shape.add_box((0, -.235, z), (1.8, .02, .08), "red dark")
    dice = random.Random(31)
    for z in (.205, .705, 1.205):  # what was left behind
        for i in range(2):
            wide, tall = dice.uniform(.10, .22), dice.uniform(.10, .24)
            shape.add_box((dice.uniform(-.75, .75), dice.uniform(-.08, .1), z + tall / 2), (wide, .14, tall), dice.choice(("paper", "blue", "yellow", "green", "wood")))
    return shape


def fridge():
    shape = Shape()
    shape.add_box((0, .02, .93), (.76, .66, 1.78), "enamel")
    shape.add_box((0, 0, .03), (.70, .62, .06), "iron")
    for z, tall in ((.60, 1.06), (1.50, .62)):
        shape.add_box((0, -.335, z), (.74, .05, tall), "enamel")
        shape.add_box((-.28, -.375, z + (.3 if z < 1 else -.1)), (.04, .04, .26), "metal dark")
    shape.add_box((0, -.32, 1.16), (.75, .03, .03), "enamel dark")
    shape.add_box((.18, -.365, 1.55), (.14, .01, .12), "yellow")
    return shape


def wardrobe():
    shape = Shape()
    shape.add_box((0, .01, 1.0), (1.18, .56, 1.86), "board dark")
    shape.add_box((0, 0, .05), (1.10, .52, .10), "gap")
    shape.add_box((0, 0, 1.96), (1.26, .62, .07), "board")
    for side in (-1, 1):
        shape.add_box((side * .285, -.285, 1.0), (.55, .03, 1.74), "board")
        shape.add_box((side * .285, -.305, 1.42), (.38, .02, .66), "board light")
        shape.add_box((side * .285, -.305, .58), (.38, .02, .66), "board light")
        shape.add_box((side * .05, -.32, 1.0), (.03, .04, .14), "metal")
    return shape


def counter():
    """For a kitchen or a shop."""
    shape = Shape()
    shape.add_box((0, .02, .47), (1.38, .56, .82), "board light")
    shape.add_box((0, .04, .04), (1.34, .50, .08), "gap")
    shape.add_box((0, 0, .91), (1.42, .66, .07), "stone light")
    for side in (-1, 1):
        shape.add_box((side * .345, -.27, .40), (.62, .03, .56), "board")
        shape.add_box((side * .345, -.27, .78), (.62, .03, .14), "board")
        shape.add_box((side * .345, -.295, .78), (.16, .03, .03), "metal")
        shape.add_box((side * .09, -.295, .52), (.03, .03, .12), "metal")
    return shape


def table():
    shape = Shape()
    for x in (-.70, .70):
        for y in (-.36, .36):
            shape.add_box((x, y, .38), (.08, .08, .76), "board dark")
    shape.add_box((0, 0, .70), (1.44, .74, .08), "board dark")
    for i in range(4):
        shape.add_box((0, -.36 + i * .24, .78), (1.60, .236, .05), ("board light", "board")[i % 2])
    return shape


def chair():
    shape = Shape()
    for x in (-.20, .20):
        shape.add_box((x, -.20, .23), (.05, .05, .46), "board dark")
        shape.add_box((x, .20, .50), (.05, .05, 1.0), "board dark")
    shape.add_box((0, 0, .47), (.48, .48, .05), "board light")
    for z in (.70, .90):
        shape.add_box((0, .20, z), (.40, .03, .10), "board")
    return shape


def sofa():
    shape = Shape()
    shape.add_box((0, .02, .20), (1.90, .78, .28), "sofa dark")
    shape.add_box((0, .34, .55), (1.90, .20, .70), "sofa dark", turned(x=-6))
    for side in (-1, 1):
        shape.add_box((side * .90, 0, .38), (.18, .82, .52), "sofa dark")
        shape.add_box((side * .405, -.04, .42), (.79, .66, .18), "sofa")
        shape.add_box((side * .405, .22, .66), (.77, .16, .42), "sofa", turned(x=-8))
        for y in (-.32, .32):
            shape.add_box((side * .86, y, .03), (.08, .08, .06), "gap")
    return shape


def toilet():
    shape = Shape()
    shape.add_tube([((0, -.06, z), (a, 0, 0), (0, b, 0)) for z, a, b in ((0, .13, .20), (.22, .12, .19), (.40, .20, .27), (.44, .20, .27))], ["enamel dark", "enamel", "enamel"], 10)
    shape.add_box((0, -.06, .455), (.36, .46, .03), "enamel")
    shape.add_box((0, .24, .62), (.42, .18, .44), "enamel")
    shape.add_box((0, .24, .85), (.46, .22, .04), "enamel dark")
    shape.add_box((-.12, .14, .76), (.08, .03, .03), "metal")
    return shape


def dumpster():
    shape = Shape()
    shape.add_box((0, 0, .60), (1.80, 1.00, .96), "dumpster")
    for x in (-.84, -.28, .28, .84):
        shape.add_box((x, 0, .58), (.07, 1.06, .90), "dumpster dark")
    shape.add_box((0, 0, 1.05), (1.88, 1.08, .07), "dumpster dark")
    for side in (-1, 1):
        shape.add_box((side * .46, .02, 1.14), (.90, 1.02, .05), "iron", turned(x=-5))
        shape.add_box((side * .96, 0, .74), (.10, .60, .07), "metal dark")
        for y in (-.40, .40):
            shape.add_box((side * .78, y, .07), (.08, .16, .14), "tire")
    return shape


def bench():
    shape = Shape()
    for x in (-.72, .72):
        shape.add_box((x, 0, .20), (.07, .44, .40), "iron")
        shape.add_box((x, .22, .62), (.07, .06, .50), "iron", turned(x=-10))
    for i in range(3):
        shape.add_box((0, -.17 + i * .17, .43), (1.80, .14, .05), ("board", "board light")[i % 2])
    for i in range(2):
        shape.add_box((0, .19 + i * .035, .62 + i * .18), (1.80, .05, .14), ("board light", "board")[i], turned(x=-10))
    return shape


def street_lamp():
    """The arm reaches over the street, to the front."""
    shape = Shape()
    shape.add_tube([((0, 0, z), (radius, 0, 0), (0, radius, 0)) for z, radius in ((0, .14), (.30, .13), (.34, .075), (4.6, .055))], ["iron", "iron", "metal dark"], 8)
    beam(shape, (0, 0, 4.5), (0, -1.1, 4.85), .08, "metal dark", wide=.08)
    shape.add_box((0, -1.25, 4.86), (.26, .60, .12), "metal dark")
    shape.add_box((0, -1.27, 4.72), (.32, .66, .19), "lamp glass")  # deep, or we would not see it from above
    return shape


def car(color):
    """A wreck: it has stood there for a long time. The front is where it drove to."""
    shape = Shape()
    shape.add_box((0, 0, .48), (1.76, 4.20, .42), color)
    shape.add_box((0, 0, .27), (1.66, 4.00, .16), "iron")
    shape.add_box((0, -1.42, .73), (1.66, 1.26, .12), color, turned(x=3))
    shape.add_box((0, 1.78, .73), (1.66, .60, .12), color)
    shape.add_box((0, .28, .96), (1.62, 2.40, .56), "car glass", top=.78)
    shape.add_box((0, .28, 1.27), (1.38, 1.62, .07), color)
    for side in (-1, 1):
        for y in (-.80, .30, 1.36):  # posts between the windows
            shape.add_box((side * .76, .28 + (y - .28) * .85, .98), (.09, .09, .58), color, turned(y=-side * 13))
        for y in (-1.32, 1.32):
            shape.add_tube([((side * x, y, .33), (0, r, 0), (0, 0, r)) for x, r in ((.68, .33), (.90, .33), (.91, .18))], ["tire", "tire", "metal dark"], 10, smooth=False)
        shape.add_box((side * .62, -2.10, .56), (.34, .05, .14), "glass light")
        shape.add_box((side * .66, 2.10, .58), (.26, .05, .14), "red")
        shape.add_box((side * .885, .30, .62), (.02, .20, .04), "metal")
    for y in (-2.13, 2.13):
        shape.add_box((0, y, .36), (1.74, .12, .16), "metal dark")
    dice = random.Random(40)
    for i in range(9):  # rust
        side = dice.choice((-1, 1))
        shape.add_box((side * .87, dice.uniform(-1.9, 1.9), dice.uniform(.34, .62)), (.03, dice.uniform(.10, .36), dice.uniform(.06, .14)), "rust")
    for i in range(4):
        shape.add_box((dice.uniform(-.6, .6), dice.uniform(-1.9, -1.0), .79), (dice.uniform(.15, .4), dice.uniform(.12, .3), .03), "rust", turned(x=3))
    return shape


def pane(opening):
    """The game draws this one see-through. The stripes are the sky in it."""
    left, right, low, high = opening
    wide, tall = right - left, high - low
    shape = Shape()
    shape.add_box(((left + right) / 2, 0, (low + high) / 2), (wide, .02, tall), "pane")
    for at, thick in ((-.16, .13), (.02, .05)):
        shape.add_box(((left + right) / 2 + at * wide, 0, (low + high) / 2 + .1 * tall), (thick, .03, tall * .55), "pane light", turned(y=28))
    return shape


def casing(opening, color):
    """The boards around a window or a door, on both sides of the wall that it is in."""
    left, right, low, high = opening
    middle, shape = (left + right) / 2, Shape()
    for x in (left - .03, right + .03):
        shape.add_box((x, 0, (low + high) / 2), (.06, WALL_DEEP + .07, high - low), color)
    shape.add_box((middle, 0, high + .035), (right - left + .16, WALL_DEEP + .08, .07), color)
    if low > 0:  # a door has none below it
        shape.add_box((middle, 0, low - .03), (right - left + .20, WALL_DEEP + .14, .06), color)
    return shape


def sash(opening, color):
    """The frame around glass that opens."""
    left, right, low, high = opening
    shape = Shape()
    for x in (left + .035, right - .035):
        shape.add_box((x, 0, (low + high) / 2), (.07, .06, high - low), color)
    for z in (low + .035, high - .035):
        shape.add_box(((left + right) / 2, 0, z), (right - left - .14, .058, .07), color)
    for side in (-1, 1):
        shape.add_box((right - .035, side * .045, (low + high) / 2), (.03, .03, .16), "metal")  # the handle
    return shape


def broken_pane(opening):
    """What is left at the edges."""
    left, right, low, high = opening
    shape = Shape()
    dice = random.Random(52)

    def piece(a, b, tip):  # both sides, because the game only shows the one that faces us
        for y, corners in ((-.01, (a, b, tip)), (.01, (b, a, tip))):
            shape.add_face([shape.add_point((x, y, z)) for x, z in corners], "pane light", False)

    for z, way in ((low, 1), (high, -1)):
        x = left
        while x < right - .05:
            end = min(x + dice.uniform(.10, .24), right)
            piece(*((x, z), (end, z))[::way], (dice.uniform(x, end), z + way * dice.uniform(.08, .42)))
            x = end
    for x, way in ((left, -1), (right, 1)):
        z = low
        while z < high - .05:
            end = min(z + dice.uniform(.12, .28), high)
            piece(*((x, z), (x, end))[::way], (x - way * dice.uniform(.05, .26), dice.uniform(z, end)))
            z = end
    return shape


city = {"tile_floor": tile_floor(), "pillar": pillar(), "shelf": shelf(), "fridge": fridge(), "wardrobe": wardrobe(), "counter": counter(), "table": table(),
        "chair": chair(), "sofa": sofa(), "toilet": toilet(), "dumpster": dumpster(), "bench": bench(), "street_lamp": street_lamp(),
        "car_red": car("car red"), "car_blue": car("car blue"), "car_white": car("car white"),
        "shop_window": city_wall(bricks, "concrete dark", "iron", SHOP_WINDOW),
        "shop_glass": casing(SHOP_WINDOW, "iron"), "shop_glass_glass": pane(SHOP_WINDOW), "shop_glass_broken": broken_pane(SHOP_WINDOW)}
for name, fill, top, frame in (("brick", bricks, "concrete dark", "sail"), ("painted", siding, "trim", "trim"), ("concrete", slabs, "concrete dark", "metal dark")):
    city |= {name + "_wall": city_wall(fill, top, frame), name + "_door": city_wall(fill, top, frame, DOOR), name + "_window": city_wall(fill, top, frame, WINDOW)}

material = start_scene()
for name, shape in {
    "fence": fence(), "wall": wall(), "door": door(), "window": window(),
    "wooden_door": casing(DOOR, "board light"), "wooden_door_leaf": door_leaf(),
    "glass_window": casing(WINDOW, "sail"), "glass_window_leaf": sash(OPENING_WINDOW, "sail"), "glass_window_glass": pane(OPENING_WINDOW), "glass_window_broken": broken_pane(OPENING_WINDOW),
    "floor": floor(), "stairs": stairs(), "roof": roof(), "gable": gable(), "flat_roof": flat_roof(),
    "crate": crate(), "workbench": workbench(), "furnace": furnace(), "anvil": anvil(), "grindstone": grindstone(), "well": well(), "bed": bed(), "campfire": campfire(), **city,
}.items():
    add_object(name, shape, material)
save(ASSETS / "buildings" / "buildings.glb")
