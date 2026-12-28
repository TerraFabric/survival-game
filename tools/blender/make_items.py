# Builds assets/items/items.glb: how each item looks when it lies in the world or is held in a hand.
# An item with its own file in tools/blender/items is shown from there instead.
# Every shape has the id of its item in items.json. Run it from the project folder:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_items.py
#
# Items lie on the ground, which is at 0. Long ones lie along x, with the part you hit with at the +x end.
# Keep them about as large as the "shape" boxes in items.json, because those say where the mouse can click.
import math
import random
import sys
from pathlib import Path
from mathutils import Euler, Vector
sys.path.insert(0, str(Path(__file__).parent))
import person
from shapes import ASSETS, Shape, add_object, beam, save, start_scene


def turned(x=0, y=0, z=0):
    return Euler((math.radians(x), math.radians(y), math.radians(z))).to_matrix()


def rod(shape, outline, colors, sides=8, flat=1.0, y=0.0):
    """A tube along x. outline: (x, height of the middle, radius)."""
    shape.add_tube([((x, y, z), (0, r, 0), (0, 0, r * flat)) for x, z, r in outline], colors, sides)


def log():
    shape = Shape()
    outline = [(-.75, .150), (-.74, .150), (-.45, .142), (-.10, .148), (.25, .140), (.55, .146), (.74, .152), (.75, .152)]
    stripes = lambda p: "wood light" if abs(p.x) > .745 else "bark dark" if math.sin(math.atan2(p.z - .15, p.y) * 5 + p.x * 3) > .45 else "bark"
    shape.add_tube([((x, 0, .15), (0, r, 0), (0, 0, r)) for x, r in outline], stripes, 14)
    for x in (-.752, .752):  # the rings of the tree at both ends
        for r, color in ((.125, "wood light"), (.085, "wood dark"), (.068, "wood light"), (.03, "wood dark")):
            end = x + math.copysign((.13 - r) * .03, x)
            shape.add_tube([((x * .99, 0, .15), (0, r, 0), (0, 0, r)), ((end, 0, .15), (0, r, 0), (0, 0, r))], [color], 14, smooth=False)
    shape.add_tube([((.2, -.05, .24), (.035, 0, 0), (0, .035, 0)), ((.24, -.09, .33), (.028, 0, 0), (0, .028, 0))], ["bark dark"], 7)  # a cut branch
    return shape


def plank():
    shape = Shape()
    for y, color in ((-.083, "wood"), (0, "wood light"), (.083, "wood")):  # three strips of grain in one plank
        shape.add_box((0, y, .035), (1.5, .083, .07), color)
    for x, y, length in ((-.4, -.05, .5), (.3, .06, .6), (.55, -.08, .25), (-.6, .09, .2)):
        shape.add_box((x, y, .069), (length, .012, .006), "wood dark")
    return shape


def nails():
    shape = Shape()
    shape.add_box((0, 0, .045), (.22, .17, .09), "rust")
    shape.add_box((0, 0, .088), (.19, .14, .008), "metal dark")
    dice = random.Random(2)
    for _ in range(16):
        x, y, angle = dice.uniform(-.07, .07), dice.uniform(-.05, .05), dice.uniform(0, 180)
        turn = turned(0, dice.uniform(-35, 10), angle)
        shape.add_box(Vector((x, y, .11)), (.11, .012, .012), "metal", turn)
        shape.add_box(Vector((x, y, .11)) + turn @ Vector((.055, 0, 0)), (.008, .032, .032), "metal light", turn)
    return shape


def food():
    shape = Shape()
    outline = [(0, .094), (.012, .100), (.022, .095), (.035, .095), (.20, .095), (.215, .095), (.228, .100), (.240, .096), (.236, .085)]
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in outline],
                   ["metal", "metal", "metal dark", "red", "red dark", "metal", "metal light", "metal"], 14)
    shape.add_tube([((x, -.0955 + abs(x) * .3, .118), (0, .004, 0), (0, 0, .045)) for x in (-.04, 0, .04)], ["paper"], 8)  # the label
    return shape


