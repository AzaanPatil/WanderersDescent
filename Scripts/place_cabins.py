"""
Replaces the village's placeholder cabin cubes with the A-Frame cabin mesh.

Each cube labeled "Cabin..." is swapped for a cabin that:
  - sits on the same spot, with its base on the same floor
  - is about 20% wider than the cube
  - faces the middle of the village plateau
The new cabin keeps the cube's label and Outliner folder.

How to run it:
  - Tools -> Execute Python Script, with Lvl_Descent open.
  - Ctrl+Z undoes it.
  - Re-running skips cabins that are already A-Frames, so it is safe to run again.

If the doors end up facing away from the village, set FRONT_YAW_OFFSET to 180 (or 90 / -90)
and run it again. The new cabins are A-Frames now, so they will be skipped: first undo the
previous run (Ctrl+Z).
"""
import math

import unreal

CABIN_MESH = "/Game/Wanderer/Environment/a-frame-cabin-sep2020"
LABEL_PREFIX = "Cabin"
CENTER_LABEL = "VillagePlateau"
SIZE_FACTOR = 1.2         # cabin width relative to the placeholder cube's longer side
FRONT_YAW_OFFSET = 0.0    # degrees; fixes the direction the mesh's front door faces
SINK = 5.0                # cm pushed into the floor, so no cabin floats

actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def main():
    cabin_mesh = unreal.EditorAssetLibrary.load_asset(CABIN_MESH)
    if cabin_mesh is None:
        unreal.log_error("Cabins: missing mesh " + CABIN_MESH)
        return
    bounds = cabin_mesh.get_bounds()
    half_width = max(bounds.box_extent.x, bounds.box_extent.y)

    actors = actor_sub.get_all_level_actors()
    center_actor = next((a for a in actors if a.get_actor_label() == CENTER_LABEL), None)
    center = center_actor.get_actor_location() if center_actor else unreal.Vector(0.0, 0.0, 0.0)

    placeholders = []
    for actor in actors:
        if not isinstance(actor, unreal.StaticMeshActor) or not actor.get_actor_label().startswith(LABEL_PREFIX):
            continue
        mesh = actor.get_editor_property("static_mesh_component").get_editor_property("static_mesh")
        if mesh == cabin_mesh:
            continue  # already replaced
        placeholders.append(actor)

    if not placeholders:
        unreal.log_warning("Cabins: no placeholder cubes labeled '%s...' found" % LABEL_PREFIX)
        return

    with unreal.ScopedEditorTransaction("Replace placeholder cabins"):
        for old in placeholders:
            origin, extent = old.get_actor_bounds(False)
            bottom_z = origin.z - extent.z
            scale = (max(extent.x, extent.y) * SIZE_FACTOR) / max(half_width, 1.0)

            dx, dy = center.x - origin.x, center.y - origin.y
            facing = math.degrees(math.atan2(dy, dx)) if math.hypot(dx, dy) > 100.0 else 0.0
            rotation = unreal.Rotator(roll=0.0, pitch=0.0, yaw=facing + FRONT_YAW_OFFSET)

            # Put the mesh's bounding-box centre over the cube's centre and its base on the floor.
            offset = unreal.Vector(bounds.origin.x * scale, bounds.origin.y * scale, 0.0).rotate(rotation)
            location = unreal.Vector(
                origin.x - offset.x,
                origin.y - offset.y,
                bottom_z - (bounds.origin.z - bounds.box_extent.z) * scale - SINK,
            )

            label, folder = old.get_actor_label(), old.get_folder_path()
            new = actor_sub.spawn_actor_from_object(cabin_mesh, location, rotation)
            new.set_actor_scale3d(unreal.Vector(scale, scale, scale))
            actor_sub.destroy_actor(old)
            new.set_actor_label(label)
            new.set_folder_path(folder)
            unreal.log("Cabins: replaced %s (scale %.2f, yaw %.0f)" % (label, scale, facing + FRONT_YAW_OFFSET))


main()
