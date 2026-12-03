"""
Live movement probe: watches the player during Play-in-Editor and says why WASD isn't moving it.
It changes nothing.

How to run it:
  1. Start PIE in Lvl_Descent.
  2. Press Shift+F1 to get the mouse back, then use Tools -> Execute Python Script -> this file.
  3. Click back into the game viewport straight away and HOLD W for about 5 seconds.
  4. Read the "MoveProbe" lines in the Output Log (Window -> Output Log).

How to read it:
  - accel = 0 while you hold W  -> the key never reaches the character (input problem).
  - accel > 0 but speed ~0      -> input arrives but something stops the body: the
                                   "blocked by" lines name what's in the way, or a
                                   root-motion montage / animation is pinning it.
  - accel > 0 and speed > 0     -> it moves; the problem is elsewhere (camera, focus).
"""
import math

import unreal

SAMPLES = 12          # one sample every INTERVAL seconds
INTERVAL = 0.5
PROBE_DISTANCE = 60.0  # cm swept in each direction to look for blockers

state = {"elapsed": 0.0, "next": 1.0, "count": 0, "handle": None}


def log(message):
    unreal.log("MoveProbe: %s" % message)


def game_world():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if world is None:
        unreal.log_error("MoveProbe: no game running; start PIE first")
    return world


def safe(fn, default="?"):
    try:
        return fn()
    except Exception as error:  # noqa: BLE001 - report and keep probing
        return "%s (%s)" % (default, error)


def first_out(result):
    if isinstance(result, tuple):
        return result[-1]
    return result


def describe_static(world, pawn, controller):
    """One-time report of settings that can freeze a character."""
    movement = pawn.get_editor_property("character_movement")
    log("pawn = %s, controller = %s" % (pawn.get_name(), controller.get_name() if controller else "None"))
    log("controller ignores move input: %s" % safe(lambda: controller.is_move_input_ignored()))
    log("movement mode: %s" % safe(lambda: movement.get_editor_property("movement_mode")))
    for prop in ("max_walk_speed", "max_acceleration", "ground_friction", "braking_deceleration_walking"):
        log("%s = %s" % (prop, safe(lambda p=prop: movement.get_editor_property(p))))
    log("movement component active: %s, ticking: %s" % (
        safe(lambda: movement.is_active()), safe(lambda: movement.is_component_tick_enabled())))
    log("pawn custom time dilation: %s, global: %s" % (
        safe(lambda: pawn.get_editor_property("custom_time_dilation")),
        safe(lambda: unreal.GameplayStatics.get_global_time_dilation(world))))

    mesh = pawn.get_editor_property("mesh")
    anim = safe(lambda: mesh.get_anim_instance(), None)
    if anim and not isinstance(anim, str):
        log("anim instance: %s, root motion mode: %s" % (
            anim.get_class().get_name(), safe(lambda: anim.get_editor_property("root_motion_mode"))))
    else:
        log("anim instance: none")

    # What's touching the capsule right now.
    capsule = pawn.get_editor_property("capsule_component")
    radius = capsule.get_unscaled_capsule_radius()
    half = capsule.get_unscaled_capsule_half_height()
    types = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1, unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
    touching = first_out(unreal.SystemLibrary.capsule_overlap_actors(
        world, pawn.get_actor_location(), radius + 2.0, half - 2.0, types, unreal.Actor.static_class(), [pawn]))
    names = [a.get_actor_label() if hasattr(a, "get_actor_label") else a.get_name() for a in (touching or [])]
    log("touching the capsule: %s" % (", ".join(names) if names else "nothing"))

    # Sweep the capsule a short way in 8 directions to see what blocks it.
    start = pawn.get_actor_location()
    start = unreal.Vector(start.x, start.y, start.z + 5.0)
    for step in range(8):
        angle = math.radians(step * 45.0)
        end = unreal.Vector(start.x + math.cos(angle) * PROBE_DISTANCE,
                            start.y + math.sin(angle) * PROBE_DISTANCE, start.z)
        hit = first_out(unreal.SystemLibrary.capsule_trace_single(
            world, start, end, radius, half - 5.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False,
            [pawn], unreal.DrawDebugTrace.FOR_DURATION, True))
        if hit is None:
            continue
        fields = hit.to_tuple()
        if fields[0]:
            actor = fields[9]
            label = actor.get_actor_label() if actor else "?"
            log("blocked by %s at %3d deg after %.0f cm%s" % (
                label, step * 45, fields[3], " (already overlapping)" if fields[1] else ""))
    log("sweeps done (red/green debug capsules show them in the viewport)")
    log("---- HOLD W NOW ----")


def sample(world, pawn):
    movement = pawn.get_editor_property("character_movement")
    velocity = pawn.get_velocity()
    speed = math.hypot(velocity.x, velocity.y)
    accel = safe(lambda: movement.get_current_acceleration(), None)
    accel_size = math.hypot(accel.x, accel.y) if accel is not None and not isinstance(accel, str) else -1
    montage = safe(lambda: pawn.get_current_montage(), None)
    root_motion = safe(lambda: pawn.is_playing_root_motion())
    log("t=%4.1fs accel=%7.1f speed=%6.1f mode=%s montage=%s rootmotion=%s" % (
        state["elapsed"], accel_size, speed,
        safe(lambda: movement.get_editor_property("movement_mode")),
        montage.get_name() if montage and not isinstance(montage, str) else "none", root_motion))


def tick(delta_seconds):
    state["elapsed"] += delta_seconds
    if state["elapsed"] < state["next"]:
        return
    state["next"] += INTERVAL

    world = game_world()
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0) if world else None
    if pawn is None:
        log("no player pawn (dead or not spawned)")
    else:
        sample(world, pawn)

    state["count"] += 1
    if state["count"] >= SAMPLES or world is None:
        unreal.unregister_slate_post_tick_callback(state["handle"])
        log("===== done =====")


def main():
    world = game_world()
    if world is None:
        return
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
    if pawn is None:
        unreal.log_error("MoveProbe: no player pawn in the running game")
        return
    log("===== start (%s) =====" % world.get_name())
    describe_static(world, pawn, pawn.get_controller())
    state["handle"] = unreal.register_slate_post_tick_callback(tick)


main()
