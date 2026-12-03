"""
Diagnoses "the player can't move" problems. It reads assets and the open level only; it
changes nothing.

How to run it:
  - Tools -> Execute Python Script, with Lvl_Descent open.
  - Read the report in the Output Log (Window -> Output Log).
  - Lines starting with FAIL are problems; WARN lines are worth a look.

It checks:
  1. Input wiring:
     - BP_WandererCharacter has a Move action.
     - BP_WandererPlayerController adds a mapping context that maps that action, and lists its keys.
  2. Movement settings: the character's max walk speed is above 0.
  3. Game mode: the level's GameMode Override, and its pawn and controller classes.
  4. Spawn points:
     - Every PlayerStart has a floor under it.
     - Nothing with collision overlaps the player's capsule standing there: foliage trees,
       cabins, rocks, walls.
"""
import unreal

CHARACTER_BP = "/Game/Wanderer/BP_WandererCharacter"
CONTROLLER_BP = "/Game/Wanderer/BP_WandererPlayerController"
CAPSULE_RADIUS = 35.0
CAPSULE_HALF_HEIGHT = 90.0

problems = []


def report(level, message):
    line = "PlayerCheck %s: %s" % (level, message)
    if level == "FAIL":
        problems.append(message)
        unreal.log_error(line)
    elif level == "WARN":
        unreal.log_warning(line)
    else:
        unreal.log(line)


def default_object(path):
    cls = unreal.EditorAssetLibrary.load_blueprint_class(path)
    if cls is None:
        report("FAIL", "could not load %s" % path)
        return None
    return unreal.get_default_object(cls)


def mapping_list(context):
    """Key mappings of an Input Mapping Context. 5.7 keeps them in DefaultKeyMappings; the old
    'mappings' array is deprecated, so it is only read as a fallback."""
    found = []
    try:
        found += list(context.get_editor_property("default_key_mappings").get_editor_property("mappings"))
    except Exception:
        pass
    if not found:
        try:
            found += list(context.get_editor_property("mappings"))
        except Exception:
            pass
    return found


def check_input():
    character = default_object(CHARACTER_BP)
    controller = default_object(CONTROLLER_BP)
    if character is None or controller is None:
        return

    move_action = character.get_editor_property("move_action")
    if move_action is None:
        report("FAIL", "BP_WandererCharacter -> Move Action is empty, so WASD is never bound")
        return
    report("OK", "Move Action = %s" % move_action.get_name())

    contexts = list(controller.get_editor_property("default_mapping_contexts") or [])
    contexts += list(controller.get_editor_property("mobile_excluded_mapping_contexts") or [])
    report("OK", "controller adds contexts: %s" % ", ".join(c.get_name() for c in contexts if c))

    keys = []
    for context in contexts:
        if context is None:
            continue
        for mapping in mapping_list(context):
            if mapping.get_editor_property("action") == move_action:
                key = mapping.get_editor_property("key")
                keys.append("%s (%s)" % (key.get_editor_property("key_name"), context.get_name()))
    if keys:
        report("OK", "Move is mapped to: %s" % ", ".join(str(k) for k in keys))
    else:
        report("FAIL", "no mapping context on the controller maps %s, so no key moves the player" % move_action.get_name())

    movement = character.get_editor_property("character_movement")
    speed = movement.get_editor_property("max_walk_speed")
    if speed <= 0:
        report("FAIL", "Character Movement -> Max Walk Speed is %s" % speed)
    else:
        report("OK", "Max Walk Speed = %.0f" % speed)


def check_game_mode(world):
    found = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.WorldSettings)
    if not found:
        report("WARN", "couldn't read World Settings")
        return
    mode = found[0].get_editor_property("default_game_mode")
    if mode is None:
        report("WARN", "Lvl_Descent has no GameMode Override (uses the project default)")
        return
    report("OK", "GameMode Override = %s" % mode.get_name())
    mode_cdo = unreal.get_default_object(mode)
    for prop in ("default_pawn_class", "player_controller_class"):
        cls = mode_cdo.get_editor_property(prop)
        report("OK", "  %s = %s" % (prop, cls.get_name() if cls else "None"))


def first_out(result):
    """UE Python returns out-params as a value, a tuple or None depending on the signature."""
    if isinstance(result, tuple):
        return result[-1]
    return result


def check_spawn(world, label, location):
    # Floor under the spawn point.
    hit = unreal.SystemLibrary.line_trace_single(
        world, location, unreal.Vector(location.x, location.y, location.z - 5000.0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
    hit = first_out(hit)
    floor_z = None
    if hit is not None:
        # to_tuple follows Break Hit Result: blocking_hit, initial_overlap, time, distance,
        # location, impact_point, normal, impact_normal, phys_mat, hit_actor, ...
        fields = hit.to_tuple()
        blocking, impact_point, hit_actor = fields[0], fields[5], fields[9]
        if blocking:
            floor_z = impact_point.z
            report("OK", "%s: floor %.0f cm below, on %s" % (label, location.z - floor_z,
                                                             hit_actor.get_actor_label() if hit_actor else "?"))
    if floor_z is None:
        report("FAIL", "%s: no floor under it within 50 m" % label)
        floor_z = location.z - CAPSULE_HALF_HEIGHT

    # Anything with collision inside the standing capsule (lifted 5 cm off the floor).
    center = unreal.Vector(location.x, location.y, floor_z + CAPSULE_HALF_HEIGHT + 5.0)
    types = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
    actors = first_out(unreal.SystemLibrary.capsule_overlap_actors(
        world, center, CAPSULE_RADIUS, CAPSULE_HALF_HEIGHT - 5.0, types, unreal.Actor.static_class(), []))
    blockers = [a for a in (actors or []) if not isinstance(a, (unreal.Volume, unreal.PlayerStart))]
    if blockers:
        names = ", ".join(a.get_actor_label() for a in blockers)
        report("FAIL", "%s: the player's capsule would spawn inside: %s" % (label, names))
        if any(isinstance(a, unreal.InstancedFoliageActor) for a in blockers):
            report("FAIL", "  -> foliage (a painted tree) is in the way: erase trees around %s in Foliage mode" % label)
    else:
        report("OK", "%s: spawn capsule is clear" % label)


def main():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    unreal.log("PlayerCheck ===== start (%s) =====" % world.get_name())

    check_input()
    check_game_mode(world)

    starts = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if isinstance(a, unreal.PlayerStart)]
    if not starts:
        report("FAIL", "no PlayerStart in the level")
    for start in starts:
        check_spawn(world, "PlayerStart '%s'" % start.get_actor_label(), start.get_actor_location())

    if problems:
        unreal.log_error("PlayerCheck ===== %d problem(s) found, see FAIL lines above =====" % len(problems))
    else:
        unreal.log("PlayerCheck ===== no problems found =====")


main()
