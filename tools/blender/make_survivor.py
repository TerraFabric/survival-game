# Builds assets/survivor/survivor.glb: a person with a skeleton, clothes, and the clips that the game plays.
# The shapes are in person.py, and this file has the movement. Run it from the project folder.
# Blender does everything without opening its window:
#
#   & "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python tools/blender/make_survivor.py
#
# The person is as tall as a real one, but the game should draw it 1.15 times larger (the scale of AnimatedModel):
# the camera looks down on people, which makes them look short.
import bpy
import math
import sys
from pathlib import Path
from mathutils import Matrix, Quaternion, Vector
sys.path.insert(0, str(Path(__file__).parent))
from person import BONES, HEAD, make_parts
from shapes import ASSETS, add_object, save, start_scene

material = start_scene()
scene = bpy.context.scene
FPS = scene.render.fps = 30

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

for part, shape in make_parts().items():
    thing = add_object(part, shape, material)
    for name in BONES:
        thing.vertex_groups.new(name=name)
    for i, bones in enumerate(shape.weights):
        for name, weight in bones.items():
            if weight > 0:
                thing.vertex_groups[name].add([i], weight, "REPLACE")
    thing.parent = skeleton
    thing.modifiers.new("Skeleton", "ARMATURE").object = skeleton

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

    def torso(self, lean=0, twist=0, side=0, hip_twist=0, hip_side=0, look=0, gaze=0):
        """lean: to the front. twist: the chest to the left. side: the chest to the left side. look: the head down.
        gaze: the head to the left."""
        self.turns["Hips"] = turn(Z, hip_twist) @ turn(Y, hip_side) @ turn(X, lean * 0.4)
        self.turns["Spine"] = turn(Z, (hip_twist + twist) / 2) @ turn(Y, side / 2) @ turn(X, lean * 0.7)
        self.turns["Chest"] = turn(Z, twist) @ turn(Y, side) @ turn(X, lean)
        self.turns["Neck"] = turn(Z, twist * 0.5) @ turn(X, lean * 0.7 + 4)
        self.turns["Head"] = turn(Z, twist * 0.15 + gaze) @ turn(X, lean * 0.25 + look)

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

    def shoulder(self, side, front=0, up=0):
        """Moves the shoulder itself, in degrees. Call it before arm or point, because the arm hangs on it."""
        x = 1 if side == "L" else -1
        self.turns[f"Clavicle.{side}"] = self.turned("Chest") @ turn(Z, -x * front) @ turn(Y, -x * up)

    def arm(self, side, swing, bend, out=7, inward=0):
        """swing: the upper arm to the front. bend: the elbow. out: away from the body. inward: the lower arm in front of the belly.
        All in degrees."""
        x = 1 if side == "L" else -1
        chest = self.turned("Chest")
        down = turn(X, -swing) @ turn(Y, -x * out) @ Vector((0, 0, -1))
        elbow = turn(X, -swing) @ Vector((0, 1, 0))
        lower = turn(Z, -x * inward) @ turn(X, -swing - bend) @ turn(Y, x * bend * 0.12) @ turn(Y, -x * out) @ Vector((0, 0, -1))
        behind = turn(Z, -x * inward) @ turn(X, -swing - bend) @ Vector((0, 1, 0))  # of the lower arm. With the elbow it would flip at a right angle
        half = turn(Z, twist_only(chest))
        for bone, direction, back, rest in ((f"UpperArm.{side}", down, elbow, HEAD[f"LowerArm.{side}"] - HEAD[f"UpperArm.{side}"]),
                                      (f"LowerArm.{side}", lower, behind, HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"])):
            self.turns[bone] = half @ facing(direction, back) @ facing(rest, Y).inverted()

    def leg(self, side, ankle, pitch=0, toe=0, out=5, yaw=0):
        """ankle: where it goes. pitch: the heel up, in degrees. toe: how far the toes bend back up. out: the toes away from
        the other foot. yaw: the knee and the foot to the left."""
        x = 1 if side == "L" else -1
        turned = turn(Z, x * out + yaw)
        self.point(f"Thigh.{side}", f"Shin.{side}", ankle, turned @ Vector((0, -1, 0.05)))
        self.turns[f"Foot.{side}"] = turned @ turn(X, pitch)
        self.turns[f"Toe.{side}"] = turned @ turn(X, pitch - toe)

    def aim(self, side, handle):
        """Turns the hand, so that what it holds points in this direction. A tool sticks out at the side of the thumb."""
        rest = HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"]
        arm = self.turned(f"LowerArm.{side}") @ rest
        self.turns[f"Hand.{side}"] = facing(handle, arm) @ facing(Vector((0, -1, 0)), rest).inverted()

    def grip(self, side, down):
        """Holds something with a stiff wrist, so it moves along with the lower arm. down: how far the wrist is bent to the ground,
        in degrees. At 0, a tool sticks out straight from the arm. Better than aim when the arm swings a lot: there the wrist has
        to turn all the time, and it flips when the arm points the same way as the tool."""
        lower = self.turned(f"LowerArm.{side}")
        arm = (lower @ (HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"])).normalized()
        out = lower @ Vector((0, -1, 0))
        out = (out - arm * out.dot(arm)).normalized()
        self.aim(side, out * math.cos(math.radians(down)) + arm * math.sin(math.radians(down)))


def twist_only(rotation):
    front = rotation @ Vector((0, -1, 0))
    return math.degrees(math.atan2(front.x, -front.y))


def facing(direction, side):
    """The rotation that has its z along the direction, and its y as close to side as possible."""
    z = direction.normalized()
    x = side.cross(z).normalized()
    return Matrix((x, z.cross(x), z)).transposed().to_quaternion()


ANKLE = 0.09                                     # its height when the foot is flat on the ground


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


SCALE = 1.15                                     # how much larger the game draws him, so its speeds are smaller for him


def gait(at, speed, seconds, way=0, stance=0.60, lift=0.05, strike=18, push=42, width=0.085):
    """The legs and hips of a walk, for all directions. speed: units per second in the game. way: where he goes compared to
    where he looks, in degrees to the left. 0 is to the front, 90 to the left and 180 back."""
    pose = PoseMaker()
    back = abs(way) > 91
    if back:  # like a walk to the front in a film that plays backwards
        way, at = way - math.copysign(180, way), stance - at
    ahead, aside = math.cos(math.radians(way)), math.sin(math.radians(way))
    side = abs(aside)
    twist = max(-24, min(24, way * 0.6))  # the hips turn a bit to where he goes
    swing, around = math.cos(2 * math.pi * at), math.sin(2 * math.pi * at)  # swing is 1 when the left foot lands
    pose.torso(lean=(1 if back else 4) - side, twist=6 * swing * ahead + twist * 0.25, side=1.5 * around, hip_twist=twist - 6 * swing * ahead,
               hip_side=-3 * around, look=2, gaze=-twist * 0.25)
    pose.hips = Vector((0.022 * around, 0, 0.945 - 0.012 * side - 0.018 * math.cos(4 * math.pi * at)))
    for foot, shift in (("L", 0), ("R", 0.5)):
        x = 1 if foot == "L" else -1
        front, height, pitch = step((at + shift) % 1, stance, speed / SCALE * seconds, lift, strike * ahead, push * ahead)
        ankle = Vector((x * (width + 0.075 * side) + front * aside, -front * ahead, height))
        pose.leg(foot, ankle, pitch, max(pitch, 0) * 0.8, yaw=twist)
    return pose


def walk(at):
    pose = gait(at, 2.0, CLIPS["Walk"][0])
    swing_arms(pose, at, 24, 9)
    return pose


def swing_arms(pose, at, swing, elbow):
    """The arms go against the legs, and a bit later than them."""
    late = math.cos(2 * math.pi * (at - 0.04))
    for side, x in (("L", 1), ("R", -1)):
        pose.shoulder(side, -7 * swing / 24 * late * x)
        pose.arm(side, 1 - swing * late * x, 20 - elbow * late * x, 7, inward=6)
    pose.aim("R", Vector((0, -1, -0.1 - 0.15 * late)))  # so a tool in his hand stays level


def slow_step(way, seconds):
    """A careful step, for when he looks around. The arms stay closer to the body."""
    def make(at):
        ahead = math.cos(math.radians(way))
        pose = gait(at, 1.1, seconds, way, 0.62, 0.05, 12, 30)
        swing_arms(pose, at, 11 * ahead, 4)
        return pose
    return seconds, make


def run(at, tool=False):
    """tool: with something in the right hand. That arm stays bent at his side and swings only a bit, so a long tool doesn't wave around."""
    pose, stance = PoseMaker(), 0.33
    swing, around = math.cos(2 * math.pi * (at - 0.04)), math.sin(2 * math.pi * at)
    pose.torso(lean=10 + 1.5 * math.cos(4 * math.pi * (at - 0.1)), twist=(6 if tool else 9) * swing, side=1.5 * around, hip_twist=-8 * swing, hip_side=-3 * around, look=1)
    pose.hips = Vector((0.010 * around, 0.01, 0.925 - 0.026 * math.cos(4 * math.pi * (at - 0.165))))
    for side, shift in (("L", 0), ("R", 0.5)):
        x, phase = 1 if side == "L" else -1, (at + shift) % 1
        front, height, pitch = step(phase, stance, 4.0 / SCALE * CLIPS["Run"][0], 0.09, 3, 46)
        front -= 0.09  # he lands with the foot almost under him, and pushes off far behind him
        if phase > stance:  # the heel comes up behind him, then the knee goes to the front
            t = (phase - stance) / (1 - stance)
            height += 0.03 * math.sin(math.pi * min(t / 0.75, 1)) ** 2
            pitch += 22 * math.sin(math.pi * min(t / 0.75, 1))
        toe = max(pitch, 0) * (0.5 if phase < stance else 0.5 + 0.2 * math.sin(math.pi * t))
        if phase > stance:  # high enough for the ball of the foot and the toes, or they go through the ground
            up, tip = math.radians(pitch), math.radians(pitch - toe)
            height = max(height, 0.06 * math.cos(up) + 0.125 * math.sin(up) + 0.075 * math.sin(tip) + 0.02 * math.sin(math.pi * t))
        pose.leg(side, Vector((x * 0.06, -front, height)), pitch, toe, out=3)
    for side, x in (("L", 1), ("R", -1)):
        still = tool and side == "R"
        pose.shoulder(side, -(4 if still else 8) * swing * x)
        if still: pose.arm(side, -16 + 9 * swing, 66 + 4 * swing, 15, inward=4)
        else: pose.arm(side, -16 - 30 * swing * x, 86 - 8 * swing * x, 10, inward=9)
        pose.grip(side, 38)
    return pose


def run_with_tool(at):
    return run(at, True)


def stand(pose, crouch=0.0, wide=0.115):
    pose.hips += Vector((0, 0, -crouch))
    for side, x, y in (("L", 1, -0.03), ("R", -1, 0.05)):
        pose.leg(side, Vector((x * wide, y + 0.015, ANKLE)), out=10)


def idle(at):
    """He breathes three times, while his weight goes from one leg to the other and he looks around a bit."""
    pose = PoseMaker()
    breath, weight = math.sin(6 * math.pi * at), math.sin(2 * math.pi * at)
    pose.torso(lean=3 + 1.0 * breath, twist=2 + 2 * weight, side=-1.5 * weight, hip_side=-2.5 * weight, look=3 + breath,
               gaze=9 * math.sin(2 * math.pi * at + 0.9) + 4 * math.sin(4 * math.pi * at))
    pose.hips += Vector((0.026 * weight, 0, 0))
    stand(pose, 0.010 + 0.002 * breath)
    for side, x in (("L", 1), ("R", -1)):
        pose.shoulder(side, 0, 1.5 * breath)
        pose.arm(side, 3 + breath + 2 * weight * x, 17 + 1.5 * breath, 8, inward=8)
    return pose


def slash(at):
    """Chops with both hands: up over the right shoulder, then down to the front. It hits at 0.45."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.28, -1), (0.45, 1), (0.58, 0.9), (1, 0)], at)  # -1 is raised, 1 is the hit
    pose.torso(lean=10 + 13 * power, twist=4 + 34 * power, hip_twist=14 * power, look=4)
    pose.hips += Vector((0.03 * power, -0.05 * power, 0))
    stand(pose, 0.035 + 0.03 * max(power, 0), 0.17)
    # The way of the hands: in front of him, over the right shoulder, the hit.
    ready, raised, hit = Vector((-0.02, -0.40, 1.12)), Vector((-0.27, -0.03, 1.74)), Vector((0.06, -0.56, 1.10))
    if at < 0.28: hands = ready.lerp(raised, smooth(at / 0.28)) + Vector((0, -0.10, 0)) * math.sin(math.pi * at / 0.28)
    elif at < 0.45: hands = raised.lerp(hit, ((at - 0.28) / 0.17) ** 1.5) + Vector((0, -0.18, 0.08)) * math.sin(math.pi * (at - 0.28) / 0.17)
    elif at < 0.58: hands = hit
    else: hands = hit.lerp(ready, smooth((at - 0.58) / 0.42))
    pose.point("UpperArm.L", "LowerArm.L", hands + Vector((0.04, 0.02, -0.06)), Vector((0.8, 0.3, -0.7)))
    pose.point("UpperArm.R", "LowerArm.R", hands + Vector((-0.04, -0.02, 0.06)), Vector((-0.8, 0.3, -0.5)))
    # The way of the axe: up in front of him, back over the shoulder, and to the front.
    ready, raised, hit = Vector((-0.2, -0.7, 0.7)), Vector((-0.35, 0.55, 0.75)), Vector((0.35, -0.85, 0.30))
    if at < 0.28: handle = ready.lerp(raised, smooth(at / 0.28))
    elif at < 0.45: handle = raised.lerp(hit, ((at - 0.28) / 0.17) ** 1.5) + Vector((-0.2, 0, 0.6)) * math.sin(math.pi * (at - 0.28) / 0.17)
    elif at < 0.58: handle = hit
    else: handle = hit.lerp(ready, smooth((at - 0.58) / 0.42))
    pose.aim("L", handle)
    pose.aim("R", handle)
    return pose


def carry(at):
    """The left hand under something long on the left shoulder, see onShoulder in player_outfit.cpp. The game only takes the
    left arm from this clip, and the rest from Idle, Walk or Run. The chest is not turned, because the thing moves along with it."""
    pose = PoseMaker()
    stand(pose, 0.007)
    pose.arm("R", 4, 20, 9)
    pose.point("UpperArm.L", "LowerArm.L", Vector((0.35, -0.23, 1.455)), Vector((0.5, -0.35, -1)))
    fingers, thumb = Vector((-0.25, -1, 0.25)), Vector((1, -0.25, 0.1))  # so the palm is up
    pose.turns["Hand.L"] = facing(thumb, fingers) @ facing(Vector((0, -1, 0)), HEAD["Hand.L"] - HEAD["LowerArm.L"]).inverted()
    return pose


def hold_light(at):
    """A torch or a lantern in the left hand, in front of the shoulder. Like Carry, the game only takes the left arm from it."""
    pose = PoseMaker()
    sway = math.sin(2 * math.pi * at)
    stand(pose, 0.007)
    pose.arm("R", 4, 20, 9)
    pose.point("UpperArm.L", "LowerArm.L", Vector((0.27 + 0.004 * sway, -0.30, 1.33 + 0.006 * sway)), Vector((0.5, 0.1, -1)))
    fingers, thumb = Vector((-0.25, -1, 0)), Vector((0.10, -0.30, 1))  # what is in the hand points up, and a bit away from his face
    pose.turns["Hand.L"] = facing(thumb, fingers) @ facing(Vector((0, -1, 0)), HEAD["Hand.L"] - HEAD["LowerArm.L"]).inverted()
    return pose


def sleep(at):
    """On his back, with the right hand on his belly. He is posed as if he stands, and then laid down: the head goes to
    the back, the middle of him is at 0, and his back is on the ground."""
    pose = PoseMaker()
    breath = math.sin(2 * math.pi * at)
    pose.hips = HEAD["Hips"] + Vector((0, -0.135, -0.94))
    pose.turns["Chest"] = turn(X, 1.2 * breath)
    pose.turns["Neck"], pose.turns["Head"] = turn(X, 9), turn(Z, 14) @ turn(X, 13)  # on the pillow, a bit to the side
    for side, x, out in (("L", 1, 0.15), ("R", -1, 0.12)):
        pose.leg(side, Vector((x * out, 0.045 - 0.135, ANKLE - 0.94 + 0.015)), pitch=32, out=28)
    pose.arm("L", -7, 14, 17)
    pose.point("UpperArm.R", "LowerArm.R", Vector((-0.10, -0.140 - 0.135 - 0.008 * breath, 1.10 - 0.94)), Vector((-1, 0.55, 0)))
    fingers, thumb = Vector((1, 0.10, -0.12)), Vector((0.1, 0, 1))  # flat on the belly
    pose.turns["Hand.R"] = facing(thumb, fingers) @ facing(Vector((0, -1, 0)), HEAD["Hand.R"] - HEAD["LowerArm.R"]).inverted()
    for bone in pose.turns:
        pose.turns[bone] = turn(X, -90) @ pose.turns[bone]
    return pose


def path(keys, at):
    """A place that goes through keys: (moment, place). It only stops where two keys are the same."""
    keys = [(t, Vector(place)) for t, place in keys]
    if at <= keys[0][0]: return keys[0][1]
    for i, ((t0, a), (t1, b)) in enumerate(zip(keys, keys[1:])):
        if at > t1: continue
        def speed(j):
            if j in (0, len(keys) - 1): return Vector((0, 0, 0))
            (before, p), (now, q), (after, r) = keys[j - 1:j + 2]
            return Vector((0, 0, 0)) if p == q or q == r else (r - p) / (after - before)
        t, long = (at - t0) / (t1 - t0), t1 - t0
        return (a * (2 * t**3 - 3 * t**2 + 1) + speed(i) * long * (t**3 - 2 * t**2 + t) + b * (3 * t**2 - 2 * t**3) + speed(i + 1) * long * (t**3 - t**2))
    return keys[-1][1]


def moved(seconds, leaves, lands):
    """What the game does by itself while he jumps, the same as in vault.cpp: how far he is and how high.
    Most of the time he starts half a unit before the obstacle, and lands half a unit behind it."""
    amount = min(max((seconds - leaves) / (lands - leaves), 0), 1)
    amount = (amount + smooth(amount)) / 2
    return Vector((0, -(amount - 0.5) * 1.24, 0.25 * 4 * amount * (1 - amount))) / SCALE


# In the clips below, 0 in y is the middle of the obstacle, and its top is at 0.80. So a hand or a foot stays where it is
# in the world, while the game moves him.

def over_fence(at):
    """The left hand on the fence, the right leg over it first, and then the left one. He goes on without stopping."""
    pose, t = PoseMaker(), at * CLIPS["Vault"][0]
    here = moved(t, 0.04, 0.62)
    lean = curve([(0, 6), (0.27, 40), (0.40, 38), (0.68, 10), (0.75, 5)], t)
    over = curve([(0.05, 0), (0.28, 1), (0.40, 1), (0.60, 0)], t)
    pose.torso(lean=lean, twist=4 - 14 * over, side=20 * over, hip_twist=-16 * over, hip_side=24 * over, look=2 - 14 * over, gaze=6 * over)
    pose.hips = Vector((-0.05 * over, here.y, path([(0, (0, 0, 0.94)), (0.09, (0, 0, 0.89)), (0.33, (0, 0, 1.18)), (0.56, (0, 0, 0.88)), (0.75, (0, 0, 0.94))], t).z)) - here
    right = path([(0, (-0.10, 0.56, ANKLE)), (0.05, (-0.10, 0.56, ANKLE)), (0.18, (-0.30, 0.38, 0.62)), (0.28, (-0.42, 0.02, 1.00)), (0.38, (-0.32, -0.36, 0.66)),
                  (0.51, (-0.11, -0.52, ANKLE)), (0.75, (-0.11, -0.52, ANKLE))], t)
    left = path([(0, (0.10, 0.50, ANKLE)), (0.13, (0.10, 0.50, ANKLE)), (0.21, (0.08, 0.52, 0.20)), (0.32, (-0.12, 0.30, 0.74)), (0.40, (-0.22, 0.00, 0.99)), (0.49, (-0.02, -0.36, 0.58)),
                 (0.63, (0.11, -0.62, ANKLE)), (0.75, (0.11, -0.62, ANKLE))], t)
    pose.leg("R", right - here, curve([(0.03, 0), (0.12, 35), (0.28, 10), (0.44, -8), (0.53, 0)], t), out=10 + 14 * over)
    pose.leg("L", left - here, curve([(0.08, 0), (0.20, 50), (0.40, 30), (0.55, -6), (0.65, 0)], t), out=8 - 10 * over)
    reach = curve([(0, 0), (0.13, 1), (0.42, 1), (0.60, 0)], t)
    pose.shoulder("L", 14 * reach, 6 * over)
    pose.arm("L", 8 - 20 * (t > 0.4) * (1 - reach), 25, 9)
    pose.point("UpperArm.L", "LowerArm.L", pose.place("Hand.L").lerp(Vector((0.36, 0.00, 0.89)) - here, reach), Vector((0.7, 0.7, 0.1)))
    pose.arm("R", 6 + 30 * over, 24 + 30 * over, 10 + 38 * over)
    return pose


def through_window(at):
    """Both hands on the sill and the right foot on it, then through with the head down, and the left foot on the ground first."""
    pose, t = PoseMaker(), at * CLIPS["Vault_Window"][0]
    here = moved(t, 0.12, 0.90)
    lean = curve([(0, 6), (0.18, 26), (0.45, 74), (0.66, 54), (0.95, 12), (1.10, 5)], t)
    inside = curve([(0.10, 0), (0.40, 1), (0.62, 1), (0.92, 0)], t)
    pose.torso(lean=lean, twist=-8 * inside, side=5 * inside, hip_twist=-10 * inside, look=-10 * inside)
    pose.hips = Vector((0.03 * inside, here.y + 0.10 * inside, path([(0, (0, 0, 0.94)), (0.14, (0, 0, 0.90)), (0.46, (0, 0, 1.30)), (0.60, (0, 0, 1.20)), (0.84, (0, 0, 0.84)), (1.10, (0, 0, 0.94))], t).z)) - here
    right = path([(0, (-0.10, 0.56, ANKLE)), (0.06, (-0.10, 0.56, ANKLE)), (0.18, (-0.14, 0.40, 0.66)), (0.28, (-0.13, 0.02, 0.89)), (0.64, (-0.13, 0.02, 0.89)),
                  (0.75, (-0.13, -0.26, 0.86)), (0.92, (-0.11, -0.60, ANKLE)), (1.10, (-0.11, -0.60, ANKLE))], t)
    left = path([(0, (0.10, 0.50, ANKLE)), (0.22, (0.10, 0.50, ANKLE)), (0.34, (0.12, 0.46, 0.46)), (0.47, (0.14, 0.12, 0.98)), (0.58, (0.13, -0.30, 0.74)), (0.74, (0.11, -0.46, ANKLE)),
                 (1.10, (0.11, -0.46, ANKLE))], t)
    pose.leg("R", right - here, curve([(0.04, 0), (0.14, 30), (0.28, 0), (0.55, 0), (0.68, 40), (0.90, 0)], t))
    pose.leg("L", left - here, curve([(0.12, 0), (0.28, 45), (0.50, 15), (0.72, 0)], t))
    for side, x, lets_go in (("L", 1, 0.62), ("R", -1, 0.50)):
        reach = curve([(0.02, 0), (0.16, 1), (lets_go, 1), (lets_go + 0.25, 0)], t)
        pose.shoulder(side, 12 * reach)
        pose.arm(side, 8, 24, 9)
        pose.point(f"UpperArm.{side}", f"LowerArm.{side}", pose.place(f"Hand.{side}").lerp(Vector((x * 0.32, 0.03, 0.87)) - here, reach), Vector((x * 0.8, 0.6, 0)))
    return pose


# --- Work. He stands still, and the hands do something. Where they are is seen from the point between his feet.

def hands(pose, left, right, down=0):
    """down: how far what he holds is bent to the ground, see grip."""
    for side, x, place in (("L", 1, left), ("R", -1, right)):
        pose.shoulder(side, 10)
        pose.point(f"UpperArm.{side}", f"LowerArm.{side}", Vector(place), Vector((x * 0.7, 0.35, -0.8)))
    pose.grip("R", down)


def craft(at):
    """Something small in front of the belly: the left hand holds it, and the right one works on it."""
    pose = PoseMaker()
    once, twice = math.sin(2 * math.pi * at), math.sin(6 * math.pi * at)
    pose.torso(lean=11 + once, twist=2 * once, side=once, look=20, gaze=3 * once)
    stand(pose, 0.02, 0.13)
    hands(pose, (0.10, -0.33 + 0.01 * once, 1.10 + 0.012 * once), (-0.07 + 0.035 * twice, -0.35 - 0.03 * math.cos(6 * math.pi * at), 1.13 + 0.03 * twice), 25)
    return pose


def hammer(at):
    """Hits something in front of him, at the height of his hips. It hits at 0.5."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.32, -1), (0.50, 1), (0.60, 0.8), (1, 0)], at)  # -1 is raised, 1 is the hit
    pose.torso(lean=24 + 5 * power, twist=-4 + 12 * power, hip_twist=4 * power, look=12)
    pose.hips += Vector((0.01 * power, 0.03, 0))
    stand(pose, 0.035 + 0.012 * power, 0.17)
    hand = path([(0, (-0.14, -0.46, 1.06)), (0.32, (-0.24, -0.28, 1.46)), (0.50, (-0.08, -0.56, 0.98)), (0.60, (-0.09, -0.55, 1.00)), (1, (-0.14, -0.46, 1.06))], at)
    hands(pose, (0.20, -0.52, 0.95), hand, 20 + 22 * power)
    return pose


def gather(at):
    """Both hands take something at the height of the hips, one after the other: berries, or wood for a fire."""
    pose = PoseMaker()
    turnabout = math.sin(2 * math.pi * at)
    pose.torso(lean=30 + 3 * math.cos(4 * math.pi * at), twist=9 * turnabout, look=10, gaze=4 * turnabout)
    pose.hips += Vector((0, 0.05, 0))
    stand(pose, 0.035, 0.15)
    near, far = Vector((0.12, -0.34, 1.00)), Vector((0.17, -0.62, 0.86))
    left, right = near.lerp(far, 0.5 - 0.5 * turnabout), near.lerp(far, 0.5 + 0.5 * turnabout)
    hands(pose, left, (-right.x, right.y, right.z), 30)
    return pose


def reach_down(at):
    """Takes something from the ground or puts it there, and comes up again."""
    pose, down = PoseMaker(), curve([(0, 0), (0.42, 1), (0.54, 1), (1, 0)], at)
    pose.torso(lean=3 + 82 * down, twist=20 * down, side=-14 * down, look=3 - 24 * down)
    pose.hips += Vector((0, 0.17 * down, -0.007 - 0.21 * down))
    for side, x, y, heel in (("L", 1, -0.03 - 0.10 * down, 0), ("R", -1, 0.05 + 0.08 * down, 22 * down)):
        pose.leg(side, Vector((x * (0.115 + 0.03 * down), y + 0.015, ANKLE + 0.034 * heel / 22)), heel, heel, out=10)
    pose.arm("L", 3, 17, 8, inward=8)
    pose.point("UpperArm.L", "LowerArm.L", pose.place("Hand.L").lerp(Vector((0.16, -0.25, 0.66)), down), Vector((0.8, 0.5, 0)))  # on his knee
    pose.arm("R", 3, 17, 8, inward=8)
    pose.shoulder("R", 14 * down)
    pose.point("UpperArm.R", "LowerArm.R", pose.place("Hand.R").lerp(Vector((-0.08, -0.46, 0.26)), down), Vector((-0.7, 0.6, -0.2)))
    return pose


def rummage(at):
    """The right hand looks for something at his left side, in a pocket or a bag."""
    pose = PoseMaker()
    once, twice = math.sin(2 * math.pi * at), math.sin(4 * math.pi * at)
    pose.torso(lean=9, twist=12 + 2 * once, side=5, look=17, gaze=16)
    stand(pose, 0.012)
    hands(pose, (0.31, -0.19, 1.06), (0.14 + 0.02 * once, -0.24 + 0.015 * twice, 1.02 + 0.03 * twice))
    return pose


def eat(at):
    """The right hand brings it to his mouth, and he chews while it goes down again."""
    pose = PoseMaker()
    up = curve([(0, 0), (0.30, 1), (0.45, 1), (0.75, 0), (1, 0)], at)
    pose.torso(lean=4 + 2 * up, twist=2, look=5 + 4 * up + 1.5 * math.sin(12 * math.pi * at) * (1 - up))
    stand(pose, 0.010)
    pose.arm("L", 4, 20, 8, inward=8)
    pose.shoulder("R", 10 * up, 4 * up)
    pose.point("UpperArm.R", "LowerArm.R", path([(0, (-0.13, -0.33, 1.22)), (0.30, (-0.07, -0.235, 1.60)), (0.45, (-0.07, -0.235, 1.60)), (0.75, (-0.13, -0.33, 1.22)), (1, (-0.13, -0.33, 1.22))], at),
               Vector((-0.8, 0.2, -0.8)))
    return pose


def read(at):
    """Holds something in front of him with both hands, and his head follows the lines."""
    pose = PoseMaker()
    breath = math.sin(4 * math.pi * at)
    pose.torso(lean=5 + 0.8 * breath, look=22, gaze=7 * math.sin(6 * math.pi * at))
    stand(pose, 0.010)
    hands(pose, (0.12, -0.34, 1.24 + 0.004 * breath), (-0.12, -0.34, 1.24 + 0.004 * breath))
    return pose


def treat(at):
    """The right hand winds a bandage around the left arm."""
    pose = PoseMaker()
    angle = 6 * math.pi * at
    pose.torso(lean=9, twist=-3, look=20, gaze=5)
    stand(pose, 0.015)
    middle = Vector((0.05, -0.33, 1.17))
    hands(pose, (-0.04, -0.36, 1.15), middle + Vector((0.02 * math.sin(2 * math.pi * at), 0.075 * math.cos(angle), 0.085 * math.sin(angle))))
    return pose


# --- Fighting. All of these hit at 0.45, see attackLands in combat.h, and they start and end the same, so he can go on with the next one.

def two_hands(pose, middle, handle):
    """Both hands around a long handle that points in this direction, the right one closer to its end."""
    along = handle.normalized() * 0.05
    pose.shoulder("L", 14)
    pose.shoulder("R", 6)
    pose.point("UpperArm.L", "LowerArm.L", middle - along, Vector((0.7, 0.2, -0.8)))
    pose.point("UpperArm.R", "LowerArm.R", middle + along, Vector((-0.7, 0.4, -0.6)))
    pose.aim("L", handle)
    pose.aim("R", handle)


def swing(at):
    """A bat or a club, from the right side around to the left."""
    pose = PoseMaker()
    around = curve([(0, -0.25), (0.28, -1), (0.45, 0.45), (0.62, 1), (0.72, 0.95), (1, -0.25)], at)  # -1 is far to the right, 1 to the left
    pose.torso(lean=9 + 3 * max(around, 0), twist=36 * around, hip_twist=16 * around, look=2, gaze=-6 * around)
    pose.hips += Vector((0.03 * around, -0.03 * around, 0))
    stand(pose, 0.045, 0.18)
    middle = path([(0, (-0.12, -0.34, 1.20)), (0.28, (-0.30, -0.16, 1.36)), (0.45, (0.02, -0.52, 1.28)), (0.62, (0.30, -0.34, 1.30)), (0.72, (0.29, -0.32, 1.30)), (1, (-0.12, -0.34, 1.20))], at)
    handle = path([(0, (-0.55, -0.25, 0.80)), (0.28, (-0.45, 0.60, 0.65)), (0.36, (-0.95, -0.15, 0.25)), (0.45, (-0.25, -0.97, 0.05)), (0.54, (0.75, -0.65, 0.12)), (0.62, (0.90, -0.05, 0.40)),
                   (0.72, (0.85, 0.0, 0.50)), (0.86, (0.15, -0.60, 0.80)), (1, (-0.55, -0.25, 0.80))], at)
    two_hands(pose, middle, handle)
    return pose


def guard(pose):
    """The left arm in front of the chest, while the right one does the work."""
    pose.shoulder("L", 10)
    pose.point("UpperArm.L", "LowerArm.L", Vector((0.17, -0.34, 1.26)), Vector((0.8, 0.2, -0.7)))


def strike(at):
    """A hammer, with the right hand from above."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.28, -1), (0.45, 1), (0.60, 0.85), (1, 0)], at)  # -1 is raised, 1 is the hit
    pose.torso(lean=9 + 9 * power, twist=4 + 22 * power, hip_twist=9 * power, look=3)
    pose.hips += Vector((0.02 * power, -0.05 * power, 0))
    stand(pose, 0.04, 0.17)
    guard(pose)
    pose.shoulder("R", 8 * power, 6 * max(-power, 0))
    pose.point("UpperArm.R", "LowerArm.R", path([(0, (-0.24, -0.32, 1.22)), (0.28, (-0.33, -0.04, 1.66)), (0.38, (-0.22, -0.40, 1.62)), (0.45, (-0.06, -0.58, 1.34)), (0.60, (-0.03, -0.55, 1.18)), (1, (-0.24, -0.32, 1.22))], at),
               Vector((-0.9, 0.3, -0.2 + 0.3 * power)))
    pose.aim("R", path([(0, (0.1, -0.45, 0.9)), (0.28, (0.15, 0.85, 0.5)), (0.38, (0.1, -0.15, 1)), (0.45, (0.08, -1, 0.35)), (0.60, (0.08, -1, 0.12)), (1, (0.1, -0.45, 0.9))], at))
    return pose


def stab(at):
    """A knife, straight to the front."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.26, -1), (0.45, 1), (0.56, 0.9), (1, 0)], at)  # -1 is pulled back, 1 is the hit
    pose.torso(lean=9 + 7 * power, twist=26 * power, hip_twist=12 * power, look=1)
    pose.hips += Vector((0, -0.07 * power, 0))
    stand(pose, 0.05, 0.16)
    guard(pose)
    pose.shoulder("R", 14 * power)
    pose.point("UpperArm.R", "LowerArm.R", path([(0, (-0.22, -0.30, 1.14)), (0.26, (-0.27, -0.08, 1.12)), (0.45, (-0.05, -0.68, 1.32)), (0.56, (-0.05, -0.66, 1.31)), (1, (-0.22, -0.30, 1.14))], at),
               Vector((-0.9, 0.4, -0.3 + 0.5 * power)))  # the elbow goes out and up at the hit
    pose.aim("R", Vector((0.1, -1, 0.62 - 0.14 * power)))  # always a bit above the arm, or the wrist would flip
    return pose


def shove(at):
    """Pushes someone away with both hands."""
    pose = PoseMaker()
    power = curve([(0, 0), (0.26, -1), (0.45, 1), (0.58, 0.9), (1, 0)], at)
    pose.torso(lean=8 + 10 * power, look=1)
    pose.hips += Vector((0, -0.07 * power, 0))
    stand(pose, 0.05, 0.14)
    out = curve([(0, 0.35), (0.26, 0.1), (0.45, 1), (0.58, 0.95), (1, 0.35)], at)
    for side, x in (("L", 1), ("R", -1)):
        pose.shoulder(side, 14 * out)
        pose.point(f"UpperArm.{side}", f"LowerArm.{side}", Vector((x * 0.19, -0.20, 1.24)).lerp(Vector((x * 0.15, -0.64, 1.36)), out), Vector((x * 0.8, 0.3, -0.7)))
        fingers, thumb = Vector((0, -0.55, 1)), Vector((-x, 0, 0.1))  # the palms to the front
        flat = facing(thumb, fingers) @ facing(Vector((0, -1, 0)), HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"]).inverted()
        pose.turns[f"Hand.{side}"] = pose.turned(f"LowerArm.{side}").slerp(flat, 0.3 + 0.7 * out)
    return pose


# --- Zombies. They hang to one side, and their arms are not the same.

def zombie_arms(pose, sway):
    pose.shoulder("L", 10, -4)
    pose.arm("L", 22 + 4 * sway, 34 + 5 * sway, 8, inward=8)
    pose.shoulder("R", 4, -6)
    pose.arm("R", 9 - 5 * sway, 16 - 3 * sway, 10, inward=4)


def zombie_idle(at):
    pose, sway = PoseMaker(), math.sin(2 * math.pi * at)
    pose.torso(lean=13 + 2 * math.sin(4 * math.pi * at), twist=5 * sway, side=5 + 3 * sway, hip_side=-2 * sway, look=14, gaze=10 * math.sin(2 * math.pi * at + 1))
    pose.hips += Vector((0.03 * sway, 0, 0))
    stand(pose, 0.03, 0.12)
    zombie_arms(pose, sway)
    return pose


def zombie_walk(at):
    """It drags its feet, and falls a bit onto the left one."""
    pose = gait(at, 1.0, CLIPS["Zombie_Walk"][0], 0, 0.66, 0.018, 4, 24, 0.10)
    sway, hips = math.cos(2 * math.pi * at), pose.hips.copy()
    pose.torso(lean=15 + 3 * math.sin(4 * math.pi * at), twist=9 * sway, side=5 + 6 * math.sin(2 * math.pi * at), hip_twist=-5 * sway, hip_side=-3 * math.sin(2 * math.pi * at), look=6,
               gaze=-5 * sway)
    pose.hips = hips
    for side in "LR":  # the hips turned another way than in the gait, so the legs again
        front, height, pitch = step((at + (0 if side == "L" else 0.5)) % 1, 0.66, 1.0 / SCALE * CLIPS["Zombie_Walk"][0], 0.018, 4, 24)
        pose.leg(side, Vector(((1 if side == "L" else -1) * 0.10, -front, height)), pitch, max(pitch, 0) * 0.8, out=3 if side == "L" else 14)
    zombie_arms(pose, sway)
    return pose


def zombie_attack(at):
    """Both hands come up and grab to the front. It hits at 0.5, see zombieAttackLands in zombies.h."""
    pose = PoseMaker()
    out = curve([(0, 0), (0.30, 0.45), (0.50, 1), (0.66, 0.9), (1, 0)], at)
    back = curve([(0, 0), (0.30, 1), (0.50, 0), (1, 0)], at)
    pose.torso(lean=13 + 15 * out - 12 * back, twist=12 * math.sin(math.pi * min(at / 0.66, 1)), side=5, look=4 - 14 * out)
    pose.hips += Vector((0, -0.10 * out + 0.04 * back, 0))
    stand(pose, 0.04, 0.14)
    zombie_arms(pose, 0)
    for side, x, up in (("L", 1, 0.05), ("R", -1, -0.04)):
        low = pose.place(f"Hand.{side}")
        pose.shoulder(side, 16 * out)
        target = path([(0, low), (0.30, (x * 0.25, -0.42, 1.52 + up)), (0.50, (x * 0.11, -0.74, 1.36 + up)), (0.66, (x * 0.09, -0.62, 1.22 + up)), (1, low)], at)
        pose.point(f"UpperArm.{side}", f"LowerArm.{side}", target, Vector((x * 0.8, 0.3, -0.6)))
    return pose


def zombie_hit(at):
    """The blow throws its chest back, and then it finds its feet again."""
    pose = PoseMaker()
    blow = curve([(0, 0), (0.22, 1), (0.40, 0.8), (1, 0)], at)
    pose.torso(lean=13 - 30 * blow, twist=5 - 24 * blow, side=5 - 12 * blow, hip_twist=-8 * blow, look=14 - 22 * blow, gaze=-14 * blow)
    pose.hips += Vector((0, 0.09 * blow, 0))
    stand(pose, 0.03 + 0.03 * blow, 0.13)
    zombie_arms(pose, 0)
    pose.arm("L", 22 + 34 * blow, 34 + 10 * blow, 8 + 26 * blow, inward=8)
    pose.arm("R", 9 + 30 * blow, 16 + 18 * blow, 10 + 32 * blow, inward=4)
    return pose


def zombie_fall(at):
    """The knees give way, and it falls on its back. The game leaves it at the end, as the body. Posed as if it stands, and then turned, like sleep."""
    pose = PoseMaker()
    down = curve([(0, 0), (0.12, 0.06), (0.62, 1), (1, 1)], at)
    flail = curve([(0, 0), (0.35, 1), (0.70, 0), (1, 0)], at)
    bounce = 0.03 * math.sin(math.pi * min(max((at - 0.62) / 0.25, 0), 1))
    over = turn(X, -90 * down)
    pose.torso(lean=(13 - 30 * curve([(0, 0), (0.12, 1), (0.40, 0)], at)) * (1 - down) + 30 * flail, twist=5 * (1 - down) + 7 * down, side=5 * (1 - down), look=14 * (1 - down) + 14 * flail, gaze=26 * down)
    pose.hips = over.inverted() @ path([(0, (0, 0, 0.94)), (0.12, (0, 0.05, 0.90)), (0.40, (0, 0.30, 0.44)), (0.62, (0, 0.42, 0.135)), (1, (0, 0.42, 0.135))], at)
    for side, x, end, height in (("L", 1, -0.40, 0.10), ("R", -1, -0.22, 0.10)):  # one knee stays bent
        ankle = path([(0, (x * 0.12, -0.02 * x, ANKLE)), (0.35, (x * 0.13, -0.06, ANKLE)), (0.62, (x * 0.17, end, height)), (1, (x * 0.19, end, height))], at)
        pose.leg(side, over.inverted() @ ankle, curve([(0, 0), (0.35, 48), (0.62, 40), (1, 34)], at), out=10 + 22 * down)
    pose.arm("L", 22 * (1 - down) + 50 * flail - 7 * down, 34 * (1 - down) + 16, 8 + 30 * flail + 38 * down)
    pose.arm("R", 9 * (1 - down) + 62 * flail - 7 * down, 16 + 24 * flail + 20 * down, 10 + 24 * flail + 26 * down)
    pose.hips += over.inverted() @ Vector((0, 0, bounce))
    for bone in pose.turns:
        pose.turns[bone] = over @ pose.turns[bone]
    return pose


CLIPS = {  # how long it takes in seconds, and the pose at each moment from 0 to 1
    "Idle": (9.0, idle),
    "Walk": (0.9, walk),       # made for a speed of 2.0 in the game
    "Run": (0.7, run),         # 4.0
    "Run_Tool": (0.7, run_with_tool),  # the same steps
    "Step_Front": slow_step(0, 1.0),  # 1.1, like the others that start with Step
    "Step_Front_Left": slow_step(45, 0.9),
    "Step_Left": slow_step(90, 0.7),
    "Step_Back_Left": slow_step(135, 0.9),
    "Step_Back": slow_step(180, 1.0),
    "Step_Back_Right": slow_step(-135, 0.9),
    "Step_Right": slow_step(-90, 0.7),
    "Step_Front_Right": slow_step(-45, 0.9),
    "Slash": (0.8, slash),
    "Carry": (1.0, carry),
    "Hold_Light": (2.0, hold_light),
    "Sleep": (4.0, sleep),
    "Vault": (22 / FPS, over_fence),        # these two take as long as in vault.cpp
    "Vault_Window": (1.1, through_window),
    "Craft": (2.0, craft),
    "Hammer": (0.8, hammer),
    "Gather": (1.6, gather),
    "Reach_Down": (0.9, reach_down),
    "Rummage": (1.0, rummage),
    "Eat": (1.6, eat),
    "Read": (6.0, read),
    "Treat": (2.4, treat),
    "Swing": (1.0, swing),                  # the game plays these and Slash as fast as the weapon is
    "Strike": (0.9, strike),
    "Stab": (0.7, stab),
    "Shove": (0.9, shove),
    "Zombie_Idle": (5.0, zombie_idle),
    "Zombie_Walk": (1.4, zombie_walk),      # made for a speed of 1.0 in the game
    "Zombie_Attack": (1.3, zombie_attack),  # as long as in zombies.json
    "Zombie_Hit": (0.6, zombie_hit),        # as long as staggerSeconds in zombies.h
    "Zombie_Fall": (1.0, zombie_fall),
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

save(ASSETS / "survivor" / "survivor.glb")
