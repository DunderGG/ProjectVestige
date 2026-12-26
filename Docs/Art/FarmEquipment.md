# Farm equipment

## ART-005 · Dirty water source

@DunderGG approved the spring's visual direction on 2026-12-26. Use the second study for the overall form and the third for the submerged outlet. The farmer, farm layout and exact dimensions are illustrative. The [mesh task](../Roadmap.md#46-interface-and-input) remains open.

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

1. **Measure and test the fit.** Capture the [well](../../Art/Blender/make_well.py) and placed `BP_DirtyWaterSource` at the same camera distance. Earlier 1280 × 800 captures differed in angle and occlusion. The well has a 90 cm ring, 55 cm rim and 130 cm pump height. The [setup script](../../EditorScripts/SetUpDirtyWaterSource.py) specifies a 120 × 84 × 54 cm blocker, 108 × 67 cm water surface at 14 cm, 42 cm backing stone and 8 cm feeder. The [interaction box](../../Source/Vestige/Farming/FarmDirtyWaterSource.cpp) measures 140 × 104 × 130 cm. Verify placed bounds and rotation in Unreal.
2. **Try the larger footprint.** Start at 3.5–4 m wide, 2.5–3 m deep and 1.2–1.5 m high. Check the [home farm approach](../Levels/HomeFarm/README.md), collision, interaction reach, camera clearance and the shortcut from the field before fixing dimensions.
3. **Prepare the modelling sheet.** Show neutral front, side and three-quarter views at one scale. Dimension the base, peaks, waterline and hand contact area. Show the ledges, scoop stone and submerged opening. Separate geometry from painted grime, moss, mineral residue and wet edges. Call out water, light and optional sediment motion separately. Repeat the greyscale thumbnail comparison without prompts and obtain independent review and visual approval.
4. **Verify the build.** Compare the finished spring with the sheet in daylight and darkness using the normal centred camera and HUD. Check that the player can see the inlet, approach the low bank and spot the drain through reflections. Record evidence under the [art workflow](README.md#brief-and-handoff-template).
