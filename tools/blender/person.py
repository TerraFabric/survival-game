# The skeleton, the body, and everything that can be worn. make_survivor.py turns it into a model.
# Clothes are a bit wider than the body and follow the same bones, so they simply cover it.
# The name of a piece of clothing is the id of its item in items.json: that is how the game knows what to show.
import math
import random
from mathutils import Vector
from shapes import Shape

# --- The skeleton: the bone that each bone hangs on, and where it starts and ends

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

# --- Helpers


def limb_ring(start, end, amount, radius, bones, flat=1.0):
    """A ring around the line from start to end."""
    along = (end - start).normalized()
    right = along.cross(Vector((0, 1, 0))).normalized()
    return (start.lerp(end, amount), right * radius, right.cross(along) * radius * flat, bones)


def blend(value, stops):
    """Bone weights along a line. stops: (value, bone), and between two stops it goes from one to the other."""
    for (low, a), (high, b) in zip(stops, stops[1:]):
        if value < high:
            amount = min(max((value - low) / (high - low), 0), 1)
            return {a: 1 - amount, b: amount} if a != b else {a: 1}
    return {stops[-1][1]: 1}


def body_weights(z):
    return blend(z, [(1.00, "Hips"), (1.14, "Spine"), (1.22, "Spine"), (1.34, "Chest")])


# --- Tubes that both the body and the clothes use. wider: how much is added to the radius

TORSO = [(0.89, .172, .126, 0), (0.93, .173, .127, 0), (1.00, .168, .122, 0), (1.08, .154, .110, 0), (1.16, .154, .110, -.003),
         (1.24, .164, .117, -.006), (1.32, .177, .125, -.006), (1.39, .186, .125, -.002), (1.445, .182, .115, .003),
         (1.49, .150, .095, .008), (1.52, .098, .078, .010), (1.555, .072, .070, .008)]  # height, half the width, half the depth, to the back


def add_torso(shape, wider, colors):
    shape.add_tube([((0, y, z), (rx + wider, 0, 0), (0, ry + wider, 0), body_weights(z)) for z, rx, ry, y in TORSO], colors, 20, 0.88)


def add_hips(shape, wider, color):
    shape.add_tube([((0, 0, z), (rx + wider, 0, 0), (0, ry + wider, 0), {"Hips": 1}) for z, rx, ry in
                    [(0.80, .06, .07), (0.84, .150, .108), (0.92, .162, .116), (0.97, .160, .114)]], [color], 16, 0.9)


def add_arm(shape, side, wider, end, colors):
    """From the shoulder down. end: how much of the lower arm it covers, 0 to 1. Below 0 it ends that much above the elbow."""
    x = 1 if side == "L" else -1
    clavicle, upper, lower, hand = (f"{bone}.{side}" for bone in ("Clavicle", "UpperArm", "LowerArm", "Hand"))
    shoulder, elbow, wrist = HEAD[upper], HEAD[lower], HEAD[hand]
    across = limb_ring(shoulder, elbow, 0, 1, {})[1]
    rings = [((x * 0.10, .008, 1.450), across * (.062 + wider), (0, .070 + wider, 0), {"Chest": 0.7, clavicle: 0.3}),
             ((x * 0.155, .009, 1.462), across * (.072 + wider), (0, .074 + wider, 0), {clavicle: 0.8, upper: 0.2})]
    rings += [limb_ring(shoulder, elbow, a, r + wider, b) for a, r, b in
              [(0.08, .074, {clavicle: 0.35, upper: 0.65}), (0.25, .070, {upper: 1}), (0.55, .063, {upper: 1}), (0.85, .057, {upper: 0.85, lower: 0.15})]]
    if end < 0:
        rings = rings[:-1]
    # Around the elbow, the rings follow both bones.
    rings += [limb_ring(elbow, wrist, a, r + wider, b) for a, r, b in
              [(0.0, .057, {upper: 0.5, lower: 0.5}), (0.14, .055, {upper: 0.15, lower: 0.85}), (0.34, .055, {lower: 1}), (0.60, .050, {lower: 1}), (0.92, .042, {lower: 1})] if a < end]
    last = limb_ring(elbow, wrist, end, 1, {lower: 1}) if end >= 0 else limb_ring(shoulder, elbow, 1 + end, 1, {upper: 1})
    size = rings[-1][1].length + 0.003
    rings += [(last[0].lerp(elbow if end >= 0 else shoulder, 0.12), last[1] * size, last[2] * size, last[3]), (last[0], last[1] * size, last[2] * size, last[3])]
    shape.add_tube(rings, [colors[0]] * (len(rings) - 2) + [colors[-1]], 12)


