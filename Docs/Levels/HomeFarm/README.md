# Home Farm

## Full property master plan

[Open the 120 × 80 m plan](HomeFarmConcept.svg) · [Edit the layout](Layout.json) · [Gameplay decisions](../../GameDesign.md#the-home-farms-land)

![Home Farm from above, with the southern gate, winding lane, pear tree and fields](HomeFarmConcept.svg)

@DunderGG chose the wider trial on 2026-12-28. **Layout.json is the single source for placement.** The drawing is generated from it. Earlier diagrams are in Git history. Use the [inherited farm painting](../../../Images/ConceptArt/HomeFarm/InheritedFarm-Codex.png) for atmosphere and the [art brief](../../Art/HomeFarm.md) for materials and silhouettes. Neither sets distances or rotations.

The local study was `/Game/Developers/HomeFarmTrial/L_HomeFarm_Wide`. The tracked project map `/Game/Maps/L_Farm` still uses the [smaller slice](#current-vertical-slice). Its builders and tests describe what is there today. They do not generate the approved layout yet.

### From the gate to the valley

From the southern gate the bin is on the right. Follow the winding lane past the stone bend and pear tree to the cottage. Turn around at the door. The tree should be ahead, the well on the left of the lane and the barn along the left fork. The greenhouse stands apart to the north. Keep the two temporary dispensers accessible along its approach until the shop moves to town.

From west of the cottage the ground falls gently through the woodland. Keep a gap looking northwest across the valley, both before clearing and with a possible orchard. See the [backdrop](Backdrop.md). Leave the rocky rise behind the barn. Keep the spring accessible from the east field via its low bank.

The pear outline reserves the requested 35% larger ART-022 target. The trial used the smaller proxy. Keep the plank and rope spacing human-sized. Check the swing sweep, roots, ground and camera again with the revised asset before fixing the bend.

## Coordinate sheet

Read positions in metres from the northwest property corner. East is +X and south is +Y. Buildings use centre, footprint and clockwise yaw from east. The barn and greenhouse sizes already follow the map axes. Rotate the square cottage around its centre. Landmark points are anchors. `landmarkYaw` uses degrees clockwise from east for actors with fixed facing. Fields use northwest X, Y, width and depth.

To convert a plan point to Unreal XY in centimetres, subtract the starter field's northwest XY, multiply by 100 and add the XY of `gridWorldCm`. The property origin is (−3620, −5040) cm. Use terrain and actor offsets for Z. The local trial scripts measured X from a point 6 m east of the new origin. That correction is already included.

Paths give centreline samples, full width and paint strength. The lane continues through the gate. Pasture entries are fence endpoints. Woodland points, rock centres and diameters, bend stones and the valley sightline guide dressing. Final mesh bounds, relief and collision still need checking.

Edit [Layout.json](Layout.json), then from the repository root run

```powershell
python Tools/draw_home_farm.py
python Tools/draw_home_farm.py --check
```

Review the regenerated drawing and commit it with the data. A failed check means the drawing needs attention. Never adjust a placement by hand in the SVG.

## How the farm grows

The full property is walkable from the start in the intended game. Reclaim it in stages as described in [GameDesign](../../GameDesign.md#the-home-farms-land). Only the 8 × 8 starter field is active. Preserve the soil bands by column. The southern extension brings the main field to 8 × 24. With the east field that leaves room for 448 tiles, or 768 if the optional west plot is used. The rocky land has no assigned tile count. Extra fields, pasture, orchard, greenhouse and barn work areas reserve space only.

## Build order

1. Preserve a recoverable copy of the playable map. Adapt `EditorScripts/BuildHomeFarmBlockout.py` and `BuildFarmLandscape.py` together to read the layout. Keep the grid anchor, level working surfaces and clear field apron. Review changes to the older slice assumptions in the [Landscape guide](../../Systems/30-Landscape.md).
2. On a separate map check the first morning, both dispensers, contamination, refill from the starter field, harvest to the bin and spring access. Verify collision, door and swing clearance. Compare the same porch, gate and tree cameras and the northwest view.
3. Update `Vestige.Level` and `Vestige.Ground` with the migration. Review before replacing the playable map. Use [PlayTest](../../PlayTest.md) for remaining questions of feel.

The wide trial recorded approximately 8.8 s from spawn along the fork to the barn, 5.8 s from the starter field to the bin and 9.8 s from the gate approach to the door. The short approach to the well (1.5 s) did not measure a refill trip from the field. The spring approach (2.6 s) started by the future east field. Repeat these routes on the integrated map.

## Current vertical slice

The following measurements and procedures apply only to the existing `L_Farm` and its regression tests. Use them to reproduce the slice or diagnose a difference during migration.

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

### Slice coordinates relative to the grid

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

## How the blockout is built

`EditorScripts/BuildHomeFarmBlockout.py` builds the layout headlessly, like `SetUpWell.py` and `SetUpSeedShop.py`. It reads the grid's location from the map and converts the old slice constants into world positions. It places or updates the farmhouse, boundary and its visible edge, the farmhouse light, and a Target Point tagged `Vestige.Level.FarmhouseDoor` so tests and the beauty pass can find the door. It places the spring and repositions `BP_Bed`, `BP_Hob` and the Player Start. It logs the grid's location, `TileSize` and yaw and the service props' positions. It stops before changing anything if the yaw isn't 0 or the well isn't 9 m (give or take 0.5 m) from the field's east edge, since the yard was placed relative to the field.

- **Reruns update in place.** Every blockout actor carries an ownership tag, `HomeFarm.Blockout`, and an ID tag of its own (`HomeFarm.Wall.North.1`; a corner piece, which has a leg on two sides, is `HomeFarm.Wall.NorthEast.1`), and sits in the Outliner folder `Blockout`. A rerun updates actors by ID, spawns missing ones and deletes owned actors whose ID the constants no longer name. The gameplay actors outlive the blockout. The script finds exactly one `BP_Bed`, `BP_Hob` and Player Start by class and moves them. It places `BP_DirtyWaterSource` when absent, moves it when already present, and reports an error for duplicates. It leaves all four free of blockout tags and folder changes. On its first run it lists every other mesh actor in the map and removes only a named list of the template's leftovers, logged. Its planning (constants to world transforms, which actors to add, update and delete) is plain Python tested with a stand-in `unreal` module, as the other scripts are.

- **The script reproduces the old slice.** A layout change is a change to its constants and a rerun, never a drag in the viewport that the next run would undo. That keeps every move reviewable in a diff and repeatable, which matters here because agents, not a person at the editor, build the level.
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
- The old Landscape reservation is about 4.5 times the core's ground, and the Landscape and its dead grass cover all of it. Most of it is out at 25 to 60 m from the core, so the grass's cull distance, not the area, sets its cost; dress the reserved land mostly with paint layers and a few instanced rubble and ruin meshes rather than dense grass, and measure from the core's edge looking out.
- Check `stat unit` from the Player Start, from the farmhouse interior at night and from the farm's far corner, against the baseline. Write the numbers into the commit message.


## The art pass after it

What is a stand-in today, and what replaces it. Each is made by the artist as a Blender script in the one stylized style ([GameDesign.md, section 12](../../GameDesign.md#12-presentation)), reviewed by the art reviewer, and placed by rerunning the blockout script with meshes in place of shapes, so positions don't move. Where one blockout box becomes several kit pieces (a wall), its constant becomes a list of pieces.

| Stand-in | Replaced by | Waits for |
|---|---|---|
| Farmhouse boxes | a small modular kit on a 50 cm grid: wall, wall with the doorway, wall with the window, corner, floor, roof pieces; walls 3.5 m high and 25 cm thick, open to a gable roof whose end stands over the door. A kit, not one mesh, because the robot town reuses it. Modelled on 2026-12-25 (`Art/Blender/make_house_kit.py`); where each piece stands is `LAYOUT` in `Art/Blender/house_kit_plan.py`. In the map since 2026-12-27 | the blockout |
| Boundary edge | a broken fence line and a low ridge, one kit piece repeated as instances | the blockout |
| Blockout floor and everything past the boundary | a Landscape (see below) | the blockout |
| Dirty-water spring | Test the [ART-005 footprint](../../Art/FarmEquipment.md#production-handoff) at the blockout position. Keep 1.5 m clear before the low bank, preserve the shortcut and leave the field-to-yard route open. The inlet and drain fit within the spring. | the blockout spring |
| Already final for the slice | `SM_Well`, `SM_ShippingBin`, `SM_Bed`, `SM_Sprinkler`, `SM_ShopDispenser_SureSprout`, `SM_ShopDispenser_Hearthwell`, Hob's body | |

For the current ground implementation see the [Landscape guide](../../Systems/30-Landscape.md). Check the new property against the [performance budget](../../Architecture.md#10-performance-by-design) before integration.
