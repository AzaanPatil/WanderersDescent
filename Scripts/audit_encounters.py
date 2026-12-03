"""
Audits Lvl_Descent's encounters and pickups, and fixes the pickups' power-up types.

How to run it: open Lvl_Descent (not playing), Tools -> Execute Python Script -> this file.
Read the "Audit" lines in the Output Log; FAIL lines are problems, WARN lines are worth a look.
Save the level afterwards if it changed pickups (Ctrl+S).

It reports:
  - Pickups: the power-up each one gives. It sets the type from the floor slab under the pickup
    (Peaks -> Heal, Forest -> Shockwave, LedgeB -> Damage Buff; see PICKUP_BY_FLOOR). Undoable
    with Ctrl+Z.
  - Spawners: enemy class, immediate or deferred, spawn count, and what's under the spawn point.
    A spawner that isn't over a known floor slab (e.g. it fell to the lava) is a FAIL.
  - Who triggers each deferred spawner: an activation volume or another spawner running out.
    A deferred spawner nothing triggers never spawns: FAIL.
  - Activation volumes: whether a floor slab passes through the box, so the player can walk into it.
"""
import unreal

# First matching substring of the floor slab's label wins.
PICKUP_BY_FLOOR = [
    ("Forest", unreal.PowerUp.SHOCKWAVE),
    ("LedgeB", unreal.PowerUp.DAMAGE_BUFF),
    ("Peaks", unreal.PowerUp.HEAL),
]

problems = []


def report(level, message):
    line = "Audit %s: %s" % (level, message)
    if level == "FAIL":
        problems.append(message)
        unreal.log_error(line)
    elif level == "WARN":
        unreal.log_warning(line)
    else:
        unreal.log(line)


def label(actor):
    return actor.get_actor_label() if actor else "None"


def first_out(result):
    if isinstance(result, tuple):
        return result[-1]
    return result


def floor_under(world, location, ignore):
    """(floor actor, drop in cm) for the first blocking hit straight down, or (None, None)."""
    start = unreal.Vector(location.x, location.y, location.z + 50.0)
    end = unreal.Vector(location.x, location.y, location.z - 20000.0)
    hit = first_out(unreal.SystemLibrary.line_trace_single(
        world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore,
        unreal.DrawDebugTrace.NONE, True))
    if hit is None:
        return None, None
    fields = hit.to_tuple()
    if not fields[0]:
        return None, None
    return fields[9], location.z - fields[5].z


def is_floor_slab(actor):
    return isinstance(actor, unreal.StaticMeshActor) and not label(actor).startswith("BD_")


def check_pickups(world, pickups):
    with unreal.ScopedEditorTransaction("Set pickup power-ups"):
        for pickup in pickups:
            floor, _ = floor_under(world, pickup.get_actor_location(), [pickup])
            floor_label = label(floor)
            wanted = next((p for key, p in PICKUP_BY_FLOOR if key.lower() in floor_label.lower()), None)
            current = pickup.get_editor_property("power_up")
            if wanted is None:
                report("WARN", "pickup '%s' on '%s' gives %s; no rule for that floor, left alone"
                       % (label(pickup), floor_label, current))
            elif wanted != current:
                pickup.set_editor_property("power_up", wanted)
                report("OK", "pickup '%s' on '%s': %s -> %s (FIXED)" % (label(pickup), floor_label, current, wanted))
            else:
                report("OK", "pickup '%s' on '%s' gives %s" % (label(pickup), floor_label, current))


def check_spawners(world, spawners, volumes):
    triggered_by = {s.get_path_name(): [] for s in spawners}
    for volume in volumes:
        for target in volume.get_editor_property("actors_to_activate") or []:
            if target and target.get_path_name() in triggered_by:
                triggered_by[target.get_path_name()].append("volume '%s'" % label(volume))
    for spawner in spawners:
        for target in spawner.get_editor_property("actors_to_activate_when_depleted") or []:
            if target and target.get_path_name() in triggered_by:
                triggered_by[target.get_path_name()].append("spawner '%s' depleting" % label(spawner))

    for spawner in spawners:
        enemy_class = spawner.get_editor_property("enemy_class")
        immediate = spawner.get_editor_property("should_spawn_enemies_immediately")
        count = spawner.get_editor_property("spawn_count")
        location = spawner.get_actor_location()
        floor, drop = floor_under(world, location, [spawner])
        triggers = triggered_by[spawner.get_path_name()]

        report("OK", "spawner '%s': %s x%d, %s, at (%.0f, %.0f, %.0f), floor '%s' %s below" % (
            label(spawner), enemy_class.get_name() if enemy_class else "NO ENEMY CLASS", count,
            "immediate" if immediate else "deferred", location.x, location.y, location.z,
            label(floor), "%.0f cm" % drop if drop is not None else "?"))

        if enemy_class is None:
            report("FAIL", "  '%s' has no Enemy Class" % label(spawner))
        if count <= 0:
            report("FAIL", "  '%s' has Spawn Count 0" % label(spawner))
        if floor is None or not is_floor_slab(floor) or (drop is not None and drop > 300.0):
            report("FAIL", "  '%s' isn't standing on a floor slab (snapped to '%s'?): move it back onto its arena"
                   % (label(spawner), label(floor)))
        if not immediate:
            if triggers:
                report("OK", "  triggered by: %s" % ", ".join(triggers))
            else:
                report("FAIL", "  '%s' is deferred but nothing triggers it, so it never spawns" % label(spawner))


def check_volumes(world, volumes):
    for volume in volumes:
        targets = [label(t) for t in (volume.get_editor_property("actors_to_activate") or [])]
        box = volume.get_editor_property("box")
        extent = box.get_scaled_box_extent()
        center = volume.get_actor_location()
        floor, drop = floor_under(world, center, [volume])
        reachable = drop is not None and drop <= extent.z
        report("OK" if reachable else "FAIL",
               "volume '%s' at (%.0f, %.0f, %.0f), half-size (%.0f, %.0f, %.0f), activates [%s]; floor '%s' %s below center%s" % (
                   label(volume), center.x, center.y, center.z, extent.x, extent.y, extent.z,
                   ", ".join(targets) if targets else "nothing", label(floor),
                   "%.0f cm" % drop if drop is not None else "?",
                   "" if reachable else " -> the player may never touch this box"))
        if not targets:
            report("WARN", "  volume '%s' activates nothing" % label(volume))


def main():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    pickups = [a for a in actors if isinstance(a, unreal.PowerUpPickup)]
    spawners = [a for a in actors if isinstance(a, unreal.CombatEnemySpawner)]
    volumes = [a for a in actors if isinstance(a, unreal.CombatActivationVolume)]
    unreal.log("Audit ===== %s: %d pickups, %d spawners, %d activation volumes =====" % (
        world.get_name(), len(pickups), len(spawners), len(volumes)))

    check_pickups(world, pickups)
    check_spawners(world, spawners, volumes)
    check_volumes(world, volumes)

    if problems:
        unreal.log_error("Audit ===== %d problem(s), see FAIL lines =====" % len(problems))
    else:
        unreal.log("Audit ===== no problems found =====")


main()