def add_leg(shape, side, wider, end, colors):
    """From the hip down. end: how much of the lower leg it covers, 0 to 1."""
    thigh, shin, foot = (f"{bone}.{side}" for bone in ("Thigh", "Shin", "Foot"))
    hip, knee, ankle = HEAD[thigh], HEAD[shin], HEAD[foot]
    rings = [limb_ring(hip, knee, a, r + wider, b, f) for a, r, b, f in
             [(-0.06, .078, {"Hips": 0.7, thigh: 0.3}, 1.25), (0.08, .088, {"Hips": 0.35, thigh: 0.65}, 1.18), (0.25, .088, {thigh: 1}, 1.1),
              (0.55, .077, {thigh: 1}, 1.08), (0.85, .066, {thigh: 0.85, shin: 0.15}, 1.05)]]
    rings += [limb_ring(knee, ankle, a, r + wider, b, f) for a, r, b, f in
              [(0.0, .064, {thigh: 0.5, shin: 0.5}, 1.08), (0.15, .062, {thigh: 0.15, shin: 0.85}, 1.05), (0.35, .064, {shin: 1}, 1.1),
               (0.60, .061, {shin: 1}, 1.05), (0.85, .058, {shin: 1}, 1.0), (0.93, .059, {shin: 1}, 1.0)] if a <= end]
    shape.add_tube(rings, [colors[0]] * (len(rings) - 2) + [colors[-1]], 12)


FOOT = [(.082, .085, .034), (.070, .110, .042), (.020, .125, .046), (-.040, .112, .045), (-.095, .085, .050), (-.140, .070, .050),
        (-.180, .055, .040), (-.198, .042, .026)]  # from the heel to the toes: how far to the back, the height, half the width


def add_foot(shape, side, wider, bottom, color, outline=FOOT):
    x = 1 if side == "L" else -1
    rings = []
    for y, top, wide in outline:
        top += wider
        middle = (x * (.110 + max(0, -y) * 0.05), y * (1 + wider * 3), (top + bottom) / 2)
        rings.append((middle, (wide + wider, 0, 0), (0, 0, (top - bottom) / 2), blend(-y, [(0.095, f"Foot.{side}"), (0.135, f"Toe.{side}")])))
    shape.add_tube(rings, [color], 10, 0.8)


# --- The body


def make_body():
    shape = Shape()
    add_torso(shape, -0.016, ["skin"])
    add_hips(shape, -0.014, "underwear")
    add_head(shape)
    for side in "LR":
        add_arm(shape, side, -0.014, 0.40, ["skin"])
        add_hand(shape, side)
        add_leg(shape, side, -0.016, 0.0, ["underwear"])
        thigh, shin, foot = (f"{bone}.{side}" for bone in ("Thigh", "Shin", "Foot"))
        shape.add_tube([limb_ring(HEAD[thigh], HEAD[shin], a, r, b) for a, r, b in
                        [(0.4, .064, {thigh: 1}), (0.7, .056, {thigh: 1}), (0.88, .050, {thigh: 0.85, shin: 0.15})]]
                       + [limb_ring(HEAD[shin], HEAD[foot], a, r, b) for a, r, b in
                          [(0.0, .049, {thigh: 0.5, shin: 0.5}), (0.15, .046, {thigh: 0.15, shin: 0.85}), (0.35, .050, {shin: 1}), (0.6, .043, {shin: 1}),
                           (0.9, .033, {shin: 1}), (1.05, .033, {shin: 0.3, foot: 0.7})]], ["skin"], 12)
        add_foot(shape, side, -0.012, 0.002, "skin")
    return shape


def only(shape, keep):
    """The same shape with some of its faces. keep: a function of the middle of a face and its color."""
    part = Shape()
    part.points, part.weights = shape.points, shape.weights
    part.faces = [face for face in shape.faces if keep(sum((shape.points[c] for c in face[0]), Vector()) / 3, face[1])]
    return part


def add_skull(shape):
    # height, half the width, the front and the back
    outline = [(1.520, .056, -.050, .062), (1.575, .055, -.050, .060), (1.590, .052, -.088, .056), (1.605, .056, -.104, .060), (1.630, .066, -.110, .074),
               (1.660, .073, -.108, .088), (1.690, .077, -.106, .097), (1.720, .079, -.102, .102), (1.750, .081, -.108, .104),
               (1.780, .081, -.108, .103), (1.810, .077, -.100, .097), (1.838, .064, -.080, .080), (1.856, .042, -.050, .052), (1.862, .012, -.012, .015)]
    rings = []
    for z, wide, front, back in outline:
        size = 1.07 if z > 1.58 else 1  # slightly larger than life, because it is only a few pixels in the game
        bones = {"Head": 1} if z > 1.58 else {"Neck": 1}
        rings.append(((0, (front + back) / 2 * size, 1.60 + (z - 1.60) * size), (wide * size, 0, 0), (0, (back - front) / 2 * size, 0), bones))
    shape.add_tube(rings, ["skin"], 18)


