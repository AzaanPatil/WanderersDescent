"""
Imports the game's sounds into /Game/Wanderer/Audio under the names the C++ sound slots expect
(see Source/WanderersDescent/Game/WandererAudio.h), and sets up the level's music and wind.

How to run it:
  1. Put the sound files in SOURCE_DIR (by default Downloads/WD_Audio). Subfolders are fine, so
     the free Kenney CC0 packs can be unzipped straight into it:
       - Impact Sounds:    https://kenney.nl/assets/impact-sounds
       - RPG Audio:        https://kenney.nl/assets/rpg-audio
       - Interface Sounds: https://kenney.nl/assets/interface-sounds
       - Music Jingles:    https://kenney.nl/assets/music-jingles
     For anything a pack doesn't cover (music, wind, a boss roar), drop in a file named after
     the role, e.g. MUS_Explore.mp3, MUS_Boss.mp3, AMB_Wind.mp3, SFX_BossRoar.wav. A file named
     after a role always wins over the pack candidates below.
  2. Open Lvl_Descent, then run Tools -> Execute Python Script -> this file.
  3. Save All.

What it does:
  - Re-running re-imports and replaces the sounds.
  - Roles with no file stay silent; the Output Log lists what was used and what's missing.
  - In Lvl_Descent it also places two Ambient Sounds that play everywhere:
      - WD_Music: the exploration music, tagged "Music" so the boss can fade it out.
      - WD_Wind: a quiet wind loop.
"""
import os

import unreal

SOURCE_DIR = os.path.join(os.path.expanduser("~"), "Downloads", "WD_Audio")
DEST = "/Game/Wanderer/Audio"
EXTENSIONS = (".ogg", ".wav", ".mp3", ".flac")

# Role -> Kenney file names to try, in order. A file named exactly like the role overrides these.
ROLES = {
    "SFX_Swing":       ["knifeSlice", "knifeSlice2", "drawKnife1"],
    "SFX_Impact":      ["impactPunch_heavy_000", "impactPunch_medium_000", "chop"],
    "SFX_Hurt":        ["impactSoft_heavy_001", "impactPunch_medium_002"],
    "SFX_Dodge":       ["cloth2", "cloth1", "cloth3"],
    "SFX_Heal":        ["maximize_006", "confirmation_002", "confirmation_001"],
    "SFX_DamageBuff":  ["maximize_008", "maximize_004", "confirmation_003"],
    "SFX_Shockwave":   ["impactBell_heavy_001", "impactMetal_heavy_002", "impactMining_003"],
    "SFX_Pickup":      ["confirmation_004", "maximize_001", "pluck_002"],
    "SFX_PlayerDeath": ["impactSoft_heavy_004", "impactPunch_heavy_004"],
    "SFX_BossAttack":  ["impactPunch_heavy_002", "impactMetal_heavy_000"],
    "SFX_BossRoar":    [],
    "SFX_BossDeath":   ["impactBell_heavy_004"],
    "MUS_Victory":     ["jingles_STEEL00", "jingles_SAX00", "jingles_NES00", "jingles_PIZZI00"],
    "MUS_Explore":     [],
    "MUS_Boss":        [],
    "MUS_Title":       [],   # falls back to the exploration music
    "AMB_Wind":        [],
}
FALLBACK_ROLE = {"MUS_Title": "MUS_Explore"}
LOOPING = {"MUS_Explore", "MUS_Boss", "MUS_Title", "AMB_Wind"}

# Ambient Sounds placed in Lvl_Descent: label -> (role, volume, tags)
LEVEL_SOUNDS = {
    "WD_Music": ("MUS_Explore", 0.45, ["Music"]),
    "WD_Wind": ("AMB_Wind", 0.3, []),
}


def index_files(root):
    """Maps lower-case file stem -> full path, for every audio file under root."""
    files = {}
    for folder, _, names in os.walk(root):
        for name in names:
            stem, ext = os.path.splitext(name)
            if ext.lower() in EXTENSIONS:
                files.setdefault(stem.lower(), os.path.join(folder, name))
    return files


def pick(role, files):
    if role.lower() in files:
        return files[role.lower()]
    for candidate in ROLES[role]:
        if candidate.lower() in files:
            return files[candidate.lower()]
    if role in FALLBACK_ROLE:
        return pick(FALLBACK_ROLE[role], files)
    return None


def import_sounds(files):
    chosen = {role: pick(role, files) for role in ROLES}
    tasks = []
    for role, path in chosen.items():
        if not path:
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", role)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    for role in LOOPING:
        asset_path = "%s/%s" % (DEST, role)
        if chosen.get(role) and unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            sound = unreal.EditorAssetLibrary.load_asset(asset_path)
            sound.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_asset(asset_path)

    for role, path in chosen.items():
        if path:
            unreal.log("Audio: %-16s <- %s" % (role, os.path.relpath(path, SOURCE_DIR)))
        else:
            unreal.log_warning("Audio: %-16s MISSING (silent until a file named %s.* is added)" % (role, role))
    return chosen


def place_level_sounds():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world is None or world.get_name() != "Lvl_Descent":
        unreal.log_warning("Audio: open Lvl_Descent and re-run to place the music and wind")
        return

    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    existing = {a.get_actor_label(): a for a in actor_sub.get_all_level_actors()}

    with unreal.ScopedEditorTransaction("Place music and wind"):
        for label, (role, volume, tags) in LEVEL_SOUNDS.items():
            asset_path = "%s/%s" % (DEST, role)
            if label in existing or not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
                continue
            sound = unreal.EditorAssetLibrary.load_asset(asset_path)
            actor = actor_sub.spawn_actor_from_object(sound, unreal.Vector(0.0, 0.0, 6500.0))
            actor.set_actor_label(label)
            actor.set_folder_path("Audio")
            actor.set_editor_property("tags", tags)
            actor.get_editor_property("audio_component").set_editor_property("volume_multiplier", volume)
            unreal.log("Audio: placed %s (%s)" % (label, role))


def main():
    if not os.path.isdir(SOURCE_DIR):
        unreal.log_error("Audio: folder not found: %s" % SOURCE_DIR)
        return
    files = index_files(SOURCE_DIR)
    unreal.log("Audio: found %d audio files in %s" % (len(files), SOURCE_DIR))
    import_sounds(files)
    place_level_sounds()


main()
