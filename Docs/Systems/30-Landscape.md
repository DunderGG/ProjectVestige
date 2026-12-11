# 30. The ground: Landscape, paint layers and grass

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first. It covers the ground an outdoor map stands on: the Landscape, its heights and paint layers, its material, and the grass the engine scatters on it. Where things stand on the farm is [the home farm plan](../Levels/HomeFarm/README.md)'s; how the ground is lit is [section 29](29-Lighting.md)'s; the land past the Landscape's edge is [the backdrop plan](../Levels/HomeFarm/Backdrop.md)'s; how editor scripts are written is [section 23](23-EditorScripting.md)'s. This guide doesn't repeat them.

**Status:** designed 2026-12-11 for the screenshot art pass ([Roadmap.md, 4.6](../Roadmap.md#46-interface-and-input), "The ground as a Landscape"), not built. Every engine call named below was checked in the UE 5.8 source.

**References:**

- Epic: "Landscape Overview", "Creating Landscapes", "Landscape Technical Guide" (the recommended sizes table), "Importing and Exporting Landscape Heightmaps", "Landscape Materials", "Grass Quick Start" (current for 5.9), "Nanite Virtualized Geometry" (Nanite Landscape), "Virtual Shadow Maps" (non-Nanite geometry and World Position Offset in the shadow cache), "World Partition Builder Commandlet" (`-AllowCommandletRendering`).
- UE 5.8 source: `Runtime/Landscape/Classes/LandscapeProxy.h` (`ALandscapeProxy::Import`, `bEnableNanite`, `IsNaniteMeshUpToDate`, `PreSave`), `Runtime/Landscape/Private/LandscapeEdit.cpp` (`Import`), `Editor/LandscapeEditor/Private/LandscapeEditorDetailCustomization_NewLandscape.cpp` (`OnCreateButtonClicked`, how the editor's New Landscape tool spawns and imports), `Runtime/Landscape/Public/LandscapeUtils.h` (`UE::Landscape::CreateTargetLayerInfo`), `Runtime/Landscape/Public/LandscapeEditTypes.h` (`ELandscapeTargetLayerBlendMethod`), `Runtime/Landscape/Public/LandscapeSettings.h` (new layer infos default to *No Weight Blending*), `Runtime/Landscape/Classes/LandscapeGrassType.h`, `Runtime/Landscape/Private/LandscapeGrass.cpp` and `LandscapeGrassMapsBuilder.cpp` (grass components, culling, `grass.*` variables, `grass.GrassMap.UseRuntimeGeneration`), `Engine/Config/BaseScalability.ini` (`FoliageQuality`).
- Lyra has no Landscape or grass in its source. Its only related setting moves `grass.DensityScale` from the foliage group to the view distance group, because its settings screen has no foliage option; we skip it, since our quality preset sets every group ([section 17](17-Settings.md)).

## Rules

### How a Landscape is made

- **A script makes it; nobody sculpts or paints it by hand.** The heights and the paint-layer weights are computed by an editor script from the map's coordinate sheet, and a rerun rebuilds the Landscape from them. A change to the ground is a change to the script's constants and a rerun, so it is reviewable in a diff and repeatable, as the blockout is ([the home farm plan](../Levels/HomeFarm/README.md#how-the-blockout-is-built)). Sculpting or painting in Landscape Mode is lost at the next rerun.
- **Python can't create a Landscape in UE 5.8,** so the creation is one small C++ function in the editor-only `VestigeEditor` module, as [section 23](23-EditorScripting.md) allows: `UVestigeLandscapeLibrary` (`VestigeEditor/Landscape/`). The engine's own way in is `ALandscapeProxy::Import`, which the editor's New Landscape tool calls; the Python API only exposes overwriting an existing Landscape from a render target, which needs a GPU, loses precision in half floats and can't create the components. The library:
  - `FindOrCreateLayerInfo(LayerName, PackagePath, AssetName)` returns the layer info asset at that path, creating it with `UE::Landscape::CreateTargetLayerInfo`, and sets its blend method to *Advanced Weight Blending* (`PremultipliedAlphaBlending`), since UE 5.8 creates new layer infos with *No Weight Blending*.
  - `CreateLandscape(Spec)` spawns an `ALandscape` in the editor world's persistent level at the spec's corner and scale, imports the heights and the layers' weights with `Import` (one edit layer, alphamaps *Additive*, the weight-blended style where the layers sum to 255), adds a target layer per layer info, sets the material and Nanite, and returns it.
  - Both refuse and return null, with the reason in `LogVestigeEditor`, when the editor is playing, the world is World Partition (its Landscapes are split into streaming proxies this function doesn't make), an array has the wrong length, a height is outside 0 to 65535, two layers share a name, or a vertex's weights don't sum to exactly 255. They save nothing; the script saves.
- **The script owns its Landscape by tag.** It carries `HomeFarm.Landscape` and an input tag, `HomeFarm.LandscapeInput.<hash>`: the first 12 hex digits of a SHA-1 over every field of the spec (corner, scale, component, section and quad counts, Nanite, the heights, each layer's name and weights), the material's path, and the material's grass outputs (each grass name with its grass type's path). A rerun with the same hash changes nothing; a different hash destroys the tagged Landscape, creates a new one and saves the map. A map with a Landscape the script doesn't own stops the script before it changes anything.
- **The map is saved after every change to the ground's material grass outputs.** Each Landscape component stores the grass types its material outputs, and the packaged game uses only those stored ones: the editor follows the material live, but the cook doesn't refresh them. Putting the grass outputs in the hash makes the rerun that follows a material change resave `L_Farm`, and a `Vestige.Level` test reads the stored grass types from the saved map.
- **It runs with rendering.** Saving a Landscape in the editor flushes its edit layers and builds and stores its grass maps, and both need a GPU (with none, they are skipped and the map keeps what it had); the Nanite mesh is built on save without one. The script runs as the other scripts do but with `-AllowCommandletRendering` in place of `-nullrhi`. Scripts that save `L_Farm` without changing the Landscape or its material (the blockout, the lighting) keep `-nullrhi`.

### The Landscape's layout

- **Size: Epic's recommended 505 by 505 vertices,** 1 m quads (scale 100), 63 quads per section, 2 by 2 sections per component, 4 by 4 components: 16 components, 504 m a side. It covers the full farm with about 200 m to spare on every side, where the backdrop's first ring starts ([its plan](../Levels/HomeFarm/Backdrop.md)). The smaller row of the table (253 by 253) would put the edge about 75 m out, inside the backdrop's near land. A Landscape's cost is in its pixels and components on screen, and 16 components is few.
- **Placed so the field's corner is a vertex:** the corner at the full farm's centre less 252 m (world (-24020, -24340) cm in `L_Farm`), its Z the grid's (-0.5 cm), so height 32768 is the farm's ground exactly. The Z scale stays 100: heights step by 0.78 cm over plus or minus 256 m.
- **Flat over the full farm** (X -40 to 60, Y -32 to 48 from the grid's corner, [the coordinate sheet](../Levels/HomeFarm/README.md#coordinate-sheet)) and 4 m beyond it, every vertex at exactly 32768: opening a stage never needs the ground re-sculpted, the layout tests stay plain geometry and the walking times stay true. Edges of the core are kit meshes on the flat ground (the fence and ridge), not relief.
- **Gentle rolls beyond,** two octaves of smooth value noise with a fixed seed (about 2.5 m over 120 m and 0.8 m over 40 m), faded in from 4 m to 40 m past the full farm and back out over the last 16 m, so **the Landscape's border is at ground level** (height 32768) all round, where the backdrop's ring meets it under its own low rise. No slope between neighbouring vertices is steeper than 15 degrees; the script refuses a plan that breaks it.

### Paint layers

- **Four weight-blended layers,** in this order: `Dust` (the base), `DeadGrass`, `PathDirt`, `Rubble`. Layer infos `LI_Dust`, `LI_DeadGrass`, `LI_PathDirt`, `LI_Rubble` in `/Game/Vestige/Environment/Ground/`. Four layers fit one weightmap texture per component; a fifth costs a second texture sample everywhere it is used, and needs a reason.
- **The weights come from zones on the coordinate sheet,** each vertex's four weights summing to 255:
  - everywhere, a mix of dust and dead grass by a low noise of about 9 m, with dead grass at about a third inside the core (a kept yard, patchy) and at most about four fifths outside it (overgrown land waiting to be reclaimed, [the home farm plan](../Levels/HomeFarm/README.md#how-the-farm-grows));
  - rubble in patches outside the core only, from a second noise of about 23 m;
  - path dirt on the planned routes (door to field, field to yard, each 2 m wide), on a pad before the service props, and at half strength along the reserved farm road, an old track towards the town;
  - **no dead grass** on the field and its apron, the farmhouse's footprint, the routes, the yard's pad and the spring's pool: its weight goes to dust there.
- **Weights are per vertex, one per metre,** and grass follows them between vertices, so a no-grass zone is zero at every vertex within 1 m outside it as well; otherwise tufts grow up to a metre into the field or the house.
- **Layers aren't content.** They are level art, like a placed mesh: no data asset, no content ID, nothing saved. A mod changes the ground by changing the map. Layer infos hold no physical material yet; footsteps by surface would add one per layer.

### The material

- **One material, `M_Landscape`, and the farm's instance `MI_Landscape_Farm`,** made by the artist's script in `/Game/Vestige/Environment/Ground/`. Each layer is a flat colour and a roughness (matte, 0.85 to 0.95), varied by a small tileable greyscale noise texture `T_GroundNoise` (512 by 512, sRGB off, made by a script) sampled at two world scales of about 7 m and 31 m, so wear and patchiness are big shapes ([GameDesign.md, section 12](../GameDesign.md#12-presentation)) and no tiling shows.
- **Blend the inputs, then one surface.** A *Landscape Layer Blend* per input (colour, roughness) in weight-blend mode feeds the legacy outputs, which Substrate turns into one slab: one BSDF however many layers. Never a Substrate slab per layer.
- **Nothing that costs in the shadows or the rasteriser:** opaque, no World Position Offset, no Pixel Depth Offset, no normal maps, no tessellation or displacement.
- **Usage flags are saved on the material asset:** `M_Landscape` has *Used with Nanite*, and `M_DeadGrass` *Used with Nanite* and *Used with Instanced Static Meshes*, set and saved by the material's script. The engine sets a missing flag only in memory in the editor, so a flag missing from the saved asset shows the default material in the packaged game alone.
- **Colours keep clear of the cues** ([GameDesign.md, section 12](../GameDesign.md#12-presentation)): the water's azure, contamination's `D63A9C`, the ripe glow's `FFE0A8`, the tile frame's yellow and the withered crop's straw-brown `8A7650`. The ground is paler and greyer than tilled soil, so the field reads by value against it.

### The Landscape's settings

- **Nanite on** (*Enable Nanite*, set through the editor property so the engine's change notifications run; the C++ field is protected): Epic's rule for virtual shadow maps is Nanite on every geometry that supports it, which the project already follows for meshes ([Architecture.md, Content rules](../Architecture.md#content-rules)); a non-Nanite Landscape is drawn into every shadow page it touches. The Nanite mesh is rebuilt when the map is saved.
- **Engine defaults otherwise:** collision at full resolution (the farmer walks on it; it blocks the pawn and the camera as the floor did), shadows cast and received, the heightfield in the global distance field for Lumen, LODs as the engine sets them, no runtime virtual texture, no navigation until Hob's schedule brings it.
- **The engine draws and culls it:** no code of ours runs per frame for the ground.

### Grass

- **The dead grass is a Landscape Grass Type,** `LGT_DeadGrass`, fed by the `DeadGrass` layer through a *Landscape Grass Output* node in the material. It is still the engine's tool for scattering small meshes by paint layer (the 5.9 Grass Quick Start), the engine instances, culls and builds it around the camera, and it needs no placement code or new framework. PCG is the rejected alternative: a new framework for one farm's tufts.
- **Its grass maps are generated at runtime** (`grass.GrassMap.UseRuntimeGeneration=1` in `DefaultEngine.ini`'s `[SystemSettings]`, checked by a test): the cooked game would otherwise use only the maps stored at the last editor save with a GPU, so a save without one would ship stale grass that only the packaged game shows. An editor save still stores maps in the map (the engine strips them at cook). Runtime generation renders each component's small map once on the GPU when it comes into range. The grass types themselves are still stored per component, which is why the map is resaved after a material grass change (above).
- **The settings, owned by the script's table** (starting values; each moves only with a measurement or a look check):

  | Setting | Value | Why |
  |---|---|---|
  | Varieties | `SM_DeadGrass_Tuft` (density 120) and `SM_DeadGrass_Stalks` (density 30) | Density is instances per 100 m² at full weight: 1.5 per m², 1.2 at High |
  | Meshes | Nanite, opaque, two-sided, no World Position Offset, at most about 50 triangles, pivot at the base, 20 to 60 cm tall | Nanite draws thousands of instances in a few draw calls; masked materials take Nanite's slow path; WPO redraws shadows every frame |
  | Cull | Start 0 (no fade), end 4000 cm | The tufts are tiny past 40 m. The `DeadGrass` layer's ground colour matches the grass, so the edge doesn't read |
  | Normal | one constant world-up normal on `M_DeadGrass` (tangent-space off) | Every blade is lit like the ground it grows from, on both faces, so tufts match the `DeadGrass` layer's tone; upright blades lit by their own normals render nearly black beside the ground. A test of this material expects the constant, not "no normal" |
  | Placement | grid with full jitter, random rotation, aligned to the surface, uniform scale 0.8 to 1.25, smaller where the weight is low (attenuation 0.5) | Natural patches with soft edges |
  | Shadows | none (dynamic and contact) | Short tufts add shadow pages for little; the shadow pass is already over its share ([section 29](29-Lighting.md#the-performance-budget-for-lighting)) |
  | Distance field lighting, decals | off | Too small for the global distance field; no decals on the farm |
  | WPO disable distance | 0 | No sway yet; the swaying grass item sets it with the motion |
  | Density scaling | on | The engine's foliage scalability: no grass at Low, 0.4 at Medium, 0.8 at High, all of it at Epic |
  | Per-quality fields (`GrassDensityQuality`, `StartCullDistanceQuality`, `EndCullDistanceQuality`) | the same values as above | The engine reads them instead if the project ever turns on grass varieties per quality level; their defaults (density 400, cull 10000) would quietly multiply the cost |

- **No grass on what the player works on or walks through indoors:** the no-grass zones above. Grass has no collision, so it never blocks the farmer, the camera or a trace.

### Cost and measuring

- **Budget: the ground (Landscape and grass) adds at most 0.10 ms of GPU time on the measuring PC at 1920x1080 High** over the blockout floor, grass at most 0.05 ms of it, and nothing measurable on the game thread (the engine updates grass from the Landscape subsystem's tick and builds it on task threads). It comes out of the Nanite and base pass, shadow and Lumen rows of [section 29's budget](29-Lighting.md#the-performance-budget-for-lighting). Without a GPU-heavy feature of its own, the Landscape replaces a floor that already filled the same pixels.
- **Measured per pass, not with `stat unit` alone:** `stat unit` gives the totals; the ground's share is read from a CSV capture's passes (or `stat gpu`) at the Player Start, the farm's far corner and the core's edge looking out, at noon, on the parent commit (the blockout) and on the change, with `grass.Enable 0` for the grass's own share, and the game thread (the capture's `GameThread`, or `stat grass`) read the same way, as [PerformanceBaseline.md](../PerformanceBaseline.md) describes. The same capture checks that walking across the farm makes no frame over the hitch limit while grass is built.
- **If it is over,** cut in this order: the grass's end cull to 3000 cm; its density by a quarter; the stalks variety; then compare the Landscape with Nanite off in one capture and keep the cheaper.

## Pitfalls

- **Hand edits in Landscape Mode** are lost at the next rerun. Change the script.
- **New layer infos don't weight-blend** in UE 5.8 (the project setting's default is *No Weight Blending*); a layer made in the editor by hand paints on top instead of sharing the 255.
- **The Landscape's Nanite mesh is a `UStaticMeshComponent`** (`ULandscapeNaniteComponent`) as large as the Landscape: a test that collects static meshes skips Landscape actors by class.
- **A save without a GPU** neither flushes the edit layers nor builds grass maps (the Nanite mesh builds either way). Any script that changes the Landscape runs with rendering; one that doesn't may keep `-nullrhi`.
- **A material grass change without a resave of the map** ships no grass: the packaged game reads the grass types each component stored at the last save, while the editor and every editor-build test follow the material live.
- **A usage flag only in memory:** the editor sets it on the fly, the cook doesn't; save the material with its flags.
- **A masked or WPO grass material** turns the cheapest instances into the most expensive ones: Nanite's programmable raster for masks, a shadow redraw every frame for WPO.
- **Grass edges follow the weights between vertices,** a metre apart: a zone that must stay grass-free needs a metre of zero around it.
- **Judging or testing the grass at the wrong quality:** Low has none and Epic has more than High; a test or a look sets its foliage quality explicitly.

## Tests

- `Vestige.Level` (the saved map): the farm stands on one Landscape the script owns and no blockout floor; its layout (corner, scale, 16 components of 2 by 2 sections of 63 quads); Nanite on and up to date; it blocks the pawn and the camera; its material blends the four layers, is opaque without WPO and has its usage flags saved; it outputs `LGT_DeadGrass` from `DeadGrass`, and every component's stored grass types are exactly that; the grass type stays within its budget (densities and their per-quality fields, end cull, no shadows, density scaling, Nanite opaque meshes without WPO, their materials' usage flags saved).
- `Vestige.Rendering`: grass maps are generated at runtime.
- `Vestige.Ground` (an off-screen game on `L_Farm`): the full farm is flat underfoot; the land beyond rolls gently and meets the border at ground level; at High foliage quality, set by the test, dead grass grows (from the dead grass meshes only; grass instances keep no CPU copy, so the test can't read where they stand). Where grass must not grow is checked in `Vestige.Level` on the weights stored in the map: the `DeadGrass` weight is zero on the field and its apron, in the farmhouse, on the door route, the yard's pad and the spring's pool, and just outside each, and above zero in open land.
- Python: the script's planning with the stand-in `unreal` module (`EditorScripts/Tests/test_build_farm_landscape.py`); the library in the real editor (`EditorScripts/Tests/editor_landscape_library.py`).