def add_head(shape):
    add_skull(shape)
    head = {"Head": 1}
    shape.add_tube([((0, -.104, 1.735), (.008, 0, 0), (0, .010, 0), head), ((0, -.128, 1.690), (.014, 0, 0), (0, .018, 0), head),
                    ((0, -.112, 1.678), (.010, 0, 0), (0, .010, 0), head)], ["skin"], 6)  # the nose
    for x in (-1, 1):  # the eyes and the ears
        shape.add_tube([((x * .034, -.104, z), (.013, 0, 0), (0, .009, 0), head) for z in (1.722, 1.736)], ["eye"], 6)
        shape.add_tube([((x * .084, .008, 1.685), (.008, 0, 0), (0, .012, 0), head), ((x * .092, .012, 1.725), (.010, 0, 0), (0, .020, 0), head),
                        ((x * .088, .012, 1.742), (.006, 0, 0), (0, .012, 0), head)], ["skin"], 6)


def add_hand(shape, side):
    x = 1 if side == "L" else -1
    lower, hand = f"LowerArm.{side}", f"Hand.{side}"
    elbow, wrist, tip = HEAD[lower], HEAD[hand], TAIL[hand]
    shape.add_tube([limb_ring(elbow, wrist, a, r, b, f) for a, r, b, f in
                    [(0.25, .043, {lower: 1}, 1), (0.45, .042, {lower: 1}, 1), (0.75, .034, {lower: 1}, 1), (1.0, .028, {lower: 0.5, hand: 0.5}, 1.1)]], ["skin"], 10)
    # A loose fist: the palm, then the fingers curling towards the body.
    rings = []
    for a, r, f, curl in [(0.0, .026, 1.1, 0), (0.25, .029, 1.45, 0), (0.55, .030, 1.5, 0), (0.78, .026, 1.45, 0.5), (0.92, .017, 1.3, 1)]:
        middle, *rest = limb_ring(wrist, tip, a, r, {hand: 1}, f)
        rings.append((middle + Vector((-x * 0.035, -0.01, 0)) * curl, *rest))
    shape.add_tube(rings, ["skin"], 8)
    start = wrist.lerp(tip, 0.2) + Vector((0, -0.035, 0))
    end = wrist.lerp(tip, 0.65) + Vector((-x * 0.02, -0.055, 0))
    shape.add_tube([limb_ring(start, end, a, r, {hand: 1}) for a, r in [(0, .014), (0.6, .013), (1, .008)]], ["skin"], 6)  # the thumb


# --- Hair and beards. The ids are in assets/data/appearance.json, and all of them are plain: the game gives them a color


def hairline(p):
    """Hair starts higher at the front than at the back."""
    front = -p.y / max(p.xy.length, 0.001)  # 1 at the front, -1 at the back
    return 1.795 if front > 0.55 else 1.735 if front > -0.05 else 1.625


def over_head(keep, low, high, color="plain"):
    """A layer over a part of the head. keep: a function of the middle of a face. low and high: how thick it is."""
    skull = Shape()
    add_skull(skull)
    layer = only(skull, lambda p, _: keep(p))
    layer.faces = [(corners, color, smooth) for corners, _, smooth in layer.faces]
    for p in layer.points:
        p += (p - Vector((0, 0, 1.73))).normalized() * random.uniform(low, high)
    return layer


def hair_on_top(low, high):
    return over_head(lambda p: p.z > hairline(p), low, high)


def hanging_hair(shape, outline, sides=14):
    """outline: the height, half the width, half the depth, and how far to the back. Below the chin, it follows the body a bit."""
    shape.add_tube([((0, y, z), (rx, 0, 0), (0, ry, 0), blend(z, [(1.50, "Chest"), (1.62, "Head")])) for z, rx, ry, y in outline], ["plain"], sides, 0.9)


def make_hair():
    long = hair_on_top(0.012, 0.022)
    hanging_hair(long, [(1.80, .095, .060, .052), (1.72, .108, .068, .052), (1.62, .112, .062, .062), (1.52, .118, .050, .088), (1.42, .112, .036, .122), (1.38, .080, .020, .128)])
    ponytail = hair_on_top(0.008, 0.012)
    hanging_hair(ponytail, [(1.815, .018, .018, .120), (1.80, .032, .030, .150), (1.74, .038, .034, .175), (1.62, .036, .030, .178), (1.52, .028, .022, .172), (1.46, .010, .008, .165)], 8)
    bun = hair_on_top(0.008, 0.012)
    bun.add_tube([((0, y, z), (r, 0, 0), (0, r * 0.7, r * 0.7), {"Head": 1}) for y, z, r in
                  [(.105, 1.785, .020), (.125, 1.800, .046), (.150, 1.818, .050), (.172, 1.834, .034), (.180, 1.840, .010)]], ["plain"], 8)
    mohawk = hair_on_top(0.003, 0.004)
    mohawk.add_tube([((0, y, z), (.020, 0, 0), (0, 0, high), {"Head": 1}) for y, z, high in
                     [(-.108, 1.835, .020), (-.090, 1.865, .050), (-.040, 1.895, .062), (.020, 1.895, .062), (.075, 1.870, .060), (.110, 1.810, .050), (.112, 1.750, .030)]], ["plain"], 8, 0.8)
    return {"short": hair_on_top(0.012, 0.028), "shaved": hair_on_top(0.003, 0.004), "curly": hair_on_top(0.034, 0.062),
            "long": long, "ponytail": ponytail, "bun": bun, "mohawk": mohawk}


