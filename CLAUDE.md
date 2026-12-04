# Wanderer's Descent

A third-person exploration/combat game, built solo as a class project (4232, Fall 2026). Unreal Engine 5.7, C++ plus Blueprints. See [README.md](README.md) for the code layout, editor setup and quick tests.

## The game (from the proposal)

The player explores Nomad Canyons, a hub connecting 3 to 5 short themed zones, on the way to Soul Valley, where a single multi-phase boss fight ends the game.

**Mechanics**
- Light and heavy attacks.
- A dodge with brief invincibility frames.
- Stamina that governs how aggressively the player can act.
- Combat power-ups on several keys, with a 10 s cooldown between power-ups.
- Light traversal and environmental storytelling.

**Style**
- Simple geometric low-poly blockouts for environments.
- Hand-painted textures, trim sheets and lighting carry most of the atmosphere.
- Full detail is reserved for hero elements: the player, weapons and the boss.

## Schedule

- **Due:** Saturday, December 5, 2026.
- **Target (revised Nov 24):** feature-complete by **Friday, Nov 27**. Nov 28–Dec 2 is polish and bug fixing only, with no new features. The user wants to be completely done by **Dec 2**, leaving Dec 3–5 as buffer.
- **Other project:** this shares the Dec 5 deadline with the user's Job Tracker C# project (ITSC 3112), so weigh scope against both.

The user's own checklist is the main plan. It uses Sunday–Saturday weeks called "Depths"; Depth 05 onward weren't shared yet. `MILESTONES.md` is an older plan written by Claude and may be out of date.

| Depth | Dates | Items |
|---|---|---|
| 01 Pre-Production & Setup | Oct 5–11 | Project created; Git set up; Mannequin moving in a test level; moodboard and color palette; combat kit on paper (attack windows, i-frames, stamina costs) |
| 02 Movement & Camera Feel | Oct 12–18 | Tune camera (distance, lag, collision); movement feel (acceleration, turning, run/sprint); idle/walk/run in the Animation Blueprint; stamina data layer (regen, costs, no UI) |
| 03 Combat Prototype | Oct 19–25 | Light/heavy attacks with hit detection; damage and hit reactions on a test dummy; dodge/roll with i-frames; combat-feel pass against a static target |
| 04 Enemy AI v1 | Oct 26–Nov 1 | AI that patrols, detects, chases and attacks (the user wrote "behavior tree"; the template uses StateTree); one enemy type fighting the player; hit-stop, camera shake, hit VFX; playtest and tune the first encounter |

**Status as of Oct 16:** the code exists for:
- the stamina data layer, sprint, and the dodge with i-frames
- light/heavy attacks and hit detection, via the template
- a test dummy and an enemy AI, both from the template

A play test in `Lvl_Combat` passed. The dodge has no animation yet (launch only), and there's no stamina or power-up UI yet; on-screen debug messages stand in for it.

**Nov 11 replan.** No work happened between Oct 16 and Nov 11 (the user was finishing other classes), so the Depth schedule was replaced with this one:

| Dates | Focus |
|---|---|
| Nov 11–14 | Core feel and systems: camera/movement tuning, idle/walk/run in the AnimBP, power-up effects, HUD (stamina, health, power-up cooldown) |
| Nov 15–20 | World: Nomad Canyons hub and 3 small zones blocked out, enemies placed, a power-up pickup at the end of each zone |
| Nov 21–25 | Boss: Soul Valley arena and a 2-phase boss. Feature-complete moves to Nov 25, taking part of the buffer. |
| Nov 26–Dec 5 | Polish and ship: hit-stop, camera shake, VFX, lighting and textures, bug fixes, packaging |

**Status as of Nov 24:** the greybox of `Lvl_Descent` is complete, with pickups, encounters, checkpoints, the lava abyss and the 2-phase boss with its victory screen (committed Nov 20). The Marsh was cut, so the Damage Buff pickup sits on Ledge B. Still needed for feature-complete (Nov 27): the HUD, a dodge animation (and a check of idle/walk/run), a title screen, and hit feel.

