"""
Generates the mountain backdrop for Lvl_Descent.

  1. Stacked rock columns under every greybox floor slab, widening as they go down, so the
     route reads as one mountainside instead of platforms floating in the sky.
  2. A ring of vista mountains around the route: tall and snowy behind the village, lower
     and warmer toward Soul Valley.

How to run it:
  - Requires the Python Editor Script Plugin, with Lvl_Descent open in the editor.
  - In the Output Log, set the box at the bottom to "Cmd", then type:
        py "<full path to this file>"

What it produces:
  - Everything it spawns is labeled "BD_...", goes in the Outliner folder "Backdrop/Generated",
    and has NoCollision.
  - NoCollision keeps falls, the boss ring-out and the camera unaffected.

Re-running and undoing:
  - Re-running deletes the previous "BD_" actors first.
  - Change SEED to get a different random layout.
  - Ctrl+Z undoes a whole run.
"""
import math
import random

import unreal

SEED = 4232

# The greybox floor slabs, by their Outliner labels. Ramps are included. The top rock under
# each slab copies the slab's rotation, so it follows a ramp's slope.
FLOOR_LABELS = [
    "VillagePlateau", "PeaksPath", "PeaksFight1", "PeaksRamp", "PeaksFight2",
    "LedgeA", "ForestEntry", "ForestClearing", "ForestExit1", "ForestExit2",
    "LedgeB", "LedgeBRamp", "LedgeC", "BossRamp", "BossArena",
]

FOLDER = "Backdrop/Generated"
LABEL_PREFIX = "BD_"

M = 100.0                   # Unreal units per meter
TOP_GAP = 0.2 * M           # rock tops sit this far below the walking surface, so nothing pokes through
TOP_TIER_HEIGHT = 20 * M    # first rock under each slab
TIER_HEIGHT = 25 * M        # each rock below that
TIER_OVERLAP = 3 * M        # tiers overlap so no gaps show between them
TIER_WIDEN = 1.12           # each lower tier is this much wider, which gives the mountain its slope
BOTTOM_Z = -100 * M         # well inside the fog and below the abyss (-60 m)
SNOW_ABOVE = 44 * M         # rock above this height gets the snowy material
GREY_ABOVE = 22 * M         # then grey down to here, then tan (the dusk-lit Rocky Cliffs)

PACK = "/Game/LP_RocksandCliffs"
ROCK_MESHES = (
    [PACK + "/Meshes/SM_Cliff_0%d" % i for i in range(1, 9)]
    + [PACK + "/Meshes/sm_cliff_%d" % i for i in range(10, 18)]
    + [PACK + "/Meshes/SM_Rock_Large_0%d" % i for i in (1, 6, 7, 8)]
    + [PACK + "/Meshes/sm_rock_large_0%d" % i for i in (2, 3, 4, 5)]
)
MOUNTAIN_MESHES = [PACK + "/Meshes/SM_Mountain_01"] + [PACK + "/Meshes/sm_mountain_0%d" % i for i in range(2, 7)]
MAT_SNOW = PACK + "/Materials/MI_Rocks_Snowy"
MAT_GREY = PACK + "/Materials/MI_Rock_Grey"
MAT_TAN = PACK + "/Materials/MI_Rocks_Tan"

actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


# ---------------------------------------------------------------- helpers

def V(x, y, z):
    return unreal.Vector(float(x), float(y), float(z))


def load(path):
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if asset is None:
        raise RuntimeError("Missing asset: " + path)
    return asset


def yaw(degrees):
    return unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(degrees))


def material_for_height(z, mats):
    if z > SNOW_ABOVE:
        return mats["snow"]
    if z > GREY_ABOVE:
        return mats["grey"]
    return mats["tan"]