def make_beards():
    def jaw(p):
        return p.y < -0.02 and 1.59 < p.z < 1.672
    head = {"Head": 1}
    moustache = Shape()
    moustache.add_tube([((x, -.119 + abs(x) * .35, 1.664 - abs(x) * .25), (0, 0, high), (0, .010, 0), head) for x, high in
                        [(-.044, .004), (-.030, .009), (0, .010), (.030, .009), (.044, .004)]], ["plain"], 6)
    long = over_head(jaw, 0.012, 0.018)
    long.add_tube([((0, y, z), (rx, 0, 0), (0, ry, 0), head) for z, rx, ry, y in
                   [(1.635, .066, .040, -.080), (1.58, .062, .036, -.092), (1.52, .046, .026, -.110), (1.47, .022, .014, -.118)]], ["plain"], 10)
    return {"stubble": over_head(jaw, 0.003, 0.004), "moustache": moustache, "full": over_head(jaw, 0.012, 0.020), "long": long}


def make_eyebrows():
    shape = Shape()
    for x in (-1, 1):
        shape.add_tube([((x * .036, -.108, z), (.019, 0, 0), (0, .010, 0), {"Head": 1}) for z in (1.752, 1.762)], ["plain"], 6)
    return shape


def make_looks():
    """The parts of a person without clothes. A hat hides the parts that end with _top."""
    body = make_body()
    parts = {"body": only(body, lambda p, color: color != "skin"), "skin": only(body, lambda p, color: color == "skin"), "eyebrows": make_eyebrows(),
             "bloody_mouth": over_head(lambda p: p.y < -0.05 and 1.60 < p.z < 1.665 and abs(p.x) < 0.05, 0.005, 0.006, "blood dark")}  # of a zombie, over its beard if that is short
    parts["skin"].faces = [(corners, "plain", smooth) for corners, _, smooth in parts["skin"].faces]
    for name, hair in make_hair().items():
        parts[f"hair_{name}"] = only(hair, lambda p, _: p.z <= 1.80)
        parts[f"hair_{name}_top"] = only(hair, lambda p, _: p.z > 1.80)
    for name, beard in make_beards().items():
        parts[f"beard_{name}"] = beard
    return parts


# --- What can be worn


def add_collar(shape, wider, color):
    shape.add_tube([((0, .008 + y, z), (r + wider, 0, 0), (0, r + wider, 0), {"Chest": 1}) for z, r, y in
                    [(1.51, .088, 0), (1.555, .084, .004), (1.575, .080, .010), (1.55, .062, .006)]], [color], 14)


def make_shirt():
    """Open at the front, with something light under it, and the sleeves rolled up."""
    def color(p):
        if p.y < -0.05 and abs(p.x) < 0.028 + max(0, p.z - 1.30) * 0.25 and p.z > 1.02:
            return "undershirt"
        return "shirt dark" if p.z < 0.93 else "shirt"
    shape = Shape()
    add_torso(shape, 0, color)
    add_collar(shape, 0, "shirt dark")
    for side in "LR":
        add_arm(shape, side, 0, 0.36, ["shirt", "shirt dark"])
    return shape


def make_jacket():
    """Thicker than a shirt and closed, with long sleeves."""
    def color(p):
        if p.y < -0.05 and abs(p.x) < 0.018:
            return "zipper"
        return "jacket dark" if p.z < 0.93 or (p.y < -0.05 and 1.02 < p.z < 1.06 and abs(p.x) > 0.06) else "jacket"
    shape = Shape()
    add_torso(shape, 0.007, color)
    add_collar(shape, 0.010, "jacket dark")
    for side in "LR":
        add_arm(shape, side, 0.006, 0.97, ["jacket", "jacket dark"])
    return shape


def make_t_shirt():
    shape = Shape()
    add_torso(shape, 0.002, ["t-shirt"])
    shape.add_tube([((0, .008, z), (r, 0, 0), (0, r, 0), {"Chest": 1}) for z, r in [(1.515, .088), (1.540, .080), (1.535, .062)]], ["t-shirt dark"], 14)
    for side in "LR":
        add_arm(shape, side, 0, -0.30, ["t-shirt", "t-shirt dark"])
    return shape


