# Map Design: The Descent

The game is a descent down a mountain of horrors. Each zone is lower than the one before it, ending at a boss fight on a cliff edge above Soul Valley.

## Tone

- **Vibrant comes from the color palette.** Every zone uses saturated, stylized colors, even the dark ones. Each zone has its own dominant hue, and the lighting and fog shift as you descend.
- **Horror comes from the monsters.** Each zone has its own kind of creature, and they get stranger and more threatening the lower you go. The environmental storytelling backs this up.

## Route: the Nomad Canyons tiered hub

**Nomad Canyons is the hub.** It's a canyon cut down the mountainside, with **ledges stepping down like terraces**:
- Each zone starts from one ledge, and its final one-way drop lands the player on the next ledge down.
- The player comes back through the hub between every zone, which matches the proposal's "small hub area connecting three to five short themed zones".
- The game still feels like a descent.

```
 ALTITUDE
   ▲
   │   [1] SNOWY PEAKS ............ home village (start); Heal pickup
   │          │ drop
   │   ═══ LEDGE A ═══  (checkpoint) ──► entrance to Forest
   │                                          │
   │                            [2] EVERGREEN FOREST ... Shockwave pickup
   │          ┌───────────────────────────────┘ drop
   │   ═══ LEDGE B ═══  (checkpoint) ──► side door to Marsh (optional)
   │          │                               │
   │          │                 [3] SWAMPY MARSH ...... Damage Buff pickup
   │          │  ┌────────────────────────────┘ drop
   │   ═══ LEDGE C ═══  (checkpoint): the Soul Valley overlook
   │          │ switchback path
   │   [4] ROCKY CLIFFS ........... boss arena on a ledge
   │          ╎ ring-out
   ▼      ~ SOUL VALLEY ~ ......... the abyss below (kill floor)
```

**How the hub ledges work:**
- **Ledge A** is the first view of the canyon. From here the player can see the lower ledges and Soul Valley glowing far below, which shows them the goal.
- **Ledge B** has two exits:
  - the side door into the Marsh
  - a path down to Ledge C, so the Marsh is skippable
- **Ledge C** is the last safe spot before the boss. Put a strong storytelling moment here.
- Every drop into the hub is one-way, so there's no backtracking and no gate logic. The Marsh is the only choice the player makes.
- **Each ledge is small:** 15–25 m across, with a few rocks, some storytelling props and a checkpoint. They're places to pause between zones, not areas to explore.

## Power-up per zone

| Zone | Power-up | Why |
|---|---|---|
| Snowy Peaks | Heal | The first tool should be forgiving. |
| Evergreen Forest | Shockwave | It's required for the ring-out, so it has to be on the critical path. |
| Swampy Marsh (optional) | Damage Buff | A bonus for exploring. If the marsh is cut, the game still works. |

This changes the plan from Nov 11, which earned them in key order. Keys stay as 1 = Heal, 2 = Damage Buff, 3 = Shockwave.

## The zone template

Every zone follows the same beats, so 3 zones means building one pattern three times:

1. **Entry.** Enter from a hub ledge and pass a checkpoint (`CombatCheckpointVolume`).
2. **Traversal.** A short stretch of ramps, ledges and narrow paths in the zone's theme.
3. **Encounter 1.** 1–2 enemies, triggered by a `CombatActivationVolume`.
4. **Storytelling beat.** A set piece hinting at those who descended before you.
5. **Encounter 2.** A harder fight in an open space, which can be cut if time runs short.
6. **Pickup.** A `PowerUpPickup`, then a one-way drop to the next hub ledge down.

Target length is **2–4 minutes per zone**. At walking speed (4 m/s) a 150–250 m path takes about 40–60 s, and the fights take up the rest.

## Zones

Each zone's monster is a reskin of the template enemy: a new mesh or material, new colors and maybe a scale change. Each can also have tuned stats (HP, speed, damage) in its own Blueprint child. Building a new AI for each zone isn't in scope.

