"""
Fixes the two encounter problems audit_encounters.py found in Lvl_Descent:
  1. The boss arena's activation volume activated nothing, so the deferred boss spawner never
     spawned the boss (and the boss music, which the boss starts, never played).
     -> BOSS_VOLUME now activates BOSS_SPAWNER.
  2. The Forest ambush volumes were a 10 m box in the middle of the clearing, easy to walk around.
     -> each volume in AMBUSH_VOLUMES is resized to cover the whole AMBUSH_FLOOR slab
        (minus EDGE_INSET), from the floor up to 10 m.

How to run it: open Lvl_Descent (not playing), Tools -> Execute Python Script -> this file,
then Ctrl+S. Ctrl+Z undoes it. Re-run audit_encounters.py to check.
"""
import unreal

BOSS_VOLUME = "BP_CombatActivationVolume7"
BOSS_SPAWNER = "BP_CombatEnemySpawner"
AMBUSH_VOLUMES = ["Ambush_CombatActivationVolume1", "Ambush_CombatActivationVolume2",
                  "Ambush_CombatActivationVolume3"]
AMBUSH_FLOOR = "ForestClearing"
EDGE_INSET = 150.0     # cm kept clear of the slab's edges
HALF_HEIGHT = 500.0    # box reaches from the floor to 2 * HALF_HEIGHT above it


def log(level, message):
    line = "FixEncounters %s: %s" % (level, message)
    if level == "FAIL":
        unreal.log_error(line)
    else:
        unreal.log(line)


def main():
    actors = {a.get_actor_label(): a for a in
              unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()}

    with unreal.ScopedEditorTransaction("Fix encounters"):
        # 1. Boss trigger.
        volume, spawner = actors.get(BOSS_VOLUME), actors.get(BOSS_SPAWNER)
        if volume and spawner:
            volume.modify()
            volume.set_editor_property("actors_to_activate", [spawner])
            log("OK", "%s now activates %s" % (BOSS_VOLUME, BOSS_SPAWNER))
        else:
            log("FAIL", "couldn't find %s or %s" % (BOSS_VOLUME, BOSS_SPAWNER))

        # 2. Ambush volumes cover the clearing.
        floor = actors.get(AMBUSH_FLOOR)
        if floor is None:
            log("FAIL", "couldn't find floor slab %s" % AMBUSH_FLOOR)
            return
        origin, extent = floor.get_actor_bounds(False)
        floor_top = origin.z + extent.z
        center = unreal.Vector(origin.x, origin.y, floor_top + HALF_HEIGHT - 50.0)
        box_extent = unreal.Vector(max(extent.x - EDGE_INSET, 300.0), max(extent.y - EDGE_INSET, 300.0), HALF_HEIGHT)

        for name in AMBUSH_VOLUMES:
            ambush = actors.get(name)
            if ambush is None:
                log("FAIL", "couldn't find %s" % name)
                continue
            ambush.modify()
            ambush.set_actor_scale3d(unreal.Vector(1.0, 1.0, 1.0))
            ambush.set_actor_rotation(unreal.Rotator(0.0, 0.0, 0.0), False)
            ambush.set_actor_location(center, False, False)
            box = ambush.get_editor_property("box")
            box.modify()
            box.set_editor_property("box_extent", box_extent)
            log("OK", "%s now covers %s: center (%.0f, %.0f, %.0f), half-size (%.0f, %.0f, %.0f)" % (
                name, AMBUSH_FLOOR, center.x, center.y, center.z, box_extent.x, box_extent.y, box_extent.z))

    log("OK", "done; save the level (Ctrl+S)")


main()
