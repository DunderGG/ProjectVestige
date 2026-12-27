# Home farm layout plan

## Full property master plan

@DunderGG chose [Concept E and the woodland studies](../../../Images/ConceptArt/HomeFarm/README.md) for the visual direction on 2026-12-25. Use this plan for new environment studies. The [slice coordinate sheet](#coordinate-sheet) still describes the playable blockout. Its measurements, tests and existing gameplay decisions remain in force until a replacement layout has been tested.

![Proposed full property with the orchard sightline and optional fields](HomeFarmConcept.svg)

### From the gate to the valley

Follow the curved lane from the proposed south gate past the shipping bin and mailbox. The old tree marks the turn between the cottage on the left and the workshop barn on the right. Keep the well close to the porch in concept views. Leave a clear approach to the starter plot. The shop dispensers are temporary economy test fixtures. Keep them out of permanent landscaping.

Walk around the west side of the cottage and look northwest along the dashed arrow. The ground falls **gently away from the house** across usable land. Keep the steep descent beyond the property. The inherited farm has mixed woodland here, with fallen branches, saplings and a few old fruit trees. A faded track leads through a break in the canopy. The river valley should just be visible.

In the restored study, the same track opens into a grassy lane between fruit trees. Keep the greenhouse and mature crowns to the sides. The view widens as brush clears. Keep woodland around the edges. The orchard is one possible use of the land. No cliff excavation or mandatory clear-cutting is assumed.

| From west of the cottage | After orchard restoration |
|---|---|
| [![Woodland and a glimpse of the valley](../../../Images/ConceptArt/HomeFarm/StandingWild-Codex.png)](../../../Images/ConceptArt/HomeFarm/StandingWild-Codex.png) | [![Grass lane between flowering trees](../../../Images/ConceptArt/HomeFarm/Standing-Codex.png)](../../../Images/ConceptArt/HomeFarm/Standing-Codex.png) |

### Room to grow

The drawing uses the full 100 × 80 m property with north up. Its field numbers describe area, not unlock order. Count one square metre per tile. The orchard, pasture, greenhouse, routes and buildings are separate.

| Plot | Footprint | Extra tiles | Total if used |
|---|---|---:|---:|
| 1 · Starter | 8 × 8 m | 64 | 64 |
| 2 · Two extensions | 8 × 8 m each | 128 | 192 |
| 3 · East | 16 × 16 m | 256 | 448 |
| 4 · Optional west field | 16 × 20 m | 320 | 768 |
| 5 · Optional quarry floor | 16 × 12 m | 192 | 960 |

The west field could replace stumps and rough grass. The northeast quarry behind the barn could expose a planting shelf after rubble removal and soil restoration. This is separate from the gentle orchard slope. The last two plots are a space study. They add no mining, animal, irrigation or extra farming rules.

### Before changing the level

Compare [the existing reservations](HomeFarmFull.svg) with the master plan. Test the porch well against the current 9 m refill trip and the gate bin against the harvest route from both fields. Check the southern approach with the town still east, the spring's shortcut, the contamination gradient and room for house extensions, utilities and future buildings. Walk the slope in both directions. Check the [valley view](Backdrop.md#the-view-from-the-cottage) through mature foliage from the normal play camera. Verify access, watering capacity and performance before counting optional land as usable.

## Current vertical slice

**Status:** the plan for laying out `/Game/Maps/L_Farm` for the vertical slice (roadmap item in [Roadmap.md, section 4.7](../../Roadmap.md#47-starting-and-testing-the-slice)). Rewritten on 2026-11-25 from the plan of 2026-11-14, which came before the well, the shipping bin, the seed dispensers and the contamination bands. Extended on 2026-12-04 with the metrics, a coordinate sheet, how the blockout is built and checked, and the art pass that follows it. Extended on 2026-12-05 with the full farm around this core, the land it grows into over the game ([how the farm grows](#how-the-farm-grows)); the core's layout didn't change.
**Map:** work in `L_Farm` itself, not in a copy. Commit the map before starting, so Git is the way back.

![Top-down plan of the home farm](./HomeFarm.svg)

## What it is for

The vertical slice needs one small farm where a first-time player can find the house, the field, Hob and the service yard without being told, and do a day's chores without long walks. This plan fixes what is already decided, sets size targets in walking time, and lists what the blockout must prove before the screenshot art pass dresses it. It adds no gameplay and no system.

It is not the robot town, not the cryo-pod opening and not the final art. Those come later and keep the room this plan leaves for them.

## Fixed by decisions already made

Don't rotate or mirror these; the game's data depends on them. Directions are on a north-up plan of the map: **east is +X** (from the field towards the well) and **south is +Y**.

- **The field stays where it is.** `BP_FarmGrid` in `L_Farm` is the anchor: yaw 0, 8 by 8 tiles of 100 cm (check the placed instance's `TileSize` in its Details panel). Everything else is placed around it. Moving the grid would move every tile's world position, and the editor scripts that set the field up (`SetUpSeedShop.py` and a one-off script for its contamination) were run against it.
- **The farmhouse is on the clean side, west of the field.** The contamination bands are columns: 0 and 1 clean, 2 to 5 light, 6 and 7 heavy, with the clean ones "nearest the farmhouse" ([Systems/27-Contamination.md](../../Systems/27-Contamination.md)). Column 0 is the west edge, where the bed stands today. `Vestige.Level.TheFarmFieldStartsCleanOnTheBedsSideAndHeavyAtTheFarEdge` measures from the placed bed, so it guards the move indoors.
- **The service yard is on the heavy side, east of the field.** The well stands about 9 m from the field's nearest edge, on the far side from the farmhouse ([GameDesign.md, section 6](../../GameDesign.md#water)). The shipping bin and the two dispensers, one for seeds and one for machines, stand in the same yard ([GameDesign.md, section 9](../../GameDesign.md#economy)). Today they are in a line at X 1880, north to south: the well, the bin, then the two dispensers 1 m apart, seeds first ([Systems/24-Water.md](../../Systems/24-Water.md), [25-Selling.md](../../Systems/25-Selling.md), [26-Shops.md](../../Systems/26-Shops.md)). The blockout keeps that order and only spreads them if a front is too tight.
- **The bed is indoors.** The farmhouse gets a small interior with the bed in it (@DunderGG, 2026-11-25). `BP_Bed` moves inside; its sleep rule doesn't change.
- **The whole farm is walkable, and no route is compulsory** (@DunderGG, 2026-11-14, [GameDesign.md, section 14](../../GameDesign.md#14-decision-log)).
- **No exit.** The farm has no way off the map until the town exists.

## Size targets

Distances are set in walking time, because that is what the player feels. The player walks at 5 m/s (`MaxWalkSpeed` 500 in `VestigeCharacter.cpp`), so 1 s is 5 m. @DunderGG walked the blockout and they are settled ([GameDesign.md, section 14](../../GameDesign.md#14-decision-log), 2026-12-06).

| Between | Target | About |
|---|---|---|
| Farmhouse door and the field's west edge | about 1.5 s | 6 to 8 m |
| Field's east edge and the well | 2 s | 9 m (decided) |
| Well, shipping bin and dispensers | within a few steps of each other | 2 to 4 m apart (the two dispensers count as one stop) |
| Farmhouse door and the well, the longest daily walk (straight across the field) | 6 s or less | 30 m or less |
| Along the core's long side (the slice's walkable farm) | 12 s or less | about 60 by 35 m (50 by 35 m until 2026-12-06, when the west end grew to give the house room) |
| Door and the farthest tile of the largest main field (8 by 24) | about 5 s | 25 m |
| Along the full farm's long side, once every stage is in use | about 20 s | 100 by 80 m |

- **Field apron:** at least 1.5 m of flat, standable ground on every side of the field, so the player can stand outside an edge tile and target it. Check it in Play at each corner; widen it if a corner can't be targeted.
- **Routes:** at least 2 m wide, flat, with nothing to snag the capsule (radius 42 cm).
- **The rest of the core is open yard.** Anything beyond the targets above is breathing room, not a destination. The parts of the core that [how the farm grows](#how-the-farm-grows) reserves (the field's southern rows, the second field's north end, the road) stay clear of blockout pieces and props.

## Metrics

The numbers the blockout is built to, read from the code on 2026-12-04. If one changes in the code, the blockout follows it, not the other way round.

| What | Value | Where it comes from |
|---|---|---|
| Farmer's capsule | radius 42 cm, half-height 96 cm (1.92 m tall) | `VestigeCharacter.cpp` |
| Hob's capsule | radius 35 cm, half-height 75 cm (1.5 m tall) | `VestigeNpcCharacter.cpp` |
| Walking speed | 5 m/s | `MaxWalkSpeed` 500 |
| Camera arm | 4 m behind the farmer | `TargetArmLength` 400 |
| Step up | 45 cm at most; use none (the farmhouse's floor is 2 cm above the ground, too low to feel) | engine default `MaxStepHeight` |
| Walkable slope | under 44 degrees | engine default walkable floor angle |
| Tile | 1 m; the grid's location is the field's north-west corner, columns run east (+X) and rows south (+Y) | `AFarmGrid::GetLocalTileCenter` |
| Doorway | 1.5 m wide, 2.2 m high | room for the farmer and Hob to pass; the camera still pulls in at the wall |
| Walls | 25 cm thick, 3.5 m high inside | Lumen's coarse distance field (see the farmhouse) |
| Grid | the outer extents (farmhouse, floor, walkable area, boundary) in multiples of 50 cm; the farmhouse's wall panels are 1 or 2 m wide, with the doorway centred on Y 4 and the window on X -12.5 | the building kit's 50 cm grid |

## Coordinate sheet

Positions in metres from the grid's location (the field's north-west corner), east +X and south +Y. The floor's top is at the grid's Z (-0.5 cm in `L_Farm`, and every blockout actor follows it); characters and the Player Start stand at their capsule's half-height above it (Hob about 80 cm, the farmer about 100 cm), or they spawn in the floor. The build turns them into world positions once it has read the grid's location (build order, step 3). Props that already stand in the service yard keep their world positions; the sheet only says where the rest goes around them.

| Thing | Position | Notes |
|---|---|---|
| Field | X 0 to 8, Y 0 to 8 | the anchor, unchanged |
| Field apron | X -1.5 to 9.5, Y -1.5 to 9.5 | nothing placed in it |
| Farmhouse, outside | X -17.5 to -7.5, Y -1 to 9 | 10 by 10 m, walls 3.5 m high; enlarged westward on 2026-12-06 from 6 by 8 m after the play-test found it cramped |
| Farmhouse door | east wall, centred at Y 4 | 7.5 m to the field's west edge: 1.5 s |
| Bed | X -16, Y 0.5, yaw 0, inside against the north-west corner (its box spans X -17.2 to -14.8, Y -0.2 to 1.2) | leaves at least 5 by 5 m clear |
| Cryo hatch patch | inside, a clear 2 by 2 m in the south-west corner | reserved floor, nothing built |
| Window | south wall, centred at X -12.5, 1.2 m wide, sill at 1 m | daylight for the room; no glass needed in the blockout |
| Hob's spot | X -6, Y 2, facing the Player Start | 2 m north of the door's route, off the apron |
| Player Start | X -3, Y 11, yaw -90 (facing north, -Y): Hob is then about 18 degrees left of centre and the field's north-west corner about 15 degrees right | the camera then stands at about Y 15, in open yard |
| Route, door to field | along Y 4, 2 m wide | |
| Route, field to yard | from the apron's east edge to the yard, 2 m wide, at the well's Y | |
| Service yard | where it stands today (the well, the bin and the dispensers in a line at world X 1880) | about X 17 relative if the field's east edge is 9 m from the well, as decided |
| Dirty-water spring | X 11, Y -3, the pool's low bank facing the field | 4.2 m from the field's north-east corner, off the field-to-yard route |
| Walkable area | X -30 to 30, Y -12 to 23 | 60 by 35 m: the core; widened west by 10 m on 2026-12-06 for the house plot |
| Boundary | just outside the walkable area | see the boundary |
| Full farm | X -40 to 60, Y -32 to 48 | 100 by 80 m; not built in the slice, but the Landscape covers it (see the art pass) |
| Reserved: field rows | tiles X 0 to 8, Y 8 to 24 (apron to Y 25.5) | rows 8 to 15 inside the core (stage 1), the rest in stage 2; nothing placed in it |
| Reserved: second field | tiles X 12 to 28, Y 17 to 33 (apron X 10.5 to 29.5, Y 15.5 to 34.5) | 16 by 16; its north end is inside the core |
| Reserved: water and energy works | X 0 to 30, Y -30 to -14 | north of the spring |
| Reserved: greenhouse plot | X -20 to -4, Y 26 to 42 | south-west of the farmhouse |
| Reserved: house plot | X -30 to -17.5, Y -6 to 14 | behind and beside the farmhouse, for rooms and additions to the house; inside the core; nothing placed in it |
| Reserved: homestead plots | X -40 to -30, Y -20 to 30 | west of the house plot |
| Reserved: farm road | X 20 to 60, Y 6 to 10 | 4 m wide, behind the yard, towards the town; its first 10 m are inside the core |
| Reserved: late plot | X 32 to 58, Y 14 to 46 | east |

The sheet is the plan's best guess at fitting the targets; when the walk measurements below miss a target, move the layout and update the sheet in the same commit.

## The places

1. **The farmhouse** (west). A house of 10 by 10 m outside, built from the [farmhouse kit](../../../Art/README.md#the-farmhouse-kit) since 2026-12-27, one room inside, the door facing the field. The room is part of `L_Farm`, not a separate level (2026-12-06, [GameDesign.md, section 14](../../GameDesign.md#14-decision-log)).
   - **Inside:** the bed and room to turn around: at least 5 by 5 m clear, walls 3.5 m high under an open gable roof, and a doorway 1.5 m wide (Hob will walk through it once he has a schedule and navigation). Check that the bed's prompt is readable.
   - **The camera:** walls and roof block the camera channel, so the 4 m spring arm pulls the camera in close behind the player indoors. The first 6 by 8 m room was too cramped in the play-test of 2026-12-05, so the room was made bigger; if it still is, hiding the roof or near walls while the player is inside is new behaviour with an owner, so it becomes a roadmap item for a design, not part of the blockout.
   - **Walls:** 25 cm thick, closed at every corner, and built from panels no longer than 2 m (one long mesh has a coarse distance field and leaks more). Lumen here traces only the coarse global distance field (`r.Lumen.TraceMeshSDFs=0` in `DefaultEngine.ini`), so thin walls leak daylight and sky light into the room. The kit's room shows no leaks at noon or at midnight (off-screen captures, 2026-12-27). After a change to the walls or the roof, look again at both, and once with Show > Visualize > Global Distance Field.
   - **Light:** nights are properly dark (@DunderGG's preference), so the room gets one movable point light at its centre, a warm lamp colour (about 3000 K; the first light rendered bluish-white from a red-blue swap in the script and read as clinical in the play-test), its radius kept to the room, shadows on (a shadowless light passes through the walls and lights the yard at night; one shadowed light is within the budget), always on and with no logic (a light that switches with the time would be a design). Check how it reads under the night exposure, and look at `stat unit` with it on.
   - **Daylight and exposure:** by day the room is lit by the doorway (left open: a door that opens and closes is a new actor with behaviour, so not in the slice) and the one window. Auto-exposure adapts walking in and out, which is what the dark nights rely on, so don't turn it off. If the room still reads black at noon or the yard blows out on the way back, tune it with a Post Process Volume over the interior only, overriding only the exposure's minimum and maximum brightness and its adaptation speeds, which is level content and needs no code. Never override its exposure compensation: `AVestigeSkyLighting` darkens the night through that value, and an interior override would light the room at midnight.
   - **The cryo pod comes later.** Leave a clear patch of floor where a hatch down to it can go; don't build the hatch, a basement or any other room.
2. **Hob's spot,** beside the farmhouse door, about 2 m off the route, in view from the Player Start. It is where Hob stands when Hob isn't working, placed as `BP_Hob` itself, whose placed rotation is the facing Hob turns back to after a talk (`Vestige.Level.HobStandsOffTheFieldInViewOfTheStart` checks it; a Smart Object comes with Hob's schedule, [Systems/10-Robots.md](../../Systems/10-Robots.md)); where Hob goes during the day is his schedule's job ([Systems/10-Robots.md](../../Systems/10-Robots.md)), not the map's. Leave room for two characters to stand facing each other without blocking the door.
3. **The field** (centre). Unchanged, with its apron kept clear: no props, no Hob, no path laid across it (the player may still walk over it). The sprinkler is placed on field tiles by the placement work ([Systems/16-PlacingAndBuilding.md](../../Systems/16-PlacingAndBuilding.md)), so the map reserves nothing for it.
4. **The service yard** (east). The well, the shipping bin and the two dispensers together, each reachable from the route without walking through the others. Leave a clear front of at least 1.5 m before each interaction box.
5. **The dirty-water spring** (north-east, nearer than the well). Place `BP_DirtyWaterSource` 3 to 5 m from the field's north-east corner, off the route to the yard. Turn the low pool bank toward the field so a player walking from the field can face the water. Keep the rocks and the trickle at the back. The contamination's cause is open in [GameDesign.md, section 15](../../GameDesign.md#15-open-questions).
6. **The Player Start,** about 6 m out from the farmhouse wall, south-east of the door, turned towards Hob and the field's north-west corner, so Hob and the field's west part are in view and the farmhouse at the edge of the frame. Closer to the wall, the 4 m camera arm would end up against the house. Check the first view with a screenshot. It is the slice's start; the cryo-pod opening replaces it later.
7. **The boundary.** Blocking walls all round the walkable area (scaled engine cubes, hidden in game, since a volume spawned from a script may get no brush), so the player can't leave the farm, with a custom collision preset (one commented entry in `DefaultEngine.ini`, as `VestigeInteractable` has) that blocks the pawn and ignores the camera and visibility channels, so the camera doesn't snap in near the edge; with a low visible edge in front of it (blockout ridge or fence line) so the player sees the limit before touching it. Invisible walls with nothing to show them feel like bugs.

## How the farm grows

@DunderGG asked on 2026-12-05 for much more space, so the field can grow over the game and later upgrades have room. The game design is [GameDesign.md, section 10](../../GameDesign.md#the-home-farms-land); this is its layout. None of it is built for the slice: the blockout, its boundary and its tests stay the core's, a scope cut for the slice.

![Top-down plan of the full farm](./HomeFarmFull.svg)

- **The core doesn't stretch.** The farmhouse, the field, the yard and the spring keep the positions above, so every walk in the size targets stays as it is. The new land lies around the core.
- **The field grows south, by rows,** because the grid's anchor is its north-west corner and the contamination bands are columns: rows added at +Y keep both. East is the yard and west the farmhouse, and neither moves. At 8 by 24 the farthest tile is about 25 m (5 s) from the door. A second field of up to 16 by 16 lies south-east of the yard, its apron 1 m from the main field's, so the two aprons make a 4 m lane between the fields.
- **Walkable from the start, cleared in stages** (2026-12-05, [GameDesign.md, section 14](../../GameDesign.md#14-decision-log)). In the full game the whole 100 by 80 m is walkable from the first day, and the reserved land is wild (rubble, stumps, overgrowth) until the player clears it; a stage is what gets cleared and usable, not where the boundary stands. What opens a stage is open in [GameDesign.md, section 15](../../GameDesign.md#15-open-questions).
- **Where the edge is.** The boundary and its visible ridge and fence sit just outside the walkable area, as today. World positions use the grid's location in `L_Farm`, world (180, 60, -0.5) cm: X_world = 180 + 100·x, Y_world = 60 + 100·y.

  | Game | Boundary encloses, relative m | World cm |
  |---|---|---|
  | The vertical slice (today; a scope cut for the slice) | the core, X -30 to 30, Y -12 to 23 | X -2820 to 3180, Y -1140 to 2360 |
  | The full game, from the first day | the full farm, X -40 to 60, Y -32 to 48 | X -3820 to 6180, Y -3140 to 4860 |

  The road (X 30 to 60, Y 6 to 10; world X 3180 to 6180, Y 660 to 1060) leads out through the east edge to the town once the town map exists.
- **Stages: what is cleared,** in rough order of use. Each stage's strip spans a whole side, so the cleared land is a rectangle after every stage.

  | Stage | Cleared and usable | Strip, relative m | Strip, world cm |
  |---|---|---|---|
  | 0, the start | the core (the slice's farm), the house plot included | X -30 to 30, Y -12 to 23 | X -2820 to 3180, Y -1140 to 2360 |
  | 1, north | the water and energy works; the field's rows to 8 by 16, inside the core | X -30 to 30, Y -32 to -12 | X -2820 to 3180, Y -3140 to -1140 |
  | 2, south | the field's rows to 8 by 24, the second field, the greenhouse plot | X -30 to 30, Y 23 to 48 | X -2820 to 3180, Y 2360 to 4860 |
  | 3, west | the homestead plots | X -40 to -30, Y -32 to 48 | X -3820 to -2820, Y -3140 to 4860 |
  | 4, east | the late plot | X 30 to 60, Y -32 to 48 | X 3180 to 6180, Y -3140 to 4860 |

  The road is cleared with the town map, whatever stage the farm is at.
- **Keep the reserved land clear in the core.** Nothing in the slice (props, dressing with collision, the boundary's kit) goes on the house plot, the reserved field rows, the second field's north end or the road, except the core's own edge (the boundary and its ridge and fence), which crosses them and which the full game moves out to the full farm.
- **Not empty in the slice.** Past the core's edge the art pass shows the reserved land as overgrown, rubble-strewn ground with a ruin or two (the old homestead's outbuildings, wrecked machines): land waiting to be reclaimed. Never as blockout boxes or labelled plots.

## How the blockout is built

`EditorScripts/BuildHomeFarmBlockout.py` builds the layout headlessly, like `SetUpWell.py` and `SetUpSeedShop.py`. It reads the grid's location from the map and turns the coordinate sheet into world positions. It places or updates the farmhouse, boundary and its visible edge, the farmhouse light, and a Target Point tagged `Vestige.Level.FarmhouseDoor` so tests and the beauty pass can find the door. It places the spring and repositions `BP_Bed`, `BP_Hob` and the Player Start. It logs the grid's location, `TileSize` and yaw and the service props' positions. It stops before changing anything if the yaw isn't 0 or the well isn't 9 m (give or take 0.5 m) from the field's east edge, since the yard was placed relative to the field.

- **Reruns update in place.** Every blockout actor carries an ownership tag, `HomeFarm.Blockout`, and an ID tag of its own (`HomeFarm.Wall.North.1`; a corner piece, which has a leg on two sides, is `HomeFarm.Wall.NorthEast.1`), and sits in the Outliner folder `Blockout`. A rerun updates actors by ID, spawns missing ones and deletes owned actors whose ID the constants no longer name. The gameplay actors outlive the blockout. The script finds exactly one `BP_Bed`, `BP_Hob` and Player Start by class and moves them. It places `BP_DirtyWaterSource` when absent, moves it when already present, and reports an error for duplicates. It leaves all four free of blockout tags and folder changes. On its first run it lists every other mesh actor in the map and removes only a named list of the template's leftovers, logged. Its planning (constants to world transforms, which actors to add, update and delete) is plain Python tested with a stand-in `unreal` module, as the other scripts are.

- **The script is the source of truth for the blockout.** A layout change is a change to its constants and a rerun, never a drag in the viewport that the next run would undo. That keeps every move reviewable in a diff and repeatable, which matters here because agents, not a person at the editor, build the level.
- It is a script for this map only, not the generic blockout generator proposed in [the level tools](../Scripts/README.md#2-data-driven-blockout-generator); that stays a proposal.
- The farmhouse is its building kit, unscaled and with its own materials. The boundary and its edge are the engine's basic shapes with simple collision; their material is `MI_Blockout_Structure`, an instance of an `M_Blockout` with a world-aligned 1 m grid, made by the artist before the script runs (the ground is the Landscape, made by `BuildFarmLandscape.py`, which runs first; the blockout places no floor). Never the engine's own grid or debug materials, which the project doesn't ship as visuals.
- No navigation. `L_Farm` has none yet, and adopting it is Hob's schedule's design ([Systems/10-Robots.md](../../Systems/10-Robots.md)), not the blockout's.

## How it is checked

Everything that can be measured is checked by a test or by an agent's off-screen run, not by a person:

- **Layout tests** (`Vestige.Level`, on the saved map, in the editor test run). The map is loaded without a play world, so no traces or physics: the tests are plain geometry over the bounds of each simple collision shape of the static meshes that block the pawn (a door panel is one mesh whose three shapes leave its doorway open), the grid and the ground excepted, and fail if they find no walls at all, so an empty set can't pass. They check: the door marker is 6 to 8 m from the field's west edge; the well is 9 m (give or take 0.5 m) from the field's east edge; no blocking box overlaps the field apron; a clear 1.5 m before each service prop and the spring (the two dispensers count as one stop); Hob stands west of the field, off the apron, within 3 m of the door marker and in view of the Player Start; a 2D box from the Player Start backwards along its facing, 5 m long (the 4 m arm plus 1 m), is clear of walls; the dirty water source is nearer the field's north-east corner than the well is; the boundary's boxes enclose the walkable area with no gap and have non-zero size. The existing `TheFarmFieldStartsCleanOnTheBedsSideAndHeavyAtTheFarEdge` and `HobStandsOffTheFieldInViewOfTheStart` move to the new places.
- **Walking times,** in the same tests: the length of each planned route (door marker to the field at (0, 4); from there along the apron to each service prop's front and to the spring's open bank; door to well across the field), divided by 5 m/s, against the size targets, and each route's 2 m corridor free of blocking boxes. In a flat, open yard that is the walk the player takes; real paths come with navigation.
- **Off-screen screenshots** the test author looks at: the first view from the Player Start, the farmhouse interior at noon and at midnight, the farmhouse from outside at midnight (so light leaking onto the yard shows), and each interior corner with the camera pulled in.
- **`stat unit`** at the Player Start, inside the farmhouse at night and at the farm's far corner, captured the way [PerformanceBaseline.md](../../PerformanceBaseline.md) describes, with the numbers in the commit message.

What only a person can judge goes into [PlayTest.md](../../PlayTest.md) as at most three checks for the milestone play-test: whether the morning walk feels short, whether the yard feels like breathing room or empty, and whether the camera in the farmhouse is comfortable. The walking targets in [GameDesign.md, section 15](../../GameDesign.md#15-open-questions) are settled by that play-test. The art pass doesn't wait for it: it goes ahead once the tests above pass, because its ground and dressing are cheap to move with the layout.

## Performance

Within the budget in [Architecture.md, section 10](../../Architecture.md#10-performance-by-design) (RTX 2060 class, 60 fps at 1080p High):

- The farmhouse is 63 Nanite kit pieces with eight material instances; the boundary uses engine basic shapes and the blockout material instance. No new lights except the farmhouse's one.
- The ground beyond the boundary and the sky are the screenshot art pass's job. Keep the scenery past the edge cheap there too: low meshes, cull distances set, no foliage that sways in the distance ([Architecture.md, section 10](../../Architecture.md#10-performance-by-design)).
- The full farm is about 4.5 times the core's ground, and the Landscape and its dead grass cover all of it. Most of it is out at 25 to 60 m from the core, so the grass's cull distance, not the area, sets its cost; dress the reserved land mostly with paint layers and a few instanced rubble and ruin meshes rather than dense grass, and measure from the core's edge looking out.
- Check `stat unit` from the Player Start, from the farmhouse interior at night and from the farm's far corner, against the baseline. Write the numbers into the commit message.

## Build order

1. **Commit `L_Farm`** as it is, so Git can restore it.
2. **The artist makes `M_Blockout`** and its instance.
3. **Write and run the blockout script** (see how the blockout is built); it checks the grid and the well before it changes anything. It moves `BP_Bed` and `BP_Hob`; in the same commit update the docs that state their old places: "the bed's side" becomes "the farmhouse's side" in [Systems/27-Contamination.md](../../Systems/27-Contamination.md) and [GameDesign.md, section 15](../../GameDesign.md#15-open-questions), and the bed and Hob's places in [Systems/07-Interaction.md](../../Systems/07-Interaction.md), [Systems/10-Robots.md](../../Systems/10-Robots.md) ("Placing Hob") and the comment on `HobStandsOffTheFieldInViewOfTheStart`.
4. **The test author writes the layout tests,** runs the whole suite, takes the screenshots and the `stat unit` numbers, and adds the three feel checks to [PlayTest.md](../../PlayTest.md).
5. **Fix the layout, not the numbers,** where a test misses: change the script's constants and the coordinate sheet, rerun.
6. **Code review** of the script, the tests and the map change, then commit.
7. **Hand over to the art pass** (below).

## The art pass after it

What is a stand-in today, and what replaces it. Each is made by the artist as a Blender script in the one stylized style ([GameDesign.md, section 12](../../GameDesign.md#12-presentation)), reviewed by the art reviewer, and placed by rerunning the blockout script with meshes in place of shapes, so positions don't move. Where one blockout box becomes several kit pieces (a wall), its constant becomes a list of pieces.

| Stand-in | Replaced by | Waits for |
|---|---|---|
| Farmhouse boxes | a small modular kit on a 50 cm grid: wall, wall with the doorway, wall with the window, corner, floor, roof pieces; walls 3.5 m high and 25 cm thick, open to a gable roof whose end stands over the door. A kit, not one mesh, because the robot town reuses it. Modelled on 2026-12-25 (`Art/Blender/make_house_kit.py`); where each piece stands is `LAYOUT` in `Art/Blender/house_kit_plan.py`. In the map since 2026-12-27 | the blockout |
| Boundary edge | a broken fence line and a low ridge, one kit piece repeated as instances | the blockout |
| Blockout floor and everything past the boundary | a Landscape (see below) | the blockout |
| Dirty-water spring | Test the [ART-005 footprint](../../Art/FarmEquipment.md#production-handoff) at the blockout position. Keep 1.5 m clear before the low bank, preserve the shortcut and leave the field-to-yard route open. The inlet and drain fit within the spring. | the blockout spring |
| Already final for the slice | `SM_Well`, `SM_ShippingBin`, `SM_Bed`, `SM_Sprinkler`, `SM_ShopDispenser_SureSprout`, `SM_ShopDispenser_Hearthwell`, Hob's body | |

**The ground is a Landscape.** A heightmap and paint-layer weights written by a script (flat at the grid's Z, the floor's top, -0.5 cm in `L_Farm`, over the whole full farm, X -40 to 60, Y -32 to 48, so opening a stage never needs the ground re-sculpted; gentle rolls beyond it out to the horizon; the core's edge is the fence and ridge kit pieces on that flat ground, not relief in the Landscape, so moving it is a rerun of the script). **Its size:** Epic's recommended 505 by 505 vertices at the default 1 m per quad (63 quads per section, 2 by 2 sections per component, 4 by 4 components: 16 components, 504 m a side), centred on the full farm's centre (relative X 10, Y 8; world 1180, 860 cm), so its corner is at world (-24020, -24340) cm and it reaches about 200 m past the full farm on every side for the rolls out to the horizon; what stands beyond that is the backdrop plan's (`Backdrop.md` in this folder); the Landscape's border is at ground level all round, where the backdrop's first ring meets it. Imported into one small Landscape with a stylized material of a few layers (dust, dead grass, path dirt, rubble) and a Landscape Grass Type on the dead-grass layer for the ground dressing. The engine instances, culls and fades that grass itself, which keeps the dressing inside the budget without a placement tool of our own; the paths are painted, not modelled. The field area stays flat and grass-free under the tiles. Rejected: a ground mesh from Blender (no paint layers or grass scattering, a re-export for every path change) and the PCG framework (a new engine framework for one small farm). How it is built, its material, its grass and its budget are [Systems.md, section 30](../../Systems/30-Landscape.md): UE 5.8's Python can't create a Landscape, so `EditorScripts/BuildFarmLandscape.py` computes the heights and weights from this sheet and a small editor-only C++ function imports them; a rerun rebuilds the Landscape, so nobody sculpts or paints it by hand. The service yard's bare pad is planned from the positions of the service props, so adding, moving or removing one changes the plan, and the next run rebuilds the Landscape with a pad of the new size; the pad in `L_Farm` still has room for three more cabinets south of the two. The Landscape is the ground: the blockout script places no floor.

Ruins towards the horizon are cheap low meshes with cull distances, placed after the Landscape.

## Done when

- From the Player Start, without signs or tutorial, the field and Hob are in view and the farmhouse at least in part.
- The layout and route tests pass, so every walk in the table above is within its target.
- Every edge and corner tile can be targeted from the apron.
- The bed works indoors, the `Vestige.Level` tests pass, the camera stays out of walls and the roof everywhere in the farmhouse, and the room is dark at midnight except for its light.
- The player can't leave the farm, and sees the edge before touching it.
- `stat unit` at the three spots is within the budget.

The play-test check for how the layout feels (does the morning walk feel short, does the yard feel like breathing room or empty, is the camera in the farmhouse comfortable) goes into [PlayTest.md](../../PlayTest.md) with the commit that builds it.