def bottle(water):
    """Of clear plastic, but nothing can be see-through. Light streaks on its sides make it look like plastic."""
    shape = Shape()
    outline = [(0, .046), (.008, .056), (.06, .058), (.066, .054), (.072, .058), (.12, .058), (.126, .054), (.132, .058), (.185, .058), (.225, .036), (.245, .021), (.262, .020)]

    def color(place):
        kind = "water" if place.z < water else "plastic"
        angle = math.degrees(math.atan2(place.y, place.x)) % 180
        if place.z < .012 or .060 < place.z < .072 or .120 < place.z < .132:  # the bottom and the two grooves
            return f"{kind} dark"
        return f"{kind} light" if 100 < angle < 135 else kind
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in outline], color, 12)
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((.250, .027), (.254, .030), (.294, .030), (.300, .026))], ["red dark", "red", "red"], 10)
    return shape


def chocolate():
    """Half of it is still in its paper."""
    shape = Shape()
    shape.add_box((-.045, 0, .012), (.125, .116, .020), "chocolate")
    for i in range(3):  # the pieces
        for y in (-.039, 0, .039):
            shape.add_box((-.088 + i * .038, y, .028), (.033, .034, .014), "chocolate light" if (i + (y > 0)) % 2 else "chocolate", top=.75)
    shape.add_box((.062, 0, .023), (.096, .130, .046), "red", top=.93)
    shape.add_box((.066, 0, .0465), (.040, .100, .003), "paper")  # the label
    for y, lift, tilt in ((-.047, .030, 24), (-.016, .040, 32), (.016, .034, 20), (.047, .042, 34)):  # the torn edge, and the foil under it
        shape.add_box((.004, y, lift + .010), (.040, .031, .003), "foil", turned(y=tilt))
    shape.add_box((.111, 0, .020), (.010, .126, .026), "red dark")  # where it is closed
    return shape


def berries():
    shape = Shape()
    for x, y, z, radius in ((-.038, -.022, .027, .027), (.028, -.040, .025, .025), (.042, .022, .027, .027), (-.018, .040, .026, .026), (.004, .000, .060, .025)):
        shape.add_berry((x, y, z), radius)
    for side in (-1, 1):  # a leaf, folded a bit along its middle
        points = [shape.add_point(p) for p in ((-.030, .030, .040), (-.062, .062 + side * .002, .062), (-.080 if side < 0 else -.036, .042 if side < 0 else .080, .046), (-.080, .080, .034))]
        shape.add_face((points[0], points[1], points[2]), "green", False)
        shape.add_face((points[1], points[3], points[2]), "green", False)
    return shape


def hammer():
    shape = Shape()
    rod(shape, [(-.25, .045, .034), (-.20, .045, .038), (-.05, .045, .030), (.27, .045, .026)], ["wood dark", "wood"], 8, .8)
    shape.add_box((.25, 0, .05), (.085, .17, .085), "metal")
    shape.add_tube([((.25, y, .05), (r, 0, 0), (0, 0, r)) for y, r in ((-.08, .035), (-.10, .050), (-.155, .050))], ["metal dark", "metal light"], 10)
    for x in (-1, 1):  # the claw
        shape.add_tube([((.25 + x * a, y, .05 - z), (w, 0, 0), (0, 0, .020)) for a, y, z, w in ((.020, .07, 0, .022), (.028, .13, .008, .015), (.034, .165, .024, .007))], ["metal"], 6)
    return shape


def axe_blade(shape, x):
    # Thick at the handle, thin and wide at the edge. The edge is at -y, which is the front.
    for (y0, half0, thick0), (y1, half1, thick1), color in (
            ((.075, .060, .034), (-.06, .055, .034), "metal dark"), ((-.06, .055, .032), (-.20, .085, .018), "metal"), ((-.20, .085, .018), (-.27, .115, .004), "metal light")):
        shape.add_tube([((x, y0, .05), (half0, 0, 0), (0, 0, thick0)), ((x, y1, .05), (half1, 0, 0), (0, 0, thick1))], [color], 4, .3, smooth=False)


def axe():
    shape = Shape()
    shape.add_tube([((x, y, .045), (0, r, 0), (0, 0, r * .75)) for x, y, r in
                    [(-.475, -.030, .030), (-.44, -.026, .042), (-.38, -.005, .034), (-.15, .006, .030), (.15, .0, .030), (.36, -.002, .033), (.475, 0, .033)]],
                   ["wood dark", "wood dark", "wood"], 8)
    axe_blade(shape, .41)
    return shape