def make_coat():
    """The thickest one: long, with a collar of fur."""
    def color(p):
        if p.y < -0.05 and abs(p.x) < 0.022:
            return "coat dark"
        return "coat dark" if p.y < -0.05 and 1.00 < p.z < 1.05 and abs(p.x) > 0.06 else "coat"
    shape = Shape()
    add_torso(shape, 0.016, color)
    # Below the hips each half follows its own leg, or the legs would go through it.
    first = len(shape.points)
    shape.add_tube([((0, 0, z), (rx, 0, 0), (0, ry, 0), {}) for z, rx, ry in [(0.98, .190, .144), (0.92, .196, .152), (0.86, .204, .160), (0.80, .212, .168), (0.77, .213, .169)]],
                   lambda p: "coat dark" if p.z < 0.80 else color(p), 20, 0.88)
    for i in range(first, len(shape.points)):
        p = shape.points[i]
        leg = min((0.98 - p.z) / 0.12, 1) * 0.9
        left = min(max(0.5 + p.x / 0.12, 0), 1)
        shape.weights[i] = {"Hips": 1 - leg, "Thigh.L": leg * left, "Thigh.R": leg * (1 - left)}
    shape.add_tube([((0, .010 + y, z), (r, 0, 0), (0, r, 0), {"Chest": 1}) for z, r, y in
                    [(1.49, .112, 0), (1.525, .124, .004), (1.565, .118, .010), (1.590, .096, .014), (1.56, .066, .008)]], ["fur"], 14)
    for side in "LR":
        add_arm(shape, side, 0.014, 0.97, ["coat", "fur"])
    return shape


def make_trousers(color, end=0.93):
    shape = Shape()
    add_hips(shape, 0, color)
    for side in "LR":
        add_leg(shape, side, 0, end, [color, color + " dark"])
    return shape


def make_cargo():
    shape = make_trousers("cargo")
    for side, x in (("L", 1), ("R", -1)):  # the big pockets
        bones = {f"Thigh.{side}": 1}
        shape.add_tube([((x * r, -.005, z), (.022, 0, 0), (0, .052, 0), bones) for z, r in [(.60, .178), (.62, .182), (.72, .186), (.74, .184)]], ["cargo dark"], 8, 0.6)
    return shape


def make_boots():
    shape = Shape()
    for side in "LR":
        shin, foot = f"Shin.{side}", f"Foot.{side}"
        shape.add_tube([limb_ring(HEAD[shin], HEAD[foot], a, r, b, 1.1) for a, r, b in
                        [(0.68, .048, {shin: 1}), (0.72, .053, {shin: 1}), (0.88, .050, {shin: 1}), (1.0, .047, {shin: 0.4, foot: 0.6}), (1.10, .046, {foot: 1})]],
                       ["strap", "boots"], 12)
        add_foot(shape, side, 0, .018, "boots")
        add_foot(shape, side, 0.003, 0, "sole", [(y, .023, wide) for y, _, wide in FOOT])
    return shape


# --- Uniforms


def add_band(shape, low, high, wider, color):
    """Around the torso, such as a belt or a stripe that shines."""
    def ring(z):
        below, above = next((a, b) for a, b in zip(TORSO, TORSO[1:]) if z <= b[0])
        amount = (z - below[0]) / (above[0] - below[0])
        _, rx, ry, y = (a + (b - a) * amount for a, b in zip(below, above))
        return ((0, y, z), (rx + wider, 0, 0), (0, ry + wider, 0), body_weights(z))
    shape.add_tube([ring(z) for z in [low, *(z for z, *_ in TORSO if low < z < high), high]], [color], 20, 0.88)


def add_patch(shape, x, y, low, high, wide, color):
    """Something flat on the chest: a badge, a pocket or a button."""
    shape.add_tube([((x, y, z), (wide, 0, 0), (0, .010, 0), body_weights(z)) for z in (low, high)], [color], 8, 0.6)


def add_limb_band(shape, start, end, places, wider, color, flat=1.0):
    """places: how far along the bone, and the radius there."""
    shape.add_tube([limb_ring(HEAD[start], HEAD[end], a, r + wider, {start: 1}, flat) for a, r in places], [color], 12)


def camouflage(shape):
    def spot(corners):
        p = sum((shape.points[c] for c in corners), Vector()) / len(corners)
        value = math.sin(p.x * 31 + p.z * 17) + math.sin(p.z * 37 - p.y * 23) + math.sin(p.y * 29 + p.x * 13)
        return "camo dark" if value > 0.75 else "camo light" if value < -0.95 else "camo"
    shape.faces = [(corners, spot(corners) if color == "camo" else color, smooth) for corners, color, smooth in shape.faces]
    return shape


def make_police_shirt():
    shape = Shape()
    add_torso(shape, 0.002, lambda p: "ink" if p.y < -0.05 and abs(p.x) < 0.016 and p.z > 1.0 else "police")  # with a tie
    add_collar(shape, 0, "police dark")
    add_band(shape, .925, .965, .008, "ink")  # the belt
    add_patch(shape, 0, -.138, .925, .965, .022, "badge")
    add_patch(shape, .080, -.122, 1.300, 1.350, .022, "badge")
    add_patch(shape, -.080, -.122, 1.285, 1.345, .030, "police dark")
    for side in "LR":
        add_arm(shape, side, 0.001, -0.25, ["police", "police dark"])
    return shape