**Status as of Nov 27: feature-complete.** The HUD, title screen (`Lvl_Title`), dodge animation and hit-stop are all in. From Nov 28 to Dec 2 it's polish only, with no new features:
- hero art (sourced from Fab or Mixamo, not modeled)
- a monster for each zone
- village cabins and zone dressing
- palettes and lighting
- sound
- bug fixes
- a packaged build

**Status as of Dec 3: demo submitted.** The playtest bugs were fixed (input, pickups, Forest ambush, boss AI and ring-out, packaging), and the demo video was recorded from the packaged build and submitted ahead of the Dec 5 deadline.

## Scope decisions (Nov 11)

- **The map is a descent down a mountain.** The zones are Snowy Peaks → Evergreen Forest → Swampy Marsh (an optional branch, cut if it isn't started by Nov 18) → Rocky Cliffs, where the boss fight is. Nomad Canyons is a tiered hub: canyon ledges stepping down the mountain, with each zone starting from one ledge and dropping onto the next. The palette is vibrant, and the horror comes from each zone's monsters. The boss can be beaten with a ring-out off the cliff. Details are in [MAP_DESIGN.md](MAP_DESIGN.md).
- **3 power-ups:** Heal, Damage Buff and Shockwave on keys 1/2/3, sharing a 10 s cooldown. Peaks gives Heal, Forest gives Shockwave (it's needed for the ring-out) and the Marsh gives Damage Buff. `IA_PowerUp4` exists but has nothing in its slot.
- **No jump.** Traversal uses ramps, paths and drops only, and Space stays as dodge.
- **The template's health numbers are kept** (player 5 HP, damage 1). Scaling them by 10 was considered and dropped: the template's `ClampMax=100` on HP and damage would make a 300 HP boss impossible to edit.

## Architecture decisions

- **Built on the template's `Variant_Combat`.** The player is `WandererCharacter`, extending `CombatCharacter`. The boss is `BossCharacter`, extending `CombatEnemy`, so it reuses the StateTree AI and life bar. Don't reimplement health, hit detection, combos or enemy AI; the template already has them.
- **Our C++ goes in `Source/WanderersDescent/Game/`.** Our assets go in `Content/Wanderer/`. Leave the template's C++ and assets unedited where possible. The only edited template assets are `IMC_Combat` (new key mappings) and `Lvl_Combat`'s GameMode Override.
- **Stamina is charged in two places:**
  - `HandleMontageStarted` charges every fresh attack, because the template can start attacks from buffered input that bypasses `DoComboAttackStart`.
  - `CheckCombo` charges each follow-up hit of a combo.

  The `Do...Start` overrides only block an attack when there isn't enough stamina.
- **Dodge invincibility** works by overriding `TakeDamage` and returning 0 while `bIsInvincible` is set.
- **Power-ups:**
  - `PowerUpComponent` holds the `EPowerUp` slots and the shared cooldown.
  - `WandererCharacter::DoActivatePowerUp` applies the effects:
    - Heal overrides the template's stub `ApplyHealing`.
    - Damage Buff raises `MeleeDamage` on a timer.
    - Shockwave is a pawn overlap sphere that calls `ICombatDamageable::ApplyDamage`.
  - Unlocks live in `UWandererProgressSubsystem` (a GameInstance subsystem), because respawning destroys the character.
  - `APowerUpPickup` unlocks one power-up on overlap.
  - Set `bUnlockAllForTesting` on the component to test without pickups.
- **Template health numbers are small:** player MaxHP is 5, enemy MaxHP 3, melee damage 1. The boss defaults to 30 HP.
- **Boss:**
  - `BossCharacter` has 2 phases by default (phase 2 at 50% HP; `Phase3HealthThreshold` is 0).
  - Phase 2 swaps in `Phase2KnockbackImpulse` and `Phase2LaunchImpulse`, which lets the boss throw the player off the cliff.
  - `HandleDeath` shows `VictoryWidgetClass` and switches to UI input.
  - `BP_Boss` is a duplicate of `BP_CombatEnemy`, reparented to `BossCharacter`. It's spawned by a spawner scaled 1.5×, so the boss comes out bigger.
  - `UWandererProgressSubsystem::ResetProgress` clears unlocks before **Play Again** reloads the level.
  - **Ring-out (Dec 3):** falling `RingOutDepth` (10 m) below its spawn height, or reaching Kill Z (`FellOutOfWorld`), calls `KillByRingOut` → `HandleDeath`. Before this, a boss knocked past the lava's edge was destroyed at Kill Z with no victory screen.
  - **Boss AI never ran (fixed Dec 3):** `ST_CombatEnemy`'s Schema → Context Actor Class was `BP_CombatEnemy`, and `BP_Boss` isn't a child of it (it's a reparented duplicate), so the StateTree refused to start ("Could not find context actor of type"). It's now the C++ `CombatEnemy`; `ACombatEnemy` had `abstract` removed (the only template C++ edit) because the class picker hides abstract classes.
  - **Melee range (Dec 3):** `ST_CombatEnemy`'s `TargetMeleeDistance` is 150 (was 100). The 1.5×-scaled boss couldn't get within 100 cm centre-to-centre, so it never attacked. `BP_Boss` Max HP is 15.
  - **Encounters (Dec 3):** [Scripts/audit_encounters.py](Scripts/audit_encounters.py) checks pickups, spawners and activation volumes and sets pickup types from the floor slab under them. [Scripts/fix_encounters.py](Scripts/fix_encounters.py) wired the boss arena volume to the boss spawner and stretched the Forest ambush volumes over `ForestClearing`.
- **HUD:**
  - `UWandererHUD` is a C++ widget base class. `NativeTick` updates widgets it binds by name: `HealthBar`, `StaminaBar`, `PowerUpBar1-3` and the optional `PowerUpLabel1-3`.
  - The layout is `WBP_HUD`, a Widget Blueprint whose parent is `WandererHUD`.
  - `WandererCharacter` creates the HUD in `NotifyControllerChanged` (from its `HUDClass` property) and removes it in `EndPlay`. It doesn't use `BeginPlay`, because a respawned character is possessed only after it spawns.
  - `NotifyControllerChanged` also resets the input mode to game-only and hides the cursor. The title and victory screens switch to UI input, and that setting carries over into the next level.
- **Title screen:**
  - `UWandererTitleScreen` binds `StartButton` and `QuitButton`. Start calls `ResetProgress`, then opens `GameLevel` (`Lvl_Descent`).
  - `AWandererTitleGameMode` has no default pawn. In `BeginPlay` it shows `TitleScreenClass`.
  - The assets are `WBP_TitleScreen`, `BP_TitleGameMode` and `Lvl_Title`.
  - **Controls list (Dec 2):** `AddControlsText` builds a `UTextBlock` in code (bottom-left, engine `DroidSansMono` font) from `DefaultControls` in `WandererTitleScreen.cpp`, so the widget layout isn't edited. The font is loaded by path, so `DefaultGame.ini` always cooks `/Engine/EngineFonts`; without that, packaged builds fall back to a proportional font. `ControlsOverride`, `ControlsFontSize` and `ControlsMargin` are in Class Defaults. Update `DefaultControls` if key mappings change.
- **Dodge animation:** if `DodgeMontage` has root motion, the animation moves the character and `LaunchCharacter` is skipped. With no input, the character rolls forward instead of hopping back. The template's `Variant_Platforming/Anims/AM_Dash` is the montage used.
- **Hit-stop:** `HitStop()` sets global time dilation to `HitStopTimeDilation` for `HitStopDuration` of real time. Its timer is scaled by the dilation, because timers run on game time.
  - It runs automatically in `TakeDamage`, and the Blueprint calls it from `DealtDamage`.
  - `EndPlay` restores normal speed if the character is destroyed mid hit-stop.
- **Hero art (Nov 29), all free Fab packs kept in their own `Content/` folders, not moved into `Wanderer/`:**
  - **Player:** `Survival_Character` (Arberry). `SK_Survival_Character` is on `BP_WandererCharacter`'s Mesh with the template's `ABP_Manny_Combat`. This works because `SKEL_Survival_Character` lists `/Game/Characters/Mannequins/Meshes/SK_Mannequin` under Compatible Skeletons (its bones are the UE5 Manny's plus correctives). The player's floating `LifeBar` is Hidden in Game, since the HUD shows health.
  - **Weapon:** a `Weapon` static mesh component (`FreeMeleeWeaps/Static_Meshes/SM_axe`, NoCollision) on the `weapon_r` socket. The template's combo uses **unarmed** punch animations (`Characters/Mannequins/Anims/Unarmed/Attack`), so a sword or axe swings like a punch until sword animations are swapped into `AM_ComboAttack`.
  - **Boss:** `Whisper` (Leks), on the **UE4** Mannequin skeleton (`SKEL_Whisper_Skeleton`) with 16 animations of its own (Attack1–3, Idle1–4, Run, Walk variants, Taking_Damage1–2, Death). It can't share Manny's ABP, so it has its own set in `Whisper/Animations/` (hooked up Dec 1):
    - `BS_Whisper_Move`: a blend space on `Speed` (Idle1 → Walk1 → Run, 0–500).
    - `ABP_Whisper`: `Speed` = the pawn's velocity length (XY), then blend space → `Slot 'DefaultSlot'` → Output Pose.
    - `AM_Whisper_Combo`: Attack1–3, in sections `Default`, `Attack2`, `Attack3` (links cleared). There's a Do Attack Trace on each attack and a Check Combo near the end of Attack1 and Attack2.
    - `AM_Whisper_Charged`: Idle2 trimmed to 1.5 s (section `Default`, the loop) and then Attack3 (section `ChargeAttack`). Check Charged Attack sits just before `ChargeAttack`, and a Do Attack Trace sits at the impact. The untrimmed Idle2 is about 11.5 s, which made the wind-up 23–58 s.
    - `BP_Boss` uses `SK_Whisper` with `ABP_Whisper`. `ComboSectionNames` is [`Default`, `Attack2`, `Attack3`], and `Min/MaxChargeLoops` is 1/2.
  - The packs' demo folders and maps were deleted, and every texture had its source shrunk (2048 for the character and boss, 1024 for weapons), which took the packs from 1.6 GB to about 290 MB.
- **Environment packs (Nov 29), for the mountain look (cliffs under and around the greybox, a vista mountain backdrop, snow):**
  - `LP_RocksandCliffs` (Low Poly Cliffs & Rocks, Jay Creations) has 51 cliff and rock meshes, including a vista mountain. The listing warns of UE 5 shadow artifacts; the fix is `r.DistanceFieldAO=0`.
  - `Polytope_Studio/Nature_Free` has pines, trees and rocks. Its textures were shrunk to 1024. The free version has no snow parameter: the plants material (`M_Plants`) has only a `TOP COLOR` / `BOTTOM COLOR` vertical gradient.
  - `Wanderer/Environment/a-frame-cabin-sep2020` is a free A-Frame Cabin imported from FBX, for the village.
  - Voxel Biomes: Winter was rejected because it's 5.8-only and can't load in 5.7. The Peaks snow (Dec 2) is made of:
    - **Ground:** the Peaks floor slabs use `MI_Rocks_Snowy`. `M_Rock_Master` has a `UseTopSnow` option.
    - **Trees:** pines painted with the Foliage tool as `FT_Pine_Snowy` (in `Wanderer/Environment`, Height Min 4400). It overrides the needles with `MI_Trees_Pine_Snowy`, whose `TOP COLOR` is white.
    - **Snowfall:** `Wanderer/FX/NS_Snowfall`, a GPU emitter made from the Hanging Particulates template, with fixed bounds. It spawns in a 70 m box. Its fall comes from Add Velocity together with Wind Force Z −150; Aerodynamic Drag is off. Several copies are placed across the Peaks.
    - **Lighting:** the warm sun makes the snow read cream at golden hour. A blue SkyLight tint was tried and rejected, because it turned the pines too blue.
  - Fab packs keep shipping orphaned `__ExternalActors__/ThirdPerson/Maps` and `__ExternalObjects__/ThirdPerson/Maps` folders, along with loose `.png` files. Delete both after each import.
- **Sound (Dec 2):**
  - **Sound slots:** they're `TSoftObjectPtr<USoundBase>` properties whose defaults point at `/Game/Wanderer/Audio/<Role>` (via `WandererAudio::Path` in `Game/WandererAudio.h`). An imported file is picked up with no Blueprint edits; a missing one is silent. `DefaultGame.ini` always cooks `/Game/Wanderer/Audio`, because soft references alone wouldn't package the files.
  - **[Scripts/import_audio.py](Scripts/import_audio.py):** imports from `Downloads/WD_Audio` under the role names. It searches the free CC0 Kenney packs (Impact, RPG, Interface, Music Jingles) by filename, and a file named after a role overrides the pack's pick. Music (`MUS_Explore`, `MUS_Boss`), `AMB_Wind` and `SFX_BossRoar` came from Pixabay. In `Lvl_Descent` the script also places the `WD_Music` (tagged `Music`) and `WD_Wind` Ambient Sounds.
  - **Player hooks:**
    - **Swing:** `DoAttackTrace` plays it at the moment a hit lands. Heavy attacks use a lower pitch.
    - **Impact:** `HitStop`, which covers hits the player lands and hits they take.
    - **Hurt:** `TakeDamage`.
    - **Dodge:** `DoDodge`.
    - **Power-ups:** `DoActivatePowerUp`, one sound per power-up.
    - **Death:** `HandleDeath`.
  - **Pickup:** `PowerUpPickup` plays its sound on collect.
  - **Boss:**
    - **Fight start:** when the player comes within `FightStartRadius` (30 m), the boss fades out `Music`-tagged Ambient Sounds, starts `MUS_Boss` and roars.
    - **Attacks and phases:** it plays its attack sound on `DoAttackTrace` and roars on each new phase.
    - **Death:** a death sound, then the boss music fades out and the `MUS_Victory` jingle plays.
  - **Title screen:** `WandererTitleGameMode` plays `MUS_Title`, which falls back to the exploration music.
- **Lighting and backdrop (Dec 1):**
  - **Lighting:** a warm sun and an `ExponentialHeightFog` at Z 1500 with falloff 0.5, so the fog thickens lower down and hides the void. `PPV_Global` is unbound. `PPV_Peaks`, `PPV_Forest` and `PPV_Cliffs` are bound, with priority 1, and tint each zone.
  - **Backdrop:** the rock and mountains come from [Scripts/generate_backdrop.py](Scripts/generate_backdrop.py). Run it with **Tools → Execute Python Script**; it needs the Python Editor Script Plugin.
    - It stacks `LP_RocksandCliffs` rocks under each floor slab, listed by Outliner label in `FLOOR_LABELS`. The stacks widen going down, and the material follows altitude (snowy, grey, tan). It also places a ring of vista mountains.
    - Everything it spawns is `BD_*`, in `Backdrop/Generated`, and NoCollision, so falls and the boss ring-out still reach the lava floor.
    - Re-running replaces the previous result, so redo hand edits to those actors after a re-run. Change `SEED` for a different layout.
    - If a floor slab is renamed or added, update `FLOOR_LABELS`.
  - **Cabins:** [Scripts/place_cabins.py](Scripts/place_cabins.py) replaced the `Cabin1–5` placeholder cubes with the A-Frame mesh. Each cabin keeps its label, sits on the floor and faces the village center (`FRONT_YAW_OFFSET` corrects the facing if it's wrong).
  - **Forest:** `FT_Pine_Green` (Height Max 4400), painted around the Forest slabs, leaving fight centers and paths clear. Foliage pines have collision, so keep them off PlayerStart, spawners and pickups.

## Gotchas

- **Folder names:** never name a source folder with a prefix of `WanderersDescent` (e.g. `Wanderer/`). Unreal's header tool matches include paths by text prefix and generates broken includes (`DescentCharacter.h`) for the template classes. That's why our folder is `Game/`.
- **Respawn class:** the respawned player's class comes from the player controller's `CharacterClass` (`BP_WandererPlayerController`), not the game mode.
- **Input Mapping Context profile overrides (5.7):** if an IMC has an entry under **Mapping Profile Overrides** for the active key profile (`""` when Enhanced Input user settings are off), *only* that entry's mappings are applied and **Default Key Mappings** are ignored. `IMC_Combat` had Dodge/Sprint/PowerUps in an override and WASD/attacks in the defaults, so only Space worked (fixed Dec 2). Add new keys to **Default Key Mappings** only.
  - Diagnose in PIE with the console command `showdebug enhancedinput`: mappings drawn greyed out aren't applied.
  - Scripts: [Scripts/check_player_setup.py](Scripts/check_player_setup.py) (static check of input, game mode and spawn points), [Scripts/probe_movement.py](Scripts/probe_movement.py) (run during PIE while holding W; samples acceleration and speed and sweeps for blockers), and [Scripts/fix_input_mappings.py](Scripts/fix_input_mappings.py) (merges overrides into the defaults).
- **Lvl_Title's GameMode Override** must be `BP_TitleGameMode`. It was once lost from the saved map, so the level fell back to the global `BP_WandererGameMode` and showed a black void with the HUD.
- **No jump:** the template's `CombatCharacter` doesn't bind jump. Space is used for dodge. If traversal needs a jump, it has to be added.
- **Default maps:** `GameDefaultMap` is `Wanderer/Maps/Lvl_Title`, so packaged builds open on the title screen. `EditorStartupMap` is `Lvl_Descent`.
- **Maps to cook:** `DefaultGame.ini` lists `Lvl_Title` and `Lvl_Descent` under `+MapsToCook`. Without it only the startup map was cooked (the title screen opens `Lvl_Descent` by name, which the cooker can't follow), so Start in the packaged game failed with "Invalid URL" and reloaded the title. Add any new level there.
- **File locks on `.cpp` edits:** saving a source file sometimes fails with `EPERM ... rename`. It's probably VS Code's C++ indexer holding the file. Retrying usually works. If it keeps failing, write the file in place (open it with truncate and write) rather than replacing it.
- **Fab assets:**
  - Check the size before committing; 8K packs can add over 1 GB to LFS.
  - Shrink textures with right-click on the selected textures → **Texture Source Actions → Reduce Size**. This shrinks the `.uasset` source; Max Texture Size only changes the cooked size.
  - Glb-only Fab downloads land in the hidden `C:\ProgramData\Epic\EpicGamesLauncher\VaultCache\FabLibrary`.
- **Force Delete of large folders crashes the editor** (stack overflow, seen with 156 packages). Instead, close the editor and delete the folders from disk, after checking for references by searching other `.uasset` files for the `/Game/...` path. Also delete the matching `Content/__ExternalActors__/<path>` and `__ExternalObjects__/<path>` folders for World Partition demo maps.
- **Obsolete scaffold:** `School\WanderersDescent` (outside `Unreal Projects`) is an early hand-written scaffold targeting UE 5.4. It isn't part of this project.

## Building and verifying

Command-line build. The editor must be closed, or Live Coding will block it:

```
"C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" WanderersDescentEditor Win64 Development "-Project=C:\Users\azaan\Coding Projects\School\Unreal Projects\WanderersDescent\WanderersDescent.uproject" -WaitMutex
```

The toolchain is Visual Studio 2026 (MSVC 14.51). Errors land in `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`.

**Packaging.** A Win64 Development build takes about 15 minutes. Close the editor first, and make sure at least 3 GB of RAM is free; VS Code's C/C++ extension alone can take 3 GB. The build goes to `Saved/Packaged/Windows/WanderersDescent.exe` (about 1 GB, gitignored). The first test package (Nov 28) had 0 errors.

```
"C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=C:\Users\azaan\Coding Projects\School\Unreal Projects\WanderersDescent\WanderersDescent.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=C:\Users\azaan\Coding Projects\School\Unreal Projects\WanderersDescent\Saved\Packaged" -utf8output
```

The `.sln` and the VS Code workspace are generated files and are gitignored. Regenerate the workspace with **Tools → Generate Visual Studio Code Project** in the editor.

Binary assets go through Git LFS (`.gitattributes`). LFS is already installed on this machine.

## Working with the user

- **Commits:** the user makes commits themselves. Stage files and check what would be committed if useful, then give them the commit message rather than running `git commit`.
- **Editor work:** when a step needs the Unreal Editor (creating assets, Blueprints, settings), give a click-by-click walkthrough with exact menu names for 5.7, and say which tool each step happens in (Unreal vs Visual Studio).
- **Screenshots:** the user often shares screenshots. Check which folder or project they show, since mixing up the old scaffold folder has happened before.