def axe_head():
    shape = Shape()
    axe_blade(shape, 0)
    shape.move(lambda p: Vector((p.x, p.y + .09, p.z - .012)))
    shape.add_tube([((0, .09, z), (.026, 0, 0), (0, .040, 0)) for z in (.04, .0725)], ["sole"], 8, smooth=False)  # the hole for the handle
    return shape


def nailed_club():
    shape = Shape()
    rod(shape, [(-.425, .06, .036), (-.40, .06, .040), (-.37, .06, .028), (-.10, .06, .034), (.15, .06, .052), (.38, .06, .060), (.42, .06, .045)],
        ["wood dark", "wood dark", "strap", "wood", "wood", "wood dark"], 9)
    for i in range(9):
        x, angle = .12 + .032 * i, i * 100
        out = turned(angle) @ Vector((0, 1, 0))
        middle = Vector((x, 0, .06))
        shape.add_tube([(middle + out * a, (r, 0, 0), out.cross(Vector((1, 0, 0))) * r) for a, r in ((.03, .009), (.095, .008), (.115, .002))], ["metal light"], 5)
    return shape.move(lambda p: Vector((p.x, p.y, max(p.z, 0))))


def scrap_metal():
    shape = Shape()
    dice = random.Random(9)
    for x, y, z, size, color, turn in (
            (-.08, .02, .04, (.30, .22, .018), "metal dark", (8, -6, 15)), (.09, -.05, .07, (.24, .20, .018), "rust", (-14, 12, -30)),
            (.02, .05, .11, (.26, .09, .022), "metal", (10, 16, 60)), (-.05, -.06, .10, (.14, .16, .014), "rust", (22, -8, 5))):
        shape.add_box((x, y, z), size, color, turned(*turn))
    rod(shape, [(-.17, .15, .022), (.15, .12, .022)], ["metal light"], 8, y=.02)
    return shape.move(lambda p: Vector((p.x, p.y, max(p.z, 0))))


def metal_plate():
    shape = Shape()
    shape.add_box((0, 0, .02), (.50, .36, .04), "metal", top=.97)
    for x in (-.21, .21):
        for y in (-.14, .14):
            shape.add_box((x, y, .045), (.035, .035, .014), "metal light", top=.6)
    shape.add_box((.05, .02, .041), (.22, .010, .003), "metal dark", turned(z=25))  # a scratch
    shape.add_box((-.08, -.06, .041), (.12, .008, .003), "metal dark", turned(z=-15))
    return shape


def rag(light="cloth", dark="cloth dark"):
    shape = Shape()
    dice = random.Random(3)
    for height, size, color in ((.012, 1, light), (.032, .72, dark), (.048, .5, light)):  # crumpled layers
        outline = [(math.cos(a * math.pi / 5) * .17 * size * dice.uniform(.8, 1.1), math.sin(a * math.pi / 5) * .13 * size * dice.uniform(.8, 1.15)) for a in range(10)]
        start = len(shape.points)
        for lift, grow in ((0, 1), (.018, .93)):
            for x, y in outline:
                shape.add_point((x * grow, y * grow, height - .012 + lift * dice.uniform(.6, 1.5)))
        shape.add_face(range(start, start + 10), color, False)
        shape.add_face(range(start + 10, start + 20), color, False)
        for i in range(10):
            j = (i + 1) % 10
            shape.add_face((start + i, start + j, start + 10 + j, start + 10 + i), color, False)
    return shape


def dirty_rag():
    """The same rag, after it was around a wound."""
    shape = rag("dirt", "dirt dark")
    for x, y, z, wide, deep, color in ((.005, -.005, .068, .058, .040, "blood"), (.012, -.010, .071, .030, .020, "blood dark"),
                                       (-.115, -.030, .034, .030, .024, "blood"), (.105, .045, .034, .026, .020, "blood"), (.070, -.070, .036, .022, .017, "blood dark")):
        shape.add_tube([((x, y, h), (wide, 0, 0), (0, deep, 0)) for h in (z - .03, z)], [color], 7, smooth=False)
    return shape