def make_police_cap():
    """With a stiff, wide top."""
    shape, head = Shape(), {"Head": 1}
    shape.add_tube([((0, .004, z), (r, 0, 0), (0, r * 1.16, 0), head) for z, r in
                    [(1.795, .110), (1.835, .113), (1.868, .142), (1.884, .144), (1.900, .118), (1.906, .020)]], ["ink", "police dark", "police"], 16)
    shape.add_tube([((0, y, z), (wide, 0, 0), (0, 0, .007), head) for y, z, wide in
                    [(-.08, 1.808, .092), (-.14, 1.804, .084), (-.180, 1.792, .056)]], ["ink"], 8, 0.7)
    shape.add_tube([((0, -.146, z), (r, 0, 0), (0, .014, 0), head) for z, r in [(1.826, .014), (1.850, .024), (1.872, .018)]], ["badge"], 8)
    return shape


def make_firefighter_jacket():
    shape = Shape()
    add_torso(shape, 0.012, lambda p: "zipper" if p.y < -0.05 and abs(p.x) < 0.018 else "turnout")
    add_collar(shape, 0.014, "turnout dark")
    add_band(shape, .925, .965, .018, "stripe")
    add_band(shape, 1.235, 1.280, .018, "stripe")
    for side in "LR":
        add_arm(shape, side, 0.010, 0.97, ["turnout", "turnout dark"])
        add_limb_band(shape, f"LowerArm.{side}", f"Hand.{side}", [(.58, .051), (.76, .046)], .016, "stripe")
    return shape


def make_firefighter_trousers():
    shape = make_trousers("turnout")
    for side in "LR":
        add_limb_band(shape, f"Shin.{side}", f"Foot.{side}", [(.50, .063), (.62, .062)], .006, "stripe", 1.08)
    return shape


def make_firefighter_helmet():
    """With a brim that is longer at the back, a ridge over the top and a shield at the front."""
    shape, head = Shape(), {"Head": 1}
    shape.add_tube([((0, y, z), (r, 0, 0), (0, r * 1.18, 0), head) for z, r, y in
                    [(1.806, .112, .004), (1.790, .156, .026), (1.798, .162, .028), (1.820, .122, .006), (1.865, .118, .004), (1.908, .096, .004), (1.932, .058, .004), (1.938, .015, .004)]],
                   ["helmet dark", "helmet dark", "helmet"], 16)
    shape.add_tube([((0, y, z), (.013, 0, 0), (0, 0, .014), head) for y, z in [(-.128, 1.860), (-.090, 1.918), (-.030, 1.944), (.035, 1.944), (.095, 1.918), (.136, 1.860)]], ["helmet dark"], 6)
    shape.add_tube([((0, -.150, z), (r, 0, 0), (0, .012, 0), head) for z, r in [(1.818, .020), (1.850, .036), (1.888, .030)]], ["badge"], 8)
    return shape


def make_military_jacket():
    shape = Shape()
    add_torso(shape, 0.006, ["camo"])
    add_collar(shape, 0.006, "camo dark")
    add_band(shape, .985, 1.030, .013, "camo dark")
    for x in (-.080, .080):
        add_patch(shape, x, -.128, 1.270, 1.340, .034, "camo dark")
    for side in "LR":
        add_arm(shape, side, 0.005, 0.97, ["camo", "camo dark"])
    return camouflage(shape)


def make_military_helmet():
    shape = Shape()
    shape.add_tube([((0, .010, z), (r, 0, 0), (0, r * 1.18, 0), {"Head": 1}) for z, r in
                    [(1.786, .116), (1.778, .128), (1.792, .130), (1.835, .127), (1.880, .112), (1.915, .078), (1.932, .036), (1.935, .010)]],
                   ["camo dark", "camo dark", "camo"], 16)
    return camouflage(shape)


def make_scrubs():
    shape = Shape()
    add_torso(shape, 0.002, ["scrubs"])
    shape.add_tube([((0, .008, z), (r, 0, 0), (0, r, 0), {"Chest": 1}) for z, r in [(1.515, .090), (1.540, .082), (1.535, .062)]], ["scrubs dark"], 14)
    add_patch(shape, .080, -.124, 1.270, 1.335, .032, "scrubs dark")
    for side in "LR":
        add_arm(shape, side, 0.002, -0.25, ["scrubs", "scrubs dark"])
    return shape


