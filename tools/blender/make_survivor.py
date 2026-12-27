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

    def aim(self, side, handle):
        """Turns the hand, so that what it holds points in this direction. A tool sticks out at the side of the thumb."""
        rest = HEAD[f"Hand.{side}"] - HEAD[f"LowerArm.{side}"]
        arm = self.turned(f"LowerArm.{side}") @ rest
        self.turns[f"Hand.{side}"] = facing(handle, arm) @ facing(Vector((0, -1, 0)), rest).inverted()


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
    pose.aim("R", Vector((0, -1, -0.1 - 0.15 * swing)))  # so a tool in his hand stays level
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
    pose.aim("R", Vector((-0.1, -0.7, 0.7 - 0.15 * swing)))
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
    "Carry": (1.0, carry),
    "Hold_Light": (2.0, hold_light),
    "Sleep": (4.0, sleep),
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

save(ASSETS / "survivor" / "survivor.glb")