class Spawner:
    def __init__(self):
        self.count = 0

    def place(self, mesh, material, rotation, center, scale, kind):
        """Spawn mesh so that its bounding-box center lands on `center` (world space)."""
        bounds = mesh.get_bounds()
        offset = V(bounds.origin.x * scale.x, bounds.origin.y * scale.y, bounds.origin.z * scale.z)
        rotated = offset.rotate(rotation)
        location = V(center.x - rotated.x, center.y - rotated.y, center.z - rotated.z)

        actor = actor_sub.spawn_actor_from_object(mesh, location, rotation)
        actor.set_actor_scale3d(scale)
        component = actor.get_editor_property("static_mesh_component")
        component.set_collision_profile_name("NoCollision")
        component.set_material(0, material)
        self.count += 1
        actor.set_actor_label("%s%s_%03d" % (LABEL_PREFIX, kind, self.count))
        actor.set_folder_path(FOLDER)
        return actor

    def place_box(self, mesh, material, rotation, center, extent, kind):
        """Stretch mesh to fill a box. `extent` is the half-size, in the rotated frame."""
        e = mesh.get_bounds().box_extent
        scale = V(extent.x / max(e.x, 1.0), extent.y / max(e.y, 1.0), extent.z / max(e.z, 1.0))
        return self.place(mesh, material, rotation, center, scale, kind)


class Floor:
    def __init__(self, actor):
        self.label = actor.get_actor_label()
        component = actor.get_editor_property("static_mesh_component")
        bounds = component.get_editor_property("static_mesh").get_bounds()
        s = actor.get_actor_scale3d()

        self.location = actor.get_actor_location()
        self.rotation = actor.get_actor_rotation()
        # The slab's box in its own (unscaled, rotated) frame.
        self.local_center = V(bounds.origin.x * s.x, bounds.origin.y * s.y, bounds.origin.z * s.z)
        self.local_extent = V(abs(bounds.box_extent.x * s.x), abs(bounds.box_extent.y * s.y), abs(bounds.box_extent.z * s.z))

        top_z = [self.to_world(self.local_corner(sx, sy, self.local_top())).z for sx in (-1, 1) for sy in (-1, 1)]
        self.surface_min = min(top_z)
        self.surface_max = max(top_z)

        self.aabb_center, self.aabb_extent = actor.get_actor_bounds(False)

    def local_top(self):
        return self.local_center.z + self.local_extent.z

    def local_corner(self, sx, sy, z):
        return V(self.local_center.x + sx * self.local_extent.x, self.local_center.y + sy * self.local_extent.y, z)

    def to_world(self, local):
        r = local.rotate(self.rotation)
        return V(self.location.x + r.x, self.location.y + r.y, self.location.z + r.z)


def overlaps_xy(center_a, extent_a, center_b, extent_b, tolerance=0.5 * M):
    return (abs(center_a.x - center_b.x) < extent_a.x + extent_b.x - tolerance
            and abs(center_a.y - center_b.y) < extent_a.y + extent_b.y - tolerance)


# ---------------------------------------------------------------- generation

def build_column(floor, floors, spawner, rocks, mats):
    # Tier 0: follows the slab's rotation (so it hugs ramps), same footprint as the slab.
    turn = random.choice((0, 90, 180, 270))
    rotation = yaw(turn).combine(floor.rotation)
    ex, ey = floor.local_extent.x, floor.local_extent.y
    if turn in (90, 270):
        ex, ey = ey, ex
    top = floor.local_top() - TOP_GAP
    center_local = V(floor.local_center.x, floor.local_center.y, top - TOP_TIER_HEIGHT / 2)
    spawner.place_box(random.choice(rocks), material_for_height(floor.surface_min, mats), rotation,
                      floor.to_world(center_local), V(ex, ey, TOP_TIER_HEIGHT / 2), "Rock")

    # The highest point of tier 0's underside. Flat tiers start just above it, so they overlap it.
    bottom_z = max(floor.to_world(floor.local_corner(sx, sy, top - TOP_TIER_HEIGHT)).z
                   for sx in (-1, 1) for sy in (-1, 1))
    tier_top = min(bottom_z + TIER_OVERLAP, floor.surface_min - 1 * M)

    # Lower tiers: flat, centered under the slab's world bounds, widening as they go down.
    tier = 1
    while tier_top > BOTTOM_Z:
        widen = TIER_WIDEN ** tier
        extent = V(floor.aabb_extent.x * widen, floor.aabb_extent.y * widen, TIER_HEIGHT / 2)
        # Never let a widened tier reach up into a neighbouring, lower slab.
        for other in floors:
            if other is not floor and other.surface_min - 1 * M < tier_top and \
                    overlaps_xy(floor.aabb_center, extent, other.aabb_center, other.aabb_extent):
                extent = V(floor.aabb_extent.x, floor.aabb_extent.y, TIER_HEIGHT / 2)
                break

        turn = random.choice((0, 90, 180, 270))
        box = V(extent.y, extent.x, extent.z) if turn in (90, 270) else extent
        center = V(floor.aabb_center.x, floor.aabb_center.y, tier_top - TIER_HEIGHT / 2)
        spawner.place_box(random.choice(rocks), material_for_height(tier_top, mats), yaw(turn),
                          center, box, "Rock")

        tier_top = tier_top - TIER_HEIGHT + TIER_OVERLAP
        tier += 1