def make_chef_jacket():
    """White, with two rows of buttons."""
    shape = Shape()
    add_torso(shape, 0.004, lambda p: "chef dark" if p.z < 0.93 else "chef")
    add_collar(shape, 0.003, "chef dark")
    for x in (-.045, .045):
        for z in (1.08, 1.18, 1.28, 1.38):
            add_patch(shape, x, -.124 if z < 1.2 else -.134, z, z + .024, .012, "ink")
    for side in "LR":
        add_arm(shape, side, 0.003, 0.80, ["chef", "chef dark"])
    return shape


def make_chef_hat():
    shape = Shape()
    shape.add_tube([((0, .006, z), (r, 0, 0), (0, r * 1.14, 0), {"Head": 1}) for z, r in
                    [(1.795, .111), (1.868, .113), (1.890, .136), (1.935, .150), (1.978, .136), (1.996, .090), (2.000, .020)]], ["chef dark", "chef"], 14)
    return shape


def make_shoes(color, sole, thick):
    """Low ones. thick: how high the sole is."""
    shape = Shape()
    for side in "LR":
        shin, foot = f"Shin.{side}", f"Foot.{side}"
        shape.add_tube([limb_ring(HEAD[shin], HEAD[foot], a, r, b, 1.1) for a, r, b in
                        [(0.94, .042, {shin: 0.6, foot: 0.4}), (0.97, .046, {shin: 0.5, foot: 0.5}), (1.10, .045, {foot: 1})]], [color], 12)
        add_foot(shape, side, 0, thick * 0.8, color)
        add_foot(shape, side, 0.003, 0, sole, [(y, thick, wide) for y, _, wide in FOOT])
        if sole == "sneaker white":  # the toes and the laces
            add_foot(shape, side, 0.002, thick * 0.8, sole, [(-.158, .066, .047), (-.180, .056, .040), (-.199, .043, .026)])
            add_foot(shape, side, 0.003, .06, sole, [(-.045, .111, .018), (-.095, .086, .018), (-.125, .075, .016)])
    return shape


def make_slippers():
    """A sole with one wide band over the foot."""
    shape = Shape()
    for side in "LR":
        add_foot(shape, side, 0.003, 0, "slipper dark", [(y, .018, wide) for y, _, wide in FOOT])
        add_foot(shape, side, 0.002, .010, "slipper", [(-.055, .104, .046), (-.095, .086, .050), (-.135, .072, .050)])
    return shape


def make_beanie():
    shape, head = Shape(), {"Head": 1}
    shape.add_tube([((0, .006, z), (r, 0, 0), (0, r * 1.18, 0), head) for z, r in
                    [(1.780, .110), (1.788, .119), (1.822, .121), (1.830, .114), (1.870, .112), (1.910, .094), (1.938, .060), (1.948, .015)]],
                   ["beanie dark", "beanie dark", "beanie dark", "beanie"], 16)
    shape.add_tube([((0, .006, z), (r, 0, 0), (0, r, 0), head) for z, r in [(1.935, .012), (1.948, .030), (1.968, .034), (1.988, .012)]], ["fur"], 8)
    return shape


def make_straw_hat():
    shape = Shape()
    shape.add_tube([((0, .004, z), (r, 0, 0), (0, r * 1.12, 0), {"Head": 1}) for z, r in
                    [(1.806, .108), (1.788, .205), (1.796, .212), (1.816, .116), (1.850, .113), (1.895, .100), (1.918, .070), (1.924, .015)]],
                   ["straw dark", "straw dark", "straw", "beanie dark", "straw"], 18)
    return shape


def make_cap():
    shape, head = Shape(), {"Head": 1}
    shape.add_tube([((0, .004, z), (r, 0, 0), (0, r * 1.18, 0), head) for z, r in
                    [(1.800, .108), (1.830, .114), (1.870, .110), (1.900, .090), (1.918, .056), (1.924, .015)]], ["cap dark", "cap"], 16)
    # The brim, from the forehead to the front.
    shape.add_tube([((0, y, z), (wide, 0, 0), (0, 0, .007), head) for y, z, wide in
                    [(-.08, 1.812, .092), (-.14, 1.812, .088), (-.19, 1.803, .070), (-.215, 1.796, .040)]], ["cap dark"], 8, 0.7)
    return shape


# The parts of each backpack: how far to the side, the colors, the corners around it, and its outline from the bottom to the top.
# The outline has the height, half the width, half the depth, and how far to the back.
def side_pockets(x, color, outline):
    return [(side * x, [color, color, f"{color} dark"], 10, outline) for side in (-1, 1)]


