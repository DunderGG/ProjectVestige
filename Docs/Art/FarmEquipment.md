# Farm equipment

## ART-005 · Dirty water source

@DunderGG approved the spring concept and the Unreal blockout on 2026-12-26. The [live spring](#unreal-integration) follows the [r4 sheet](#production-handoff) for dimensions, r2 for the form and r3 for the submerged outlet.

### The spring beside the field

The well stores clean water. When it runs dry, the player should be able to pick out the unlimited dirty spring from across the field. Keep the existing [fill action and water quality rules](../Systems/24-Water.md). Give the player a low, flat stone at the field-facing edge where they can reach the water with a can.

Set two unequal rocks into a mossy bank. Include the turf and an overhanging slab in the model so the spring can stand on level ground. Leave the rock tops dry. Water emerges from a dark recess beneath the slab, spills down two wet ledges and spreads into a broad, shallow pool with an irregular shore. A few grasses and loose stones can blend the bank into the farm.

Use the existing raspberry-magenta contamination cue (`#D63A9C`). Let pebbles show through the shallows. At night the cascade catches the eye first. Keep the glow local to the water, wet stone and nearby grass, with a little reflected colour on the can. The rest of the farm stays dark.

### Where the water goes

A stride out from the scoop stone, away from the glare of the falls, water drains into a tapered crack between submerged slabs. Make it smaller than in r3. Carry ripples across the opening, catch a little pink light on the stone edges and keep the interior dark. A few grains of silt drifting into the gap could show the current. A whirlpool, glowing outline or round hole could suggest a hazard or an entrance. Give the fissure no prompt.

A surface stream would need a route across the farm. Seepage through gravel alone would be hard to see. The submerged crack keeps the spring self-contained and lets the player follow the water both ways.

**Storytelling opportunity.** While filling the can, the player can see the same raspberry light where the water emerges and where it returns underground. Someone who has noticed the soil nearby might wonder where that water travels. Leave its route and the [cause of contamination](../GameDesign.md#15-open-questions) open.

### Studies and review

The Codex artist directed these five original PNGs for @DunderGG on 2026-12-26. The coordinator used OpenAI image generation through Codex. The independent art reviewer approved each revision with minor observations for visual selection. The writer supplied the storytelling note. See [credits](../../CREDITS.md#ai-tools) and [licensing records](../LicensingRecords.md).

| Revision | Inputs and decision |
|---|---|
| [r1 · Well, shelf A and split rocks B](../../Images/ConceptArt/Equipment/ART-005-r1-Codex.png) | Farm captures, [Concept E and woodland](../../Images/ConceptArt/HomeFarm/README.md). Both silhouettes differed from the pump well in greyscale. At 288 px across the lineup, A lost its trickle. Keep B's notch. The larger landmark supersedes the original placeholder height target. |
| r2 · [Day](../../Images/ConceptArt/Equipment/ART-005-r2-day-Codex.png) and [night](../../Images/ConceptArt/Equipment/ART-005-r2-night-Codex.png) | R1 and the standing woodland and orchard views informed daylight, then daylight informed night. @DunderGG wanted a larger spring with a visible source. Use the recessed inlet, open bank and lighting. The pool may look wider than 4 m. |
| r3 · [Day](../../Images/ConceptArt/Equipment/ART-005-r3-day-Codex.png) and [night](../../Images/ConceptArt/Equipment/ART-005-r3-night-Codex.png) | R2 day informed the view from behind the farmer. R3 day and r2 night informed the relighting. The fissure remains visible in both 360 px previews. The pool and fissure grew in these views. The camera looks down with the player offset. |

### Production handoff

**ART-005 r4 · 2026-12-26 · Approved by @DunderGG on 2026-12-27.** The Codex artist projected the tested solids at one scale. The coordinator added dimensions and produced the separate finish study. The [editable SVG](../../Images/ConceptArt/Equipment/ART-005-r4-Dimensions.svg) and [2800 × 2320 PNG](../../Images/ConceptArt/Equipment/ART-005-r4-Dimensions.png) show the same geometry.

![Front and east elevations, plan and three-quarter projection of the dirty spring](../../Images/ConceptArt/Equipment/ART-005-r4-Dimensions.png)

Use the [material reference](../../Images/ConceptArt/Equipment/ART-005-r4-Materials-Codex.png) for weathered granite, moss, mineral stains and translucent water. It draws on the tested daytime view and the r2 and r3 daylight paintings. Follow the drawing for the scoop stone, crack length and rock placement. Round and break up the block shapes within the envelope.

#### Modelling dimensions

All measurements are in centimetres relative to the spring pivot. In the Unreal import's local axes, +X points toward the taller peak, +Y faces the scoop bank and +Z is up. The drawing clips buried rock at grade. The lowest corner extends 24.3 below grade.

| Feature | Measured blockout or modelling guide |
|---|---|
| Base | Reserve 400 × 300. Visible span 393.57 × 297.04. West peak 108.3, east peak 143.0. |
| Inlet | Recess marker 88 × 40 under a 141 × 54 × 25 slab. Centre the flow at X 15. Step tops 44.5 and 31.7. |
| Pool | Surface 368 × 245 centred at (0, 15), waterline Z 19. Keep the low shore accessible. |
| Hand access | Flat stone 90 × 38 centred at (−33, 125), top 21.9. Leave 150 clear in front of the full bank. |
| Drain | The two surface markers are 33 × 6 and 23 × 4 centred at (−49, 56) and (−24, 50). Use them to place one tapered seam below the water. Depth remains open. |

#### Placement evidence and remaining work

The temporary UE 5.8 study on `L_Farm` kept the [position planned at the time](../Levels/HomeFarm/README.md) at world (1280, −240, −0.5), yaw 0°, 4.24 m from the field's northeast corner. It used a 400 × 300 × 54 blocker and an interaction box with half extents (210, 160, 65) centred at Z 65. The [original shapes](../../EditorScripts/SetUpDirtyWaterSource.py) were the saved blockout.

The well and original spring were captured from 220 cm away. The enlarged spring remained distinct from the pump well in greyscale thumbnails without prompts. The full approach cleared the overlap check. The farmer walked around the spring and on to the well, stopped 185.1 cm from the spring centre along Y with a live capsule radius of 35, and filled an empty can to 8/8 dirty. The camera stayed 400 cm from the pawn in all 13 enlarged views.

### Blender handoff

The [Blender generator](../../Art/Blender/make_dirty_spring.py) is the source for [SM_DirtySpring.fbx](../../Art/Export/SM_DirtySpring.fbx). The home farm redesign owns placement, landscape and level transforms. The earlier playtest verified the prototype only.

Rebuild from the repository root with Blender 5.0.1. The optional final argument saves an editable copy alongside the preview files. Omit everything from `--` after the script name to export just the FBX.

```powershell
blender --background --factory-startup --python-exit-code 1 --python Art/Blender/make_dirty_spring.py -- --save-blend Saved/AgentWork/spring-model/SM_DirtySpring.blend
```

The exported mesh measures 393.56 × 296.97 × 143.03 cm. Its 7,536 triangles exceed the usual small prop budget. This single four-metre landmark uses the larger allowance for the stepped banks, submerged bed, water and ground cover. Two closed convex collision hulls add 60 triangles. The low hull ends at Unreal +143 cm along the centre approach, 7 cm inside the rectangular prototype. The second hull covers the high rocks.

- **Frame.** Work in metres at unit scale with Z up and the pivot at grade beneath the centre of the reserved 4 × 3 m area. The scoop shore faces Blender −Y, which becomes +Y in Unreal. The taller peak stays on +X. The inlet is at the back. Water sits 19 cm above the pivot.
- **Access.** Keep a clear 4 × 1.5 m strip along the low shore. Allow the farmer to stand at the flat stone near local Unreal (−33, +125) cm. Start with the tested interaction half extents and centre above. Recheck prompt, refill and walking clearance against the imported collision, including at the curved ends.
- **Finish.** Import vertex colours with Replace and keep the three material slots. The Blender shaders are previews. Rebuild granite and moss from the colour data, give the pool a translucent surface over the drain and light the cascade locally. Check the inlet after dark and the drain from both straight and oblique views. Follow the [art workflow](README.md#brief-and-handoff-template) for integration.

The FBX carries linear `Col` colours and no UV maps. Use object-space detail for `MI_Spring_Granite`, transparency for `MI_Spring_Pool` and the separate `MI_Spring_Flow` slot for the cascade and six ripple arcs. If retaining the combined translucent mesh, keep Nanite off and provide LODs on import. The Blender lighting rigs stay outside the asset.

### Unreal integration

The granite and damp stone reuse the farm’s Fieldstone colour, roughness and normal textures and use vertex colours to place moss. The pool uses moving surface normals and carries the stronger pink tint while leaving the submerged drain visible. Broken, staggered foam highlights move down the falling sheet and into ripples at the foot of the cascade. The combined mesh uses 7,536, 3,768 and 1,883 triangles across its three LODs. Nanite is disabled. Only the granite section casts shadows.

`EditorScripts/ImportDirtySpring.py` regenerates `/Game/Vestige/Meshes/SM_DirtySpring` and the six material packages in `/Game/Vestige/Materials/Spring` with `-SpringProduction`. Add `-SpringMaterialsOnly` to regenerate the material graphs while keeping the existing mesh package. Rerunning the importer overwrites manual edits to the generated graphs. `EditorScripts/IntegrateDirtySpring.py` updates the Blueprint. The farm instance sits at (7280, 660, −0.5) cm. Its 120° yaw reveals the pink cascade and a sliver of the pool a few steps outside the cottage. @DunderGG approved hiding the five separate decorative blockout rocks so the inlet stays visible. Their collision was already off. See the [water guide](../Systems/24-Water.md) for the production collision and interaction shapes.