def place_mountain(spawner, mountains, x, y, top_z, max_radius, material):
    mesh = random.choice(mountains)
    e = mesh.get_bounds().box_extent
    height = top_z - BOTTOM_Z
    scale_z = height / (2 * max(e.z, 1.0))
    # The footprint's worst-case radius at any yaw. Squash it horizontally if it would reach the route.
    radius = math.hypot(e.x, e.y) * scale_z
    scale_xy = scale_z if radius <= max_radius else max_radius / math.hypot(e.x, e.y)
    center = V(x + random.uniform(-30, 30) * M, y + random.uniform(-30, 30) * M, BOTTOM_Z + height / 2)
    spawner.place(mesh, material, yaw(random.uniform(0, 360)), center, V(scale_xy, scale_xy, scale_z), "Mountain")


def build_mountains(floors, spawner, mountains, mats):
    min_x = min(f.aabb_center.x - f.aabb_extent.x for f in floors)
    max_x = max(f.aabb_center.x + f.aabb_extent.x for f in floors)
    min_y = min(f.aabb_center.y - f.aabb_extent.y for f in floors)
    max_y = max(f.aabb_center.y + f.aabb_extent.y for f in floors)
    cy = (min_y + max_y) / 2

    def mat(top_z):
        if top_z > 80 * M:
            return mats["snow"]
        return mats["grey"] if top_z > 40 * M else mats["tan"]

    # Behind the village: the summit the Wanderer is coming down from.
    for dx, dy, top, radius in ((-350, 0, 160, 250), (-250, 300, 120, 180), (-250, -300, 110, 180)):
        place_mountain(spawner, mountains, min_x + dx * M, cy + dy * M, top * M, radius * M, mat(top * M))

    # Both sides of the descent, getting lower toward the boss.
    for t in (0.2, 0.5, 0.8):
        x = min_x + (max_x - min_x) * t
        top = (110 + (45 - 110) * t) * M
        place_mountain(spawner, mountains, x, max_y + 220 * M, top, 170 * M, mat(top))
        place_mountain(spawner, mountains, x, min_y - 220 * M, top, 170 * M, mat(top))

    # Past the boss arena: low and warm, with the centre left open toward Soul Valley.
    for dy in (300, -300):
        place_mountain(spawner, mountains, max_x + 500 * M, cy + dy * M, 30 * M, 200 * M, mats["tan"])


def main():
    random.seed(SEED)

    actors = actor_sub.get_all_level_actors()
    by_label = {a.get_actor_label(): a for a in actors}

    floors = []
    for label in FLOOR_LABELS:
        actor = by_label.get(label)
        if actor is None or not isinstance(actor, unreal.StaticMeshActor):
            unreal.log_warning("Backdrop: no static mesh actor labeled '%s', skipping it" % label)
            continue
        floors.append(Floor(actor))
    if not floors:
        unreal.log_error("Backdrop: none of the floor slabs were found. Is Lvl_Descent open?")
        return

    rocks = [load(p) for p in ROCK_MESHES]
    mountains = [load(p) for p in MOUNTAIN_MESHES]
    mats = {"snow": load(MAT_SNOW), "grey": load(MAT_GREY), "tan": load(MAT_TAN)}

    with unreal.ScopedEditorTransaction("Generate mountain backdrop"):
        old = [a for a in actors if a.get_actor_label().startswith(LABEL_PREFIX)]
        for a in old:
            actor_sub.destroy_actor(a)

        spawner = Spawner()
        for floor in floors:
            build_column(floor, floors, spawner, rocks, mats)
        build_mountains(floors, spawner, mountains, mats)

    unreal.log("Backdrop: removed %d old actors, spawned %d (%d floors)" % (len(old), spawner.count, len(floors)))


main()