BACKPACKS = {
    "backpack": [
        (0, ["pack"], 16, [(1.03, .105, .050, .175), (1.05, .130, .070, .182), (1.20, .138, .078, .190), (1.36, .132, .070, .185), (1.42, .118, .058, .178)]),
        (0, ["pack dark"], 16, [(1.36, .140, .078, .186), (1.42, .134, .072, .184), (1.465, .100, .050, .176), (1.475, .05, .025, .172)]),
        (0, ["pack", "pack", "pack dark"], 12, [(1.07, .085, .030, .262), (1.09, .098, .040, .264), (1.20, .096, .038, .264), (1.23, .080, .026, .256)]),
    ],
    "medium_backpack": [
        (0, ["cargo"], 16, [(1.00, .115, .055, .178), (1.02, .142, .078, .190), (1.20, .150, .088, .200), (1.40, .146, .082, .196), (1.47, .130, .066, .186)]),
        (0, ["cargo dark"], 16, [(1.41, .154, .090, .198), (1.47, .148, .084, .196), (1.515, .112, .060, .186), (1.526, .06, .03, .180)]),
        (0, ["cargo", "cargo", "cargo dark"], 12, [(1.04, .092, .032, .290), (1.06, .106, .046, .292), (1.22, .104, .044, .292), (1.255, .086, .030, .282)]),
        *side_pockets(.160, "cargo", [(1.04, .026, .040, .195), (1.06, .036, .050, .197), (1.18, .036, .050, .197), (1.21, .026, .038, .195)]),
    ],
    "large_backpack": [
        (0, ["case"], 16, [(.96, .125, .065, .190), (.985, .152, .092, .208), (1.20, .162, .102, .218), (1.44, .158, .096, .212), (1.52, .142, .078, .202)]),
        (0, ["case dark"], 16, [(1.45, .166, .104, .214), (1.52, .160, .098, .212), (1.565, .122, .070, .200), (1.577, .07, .035, .194)]),
        (0, ["case", "case", "case dark"], 12, [(1.00, .100, .034, .326), (1.02, .116, .048, .328), (1.24, .114, .046, .328), (1.28, .094, .032, .318)]),
        *side_pockets(.176, "case", [(1.00, .030, .044, .210), (1.02, .040, .056, .212), (1.26, .040, .056, .212), (1.30, .028, .042, .210)]),
    ],
}


def make_backpack(kind="backpack", worn=True):
    shape = Shape()
    for x, colors, sides, outline in BACKPACKS[kind]:
        shape.add_tube([((x, y, z), (rx, 0, 0), (0, ry, 0), blend(z, [(1.05, "Spine"), (1.30, "Chest")])) for z, rx, ry, y in outline], colors, sides, 0.55)
    if kind == "large_backpack":  # a rolled up blanket on top
        shape.add_tube([((x, .205, 1.622), (0, .050 * r, 0), (0, 0, .050 * r), {"Chest": 1}) for x, r in
                        [(-.190, .8), (-.180, 1), (-.10, 1), (-.085, 1.06), (-.065, 1), (.065, 1), (.085, 1.06), (.10, 1), (.180, 1), (.190, .8)]],
                       ["blanket", "blanket", "strap", "strap", "blanket", "strap", "strap", "blanket", "blanket"], 10)
    if not worn:
        return shape

    for x in (-1, 1):  # the straps go over the shoulders and back under the arms
        path = [Vector((x * a, b, c)) for a, b, c in
                [(.085, .125, 1.45), (.098, .06, 1.518), (.105, .0, 1.526), (.110, -.07, 1.493), (.112, -.124, 1.42), (.114, -.137, 1.33), (.127, -.124, 1.22),
                 (.156, -.05, 1.13), (.150, .06, 1.09), (.11, .12, 1.08)]]
        rings = []
        for i, p in enumerate(path):
            along = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
            right = along.cross((p - Vector((x * 0.05, 0, 1.30))).normalized()).normalized()
            rings.append((p, right * 0.022, right.cross(along) * 0.012, body_weights(p.z)))
        shape.add_tube(rings, ["strap"], 6)
    return shape


def make_parts():
    return {**make_looks(), "shirt": make_shirt(), "jacket": make_jacket(), "jeans": make_trousers("jeans"), "cargo_trousers": make_cargo(),
            "boots": make_boots(), "cap": make_cap(), "t_shirt": make_t_shirt(), "coat": make_coat(), "shorts": make_trousers("shorts", 0.15),
            "shoes": make_shoes("leather", "sole", .020), "sneakers": make_shoes("sneaker", "sneaker white", .034), "slippers": make_slippers(),
            "beanie": make_beanie(), "straw_hat": make_straw_hat(),
            "police_shirt": make_police_shirt(), "police_trousers": make_trousers("police"), "police_cap": make_police_cap(),
            "firefighter_jacket": make_firefighter_jacket(), "firefighter_trousers": make_firefighter_trousers(), "firefighter_helmet": make_firefighter_helmet(),
            "military_jacket": make_military_jacket(), "military_trousers": camouflage(make_trousers("camo")), "military_helmet": make_military_helmet(),
            "scrubs": make_scrubs(), "scrubs_trousers": make_trousers("scrubs"), "chef_jacket": make_chef_jacket(), "chef_hat": make_chef_hat(),
            **{kind: make_backpack(kind) for kind in BACKPACKS}}