def bandage():
    """A roll that stands up, with a loose end."""
    shape = Shape()
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((0, .046), (.004, .049), (.066, .049), (.070, .046))], ["bandage"], 14)
    for r, z, color in ((.038, .0712, "bandage dark"), (.031, .0722, "bandage"), (.022, .0732, "bandage dark"), (.015, .0742, "bandage"), (.007, .0750, "bandage dark")):
        shape.add_tube([((0, 0, h), (r, 0, 0), (0, r, 0)) for h in (.06, z)], [color], 12, smooth=False)  # the layers, from above
    shape.add_box((.030, -.050, .035), (.062, .005, .066), "bandage", turned(z=8))
    shape.add_box((.062, -.046, .035), (.006, .007, .066), "bandage dark", turned(z=8))
    shape.add_box((.030, -.0535, .035), (.022, .003, .012), "metal", turned(z=8))  # the clip
    return shape


def suture_kit():
    """An open case with thread, a bent needle and tweezers."""
    shape = Shape()
    shape.add_box((0, 0, .009), (.14, .10, .018), "case")
    shape.add_box((0, 0, .0185), (.124, .084, .003), "bandage")
    for x, y, wide, deep in ((0, -.047, .14, .006), (0, .047, .14, .006), (-.067, 0, .006, .10), (.067, 0, .006, .10)):  # its edge
        shape.add_box((x, y, .015), (wide, deep, .030), "case dark")
    for r, z0, z1, color in ((.021, .018, .023, "wood light"), (.016, .023, .043, "blue"), (.021, .043, .048, "wood light"), (.006, .048, .0485, "wood dark")):  # the thread
        shape.add_tube([((-.038, .010, z), (r, 0, 0), (0, r, 0)) for z in (z0, z1)], [color], 10, smooth=color == "blue")
    bent = [Vector((.020 + math.cos(math.radians(a)) * .022, .012 + math.sin(math.radians(a)) * .022, .023)) for a in (-20, 25, 70, 115, 160, 200)]
    for a, b in zip(bent, bent[1:]):
        beam(shape, a, b, .005, "metal dark")
    beam(shape, (-.030, -.010, .024), bent[-1], .003, "blue")
    for side in (-1, 1):
        beam(shape, (-.030, -.030, .023), (.052, -.030 + side * .007, .023), .005, "metal")
    return shape


def splint():
    """Two pieces of wood, with cloth around them."""
    shape = Shape()
    for y, long, shift, color in ((-.033, .40, 0, "wood"), (.033, .385, .006, "wood light")):
        shape.add_box((shift, y, .026), (long, .046, .022), color, turned(z=1.5 if y > 0 else -1))
        shape.add_box((shift - .03, y + .008, .0375), (long * .5, .004, .002), "wood dark")
    for x, wide, tilt in ((-.125, .050, 4), (.005, .040, -5), (.128, .052, 3)):
        shape.add_tube([((x + d, 0, .026), (0, .066, 0), (0, 0, .026)) for d in (-wide / 2, wide / 2)], ["bandage"], 10, .45, smooth=False)
        shape.add_box((x, 0, .0515), (.005, .10, .003), "bandage dark", turned(z=tilt * 3))
    shape.add_box((.018, -.030, .056), (.040, .014, .008), "bandage", turned(z=35))  # the knot
    shape.add_box((.000, -.040, .056), (.036, .012, .008), "bandage", turned(z=-40))
    return shape


def painkillers():
    shape = Shape()
    color = lambda p: "pills light" if 100 < math.degrees(math.atan2(p.y, p.x)) % 180 < 135 else "pills"
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((0, .031), (.004, .034), (.082, .034), (.090, .027))], color, 12)
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((.088, .028), (.090, .030), (.107, .030), (.110, .027))], ["bandage dark", "bandage", "bandage"], 12)
    shape.add_box((0, -.0335, .034), (.034, .006, .026), "paper")  # a small label: a large one would hide the orange in the game
    shape.add_box((0, -.0355, .039), (.026, .005, .006), "red")
    return shape


