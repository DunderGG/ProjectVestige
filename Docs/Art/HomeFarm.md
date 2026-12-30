# The home farm

Use the [level plan](../Levels/HomeFarm/README.md), [farm pass](../Roadmap.md#46-interface-and-input) and [camera guide](../Systems/12-Camera.md).

## ART-001 · A view to build towards

### Selected direction

Use the [120 × 80 m plan](../Levels/HomeFarm/HomeFarmConcept.svg) for every placement and camera study. [Layout.json](../Levels/HomeFarm/Layout.json) supplies its measurements. The [woodland and orchard pair](../../Images/ConceptArt/HomeFarm/README.md) selected on 2026-12-25 guides the valley opening and restoration.

Keep the old tree and winding lane recognisable across stages. Compare the same season and light. The bare crown, uneven first leaves and full blossom explore how recovery could read at a distance. Tree health rules and exact timing remain open. Preserve the well on the right-hand field path when leaving the house in concept views, the shipping bin by the south gate, and the barn against the higher northeast ground. Show temporary dispensers only in slice captures or a removable overlay.

### Cinderium on the inherited farm

On 2026-12-27 @DunderGG approved [ART-001 r4 B](../../Images/ConceptArt/HomeFarm/InheritedFarm-Codex.png) as the reference for the farm on arrival. Codex coordinated the artist and independent art review. The reviewer approved this 1672×941 painting for concept use. It supersedes the earlier low haze study for colour and atmosphere. Keep the woodland and orchard views for layout and sightlines.

Show Cinderium embedded in broken clods and exposed roots. Carry irregular raspberry seams beyond the right field into worn ruts and gaps in the grass. Leave brown earth between deposits, with straw stubble and surviving tufts around them. Keep the fenced seedlings green and the stream blue.

Three effects overlap in the same air.

- **Regional haze** softens sunlight and reduces contrast with distance. Keep cool layers visible in the hills beyond the copper veil. Regional weather controls distant visibility.
- **Local airborne dust** hangs throughout the yard. Keep the gate crisp and let the barn roof and trees soften behind the old tree's branches. As plant cover returns, less soil lifts into the air and nearby details become clearer.
- **Near-ground dust** briefly thickens above exposed ruts, roots and furrows when wind or work disturbs the soil. Let it fade into the air above without a sharp upper edge. Keep the soil markings visible.

These are visual cues for the [haze design](../GameDesign.md#land-health-and-the-haze). See the [dust and recovery notes](../Spoilers/Lore.md#cinderium-dust-and-land-recovery). When comparing recovery, hold the camera, sun angle and regional weather fixed. A healthier farm can brighten the yard without clearing the distant valley.

### Standing view check

Frame a matched pair from the west side of the cottage looking northwest. Keep the land gently descending and usable, with no cliff or staircase of terraces. Check the narrow view through wild undergrowth and the wider view between mature orchard rows. Keep the greenhouse off that line. Use the [backdrop guide](../Levels/HomeFarm/Backdrop.md#the-view-from-the-cottage) for the distance.

### Paint the selected view

Capture L_Farm without the HUD from the normal third-person camera looking from the plot towards the house. Keep the farmer for scale. Pair the original with one matched 16:9 daylight concept PNG at 1920×1080 target size. Overlay the views and annotate layout changes separately from dressing. Check for foliage hiding usable soil. Give the modeller a short list of changes in order of visual impact. The approved view informs [the house](Farmhouse.md).

### ART-022 placement in the playable map

@DunderGG approved the r5 blockout with a 35% larger pear and the original human-sized swing. Codex coordinated the Blender geometry and independent art review. Use the [tracked source and handoff](../Levels/HomeFarm/README.md#the-art-pass-after-it) for this temporary mesh. The swing is fixed. Keep the porch, gate and barn entrances legible when adding foliage.

## ART-006 · Boundary

After ART-001, show a broken fence and low ridge from the field, then isolate one repeatable section with end views. Mark joins and variations. Check three repeats for obvious seams and gaps that look walkable. Leave collision to the level implementation.

Use the [handoff record](README.md#brief-and-handoff-template) for each revision.

### ART-006 r2 · South-gate fence

@DunderGG approved the independently reviewed r2 comparison for `/Game/Maps/L_Farm` on 2026-12-30. This first section uses the gate adapter, three bays at 3.833 m pitch and a terminal post east of the south gate. The bays keep a continuous upper rail through the shallow split. The gate adapter keeps the wider fracture and meets the existing stone pier. The terminal takes the incoming rails and the retained stand-in rail.

The ART-006 artist authored the meshes and texture derivatives. The [Blender generator](../../Art/Blender/make_farm_fence.py) and [timber preparation script](../../Art/Blender/prepare_fence_timber.py) reproduce the FBXs and three 1K maps under `Art/Export/`. The meshes import under `/Game/Vestige/Meshes` and share `/Game/Vestige/Materials/MI_Farm_WeatheredTimber`. See the [licensing records](../LicensingRecords.md) for the timber source.

The five new pieces are visual dressing. The nine old post and rail stand-ins at this section are hidden in play. The existing ridge, gate and perimeter collision still own the boundary. The rest of the fence is still in the [farm art pass](../Roadmap.md#46-interface-and-input).