**1. Snowy Peaks** (start, highest point: the Wanderer's home village)
- **Palette:** icy blues and whites, with warm sunlight and warm orange cabin windows.
- **The village:** the game opens here, with no enemies.
  - 4–6 cabins around a small square, with a lit fire or lantern at the center.
  - It's a calm moment to learn movement before the first fight.
  - The way out is a path past the last cabin, toward the edge of the mountain.
- **Cabins:** build one modular cabin, then place copies with variations:
  - The base cabin is a box body with a wedge roof, a door frame and lit window planes, with no interior.
  - Vary them by rotation, scale, roof color, a chimney or a lean-to.
  - That's about half a day of work, and it suits the low-poly style.
- **Monster:** _TBD_.
- **Traversal** (after the village): narrow ridge paths with walls on one side, plus snow-drift ramps.
- **Story:** the village is home. Just past its edge, the signs of what lies below begin: claw marks, a broken watch post, frozen figures facing downhill.
- **Encounters:** none in the village. Then 1 enemy at the village edge, then 2 further along. This doubles as the combat tutorial.

**2. Evergreen Forest**
- **Palette:** deep emerald and teal, with golden light shafts through the canopy.
- **Monster:** _TBD_.
- **Traversal:** dense trunks break up sightlines, and fallen logs serve as ramps and bridges.
- **Story:** trees marked with warnings, and a path of discarded gear.
- **Encounters:** an ambush in a clearing with 3 enemies. Picking up the Shockwave just before it teaches the player to use it.

**3. Swampy Marsh** (optional branch)
- **Palette:** acid green and violet, with glowing fog.
- **Monster:** _TBD_.
- **Traversal:** boardwalks over murky water and sunken ruins.
- **Story:** half-sunk shrines.
- **Encounters:** 2 fights on narrow boardwalks. If time is short, make it one.

**4. Rocky Cliffs: the boss**
- **Palette:** burnt orange and crimson rock under a magenta dusk, with Soul Valley glowing far below.
- **Approach:** a switchback path down from Ledge C, ending at a ledge arena.

## Boss arena and the ring-out

The arena is a ledge **30–40 m across**. One side is an open cliff edge about 10–15 m long; the other sides are rock walls.

- **The abyss:** a `CombatLavaFloor`, hidden from the player, sits far below the edge with `Damage` set to 100. It kills the player or the boss on contact. This uses the template class with no new code.
- **Ring-out on the boss:** knock the boss off the edge with a Shockwave or a heavy attack. The AI's navmesh stops it walking off by itself, so only knockback can send it over.
- **Ring-out on the player:** in phase 2 the boss's hits get much larger knockback. That's a small C++ change in `ABossCharacter::OnEnterPhase`.
- **Respawn:** place a checkpoint at the arena entrance so a ring-out death restarts the fight there.

## Build measurements

These come from the tuned values (Nov 14): capsule 35 cm radius and 180 cm tall, walk 450 cm/s, sprint 700 cm/s, dodge launch 1200 cm/s, and camera distance 350 cm.

**Suggested elevations** (Z values; 1 m = 100 units):

| Area | Elevation | Size |
|---|---|---|
| Village plateau | 60 m | about 40 × 40 m |
| Ledge A | 45 m | 15–25 m |
| Forest | descends from 45 m to 30 m | about 60 × 60 m |
| Ledge B | 30 m | 15–25 m |
| Marsh | 30 m down to 15 m | small |
| Ledge C | 15 m | 15–25 m |
| Boss arena | 5 m | 30–40 m |
| Abyss kill floor | −60 m | |

| Element | Size |
|---|---|
| Path with no combat | at least 3 m wide |
| Path with enemies | at least 6 m wide |
| Encounter space (1–3 enemies) | 15–20 m across |
| Boss arena | 30–40 m across |
| Ceilings and overhangs where you fight | at least 4 m, so the camera doesn't clip |
| Ramps | at most 35° (the engine's walkable limit is about 44°) |
| Steps | at most 45 cm (`MaxStepHeight`). Anything taller blocks the player, because there's no jump. |
| One-way drops | 3–8 m. The template has no fall damage. |
| Edges the player shouldn't fall off | block them with walls or rocks, or put a kill floor and a checkpoint underneath |

## Technical setup

- **One map:** `Content/Wanderer/Maps/Lvl_Descent`, created from the **Basic** level template, **without World Partition**. World Partition streams areas in and out, which suits huge open worlds. Here it would only get in the way, since the view from Ledge A down to Soul Valley needs distant areas to stay loaded. There are no level transitions.
- **Atmosphere comes mostly from altitude.** Use one Exponential Height Fog, so fog naturally gets thicker lower down: clear peaks, foggy marsh, murky valley. Add one unbound Post Process Volume per zone for its color grade.
- **Template pieces to use:**
  - `CombatCheckpointVolume` for respawn points
  - `CombatActivationVolume` and the enemy spawner for encounters
  - `CombatLavaFloor` for the abyss
- **Code still needed:**
  - Boss knockback that increases in phase 2
  - A win screen when the boss dies, or falls

## Starter greybox layout

Every piece below is a **Shapes → Cube** with the given Location, Rotation and Scale, entered in the **Details** panel. The values are in Unreal units (cm). A cube is 1 m on each side, so its Scale equals its size in meters.

- The route heads east, along **+X**. The zones loop out to the **+Y** side.
- Each slab is 1 m thick, and its Location Z is half a meter below its walking surface.
- Treat this as a starting point. Move, stretch or reshape pieces once you've walked through them.

| Name | Location (X, Y, Z) | Rotation (Pitch) | Scale (X, Y, Z) | Surface height | Connects to |
|---|---|---|---|---|---|
| Village_Plateau | 0, 0, 5900 | 0 | 40, 40, 1 | 59.5 m | Its east edge continues into Peaks_Path |
| Peaks_Path | 5000, 0, 5900 | 0 | 60, 6, 1 | 59.5 m | A 4 m drop into Fight1 |
| Peaks_Fight1 | 8900, 0, 5500 | 0 | 18, 18, 1 | 55.5 m | The ramp down |
| Peaks_Ramp | 11800, 0, 5225 | **−7.8** | 40.4, 6, 1 | 55.5 → 50 m | Fight2 |
| Peaks_Fight2 | 14800, 0, 4950 | 0 | 20, 20, 1 | 50 m | A 5 m drop onto Ledge A (Heal pickup here) |
| **Ledge_A** | 16800, 0, 4450 | 0 | 20, 20, 1 | 45 m | Its +Y side is the Forest entrance |
| Forest_Entry | 16800, 2500, 4150 | 0 | 16, 30, 1 | 42 m | A 4 m drop into the Clearing |
| Forest_Clearing | 18000, 5500, 3750 | 0 | 30, 30, 1 | 38 m | The ambush, with the Shockwave pickup at its entrance |
| Forest_Exit1 | 21250, 5000, 3450 | 0 | 35, 10, 1 | 35 m | A 2 m drop onto Exit2 |
| Forest_Exit2 | 23000, 3250, 3250 | 0 | 16, 45, 1 | 33 m | A 3 m drop onto Ledge B |
| **Ledge_B** | 23000, 0, 2950 | 0 | 20, 20, 1 | 30 m | Marsh side door on its −Y side (later), ramp to the east |
| LedgeB_Ramp | 26000, 0, 2203 | **−20.6** | 42.7, 6, 1 | 30 → 15 m | Ledge C |
| **Ledge_C** | 29000, 0, 1450 | 0 | 20, 20, 1 | 15 m | The boss ramp |
| Boss_Ramp | 31500, 0, 953 | **−18.4** | 31.6, 6, 1 | 15 → 5 m | The arena |
| Boss_Arena | 34750, 0, 450 | 0 | 35, 35, 1 | 5 m | The cliff edge is its east (+X) side |

**Village placeholders.** Put 5 cubes on the plateau as cabins, each with Scale 6, 5, 4 and Location Z 6150, so they sit on the surface. Spread them around the west half of the plateau, for example at (−1200, −1200), (−1200, 0), (−1200, 1200), (0, −1400) and (0, 1400). Keep the east side clear for the path out.

## Gameplay placements

All values are in cm. A yaw of 180 makes a spawner face west, toward the player arriving.

**Pickups** (`PowerUpPickup`):

| Power-up | Where | Location |
|---|---|---|
| Heal | Peaks_Fight2, by the drop to Ledge A | 15500, 0, 5100 |
| Shockwave | Forest_Clearing, just inside the entrance | 17000, 4300, 3900 |
| Damage Buff | Ledge B. A placeholder home while the Marsh is cut; it moves into the Marsh if the Marsh is built. | 23500, -600, 3100 |

**Encounters:**
- Each enemy is one `BP_CombatEnemySpawner`, with **Should Spawn Enemies Immediately** off and **Spawn Count** 1.
- One `BP_CombatActivationVolume` per fight triggers that fight's spawners.

| Fight | Spawners (Location, Yaw) | Activation volume |
|---|---|---|
| Peaks Fight 1 | (9500, 0, 5650), yaw 180 | 8600, 0, 5600 |
| Peaks Fight 2 | (15200, -500, 5150) and (15200, 500, 5150), yaw 180 | 14000, 0, 5100 |
| Forest ambush | (17200, 6600, 3950), (18800, 6600, 3950) and (19000, 4800, 3950), yaw 180 | 18000, 5500, 4300 |

**Checkpoints** (`BP_CombatCheckpointVolume`): Ledge A (16800, 0, 4600), Ledge B (23000, 0, 3100) and Ledge C (29000, 0, 1600).

**The abyss** (`BP_CombatLavaFloor`): centered at (40000, 0, −6000) and at least 150 × 150 m, so it catches anything knocked off the arena's east edge.
- It sits above the map's Kill Z of −7000, so falling bodies land on it and die properly, rather than being removed by Kill Z without counting as a death.
- Leave it visible: from the ledges above, it's Soul Valley glowing below.

## Build order

Build the critical path first, so cutting the marsh is clean:

1. **Greybox the hub canyon and the whole route roughly** (about 1 day). Ledges A–C and every zone are plain boxes, but you can walk from start to boss. Use it to check scale with the tuned movement.
2. **Snowy Peaks:** the full blockout, its encounters and the Heal pickup.
3. **Evergreen Forest:** the full blockout, its encounters and the Shockwave pickup.
4. **Rocky Cliffs:** the arena, the abyss, and a boss placeholder.
5. **Swampy Marsh**, only if steps 1–4 are done by **Nov 18**. Otherwise cut it and mention the cut in the writeup.
