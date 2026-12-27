# The land beyond the farm

**Status:** the plan for what the player sees past the home farm's edge in `/Game/Maps/L_Farm`, in every direction. Written on 2026-12-05. Not built yet: the build is a roadmap item for after the slice ([Roadmap.md, section 6](../../Roadmap.md#look-and-interface-polish)). It adds no gameplay, no code and no system; it is level content made by the artist and placed by a script.

**Where it starts:** past the full farm, the land the farm grows into over the game ([home farm plan](README.md#how-the-farm-grows), coordinate sheet: X -40 to 60, Y -32 to 48 from the grid's corner). Everything inside that, the Landscape, the boundary's fence and ridge at each stage, and the ground dressing, is the home farm plan's. The planned Landscape is about 504 m a side, centred on the farm, so its edge is about 250 m out. This plan starts at that edge and never puts anything inside the full farm; the boundary encloses the core in the slice and the full farm in the full game, with the clearing stages inside it, so no stage of the farm's growth moves the backdrop. If the architect shrinks the Landscape (the fallback is about 252 m a side), ring 1 starts at its new edge and nothing else changes.

**Where things are** comes from the rough region sketch, `Docs/Spoilers/Region.md` (the writer's, 2026-12-05). Its last table is spoiler-free and is the brief here:

| Direction | What the player sees | When |
|---|---|---|
| North | A mountain range, 10 to 20 km off, snow-capped in winter; in one valley, a pale dam wall | Range always; ridges and dam when the air is clear |
| North-east | A line of power pylons, some fallen; a ruined farmstead by them; bare ground past the field | Always |
| East | The town along the farm road: a water tower and a pumping station's stack; a few streetlamps at dusk | Always |
| South-east | A pre-war solar field that glints in the sun | Always |
| South | A flat plain; far off, a ruined city's skyline | Plain always; skyline on the clearest days |
| South-west | A second ruined farmstead, low rolling ground | Always |
| West-north-west | A low hill with an old broadcast tower and a blinking red light | Always; the light at night |

Later maps (the town, the wasteland zones, the world map screen) keep these directions, so the farm's horizon stays true when the player gets there.

## The view from the cottage

The [master plan](README.md#full-property-master-plan) marks the view northwest from just west of the cottage. The orchard slope belongs to the playable farm. Continue it into distant woodland and layered hills beyond the property. Leave the low broadcast hill to the west-northwest and the mountains to the north. The valley sits between them. The painted river is a distant visual reference. It implies no new route or playable water.

Compare the [overgrown](../../../Images/ConceptArt/HomeFarm/StandingWild-Codex.png) and [restored](../../../Images/ConceptArt/HomeFarm/Standing-Codex.png) views in the same daylight and haze. The first retains a glimpse of the valley through branches. The second opens the view between the rows. Avoid a ridge rising behind the cottage or a cliff at the back door. Check the sightline from standing height as well as the third-person camera. A southern gate can lead to a road bending east without moving the town silhouette.

## What it is for

- **Frame the farm, don't box it in.** The farm sits in a shallow valley open to the south. High ground closes one side (north) and lower hills the sides; the south stays open and flat to the horizon.
- **Tell the world without a word.** Every silhouette is a place the player can reach or learn about later: a town close by, pylons and farmsteads in a quiet country, a tower on a hill, a far city. The reasons for each are in the region sketch; none is spelled out on screen.
- **Keep the sky.** Sunrise, sunset and the dark night are a large part of the look ([Systems.md, section 29](../../Systems/29-Lighting.md)). The horizon stays low to the east, south and west; only the north rises high.
- **Night tells something too.** At night the horizon is almost black, with a few warm streetlamps in the town and the tower's slow red blink: the only signs that anything is still running out there.

## Why mountains, and why only in the north

@DunderGG asked for mountains. They belong, but as one layer, not a ring.

- **For:** the region sketch puts the high ground in the north for reasons of its own, a far range is the cheapest way to give a big sky depth, and it is the strongest landmark for finding your bearings.
- **Not all round:** a ring of mountains reads as a bowl, the edge of a level, and hides sunrise and sunset. Mountains in the east or west would put the sun's disk behind rock at the hours the clock calls sunrise and sunset.
- **Why north:** the Player Start faces north ([home farm plan](README.md#coordinate-sheet)), so the range is the first view of the game; and with the sun crossing the south at noon, its faces are lit from the front, not in silhouette.

## The layers

Four rings, out from the farm. Distances are from the farmhouse. Every piece is made by the artist as a Blender script in the one stylized style ([GameDesign.md, section 12](../../GameDesign.md#12-presentation)): flat colours, vertex colour, no textures, one shared material.

| Ring | Distance | What | How |
|---|---|---|---|
| 0. The farm | inside the full farm | Landscape, fence and ridge per stage, ground dressing | the [home farm plan](README.md#the-art-pass-after-it), not this one |
| 1. The near land | the Landscape's edge (about 250 m) to about 1 km | The valley floor continuing past the Landscape: dun ground, bare scrub, dead trees; the bare ground east of the field; the pylon line; the north-east farmstead (600 m); the solar field (south-east, 1 km); the south-west farmstead (1 km) | A low-poly ground ring in four quarter meshes whose inner edge meets the Landscape under a low rise, so the seam is never seen. Dead trees and scrub as instances of 2 to 3 meshes. Farmsteads, pylons and panels as a few kit meshes |
| 2. The middle distance | 1 to 4 km | The town's silhouette in the east (water tower, the station's stack, roofs, streetlamps); the tower's hill in the west-north-west; low hills closing the valley's sides; the valley floor running on | Low-poly silhouettes with real depth (not flat cards), a few hundred triangles each. The town's pieces are proxies: when the town map is built, its own simplified meshes replace them in the same places |
| 3. The far range | 10 to 20 km, placed at the region sketch's distances | The mountain range from north-west to north-east, the dam's pale notch in one valley, snow on the peaks as a vertex colour band | Three to five sector meshes, each a few thousand triangles. Placed at the lore's distance: there is no precision or cost reason to pull it in, and the fog doesn't care (see haze) |
| (later) The city | 40 km south | The ruined city's skyline, low on the horizon | Waits for weather: it only shows on clear days after rain, which need the weather system, so it isn't built until then. Today's haze would hide it and its pixels would be paid for nothing |

**How tall:** the camera stands about 2 to 3 m above the ground, so what matters is the angle above the horizon. The range's highest peaks about 5 to 6 degrees (about a tenth of the screen's height at the default 90-degree field of view, about 59 degrees vertically at 16:9) and its saddles 2 to 3 (4 to 5%); the tower's hill about 1 degree with the mast another degree; the town's water tower under 1 degree. The third-person camera pitches down, so the range sits near the top of the screen. The ground ring falls gently below the line of sight past 4 km, so its outer edge is always under the horizon haze. Check each from the Player Start and the full farm's corners.

**Nothing smaller than a pixel.** At 1920x1080 and 90 degrees a pixel is about 0.047 degrees: 0.8 m at 1 km, 1.6 m at 2 km, 2.9 m at 3.5 km (half as large again at the handheld's 1280x800). Anything thinner flickers and crawls under TSR, and Nanite drops triangles that miss every sample. So every emissive point covers 2 to 3 pixels at its distance at 1080p (the tower's light about 6 to 9 m across, the town's lamps 3 to 5 m) as a simple shape, with bloom doing the glow; pylons are solid silhouettes, no lattice and no cables past the Landscape; no piece past 1 km has a part under about 1 m thick.

**The sun's bearing:** the plan assumes the sun rises in the east (+X) and crosses the south. The build reads `AVestigeSkyLighting`'s placed yaw in `L_Farm` first; if the sun doesn't rise in the east, that is fixed in the sun's placed yaw (the lighting guide's value), not by turning the region.

## Haze and the time of day

Use the [woodland and orchard views](../../../Images/ConceptArt/HomeFarm/README.md#layout-and-sightlines) for terrain and framing. Match the [inherited farm](../../../Images/ConceptArt/HomeFarm/InheritedFarm-Codex.png) for colour and [how the haze builds with distance](../../Art/HomeFarm.md#cinderium-on-the-inherited-farm). Check the air between branches, across the barn roof and out to the hills. Clearing a gap through trees opens the sightline. As [land health](../../GameDesign.md#land-health-and-the-haze) improves, local dust thins while distant visibility still depends on regional weather.

Nothing here adds a fog or a haze. The far layers get theirs for free from what the [lighting guide](../../Systems/29-Lighting.md) already places:

- **The height fog** fades far things by **how high above eye level they stand, not how far away they are.** Past about 2 km a ray that climbs leaves the fog's thick bottom layer, so with the lighting guide's fog (density about 0.011 at Z 0, halving every 50 m of height) roughly half the contrast is left to a point seen 6 degrees up (the peaks), about a third at 2 to 3 degrees (saddles, the mast, the water tower), and almost nothing at eye level beyond 4 km (the range's foot, a valley floor, the ground ring's edge). Near things lose less: about 60% left at 600 m, about half at 1 km. These numbers are the reviewer's from the fog's maths, to be confirmed against the 5.8 source and a screenshot before the artist tunes anything; the knob is a piece's angular height, never its distance and never the fog, whose values the lighting item sets.
- **The sky atmosphere's aerial perspective** adds a weaker paling and blueing that does grow with distance (about half the blue left at 15 km with the guide's Mie 0.012). With the fog, that makes the range a soft silhouette with its foot dissolved in haze and the near ring sharp, as the region sketch wants.
- **The dam stays hidden until the air clears.** Low in a valley, it is at eye level and the fog hides it at any distance. It is modelled into the range now and shows only when clear weather lowers the fog's density; that is a requirement passed to the weather design and the haze item (one writer of the fog's density), not something to cheat here. The same holds for the city later.
- **When the haze item changes them** ([Roadmap.md, Energy and the land](../../Roadmap.md#energy-and-the-land): the haze follows land health), the near ring reads sharper and warmer as the farm heals. The far range and the city change with the weather instead, as the region sketch says: one farm can't clear the air over a range 15 km away. The height fog's density is one value for the whole map, so the haze's one owner decides how land health and weather share it; as planned, the ridges, the dam and the city show mainly on clear-weather days, and whether the farm's healing alone may reveal them is that owner's design call. The requirement is on the weather and haze items in the roadmap.
- **Lit like the farm:** the meshes use a lit, opaque material, so dawn, noon, dusk and night colour them with the sun and the sky. Painted cards or a skybox can't do that with a moving sun.
- **Lights at night, with no light:** the town's streetlamps and the tower's warning light are emissive material only. The exposure doesn't hide an always-on emissive by day (the guide's exposure range makes it only about 1.4 times brighter on screen at night than at noon), so **the streetlamps multiply their emissive by `MPC_World.NightFade`** and come on at dusk. The emissive is in display units, multiplied by `EyeAdaptationInverse` as the game's cues are, so its number means the same brightness on screen at any exposure; `M_Backdrop` only reads it, and `AVestigeSkyLighting` stays its one writer ([Systems.md, section 15](../../Systems/15-EffectsAndFeedback.md)). The tower's light stays on day and night, as a warning light on a mast would, and blinks with the material's time, a slow red pulse of about 1 s in 3 (the `Time` node pauses with the game, as the ripe glow does); it is the "one blinking red light on a distant mast" of the ambient effects item. The fog dims both to about a quarter at their distance, so their brightness is tuned in the midnight screenshot through the fog. No light component, no new parameter, no timer, no tick: adding any of those would make the build Lane C.

## Cost

The GPU is already over its share on the measuring PC (4.6 ms against 3.7, [Architecture.md, section 10](../../Architecture.md#10-performance-by-design)), so the backdrop has a budget of its own: **at most 0.15 ms of GPU time on the measuring PC at 1920x1080 High** (about 0.45 ms on the target), measured as below. Estimates per ring, to be replaced by the measurement:

| Ring | Main cost | Estimate (measuring PC) |
|---|---|---|
| 1. Near land | The base pass, Lumen's per-pixel lighting and the sun's shadow projection on ground that was sky; the instances | about 0.07 ms |
| 2. Middle distance | The same on a small share of the screen | about 0.02 ms |
| 3. Far range | The same on a thin band of the screen; its shadow depths if it casts | about 0.03 ms |
| Lights at night | An emissive term in the material | under 0.01 ms |

What keeps it there:

- **Nanite on, as on every static mesh** ([Architecture.md, Content rules](../../Architecture.md#content-rules)). Far triangles then cost about what their pixels cost, and the high-poly-versus-low-poly question goes away.
- **Cast Shadow off for the small pieces** past the Landscape (instances, pylons, farmsteads, the solar field, the town's proxies): their shadows are thin and short and would only add shadow pages, rendered again at every sun step. **For the landforms** (ring 2's hills, the range) it is a look trade: virtual shadow maps reach about 40 km, so with shadows the hills throw long shadows across the plain at dawn and dusk and the range shades its own valleys; without them, neither. Start with them off, take the dawn and dusk screenshots and measure the shadow depths both ways, and turn them on only if the look is worth what it costs. Every new opaque pixel still pays the sun's shadow projection (the Lights pass) whether anything casts or not; the estimates include it.
- **Affect Distance Field Lighting off** on everything past the Landscape: Lumen traces only the coarse global distance field near the camera here, and these meshes would only add to its update. Lumen lights them from its screen traces and the sky light.
- **No collision, no overlap events** (the player can't reach them), and no World Position Offset (nothing sways past the near grass).
- **One shared opaque material, no textures:** colour from vertex colour and a few parameters per material instance; no translucency, no masked cutouts.
- **Few actors:** about 30 to 40 meshes in all, the rings' pieces merged by sector in Blender, plus the ring 1 instances in one or two instanced components, with no cull distance (one under the ring's radius plus the farm's size would pop them in and out as the player crosses the farm; Nanite already culls by cluster).
- **Clouds behind mountains may get cheaper:** the volumetric clouds stop tracing at opaque depth, so the range may take a little off the clouds' 0.74 ms. Not counted on.

**Measured** as [Architecture.md, section 10](../../Architecture.md#10-performance-by-design) says, in Standalone or the packaged Development build, never Play in Editor: at the Player Start facing north (the most backdrop on screen) and at the core's south-east corner facing west, at noon and at 22:00. Two runs: one with the backdrop actors Hidden in Game (the placement script's switch for the measurement, run on the map without saving it; hiding the outliner folder only hides them in the editor) and one shown, each a CSV capture of at least 10 s, repeated, comparing the pass rows (Nanite and base pass, Lumen, Lights, fog and sky). The difference is the backdrop's cost; `stat gpu`'s frame-to-frame noise is about the size of the budget, so one reading doesn't count. The budget is drawn from the Nanite and base pass, Lumen and Lights rows of the lighting guide's budget table, and noted there. The GPU is already over its limit, and a change that breaks the budget is fixed before more features go in, so the build waits for the lighting item's measurement under 3.7 ms. If the backdrop is over 0.15 ms, cut in this order: ring 1's instances, ring 2's detail, the ground ring's triangle count, the landforms' shadows. The range stays.

Rejected:

- **Hierarchical LOD (HLOD).** Made for many actors streamed with World Partition; here a few dozen meshes are already merged by sector, so it would add a build step and nothing else.
- **Painted cards or impostors.** Lit opaque cards would work for the range (they take the fog and aerial perspective like any mesh, and at 10 km there is no parallax across the farm), but a low-poly Nanite mesh costs about the same, real facets catch dawn and dusk light without authored normals, and every ring then uses one pipeline and one material. **A skybox** (a painted sky with the land in it) can't follow the moving sun or the haze at all.
- **One big Landscape out to the hills.** One resolution for the whole Landscape, chosen for the farm, wastes memory and editing over kilometres the player never reaches; a low-poly ground ring past it is cheaper and simpler.
- **Mountains all round the farm.** A bowl, the edge of a level, and no sunrise or sunset (see above).

## How it is built

1. **The artist** writes one Blender script per piece (`Art/Blender/make_backdrop_<piece>.py`, sharing `Art/Blender/vestige_art/`), exports to `Art/Export/`, and imports with `EditorScripts/ImportProp.py` into `Content/Vestige/Environment/Backdrop/`, with one `M_Backdrop` and its instances. The art reviewer reviews the renders and the meshes, including each piece's triangle count against this plan.
2. **A placement script,** `EditorScripts/PlaceFarmBackdrop.py`, places every piece by an ID tag at its bearing and distance from the farmhouse (the table it reads is the one above, turned into numbers in the script's constants), sets the flags above on each, puts them in a `Backdrop` outliner folder, and updates in place on a rerun, as the blockout script does. It checks that nothing falls inside the full farm.
3. **The test author** adds `Vestige.Level` tests: every backdrop actor lies outside the full farm, has no collision, is not Hidden in Game (so a measurement's switch saved by mistake fails), has Affect Distance Field Lighting off, no World Position Offset and Nanite on its mesh, and casts no shadow unless it is a landform the look check turned on; `M_Backdrop`'s lamp path reads `NightFade`. They take off-screen screenshots in the four directions at noon, dusk and midnight, and a few frames at night with the camera moving to catch flicker. The cost is a measurement written into [PerformanceBaseline.md](../../PerformanceBaseline.md), not a test. After placement, the noon EV and the night stills are read again (the range and the town replace bright horizon sky in the exposure's metering), as the lighting guide asks after any change that moves noon's EV. The code review covers the script, the tests and the map change.
4. **Manual checks** (two, for the milestone play-test, [PlayTest.md](../../PlayTest.md)): does the farm feel framed by a wide country, not boxed in or floating on a flat disc; at night, do the town's lamps and the tower's light read as far away and still running.

Before it, as the screenshot art pass already orders: the Landscape (its outer edge is where ring 1 starts) and the lighting and look item (the fog and atmosphere values these layers are tuned against).