def magazine(color):
    shape = Shape()
    shape.add_box((0, 0, .020), (.335, .455, .034), "paper")
    shape.add_box((0, 0, .041), (.35, .47, .008), color)
    shape.add_box((-.171, 0, .021), (.010, .47, .042), color)
    shape.add_box((.01, .16, .046), (.27, .08, .004), "paper")  # the title
    shape.add_box((.01, -.06, .046), (.20, .20, .004), "paper")  # a picture
    shape.add_box((.01, -.08, .049), (.14, .10, .003), color + " dark" if color == "red" else "metal dark")
    return shape


def comic():
    """Thinner than a magazine, with a hero in front of a burst of light."""
    shape = Shape()
    shape.add_box((0, 0, .012), (.285, .385, .020), "paper")
    shape.add_box((0, 0, .025), (.30, .40, .006), "yellow")
    shape.add_box((-.147, 0, .014), (.008, .40, .027), "yellow")
    shape.add_box((0, .145, .0295), (.27, .075, .003), "red")  # the title
    for x in (-.09, -.045, 0, .045, .09):
        shape.add_box((x, .145, .0320), (.028, .045, .002), "paper")
    shape.add_box((0, -.045, .0295), (.27, .275, .003), "blue")  # the picture
    for i in range(4):
        shape.add_box((0, -.045, .0318 + i * .0002), (.045, .25, .0015), "yellow", turned(z=22.5 + 45 * i))
    shape.add_box((0, -.10, .0345), (.080, .12, .002), "red")  # the hero, with a cape
    shape.add_box((0, -.085, .0365), (.045, .10, .002), "ink")
    shape.add_box((0, -.015, .0365), (.040, .042, .002), "skin")
    return shape


def whiskey():
    shape = Shape()
    outline = [(0, .042), (.008, .050), (.165, .050), (.195, .042), (.215, .020), (.262, .017)]
    streak = lambda p: "whiskey dark" if p.z < .012 else "whiskey light" if 100 < math.degrees(math.atan2(p.y, p.x)) % 180 < 135 else "whiskey"
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in outline], streak, 12, .6)
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((.255, .021), (.258, .022), (.296, .022), (.300, .019))], ["ink"], 8)
    shape.add_tube([((0, 0, z), (.0525, 0, 0), (0, .0525, 0)) for z in (.045, .055, .125, .135)], ["yellow", "paper", "yellow"], 12, .6)  # the label
    shape.add_box((0, -.0515, .092), (.045, .004, .022), "ink")
    return shape


def torch():
    """Not burning: the game adds the flame at its head, which is at +x."""
    shape = Shape()
    rod(shape, [(-.30, .045, .020), (-.29, .045, .025), (-.10, .045, .023), (.12, .045, .026)], ["wood dark", "wood", "wood dark"], 7)
    wraps = [(.10, .030), (.115, .040), (.145, .043), (.150, .038), (.185, .046), (.190, .041), (.225, .047), (.230, .041), (.262, .043), (.285, .034), (.300, .016)]
    rod(shape, [(x, .045, r) for x, r in wraps], ["cloth dark", "cloth", "strap", "cloth", "strap", "cloth", "burnt", "burnt", "burnt", "burnt"], 9)
    return shape


def lantern():
    """The game adds the light in the middle of the glass, which is .14 high."""
    shape = Shape()

    def ring(z, r):
        return ((0, 0, z), (r, 0, 0), (0, r, 0))
    shape.add_tube([ring(z, r) for z, r in ((0, .080), (.008, .085), (.040, .085), (.052, .070), (.064, .052))], ["red dark", "red", "red", "metal dark"], 12)
    glass = lambda p: "glass light" if 95 < math.degrees(math.atan2(p.y, p.x)) % 180 < 130 else "glass"
    shape.add_tube([ring(z, r) for z, r in ((.062, .048), (.10, .062), (.14, .066), (.18, .060), (.215, .044))], glass, 12)
    shape.add_tube([ring(z, r) for z, r in ((.212, .050), (.222, .056), (.236, .050), (.246, .034), (.262, .034), (.268, .042), (.276, .020))], ["metal dark", "red", "red", "red dark", "red", "red"], 12)
    for side in (-1, 1):  # the frame at both sides, and the handle
        path = [(.078, .045), (.086, .09), (.086, .19), (.052, .232)]
        for a, b in zip(path, path[1:]):
            beam(shape, (side * a[0], 0, a[1]), (side * b[0], 0, b[1]), .014, "red dark")
        handle = [(.052, .236), (.060, .275), (.036, .308), (0, .316)]
        for a, b in zip(handle, handle[1:]):
            beam(shape, (side * a[0], 0, a[1]), (side * b[0], 0, b[1]), .010, "metal dark")
    return shape


