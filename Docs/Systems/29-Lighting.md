# 29. Lighting, sky and the rendered look

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first. It covers every rendering setting that decides how an outdoor level looks: the lights, the sky, fog and clouds, global illumination, shadows, exposure, post-processing, anti-aliasing and the scalability levels, with the value or rule we use for each and why. [Section 4](04-Time.md) owns how the lights *move* with the clock (the sun and the moon, the stars, `NightFade`); [section 15](15-EffectsAndFeedback.md) owns the glowing cues (the ripe glow, the tile frame); [Architecture.md, section 10](../Architecture.md#10-performance-by-design) owns the budget. This guide doesn't repeat them; it says how the rest of the picture is set up around them.

**Status:** written 2026-12-04 from what `L_Farm`, `Config/DefaultEngine.ini` and `Config/DefaultScalability.ini` hold today (a dump of every lighting actor's non-default values, read headless from the saved map) and from UE 5.8's own `Engine/Config/BaseScalability.ini`. The rules below are the rules, in the present tense. Where `L_Farm` or the config doesn't follow them yet, the gap is listed here and closed by the roadmap item "Set up the farm's lighting and look" ([Roadmap.md, 4.7](../Roadmap.md#47-starting-and-testing-the-slice)), after the home farm blockout, because the blockout's farmhouse is the first interior and the first test of most of these rules; the sky's dusty look comes with the art pass ([4.6](../Roadmap.md#46-interface-and-input)).

**Known deviations (2026-12-04):** the sun has light shaft occlusion on; the sky light's lower hemisphere isn't solid; the height fog sits 68.5 m below the ground at density 0.0436 with the engine's blue inscattering colour; there is no `BP_LevelLook`, so exposure has no range and bloom, vignette and motion blur are the engine's; motion blur and lens flares are on in the project settings; `DefaultEngine.ini` sets `r.Lumen.TraceMeshSDFs=0`; `DefaultScalability.ini` has no reflection or shadow overrides; the sky atmosphere is at the engine's defaults.

**References:**

- Epic's pages "Lumen Global Illumination and Reflections", "Lumen Technical Details" and "Lumen Performance Guide"; "Virtual Shadow Maps"; "Sky Atmosphere Component Properties"; "Volumetric Cloud Component Properties"; "Exponential Height Fog"; "Auto Exposure" (Eye Adaptation) and "Post Process Effects"; "Bloom"; "Temporal Super Resolution"; "Nanite Virtualized Geometry"; "Scalability Reference"; "Using the Physical Lighting Units".
- UE 5.8 `Engine/Config/BaseScalability.ini`, read 2026-12-04 (the levels quoted below are from it, not from memory): Global Illumination at Low turns Lumen's GI off (`r.Lumen.DiffuseIndirect.Allow=0`, and distance field AO off); at Medium it is on with the cheaper **Lumen Irradiance Volume** final gather (`r.Lumen.FinalGatherMethod=0`); at High and Epic the screen probe gather (`=1`), downsampled 32 times at High and 16 at Epic. Reflections: Lumen reflections only at High and Epic, screen-space reflections below. Shadows at Low: `r.ShadowQuality=0`, no dynamic shadows at all. Post-process: lens flares and light shafts only from High (`r.LensFlareQuality=2`, `r.LightShaftQuality=1`). Volumetric fog only from High.
- Lyra: its `ULyraSettingsLocal` sets quality through the engine's scalability groups, as ours does ([section 17](17-Settings.md)). Lyra has no day and night cycle, so for lighting across a day it is no reference; how its maps place their lights wasn't checked for this guide.

## Rules

### What the picture is made of

The farm is lit at runtime only. Everything is movable, nothing is baked (`r.AllowStaticLighting=False`): the sun crosses the sky every day, and baked lighting holds for one sun position only. That one fact decides most of the rest: the only full dynamic global illumination Unreal has is Lumen, shadows have to be dynamic (virtual shadow maps), and the sky has to be computed (sky atmosphere), not painted.

An outdoor level has exactly these lighting actors, and nothing else adds light to the whole level:

| Actor | Job | Who sets it |
|---|---|---|
| Directional light (placed) | The sun, atmosphere light 0 | Placed values are the art; `AVestigeSkyLighting` moves it and fades it ([section 4](04-Time.md)) |
| `MoonLight` on `AVestigeSkyLighting` | The moon, atmosphere light 1 | Code only ([section 4](04-Time.md)) |
| Sky light (placed) | Light from the whole sky, captured from the atmosphere | Placed values; `AVestigeSkyLighting` scales its intensity |
| Sky atmosphere (placed) | The sky's colour, the sun's and moon's disks, the haze toward the horizon | Placed values (art) |
| Volumetric cloud (placed) | The clouds | Placed values (art); sample counts per scalability level in `DefaultScalability.ini` |
| Exponential height fog (placed) | Ground haze and distance fog | Placed values (art) |
| `NightPostProcess` on `AVestigeSkyLighting` | The night's exposure bias, nothing else | Code only |
| The level's look (planned, `BP_LevelLook`) | Every other post-process value: exposure range, bloom, vignette, grading | Placed asset (art), below |

Interiors add their own local lights and one bound post-process volume each ([the home farm plan](../Levels/HomeFarm/README.md)). Each setting below names its owner; a value is changed only where it is owned.

### The sun

- **What it is.** A directional light: parallel light from one direction, measured in lux (light arriving on a surface). It casts the shadows, lights the clouds and, as atmosphere light 0, makes the sky blue by day and red at dusk.
- **Ours:** intensity **6 lux**, colour by **temperature** (on), source angle **0.74 degrees** (a little wider than the real sun's 0.53, for softer shadow edges), movable, **atmosphere sun light index 0**, cast shadows on. 6 lux is far below a real sun (about 100,000 lux): we don't use physical units, and auto-exposure brings any level up to a normal picture. What matters is the ratio between the sun, the sky light and the house light, so those three are tuned together and never one alone.
- **Light shafts: off** ("Light Shaft Occlusion" and "Light Shaft Bloom" on the light). Light shafts are an old screen-space effect (rays smeared from the sun's position on screen); they only draw from High, so Low and Medium look different, and with the sun often behind the camera in a third-person game they rarely show. The atmosphere already gives the sun its glow.
- **Cloud shadows on the ground: off** ("Cast Cloud Shadows" on the light). The cloud cover is thin and fast; moving patches of shade over the field would hide the water and contamination cues on the soil, which are read by brightness.
- **Light functions: none** (a material that masks a light, such as fake cloud shadows). They cost on every lit pixel and need `r.LightFunctionQuality`, off at Low. A light-function scale without a light-function material does nothing.
- **Shadow distances in the Details panel** (Dynamic Shadow Distance, Distance Field Shadow Distance, whole-scene shadow radius) belong to the older cascaded shadow maps. With virtual shadow maps they do nothing, whatever their values.
- **It turns in steps** of `SunStepDegrees` (0.05 degrees), set on `AVestigeSkyLighting`, not every frame ([section 4](04-Time.md)): each change of direction throws away the sun's cached shadows. Measured 2026-11-05: shadow depths 0.68 ms with the steps against 0.92 ms without.

### The moon

Built and owned by [section 4](04-Time.md): `MoonLight`, atmosphere light 1, forward shading priority 1, at `NightLightFraction` (3%) of the sun's intensity, opposite the sun. Nothing here changes it. Its colour (`MoonColor`, pale blue) is the main colour of the night.

### The sky light

- **What it is.** Light that comes from the whole sky rather than one direction: what lights the shaded side of everything. In UE5 it is "captured", meaning the engine renders the sky into a small cube map and uses that as the light.
- **Ours:** movable, **Real Time Capture on** (the sky changes all day; a one-time capture would keep noon's sky at midnight), source **Captured Scene** (the atmosphere, no HDRI image), intensity as placed, scaled from the day value down to `NightLightFraction` by `AVestigeSkyLighting`.
- **Lower Hemisphere Is Solid Color: on** (the engine's default), black. Off, the sky light also lights surfaces from below the horizon with the sky's colour. With Lumen that is hidden, because the ground blocks it; at Low, with nothing occluding the sky light, it lights the undersides of everything from below. A dark ground colour instead of black is fine if undersides read too dark at Low.
- **Nothing but Lumen or distance field AO occludes it.** The sky light shines from every direction through anything; only Lumen's GI and AO (Medium and up) or distance field AO block it. Where neither runs (the engine's Low), it lights an interior through the roof as brightly as the yard, by day and at night (see [Scalability levels](#scalability-levels)).
- **The stars are not in it** (the sky dome is hidden from captures, [section 4](04-Time.md)), so starlight never lights the farm.

### The sky atmosphere

- **What it is.** A physical model of the air around a planet. It computes the sky's colour from the sun's and the moon's angle, draws their disks and adds "aerial perspective", the haze that makes far things paler and bluer. Its two kinds of particles:
  - **Rayleigh scattering** is the air itself: it scatters blue light most, which makes the sky blue and sunsets red. Its scale sets how much air there is.
  - **Mie scattering** is dust, smoke and water droplets (aerosols): it scatters every colour about equally, mostly forwards, so it gives the whitish glow around the sun and the pale, hazy horizon. **Mie scattering scale** sets how much dust there is; **Mie absorption scale** how much light the dust swallows (dirtier, darker haze); **Mie anisotropy** how strongly the glow gathers around the sun.
- **Placement:** **Planet Top at Component Transform**, 60 m below the farm, so the ground of the level sits on the planet's surface.
- **The look we want** is a washed-out, dusty wasteland ([GameDesign.md, section 12](../GameDesign.md#12-presentation)): a paler sky, a whitish, dusty horizon and a bigger glow around the sun, without turning the day grey. That is mostly Mie. Starting values for the art pass, each to be judged in screenshots at 08:00, noon and 19:00 from the game camera: **Mie scattering scale about 0.012** (three times the engine's 0.004), **Mie absorption scale about 0.002** with a slightly warm absorption colour (dust, not smoke), **Rayleigh scattering scale** left at the engine's value (lowering it makes the sky grey before it makes it pale), Mie anisotropy left at 0.8. The art pass tunes them; these are the direction.
- **Transmittance Min Light Elevation Angle stays at the engine's -90** (pitfall in [section 4](04-Time.md)).
- **Later:** the farm's haze is meant to thin as the land heals ([GameDesign.md, section 16](../GameDesign.md#16-mechanics-glossary), land health and local haze). When that is designed, the Mie values are what changes, and the sky lighting (or a weather owner, if one exists by then) is their one writer. Not in the slice.

### Volumetric clouds

- **What they are.** Real 3D clouds, ray-marched through a noise volume every frame: they move, catch the sunset light and cast shadows on each other. The most expensive single part of our sky: 0.74 ms at High at 1920x1080 on the measuring PC (2026-11-05), so about 2 ms on the target GPU.
- **Ours:** kept, with the engine's simple cloud material, the samples capped below Epic in `DefaultScalability.ini` ([Architecture.md, Scalability](../Architecture.md#scalability)), and L_Farm's tracing distances (start at most 200 km away, trace at most 200 km from the camera), which keep far clouds near the horizon in view of the star dome ([section 4](04-Time.md)).
- **Why kept:** a static or painted sky would be cheaper, but the cheap way to paint a sky in UE5 is an **Is Sky** material, which doesn't draw in our engine version (pitfall and roadmap item in [section 4](04-Time.md)), and a moving cloud deck is most of what makes the day cycle read as weather. Their samples are among the first cuts if the target GPU is over budget; the clouds themselves are the last (the cut order, below).

### Exponential height fog

- **What it is.** Fog that is thickest at the bottom and thins out with height: a cheap way to get ground haze and to fade the distance. **Density** is how thick it is at the fog actor's own height; **Height Falloff** how fast it thins going up; **Start Distance** how far from the camera it begins.
- **The fog actor sits at the ground's height (Z 0), at density about 0.011 and the engine's falloff 0.2,** so the Density in the Details panel is the density the player stands in. (Below the ground, the density shown is multiplied down by the height difference: L_Farm's 0.0436 at 68.5 m down is the same 0.011 at the ground.)
- **Fog colour follows the sky, never a fixed colour.** The fog's own **Fog Inscattering Luminance** is a fixed, glowing colour: it doesn't darken at night, so a night fog with it set glows like a lit veil. It is **black**, and the colour comes from the atmosphere (**Sky Atmosphere Ambient Contribution Color Scale**, white), so the fog darkens with the sky. That needs the project setting **Support Sky Atmosphere Affecting Height Fog** (`r.SupportSkyAtmosphereAffectsHeightFog`, on by default); with it off the fog turns black. The roadmap item checks both in the engine source and in a midnight still before changing the colour. **Directional Inscattering** stays black (pitfall in [section 4](04-Time.md)).
- **Volumetric fog: off.** It lights the fog per light, with shadows, so shafts of light through the farmhouse window and around the sun become possible. It costs about 1 ms or more on the target at High, and only draws from High, so Low and Medium would look different. Not for the slice; a candidate for dust storms ([GameDesign.md](../GameDesign.md), weather), designed and measured then.
- **Second fog layer: off.** One layer is enough for a flat farm.

### Global illumination: Lumen

- **What it is.** Light that bounces: the sunlit ground lights the underside of the roof, a red wall tints the floor next to it. Without it, everything in shadow is lit only by the flat sky light, and interiors read black or flat. Lumen computes it every frame for moving lights, which is what a day cycle needs. It also does reflections.
- **Why Lumen and not something cheaper:** with a moving sun the alternatives are screen-space GI (only sees what is on screen, flickers at the edges) and no GI at all. Baked lighting can't move. Lumen as a whole cost about 0.6 ms of a 6.0 ms frame in the first baseline, most of it reflections, less than the clouds or the shadows ([decision log](../DecisionLog.md), 2026-11-04).
- **Software ray tracing only** (`r.RayTracing=False`), at every level. Hardware ray tracing costs memory and shader compiles for no visible gain on a stylized, rough-material look.
- **Tracing detail: the scalability levels decide.** The engine's levels trace only the coarse global distance field at Medium and High (`r.Lumen.TraceMeshSDFs.Allow=0`) and the finer per-mesh distance fields at Epic, which leak less light through thin walls. The project doesn't set Software Ray Tracing Mode (`r.Lumen.TraceMeshSDFs`); the line in `DefaultEngine.ini` is most likely the template's Global Tracing choice, and it takes the finer tracing away from Epic too. High is the same either way. The farmhouse's walls are built for the coarse tracing anyway (25 cm, segments of 2 m at most, [the home farm plan](../Levels/HomeFarm/README.md)).
- **Lumen settings in the post-process volume stay at the engine's defaults** (Lumen Scene Lighting Quality, Detail, View Distance, Final Gather Quality, Max Trace Distance). Raising any of them costs on every frame for a stylized look that doesn't show the difference. **Skylight Leaking stays 0**: it lets sky light into interiors to brighten them, which breaks dark nights indoors.
- **Emissive lights the scene through Lumen.** A glowing surface is a light source for Lumen, so the cues stay small (the rule in [section 15](15-EffectsAndFeedback.md)).
- **Reflections: Lumen reflections only at Epic.** The art style is flat colour with high roughness ([GameDesign.md, section 12](../GameDesign.md#12-presentation)): almost nothing on the farm is shiny enough to show a sharp reflection, so Lumen reflections at High (0.56 ms on the measuring PC, about 1.7 ms on the target) buy little. `ReflectionQuality@2` in `DefaultScalability.ini` sets `r.Lumen.Reflections.Allow=0`. The engine's High then runs screen-space reflections instead (`r.SSR.Quality=2`), a full-screen pass of its own, so the saving is Lumen's cost minus SSR's: measure both, and if nothing on the farm shows a screen-space reflection, turn SSR off at High as well (`r.SSR.Quality=0`). Without Lumen's reflections, rough specular indoors comes from the sky light's cube map, which can give interiors a sky-coloured sheen: the farmhouse at noon at High is one of the stills that judges it. ([Decision log](../DecisionLog.md), 2026-12-04.) Reconsider when the farm gets water a player looks into (a pond, the well's surface).
- **Medium** uses the engine's Lumen Irradiance Volume (UE 5.8): a cheaper, softer GI meant for handhelds and low-end PCs. Kept as the engine sets it.
- **Low** has no global illumination and no AO at all in the engine's level, and no shadows. See [Scalability levels](#scalability-levels).

### Ambient occlusion

The darkening in creases and under objects, and the only thing besides Lumen that keeps the sky light out of interiors. With Lumen on, Lumen's own short-range AO replaces the screen-space AO, so there is nothing to set. At Low the engine turns every kind off (`r.DistanceFieldAO=0`, `r.AmbientOcclusionLevels=0`), so the sky light reaches everywhere; Low's sky occlusion is decided under [Scalability levels](#scalability-levels).

### Shadows

- **Virtual shadow maps** (`r.Shadow.Virtual.Enable=1`): very high-resolution shadow maps split into pages that are cached and only redrawn where something changed. Kept: they give sharp, stable shadows near the camera and soft ones further out with no tuning, and they are the UE5 default that Nanite is built for.
- **What redraws their pages:** the light turning (hence the sun's steps), anything moving under it, and meshes with World Position Offset (swaying plants; rule in [Architecture.md, section 10](../Architecture.md#content-rules)).
- **Contact shadows: off** (the light's Contact Shadow Length 0). VSM is already sharp at the camera's distance.
- **The farmhouse light casts shadows** ([the home farm plan](../Levels/HomeFarm/README.md)): a shadowless point light shines through walls and lights the yard at night. One small shadowed light is within budget; every further shadowed light needs a reason and a `stat gpu` look.
- **MegaLights: not used.** UE 5.8's system for scenes with many shadowed local lights. We have two directional lights and a handful of local ones; it would add its fixed cost and noise for nothing. The post-process defaults list MegaLights as allowed, so the roadmap item finds its 5.8 project switch and default and makes sure it is off.

### Nanite

- **What it is.** Unreal's virtualized geometry: it draws meshes in small clusters, culls what isn't seen at the cluster level and picks the detail per pixel.
- **Ours: on for every static mesh, low-poly props included** (already the rule in [Architecture.md, Content rules](../Architecture.md#content-rules)). A low-poly mesh doesn't need Nanite's detail, which is the reason it is often called useless for stylized games; but that is not why we use it. With virtual shadow maps, a non-Nanite mesh is drawn into every shadow page it touches with far less culling, so it costs much more in the shadow pass, and Nanite draws all our instances (the field's tiles and crops) together in a handful of draw calls (measured 2026-11-05: about 100 draw calls for 3,600 tiles). Turning it off would make the shadows, our second-largest cost, more expensive.
- **Not Nanite:** skinned meshes (the farmer, Hob, robots), translucent materials, and the sky dome. Nanite tessellation and displacement: off (detail the style doesn't use).

### Exposure

- **What it is.** How bright the camera makes the picture, like a camera's aperture and shutter. Measured in **EV100**: one step of EV is one "stop", double or half the light. **Auto exposure** (eye adaptation) measures the scene every frame and adjusts, the way eyes adjust walking from sun into a room. **Exposure compensation** (bias) shifts the result by a number of stops.
- **The choice: auto exposure, with a fixed range.** Fixed (manual) exposure would make the night exactly as dark as we set it, but the inside of the farmhouse at noon would be black and walking out would be a white glare: a day cycle with interiors needs the camera to adapt. Unlimited auto exposure does the opposite: it brightens the night back up toward a grey day (the engine's range goes down to EV100 -10, "extended luminance range" in the project settings), and `NightExposureBias` (-2.5 stops at night) has to fight it. So: auto exposure, with a **minimum and maximum EV100** that stop it from brightening the night beyond a floor, and the night bias kept as the fine control on top.
- **The values** (in the level's look, below), measured, not guessed, with **Show > Visualize > HDR (Eye Adaptation)** in Play, which shows the current EV100:
  - **Metering mode: Auto Exposure Histogram** (the default; it ignores the darkest 10% and the brightest 10% of the picture, Low and High Percent 10 and 90, so the sun disk or a dark doorway doesn't swing the picture).
  - **Max EV100: the noon EV outdoors plus 1**, so a bright noon can't be darkened further than a stop by a white wall filling the screen.
  - **Min EV100: the noon EV minus 3.** The camera may brighten a dark scene by at most 3 stops (8 times) compared with noon: enough to see inside the farmhouse by day through its door and window, not enough to lift the night, whose light is about 5 stops (3%) below the day's. With the floor, `NightExposureBias` can probably be made smaller (less negative); the art pass tunes it in screenshots at 22:00 and 02:00, keeping the night as dark as @DunderGG approved it.
  - **Speed up 3 and speed down 1** stops a second (the engine's defaults): stepping out of the farmhouse adapts in about a second; stepping in brightens by several stops at 1 a second, so 3 to 6 seconds. The stills and the milestone play-test judge whether that is too slow.
  - **Exposure compensation: never set in the level's look or in an interior.** `AVestigeSkyLighting` owns it at night through `NightPostProcess`; a second writer would overwrite it ([the home farm plan](../Levels/HomeFarm/README.md), "Daylight and exposure").
  - **Exposure compensation curve and physical camera exposure: unused** (the curve reshapes adaptation by scene brightness, the physical camera matters only for manual exposure).
- **The range is in absolute EV100** (the project's extended luminance range is on). Retuning the sun, the sky light or the sky moves noon's EV, so the range is measured again after any such change.
- **Local exposure** (project defaults, highlight and shadow contrast 0.8): compresses contrast inside one picture, so a sunlit field and a shaded wall both keep detail. Kept as set.
- **Interiors** get a bound post-process volume that may override only Min EV100, Max EV100 and the two speeds ([the home farm plan](../Levels/HomeFarm/README.md)). Lowering Min EV100 inside lets the camera adapt further into the room; the room's own light keeps it from becoming a grey cave at night. A bound volume blends by where the **camera** is, not the player: with the spring-arm camera the interior volume (with its blend radius) covers wherever the camera sits inside the room.
- **Emissive cues ignore the exposure** (they multiply by `EyeAdaptationInverse`, [section 15](15-EffectsAndFeedback.md)), so tightening the range doesn't change how bright a glow reads; recheck the night screenshots of the ripe glow anyway after the range is set.

### The level's look: one post-process asset

- **Every outdoor level places one `BP_LevelLook`** (`Content/Vestige/Lighting/`): a Blueprint actor with one unbound `UPostProcessComponent` at priority 0, holding the exposure range and every look value below. One asset, so the robot town and the wasteland maps get the same look and a change is made once; a map that needs another look overrides only what differs in its own copy's Details. Rejected: a Post Process Volume per map (the values would be copied by hand into each map and drift); the values on `AVestigeSkyLighting` (code would own art). The placed sun, sky light, atmosphere, clouds and fog have the same drift problem; how they are shared (a lighting Level Instance, or a script like the blockout's) is decided with the second outdoor map, not now.
- **Features we turn off everywhere go in the project's settings**, not in the look (Project Settings > Engine > Rendering > Default Settings), so test maps and new maps start right: **Motion Blur off** (`r.DefaultFeature.MotionBlur=False`) and **Lens Flares off** (`r.DefaultFeature.LensFlare=False`). Bloom and auto exposure stay on.
- **Motion blur: off.** It smears the whole screen whenever the camera turns, which in a third-person game is all the time; it hides the crops' and tiles' cues while the player looks around, and many players turn it off first. A small saving too.
- **Lens flare: off.** The image-based lens flare draws ghost shapes from every bright pixel: the sun, and our glowing ripe crops at night. It is a film-camera effect, wrong for a picture that wants to read cleanly, and only drawn from High (so Low looks different).
- **Bloom: on, Standard (Gaussian), intensity at the engine's default 0.675, threshold at the default (-1, everything blooms in proportion to its brightness).** Bloom is the soft glow that bright things spill around themselves; the ripe glow and the tile frame were tuned with it as it is, so changing it means retuning those cues. Convolution bloom (a more realistic, expensive kind): off. Any later change to bloom comes with new noon and midnight screenshots of the cues ([section 15](15-EffectsAndFeedback.md)).
- **Vignette: 0.25** (the engine's 0.4): the darkened screen corners. Slightly less, since the HUD sits in the corners and the bottom of the screen.
- **Film grain, chromatic aberration (scene fringe), depth of field: off** (the engine's defaults already have them off or unused). Grain fights a flat-colour style and compresses badly in devlog video; chromatic aberration blurs text-like UI at the edges; depth of field may come back for talks with Hob, as its own design.
- **Colour grading: neutral for now, done in the look's grading values, no LUT.** The washed-out wasteland comes first from the sky (Mie), the fog and the materials' colours, not from desaturating the whole picture. If the art pass needs more, it uses the look's Global Saturation, Contrast and White Balance; a colour lookup texture (LUT) is a separate asset to keep in step and isn't needed for a few sliders. Later, "the farm grows more saturated as it heals" ([GameDesign.md, section 12](../GameDesign.md#12-presentation)) is a design of its own: probably the materials, perhaps a saturation value driven by land health; not the slice.
- **Tone mapper: the engine's default film curve, untouched** (Slope, Toe, Shoulder, Black and White Clip). Changing it shifts every colour the artist has tuned.

### Anti-aliasing and resolution

- **Temporal Super Resolution (TSR)**, the UE5 default: it smooths edges by combining several frames, and can render below the screen's resolution and upscale. Lumen and virtual shadow maps rely on a temporal pass to hide their noise, so the cheaper options (FXAA, no anti-aliasing) leave the lighting grainy. Kept.
- **At 1920x1080 on desktop, 100% resolution** (the presets never change it, [section 17](17-Settings.md)). TSR at 100% is anti-aliasing only (0.76 ms on the measuring PC, 2026-11-05).
- **On a handheld at 1280x800**, the place to save is the render resolution, not the lighting: about 67 to 75% with TSR upscaling. That needs a resolution option in the settings ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release), fine-grained graphics options). Vendor upscalers (DLSS, FSR) are third-party plugins with their own licences; not now ([CONTRIBUTING.md](../../CONTRIBUTING.md#third-party-material)).

### Glowing cues and bloom

The rules are [section 15](15-EffectsAndFeedback.md)'s: cues are set in display units with `EyeAdaptationInverse`, small in area, tuned in noon and midnight screenshots. From the look's side: lens flare is off, so no cue can rely on it, and bloom stays at the values the cues were tuned with.

### Scalability levels

The four levels the player picks in the settings ([section 17](17-Settings.md)). The project changes as little of Epic's levels as it can, and every change is listed in `DefaultScalability.ini` with its reason and checked by a test.

| Level | Who | GI and reflections | Shadows | Our changes to the engine's level |
|---|---|---|---|---|
| **Epic** | Faster PCs | Lumen screen probes, finer mesh tracing, Lumen reflections | VSM, highest | Clouds at the engine's full samples (named, so a switch back from Low restores them) |
| **High** | The target: RTX 2060 class, 1920x1080, 60 fps; new players start here | Lumen screen probes, coarse tracing; screen-space reflections | VSM | Clouds capped (48 and 5); **Lumen reflections off** (new) |
| **Medium** | Older desktops; handhelds at Medium or Low, decided by the handheld measurement | Lumen Irradiance Volume; screen-space reflections | VSM, softer | Clouds capped (32 and 4) |
| **Low** | The floor: the game must still read | Engine: none, and no AO | Engine: **none** | Clouds capped (24 and 4); **shadows kept**, and sky occlusion decided by measurement (below) |

- **Low keeps shadows.** The engine's Low turns all dynamic shadows off (`r.ShadowQuality=0`). For us that breaks the game, not just the look: the sun lights the farmhouse's floor through its roof, and the farmhouse light lights the yard through the walls at night. `ShadowQuality@0` sets `r.ShadowQuality=1` with a coarser sun (`r.Shadow.Virtual.ResolutionLodBiasDirectional` about 1). That brings virtual shadow maps back for every light, the farmhouse light included, which is what we want; the architect confirms in the engine source that nothing else at Low keeps them off.
- **Low's sky occlusion** is decided by measurement on the blockout, because shadows alone leave the bigger leak: the sky light, unoccluded at Low, lights the farmhouse inside through the roof by day and at 3% at night, as brightly as the yard. First try distance field AO at Low (`r.DistanceFieldAO=1` under `GlobalIlluminationQuality@0`: sky occlusion only, usually well under Lumen's cost); if the room still reads wrong, give Low the Medium level's Irradiance Volume and lower the render resolution instead (cut pixels before lighting features). The handheld play-test looks at Low every milestone ([GameDesign.md, section 14](../GameDesign.md#14-decision-log), 2026-11-26).
- **No device profiles yet.** A handheld profile (its default level and resolution) comes with the handheld measurement.

### The performance budget for lighting

The frame budget is [Architecture.md, section 10](../Architecture.md#budget)'s: 16.6 ms on the target at 1920x1080 High. The GPU gets about 14 ms of it, leaving room for spikes. Split by pass, as `stat gpu` (in the console while playing) or a CSV capture names them, on the target and on the measuring PC. The measuring PC is about three times the target's GPU (an estimate from published comparisons, not a measurement), so its limit is a third of the target's, less a 20% margin for the error in that estimate ([Architecture.md, section 10](../Architecture.md#checking-the-budget-without-the-target-hardware)):

| Pass in `stat gpu` | Target (RTX 2060 class) | Measuring PC | Last measured on the measuring PC |
|---|---|---|---|
| Shadow depths (virtual shadow maps) | 1.8 ms | 0.48 ms | 0.68 (2026-11-05, real clock speed) |
| Lights (direct lighting: shadow projection and filtering) | 1.2 ms | 0.32 ms | not split out yet |
| Lumen (scene update, GI; reflections at Epic only) | 2.0 ms | 0.53 ms | about 0.6 in all (2026-11-04): 0.5 reflections, 0.1 scene update, and GI under 0.01, which is almost certainly filed under another name (`DiffuseIndirectAndAO`, `LumenScreenProbeGather`), so Lumen's GI is unmeasured |
| Nanite and base pass (the geometry) | 2.8 ms | 0.75 ms | not split out yet |
| Volumetric clouds | 1.5 ms | 0.40 ms | 0.74 (2026-11-05) |
| Sky atmosphere, the sky light's real-time capture, height fog | 0.6 ms | 0.16 ms | not split out yet |
| TSR | 2.0 ms | 0.53 ms | 0.76 (2026-11-05) |
| Post-processing (bloom, exposure, tone mapping; SSR where it runs) | 1.1 ms | 0.29 ms | not split out yet |
| Translucency, effects, the UI | 1.0 ms | 0.27 ms | not split out yet |
| **GPU frame** | **14 ms** | **3.7 ms** | **4.6 ms** (2026-11-05, the 60 by 60 field, the latest); 5.7 to 6.0 ms in the earlier runs |

- **The latest run is 0.9 ms over the measuring PC's limit** (4.6 against 3.7 ms), before the blockout, the Landscape and the grass; without the margin it would be just under the target's 14 ms (13.8). Everything the art pass adds has to be paid for on top of that. The clouds (0.74 against 0.40), TSR (0.76 against 0.53) and the shadows (0.68 against 0.48) are over their shares. Taking Lumen's reflections (about 0.5 ms) out of High, as the lighting setup does, wins back most of the overrun.
- **The land beyond the farm** has its own 0.15 ms on the measuring PC (about 0.45 ms on the target), drawn from the Nanite and base pass, Lumen and Lights rows above, not added to them ([its plan](../Levels/HomeFarm/Backdrop.md#cost)). It is built after the lighting item's measurement, and it is in the cut order there.

- **The cut order** if the measured frame is over, cheapest loss of look first: (1) Lumen reflections at High (decided above), with SSR at High if nothing shows it; (2) the clouds' samples at High, then the cloud rendering resolution; (3) the sun's shadow resolution at High (`ResolutionLodBiasDirectional`); (4) the render resolution at High with TSR upscaling (needs a change to the settings rule in [section 17](17-Settings.md)); (5) the clouds themselves, replaced by a cheaper sky once the Is Sky problem is solved.
- **Measure, don't estimate.** The target column is an estimate until someone runs the game on a GPU of the target's class ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release), the one rented low-end run). Until then the laptop's milestone runs give a second estimate, and the stricter of the two is enforced ([Architecture.md, section 10](../Architecture.md#checking-the-budget-without-the-target-hardware)), and each baseline run ([PerformanceBaseline.md](../PerformanceBaseline.md)) reads `stat gpu`'s passes against the measuring-PC column, under the names `stat gpu` shows in that build; the performance analyst agent's item ([Roadmap.md, 4.1](../Roadmap.md#41-foundations)) owns it.

## Pitfalls

- **Tuning a light alone.** The sun, sky light, moon and house light only look right in proportion; auto exposure hides any overall level. Change one, recheck the others in the noon and midnight screenshots, and measure the exposure range again (it is in absolute EV100).
- **Darkening the night through the lights alone.** Auto exposure brightens a dark scene back up, so a dimmer moon makes a grainier night, not a darker one. Darken through the exposure range and `NightExposureBias`.
- **Exposure compensation in a level's post-process volume.** It overrides `NightPostProcess`'s night bias wherever the volume is, which lights the night ([the home farm plan](../Levels/HomeFarm/README.md)).
- **Fog Inscattering Luminance set to a colour.** The fog glows at night with that colour while everything else darkens.
- **A fog actor far below the ground.** The Density in the Details panel is then not the density the player sees; it is multiplied down by the height difference.
- **Judging the look at Epic in the editor.** The editor viewport runs at the editor's own scalability (Settings > Engine Scalability Settings in the level viewport), often Epic. Set it to High, the target, before judging, and look at Low before calling a look done.
- **Judging at Low what only the engine's Low does.** The engine's Low has no shadows, no GI and no AO, so the sun and the sky light both reach inside the farmhouse: a room lit through the roof at Low is that, not a broken wall.
- **An interior post-process volume that holds the player but not the camera.** Volumes blend by the camera's position; with the spring arm the camera can sit outside a tight volume while the player stands inside.
- **Shadowless local lights indoors.** They light through the walls, so the yard brightens around a house at night.
- **Skylight Leaking above 0.** It brightens interiors by letting the sky light in everywhere, at night as well.
- **Changing bloom or the tone mapper after the cues are tuned.** Every glow's look changes with them.
- **The engine's sky sphere left in a map** (`SM_SkySphere` with `M_SimpleSkyDome`, from the template): it is an Is Sky mesh and stops the atmosphere drawing the sky. L_Farm's was removed on 2026-11-30.
- **A second directional light, a second sky light or a second unbound post-process volume with overlapping settings.** One of each per level; the order between two unbound volumes is their priority, and equal priorities give an order that isn't defined.
- **Reading costs from a run at 1.5 s per game hour.** The sun then crosses a step every frame, so shadow costs look as if there were no steps; compare at the real clock speed ([PerformanceBaseline.md](../PerformanceBaseline.md)).
