# Home Farm

## Full property master plan

[Open the 120 × 80 m plan](HomeFarmConcept.svg) · [Edit the layout](Layout.json) · [Gameplay decisions](../../GameDesign.md#the-home-farms-land)

![Home Farm from above, with the southern gate, winding lane, pear tree and fields](HomeFarmConcept.svg)

@DunderGG chose the wider trial on 2026-12-28. **Layout.json is the single source for placement.** The drawing is generated from it. Earlier diagrams are in Git history. Use the [inherited farm painting](../../../Images/ConceptArt/HomeFarm/InheritedFarm-Codex.png) for atmosphere and the [art brief](../../Art/HomeFarm.md) for materials and silhouettes. Neither sets distances or rotations.

Open **/Game/Maps/L_Farm** in Unreal and press Play. This is the 120 × 80 m blockout with the larger ART-022 pear and the well on the starter field path. The map and tree ship together in the project. Local developer trials are optional comparisons.

### From the gate to the valley

From the southern gate the bin is on the right. Follow the winding lane past the stone bend and pear tree to the cottage. Turn around at the door. The tree should be ahead, the well on the right beside the path to the starter field and the barn along the left fork. The greenhouse stands apart to the north. Keep the two temporary dispensers accessible along its approach until the shop moves to town.

From west of the cottage the ground falls gently through the woodland. Keep a gap looking northwest across the valley, both before clearing and with a possible orchard. See the [backdrop](Backdrop.md). Leave the rocky rise behind the barn. Keep the spring accessible from the east field via its low bank.

The bare pear stands 11.1 m above grade with a 16 m spread. ART-022 r5 includes the 35% increase in the geometry. Keep the actor at unit scale. The plank and ropes stay human-sized. The swing is static. The empty ±45° sweep clears the stones, but moving it with a rider needs a fresh clearance test.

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

1. Start from the tracked map. Keep a recoverable copy before changing layout or terrain. Change the measured plan first and regenerate the overview.
2. Update the saved placements in Unreal. Run [BuildHomeFarmBlockout.py](../../../EditorScripts/BuildHomeFarmBlockout.py) to validate the map against the plan. It does not recreate a missing map. [BuildFarmLandscape.py](../../../EditorScripts/BuildFarmLandscape.py) owns the ground and paths. Review its [Landscape guide](../../Systems/30-Landscape.md) before rebuilding.
3. Check both dispensers, contamination bands, water sources and shipping. Compare the porch, gate, tree and northwest views at matching angles. Run the editor suite and off-screen ground and smoke tests before accepting changes.

## Current vertical slice

From the porch, turn right onto the field path. The well stands to the right of that path and faces east. The approved trial took about 1.4 s from the porch to the pump and 1.8 s from there to the near field edge. The distance from the well to the nearest soil is 8 m. Actual walks depend on the approach. The spring remains a longer trip and the bin stands beside the southern gate.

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

## How the blockout is built

The saved map contains the cottage kit, the Landscape, a blocked perimeter, the farm services and placeholder structures. The field grid anchors the world conversion. Keep the bed, doorway, player start and camera clear as the house evolves. Leave room inside for the future hatch.

## How it is checked

`Vestige.Level` checks the saved map. `Vestige.Ground` checks the terrain in play. Use [PlayTest](../../PlayTest.md) for questions of feel. The [system budget](../../Architecture.md#10-performance-by-design) applies across the full property.

## The art pass after it

Use the [farm art brief](../../Art/HomeFarm.md) and [equipment handoff](../../Art/FarmEquipment.md#production-handoff). Keep 1.5 m clear before the spring's low bank. Replace the barn, greenhouse, fence and vegetation stand-ins in place.

[The tree generator](../../../Art/Blender/make_old_pear_blockout.py) produces the joined bare tree and swing in `Art/Export/SM_OldPear_Blockout.fbx`. The imported mesh is `/Game/Vestige/Environment/HomeFarm/SM_OldPear_Blockout`. Its 141,364 triangles and per-triangle collision preserve the approved shape for testing. A player can step up on a root. Replace the collision before final art and recheck camera clearance, foliage and the view of the barn roof.