def lamp_oil():
    shape = Shape()
    color = lambda p: "oil light" if 100 < math.degrees(math.atan2(p.y, p.x)) % 180 < 135 else "oil"
    outline = [(0, .040), (.006, .045), (.130, .045), (.155, .034), (.170, .017), (.190, .016)]
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in outline], color, 10, .7)
    shape.add_tube([((0, 0, z), (r, 0, 0), (0, r, 0)) for z, r in ((.182, .020), (.185, .021), (.216, .021), (.220, .018))], ["ink"], 8)
    shape.add_tube([((0, 0, z), (.047, 0, 0), (0, .047, 0)) for z in (.035, .105)], ["paper"], 10, .7)  # the label, with a flame on it
    shape.add_box((0, -.047, .064), (.026, .006, .026), "red", turned(y=45))
    return shape


def folded(colors, size, layers):
    """Clothes, folded in a pile."""
    shape = Shape()
    height = size[2] / layers
    for i in range(layers):
        color, shift = colors[i % len(colors)], (i % 2) * .012
        shape.add_tube([((shift, 0, height * (i + a)), (size[0] / 2 * r, 0, 0), (0, size[1] / 2 * r, 0)) for a, r in ((.02, .95), (.3, 1), (.75, 1), (.98, .94))], [color], 16, .35)
    return shape


def folded_top(color, dark):
    shape = folded([color, dark, color], (.40, .32, .13), 3)
    shape.add_tube([((0, .10 + y, z), (r, 0, 0), (0, r * .7, 0)) for z, r, y in ((.12, .085, 0), (.155, .080, .005), (.15, .055, 0))], [dark], 12)  # the collar
    shape.add_box((0, -.05, .131), (.016, .20, .004), "undershirt" if color == "shirt" else "zipper")
    return shape


def folded_trousers(color):
    shape = folded([color, color + " dark"], (.42, .30, .12), 2)
    shape.add_box((0, .11, .120), (.36, .035, .006), "strap")  # a belt
    return shape


def on_ground(shape, turn=0):
    """For things made for the body: down to the ground and to the middle."""
    low = min(p.z for p in shape.points)
    middle = Vector((sum(f(p.x for p in shape.points) for f in (min, max)) / 2, sum(f(p.y for p in shape.points) for f in (min, max)) / 2, low))
    return shape.move(lambda p: turned(z=turn) @ (p - middle))


ITEMS = {
    "log": log(), "plank": plank(), "nails": nails(), "food": food(), "water_bottle": bottle(.20), "empty_bottle": bottle(0), "chocolate": chocolate(), "berries": berries(), "whiskey": whiskey(), "torch": torch(), "lantern": lantern(), "lamp_oil": lamp_oil(),
   
    "hammer": hammer(), "axe": axe(), "rag": rag(), "dirty_rag": dirty_rag(), "bandage": bandage(), "suture_kit": suture_kit(),
    "splint": splint(), "painkillers": painkillers(), "nailed_club": nailed_club(),
    "scrap_metal": scrap_metal(), "metal_plate": metal_plate(), "axe_head": axe_head(),
    "wood_magazine": magazine("green"), "metal_magazine": magazine("red"), "smith_magazine": magazine("blue"), "comic": comic(),
    "shirt": folded_top("shirt", "shirt dark"), "jacket": folded_top("jacket", "jacket dark"),
    "jeans": folded_trousers("jeans"), "cargo_trousers": folded_trousers("cargo"),
    "boots": on_ground(person.make_boots()), "cap": on_ground(person.make_cap()), "backpack": on_ground(person.make_backpack(worn=False), 180),
}

material = start_scene()
for name, shape in ITEMS.items():
    add_object(name, shape, material)
save(ASSETS / "items" / "items.glb")
