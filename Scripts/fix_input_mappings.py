"""
Fixes mapping contexts whose keys are split between "Default Key Mappings" and "Mapping Profile
Overrides" (a UE 5.7 Input Mapping Context feature).

Why: when an override entry exists for the active key profile (with user settings off that's the
empty name ""), Enhanced Input applies ONLY the override's mappings and ignores the defaults.
IMC_Combat ended up with Dodge/Sprint/PowerUps in an override and WASD/attacks in the defaults,
so Space worked but WASD and left-click did nothing. `showdebug enhancedinput` showed the default
mappings greyed out (not applied).

What it does, for every Input Mapping Context under /Game:
  - If it has profile overrides, merges every override mapping into Default Key Mappings
    (skipping exact action+key duplicates), clears the overrides, and saves the asset.
  - Logs each context's mappings before and after. Contexts without overrides are left alone.

How to run it: stop Play first, then Tools -> Execute Python Script -> this file, then press Play.
Read the "InputFix" lines in the Output Log. Undo = revert the .uasset in Git.
"""
import unreal


def log(message):
    unreal.log("InputFix: %s" % message)


def describe(mapping):
    action = mapping.get_editor_property("action")
    key = mapping.get_editor_property("key").get_editor_property("key_name")
    return (action.get_name() if action else "None", str(key))


def mapping_id(mapping):
    action = mapping.get_editor_property("action")
    key = mapping.get_editor_property("key").get_editor_property("key_name")
    return (action.get_path_name() if action else "", str(key))


def summarize(label, mappings):
    by_action = {}
    for mapping in mappings:
        action, key = describe(mapping)
        by_action.setdefault(action, []).append(key)
    log("  %s (%d):" % (label, len(mappings)))
    for action in sorted(by_action):
        log("    %s: %s" % (action, ", ".join(by_action[action])))


def fix_context(path):
    context = unreal.EditorAssetLibrary.load_asset(path)
    overrides = context.get_editor_property("mapping_profile_overrides")
    if not overrides or len(overrides) == 0:
        return False

    defaults = list(context.get_editor_property("default_key_mappings").get_editor_property("mappings"))
    log("%s has %d profile override(s)" % (context.get_name(), len(overrides)))
    summarize("Default Key Mappings (before)", defaults)

    merged = list(defaults)
    seen = {mapping_id(m) for m in merged}
    for profile, data in overrides.items():
        override_mappings = list(data.get_editor_property("mappings"))
        summarize("Override for profile '%s'" % profile, override_mappings)
        for mapping in override_mappings:
            if mapping_id(mapping) not in seen:
                merged.append(mapping)
                seen.add(mapping_id(mapping))

    new_defaults = unreal.InputMappingContextMappingData()
    new_defaults.set_editor_property("mappings", merged)
    context.set_editor_property("default_key_mappings", new_defaults)
    context.set_editor_property("mapping_profile_overrides",
                                unreal.Map(str, unreal.InputMappingContextMappingData))
    unreal.EditorAssetLibrary.save_loaded_asset(context, False)

    summarize("Default Key Mappings (after, overrides cleared, saved)", merged)
    return True


def main():
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    class_path = unreal.TopLevelAssetPath("/Script/EnhancedInput", "InputMappingContext")
    assets = registry.get_assets_by_class(class_path)
    fixed = 0
    for data in assets:
        path = str(data.package_name)
        if not path.startswith("/Game/"):
            continue
        if fix_context(path):
            fixed += 1
        else:
            log("%s: no profile overrides, left alone" % path)
    log("===== done: fixed %d mapping context(s) =====" % fixed)


main()
