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

@DunderGG approved the independently reviewed r2 comparison for `/Game/Maps/L_Farm` on 2026-12-30. This first section uses the gate adapter, three bays at 3.833 m pitch and a terminal post east of the south gate. The bays keep a continuous upper rail through the shallow split. The gate adapter keeps the wider fracture and meets the existing stone pier. The terminal takes the incoming rails, and r3's rails start there.

The ART-006 artist authored the meshes and texture derivatives. The [Blender generator](../../Art/Blender/make_farm_fence.py) and [timber preparation script](../../Art/Blender/prepare_fence_timber.py) reproduce the FBXs and three 1K maps under `Art/Export/`. The meshes import under `/Game/Vestige/Meshes` and share `/Game/Vestige/Materials/MI_Farm_WeatheredTimber`. See the [licensing records](../LicensingRecords.md) for the timber source.

The five new pieces are visual dressing. The hidden `HomeFarm.Boundary` boxes own the boundary. [r3](#art-006-r3--the-whole-perimeter) carries the fence round the rest of the farm and replaces the stand-ins and the ridge.

### ART-006 r3 · The whole perimeter

The rest of the fence, 2026-12-30, built from r2's timber. The five r2 actors are unchanged. Posts and rails are separate meshes here: the north, west and east sides climb slopes of up to 12 degrees, where posts must stay upright while the rails follow the ground. `SM_Farm_FenceBay_Terminal` is the post. `SM_Farm_FenceRails` is the r2 bay without its post, and `_Split` and `_Fallen` are its two broken forms. Thirteen of the 96 new bays are broken, never two together and none within three bays of the gate, whose own bay on the west side copies r2's open split. The lower rail is whole in every bay, so none looks like a way out.

A low dry-stone wall replaces the plain ridge all the way round, r2's section included, as in the [inherited farm painting](../../Images/ConceptArt/HomeFarm/InheritedFarm-Codex.png): `SM_Farm_FieldstoneWall_A` and `_B`, on `MI_Farm_Fieldstone`. The sources are [make_farm_fence.py](../../Art/Blender/make_farm_fence.py), [make_fieldstone_wall.py](../../Art/Blender/make_fieldstone_wall.py) and [prepare_fieldstone.py](../../Art/Blender/prepare_fieldstone.py).

[SetUpFarmFence.py](../../EditorScripts/SetUpFarmFence.py) places it from [Layout.json](../Levels/HomeFarm/Layout.json) as instances, one actor per run, and takes the heights from the Landscape. After a change to the terrain, run it again. After a change to the property's size, move r2's five pieces by hand first: the script leaves them where they are. The fence has no collision: the hidden `HomeFarm.Boundary` boxes still stop the farmer. The gate and its piers belong to ART-024 and the pasture's fence to ART-023.

Verified 2026-12-30: the art and code reviewers approved the result in the game, by day and at dusk. The saved map kept all 291 instances, a second run changed nothing, and the farmer stops where they did before at 15 places round the edge. @DunderGG's look at r3 is still a [pending check](../PlayTest.md#2-pending-checks).

## Full property studies

Work from the [overhead plan](../Levels/HomeFarm/HomeFarmConcept.svg) and [restoration gallery](../../Images/ConceptArt/HomeFarm/README.md). Start each study with a landscape PNG at the scale of its intended view. Keep the camera and season fixed across changes. Mark proposed dimensions separately from measured ones. These pictures explore the future property without changing the slice.

## ART-022 · Old tree and swing

Keep the trunk fork, exposed roots and long right limb recognisable from the gate at all three stages. Show the bare crown, uneven first leaves and full blossom side by side. Include an adult for scale and a detail of the plank, rope wraps and branch. Check the swing arc against the right root in Blender before committing to dimensions.

The 2026-12-26 study started under ART-001. Continue from the independently reviewed r2b sheet in the old tree thread. The r5 placement is approved for the blockout. Clear reference rights before final production. Keep the [photograph study](../Spoilers/Art/README.md#home-farm-photograph) in the spoiler area.

## ART-023 · Barn and workshop

Compare the damaged roof, repairs in progress and working barn from the bend at the old tree. Show which rafters survive across all three. Add a cutaway with a loft, sliding doors, workbench, machine storage and a clear route to the pasture. Use a farmer and a machine for scale. Check that the open doors leave a usable loading area and that the roof is recognisable from the gate.

## ART-024 · Southern entrance

Show arrival from the town road and departure from the tree. Place the shipping bin and mailbox together beside the gate, clear of the swinging leaves and the walking line. Test whether the two props can be told apart at dusk. Show how the road could bend east beyond the gate. Coordinate the fence ends with [ART-006](#art-006--boundary). Keep level travel and interaction changes separate.

## ART-025 · Woodland and orchard

Use the [standing views](../Levels/HomeFarm/README.md#from-the-gate-to-the-valley) as the endpoints. Draw the missing intermediate stage with surviving fruit trees, cleared brush and woodland retained at the edges. Pair it with a side view down the gentle northwest slope. Show how the valley stays visible between mature crowns and mark the greenhouse clearance for ART-026.

## ART-026 · Greenhouse

Once ART-025 establishes the clear view from the cottage, compare two roof heights from that spot. Show the chosen frame with broken panes, partial repairs and finished glazing. Include a door and bench section at farmer scale. Check the aisle and make sure reflected light leaves the entrance readable.

## ART-027 · Quarry reclamation

Once ART-023 shows the route behind the barn, follow it to the northeast rockfall. Draw the buried site, partial clearance and exposed shelf from one viewpoint. Separate the permanent cliff from loose rock and salvage. Sketch access to the optional 16 × 12 m plot, including a way around any steps. Keep the old winch as a landmark. Flag where the proposed planting area would need soil or water.
