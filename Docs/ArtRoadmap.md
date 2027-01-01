# Art roadmap

[Implementation roadmap](Roadmap.md) sets game scope and timing. The ART tables track pictures we can prepare alongside that work. For models, materials and placement, see [Home Farm environment production](#home-farm-environment-production). Start with the [workflow](Art/README.md) and [art direction](Design/ArtDirection.md). See the [archive](ArtRoadmapArchive.md) for completed work.

**Pick the first Ready row in priority order** unless @DunderGG chooses another. Within a priority use table order. Resume work already assigned to you first. If nothing is ready, prepare the highest priority unblocked brief. Follow the links for dependencies. The status column is the single live record.

## Vertical slice

The [farm art pass](Roadmap.md#46-interface-and-input) needs a house, a dirty water source and a boundary. These references support the builds. Only an explicit dependency in the implementation plan makes a picture required.

| ID | Brief | Priority | Status |
|---|---|---|---|
| ART-001 | [Home farm from the play camera](Art/HomeFarm.md) · [120 × 80 m playable layout](Levels/HomeFarm/README.md#full-property-master-plan) · [ART-022 r5 blockout](Art/HomeFarm.md#art-022-placement-in-the-playable-map) | High | Ready |
| ART-002 | [Farmhouse exterior](Art/Farmhouse.md) | High | Planned |
| ART-003 | [Farmhouse interior](Art/Farmhouse.md) | High | Planned |
| ART-004 | [Modular elevations](Art/Farmhouse.md) | High | Planned |
| ART-005 | [Dirty spring · approved sheet and Blender handoff](Art/FarmEquipment.md#blender-handoff) | High | Ready for implementation |

## Home farm expansion

These studies support the [120 × 80 m plan](Levels/HomeFarm/README.md#full-property-master-plan). They can proceed alongside the slice without adding milestone requirements. Use the [selected paintings](../Images/ConceptArt/HomeFarm/README.md) for continuity. The Cinderium colour comparison stays with ART-001.

| ID | Brief | Priority | Status |
|---|---|---|---|
| ART-022 | [Old tree and swing](Art/HomeFarm.md#art-022--old-tree-and-swing) | High | Blockout approved, final art pending |
| ART-023 | [Barn and workshop](Art/HomeFarm.md#art-023--barn-and-workshop) | High | Ready |
| ART-024 | [Southern entrance, shipping bin and mailbox](Art/HomeFarm.md#art-024--southern-entrance) | Medium | Ready |
| ART-025 | [Woodland and orchard](Art/HomeFarm.md#art-025--woodland-and-orchard) | Medium | Ready |
| ART-026 | [Greenhouse](Art/HomeFarm.md#art-026--greenhouse) | Medium | Planned |
| ART-027 | [Quarry reclamation](Art/HomeFarm.md#art-027--quarry-reclamation) | Medium | Planned |

## Optional studies for the current game

These can wait until the [slice play-test](Roadmap.md#47-starting-and-testing-the-slice). Existing screens stay in use.

| ID | Brief | Priority | Status |
|---|---|---|---|
| ART-007 | [Seed packet faces](Art/ProductPackaging.md) | Medium | Planned |
| ART-008 | [Bag](Art/InterfaceArt.md) | Medium | Planned |
| ART-009 | [Dialogue](Art/InterfaceArt.md) | Medium | Planned |
| ART-010 | [Settings](Art/InterfaceArt.md) | Medium | Planned |

## After the slice

Follow [the farmer](Roadmap.md#the-farmer) and [one town loop](Roadmap.md#milestone-3-plan-one-town-loop). Prepare the next character or facility only once selected. These are candidates across milestones, with no commitment to ship all of them in milestone 3.

| ID | Brief | Priority | Status |
|---|---|---|---|
| ART-011 | [Farmer production sheet](Art/Farmer.md) | High | Feminine build approved for now (round 3d) and in the game as the player character (2026-12-31). Refinement and the masculine build are in [the roadmap](Roadmap.md#the-farmer) |
| ART-012 | [Character creator](Art/InterfaceArt.md) | Medium | Planned |
| ART-013 | [Town kit and first restoration](Art/EnvironmentalArt.md) | High | Planned |
| ART-014 | [First resident sheet](Art/CharacterArt.md) | High | Planned |
| ART-015 | [Journal and calendar](Art/InterfaceArt.md) | Medium | Planned |
| ART-016 | [Shop](Art/InterfaceArt.md) | Medium | Planned |

## Optional library

Choose a concrete use before producing a set. Split out separate IDs as individual pieces enter production.

| ID | Brief | Priority | Status |
|---|---|---|---|
| ART-017 | [Seasonal and night studies](Art/EnvironmentalArt.md) | Low | Planned |
| ART-018 | [In-world print and photographs](Spoilers/Art/README.md) · spoilers | Low | Planned |
| ART-019 | [Regional map](Art/WorldMap.md) | Low | Planned |
| ART-020 | [Loading and promotional illustrations](Art/EnvironmentalArt.md) | Low | Planned |
| ART-021 | [Future interface ideas](Art/InterfaceArt.md) | Low | Planned |

## Home Farm environment production

**First task for the farm art pass** — compare the existing ground materials from the west side of the cottage before adding more meshes. Use the same view to judge grass, then dressing. The goal for [§4.6](Roadmap.md#46-interface-and-input) is a readable, worn farm in gameplay screenshots. Finishing the entire property extends beyond the slice.

Use the work below when assigned an environment task. Pick one named output within the assigned roadmap item. The order here describes dependencies. Keep scheduling and completion in [Roadmap.md](Roadmap.md) and picture status in the ART tables. A Ready picture brief can still need a painting, a model and an Unreal build.

### What already exists

Checked 2026-12-30. Recheck the target checkout before replacing anything.

| Area | Evidence to start from | Still open |
|---|---|---|
| Playable farm | [Home Farm plan](Levels/HomeFarm/README.md), blockout `53507ce`, sightlines `0a5e3b2`, terrain and path transitions `56e3f34`. The 120 × 80 m site sits inside a 504 m Landscape. | Finish surfaces and replace stand-ins in place. |
| Ground and grass | [Landscape guide](Systems/30-Landscape.md). Brown Mud and Gravel Floor detail, painted paths, scattered dead tufts and stalks are live. | Surface depth, grass quality, untilled tile appearance and local dressing. |
| Cottage and equipment | §4.6 records the twelve-piece textured cottage kit imported and placed. [ART-005](Art/FarmEquipment.md#blender-handoff) has an approved dimensioned study and a Blender source generator. | Cottage repetition and night checks. The playable spring still uses temporary shapes. |
| Tree and boundary | The bare ART-022 r5 pear with static swing is placed. The perimeter blocks travel, and [ART-006 r3](Art/HomeFarm.md#art-006-r3--the-whole-perimeter) dresses it with a fence and a low wall. | Final tree art and collision. |
| Northwest valley | A local Unreal trial of revision 4 passed visual and reload review. Nine meshes, 88,069 triangles, one vertex-colour material. | Only the northwest view was tried. Production placement, wider coverage and cost checks remain open. |

### Start one task

1. Read the linked roadmap item, [art direction](Design/ArtDirection.md), [subject brief](Art/HomeFarm.md) and [selected references](../Images/ConceptArt/HomeFarm/README.md). Check Git status and current asset references. Follow the [project workflow](AgentWorkflow.md). In `Saved/AgentWork/<slug>/brief.md`, name the target map, owner, exact files, baseline revision, output and acceptance view. Coordinate shared files and serialize editor runs.
2. Use `/Game/Maps/L_Farm` as the playable baseline. Back it up before edits. [Layout.json](Levels/HomeFarm/Layout.json) alone supplies placement in metres from the northwest corner, east +X and south +Y. Use the [coordinate conversion](Levels/HomeFarm/README.md#coordinate-sheet). [BuildHomeFarmBlockout.py](../EditorScripts/BuildHomeFarmBlockout.py) validates placements. [BuildFarmLandscape.py](../EditorScripts/BuildFarmLandscape.py) owns terrain and path paint. Leave both alone for a material comparison.
3. Capture matching 1920 × 1080 frames with the HUD hidden. Record time, weather, camera and quality settings. For the northwest pair use the two `valley` points in the sheet, from (29, 41) towards (9, 4). The recorded gameplay look is yaw −119°, pitch −9°, horizontal FOV 90°. Also check at standing eye height. Keep the existing gameplay camera, grade, lights and fog fixed between variants.
4. For a reversible trial, isolate every changed asset and redirect only the trial's references. A copied level still shares its materials, meshes and Blueprints. Keep trial sources and evidence together under `Saved/AgentWork/`. Use the [production handoff](Art/README.md#brief-and-handoff-template) for anything another checkout must build.

### Slice work in §4.6

Each task can be handed off separately. Split separate assets or decisions within an item into their own passes. Follow the [editor scripting guide](Systems/23-EditorScripting.md) for scripted changes.

#### Ground depth — one material comparison

Inspect [SetUpGroundPBR.py](../EditorScripts/SetUpGroundPBR.py), `M_Landscape` and `MI_Landscape_Farm` under `/Game/Vestige/Environment/Ground`. Trace Brown Mud normals and ambient occlusion (AO) through the graph and Gravel Floor through `PathDirt`. The separate `FarmSoilNormalStrength` controls farm tiles.

Compare the baseline with normal strength alone changed, then AO contrast alone. Record each value. Keep Dust, DeadGrass, PathDirt and Rubble weights fixed. Check ruts from the porch, gravel at the gate and rubble at the quarry. Reject shiny dust, black seams, obvious repeats or detail that vanishes at play distance. Check the existing graph markers before editing. The setup script skips an installed graph. Update existing nodes as well as fresh builds, then verify a second run leaves the selected values intact.

#### Grass and soil — two outputs

After the ground comparison, use [make_dead_grass.py](../Art/Blender/make_dead_grass.py) and [SetUpDeadGrass.py](../EditorScripts/SetUpDeadGrass.py) for the tuft and stalk meshes and `M_DeadGrass`. Vary clump outlines, bent tips and colour from root to tip. Check `LGT_DeadGrass` coverage at path edges and the gate before changing density.

Separately trace the untilled tile’s assigned material and compare it with `MI_FarmSoil_Tilled`. Preserve the water and contamination inputs described in [SetUpDrySoil.py](../EditorScripts/SetUpDrySoil.py). Compare untilled, tilled, watered and contaminated neighbours from the field path. Keep each state legible and crops visible. Leave tile rules and contamination values unchanged.

#### Field dressing — one repeatable cluster

Once layout tests pass and ground depth is judged, place a small rock or ruin group beside the field. Seat it against the slope, vary rotation and scale, then instance repeats.

Check for floating edges, buried paths, false steps and visual clutter around interactions. Keep the porch-to-well route, both temporary dispensers and shipping approach usable. Broader woodland undergrowth belongs with ART-025 below.

#### Cottage wear — one wall comparison

The [approved r2 first section](Art/Farmhouse.md#art-004-r2--south-window-plaster) applies quieter plaster to five south-window panels and a separate crack beside the window on the live farm. The field-distance gable comparison kept the existing gable.

Use the [farmhouse brief](Art/Farmhouse.md), [kit plan](../Art/Blender/house_kit_plan.py), [texture preparation script](../Art/Blender/prepare_house_textures.py) and [importer](../EditorScripts/ImportHouseKit.py). Reuse the tinted scans. Reduce repeating plaster detail and layer varied cracks separately so future repairs can remove them.

Check adjacent interior panels and the exterior gable from the field. Keep IDs, dimensions, pivots, doors, bed and start clear. Record midnight light leaks from about 10 m away. The porch lamp decision and lighting experiments stay separate in §4.6.

#### Spring — finish ART-005

Follow the [production dimensions](Art/FarmEquipment.md#production-handoff) and [Blender handoff](Art/FarmEquipment.md#blender-handoff). Use the checked-in [SM_DirtySpring.fbx](../Art/Export/SM_DirtySpring.fbx). To regenerate it, run the [generator](../Art/Blender/make_dirty_spring.py) in Blender as the handoff describes. Import linear vertex colours with Replace. The mesh has no UVs. Keep granite and moss on `MI_Spring_Granite`, the translucent pool on `MI_Spring_Pool` and the cascade and ripples on `MI_Spring_Flow`. For the combined translucent mesh, disable Nanite and provide LODs.

Replace only the temporary shapes in `BP_DirtyWaterSource`. Keep the 4 × 1.5 m shore approach clear. Walk both ends, fill the can and inspect the inlet, underwater drain and glow from straight and oblique views by day and night. Keep the well separate.

### Wider property and backdrop

The [master plan](Levels/HomeFarm/README.md#the-art-pass-after-it) identifies stand-ins. Prepare references alongside the slice. Where the game roadmap has no scheduled build, keep the work at study or explicitly requested prototype stage.

| Subject | Next output and prerequisite | Check before extending it |
|---|---|---|
| Woodland and orchard · ART-025 | Compare the approved wild and restored standing views. Draw the intermediate clearing and side profile first. Trial a single group of trunks, bark, varied crowns, brush and litter at existing woodland anchors. | Leave a glimpse in the wild state and a wider opening between mature rows. Check both camera heights, path clearance and the greenhouse envelope. Preserve gaps before extending the group downhill. |
| Old pear · ART-022 | Keep the 11.1 m high, 16 m wide r5 blockout at unit scale. Study bark, roots, bare limbs, first leaves and blossom. [Building and crafting](Roadmap.md#building-and-crafting) owns mesh optimisation and collision replacement. | Keep the fork and swing legible from the gate. Retest roots, camera and barn roof. Leave the swing static until rider clearance is tested. |
| Barn and quarry · ART-023 then ART-027 | From the pear bend establish the barn roof, surviving rafters, worn boards, sliding doors and pasture route. Once the rear route is clear, separate permanent cliff, loose rubble and salvage in the quarry study. | Read the roof from the gate. Keep loading space and the route behind the barn clear. Show access around steps without creating a playable plot. |
| Entrance · ART-024 | Coordinate with ART-006. Compare bin and mailbox silhouettes, timber and worn metal from both approach directions. | Distinguish both at dusk. Keep the gate swing, walking line and shipping interaction clear. Leave travel unchanged. |
| Greenhouse · ART-026 | After ART-025 sets the view corridor, compare two roof heights from the cottage. Show the frame, damaged glass and repaired glazing. | Check reflections, doorway, bench and aisle at farmer scale. Keep the valley visible. |
| Land beyond the Landscape · [§6](Roadmap.md#look-and-interface-polish) | Follow the [backdrop plan](Levels/HomeFarm/Backdrop.md). Join the near land at the actual Landscape edge. Keep distant woodland and ridges on a shared opaque vertex-colour material with no collision or distance-field lighting. | Check seams, moving views and the whole perimeter. Compare hidden and shown at noon and 22:00 in Standalone. The 0.15 ms desktop estimate is advisory. |

The local trial `/Game/Developers/VestigeNW/L_Farm_NW` and `Saved/AgentWork/nw-unreal/brief.md` may be absent on another machine. Use them only for comparison. Its highest peak reaches about 10.8° against the guide's 5–6°. Simplified crown backs were checked for direct views inside the property up to world Z 12 m. Revisit ridge height, off-property views, reflections and shadows before promotion. Keep the full regional backdrop and weather-dependent skyline in their roadmap phases.

### Finish and verify one pass

- **Assets.** Reuse recorded sources first. Follow [CONTRIBUTING](../CONTRIBUTING.md) and [licensing](../LICENSING.md) before introducing scans. Obtain required approval and record source, licence and paths in [credits](../CREDITS.md) and [licensing records](LicensingRecords.md). Fab Standard and Megascans stay excluded. Keep Blender generators under `Art/Blender/`, exports under `Art/Export/` and production imports under `Content/Vestige/`. Check scale, pivot, UV seams, texture scale, normal orientation, colour space, material slots and collision after reopening the asset.
- **Level cleanup.** Walk porch → well → field → pear → gate, then check the barn fork and northwest slope. Look for floating props, repeats, clipped foliage, bright blockout surfaces and missing material slots. Replace only the assigned stand-in. Retain functional test props and existing interaction cues. Use [lighting guidance](Systems/29-Lighting.md) for matched daylight, dusk and dark-night checks. Keep sky tuning separate from surface work.
- **Evidence.** Record each stage in the [handoff](Art/README.md#brief-and-handoff-template) with revision, owner, source paths, consumer, review result and remaining work. Distinguish concept selection, model, material, Unreal placement and visual approval. Attach before/after frames and the reference. The art reviewer checks the final asset. The code reviewer checks scripts, affected Blueprints and map integration.
- **Acceptance.** For playable map changes follow the [level checks](Levels/HomeFarm/README.md#how-it-is-checked). Run `Tools/Verify-Vestige.ps1` for the full suite including `Vestige.Level`, then separate `-Game -Filter Vestige.Ground` and `-Game -Filter Vestige.Smoke` runs. Capture the actual trial separately when tests target the tracked map. Record commands, summaries and log paths. Leave only human look and feel checks in [PlayTest](PlayTest.md). [§4.7](Roadmap.md#47-starting-and-testing-the-slice) owns the packaged milestone profile and beauty pass. Review captures for spoilers before any public handoff.
