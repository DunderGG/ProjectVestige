# Project Vestige performance baseline

The measurements [Architecture.md, section 10](Architecture.md#measuring) asks for at the end of each milestone, against the [budget](Architecture.md#budget): the table of runs, how they are measured and what each run found. Moved from that section on 2026-11-11, unchanged. Since 2026-12-05 the runs are read against the measuring PC's scaled limits, and each milestone also gets rows from the laptop ([Architecture.md, section 10](Architecture.md#checking-the-budget-without-the-target-hardware)).

| Date | Build | Hardware | Scene | Frame | Game thread | GPU | Worst hitch | New day |
|---|---|---|---|---|---|---|---|---|
| 2026-11-04 | Packaged Development, UE 5.8.4 | RTX 4070 Ti Super, Ryzen 7 9800X3D, 64 GB (about three times the target's GPU) | Benchmark field, 1920x1080 windowed, High, dawn to the next morning | 7.05 ms mean, 8.2 p99 (142 fps); the render thread (7.0 ms) sets the pace | 1.1 ms mean, 2.6 p99 | 6.0 ms mean, 7.4 p99 | 266 ms, a GPU stall 2 seconds after the new day, not explained yet. First-run shader pipeline compiles: 1.9 s on the first frame, then up to 222 ms | About 2.5 ms (that frame's game thread 3.5 ms; the save 2 ms) |
| 2026-11-05 | Packaged Development, UE 5.8.4; ray tracing off, cheaper clouds, sun in 0.05 degree steps | Same PC | Benchmark field, 1920x1080 off screen, High, dawn to the next evening | 6.65 ms mean, 15.3 p99 (150 fps); waiting on the GPU, which sets the pace | 0.9 ms mean, 1.5 p99 | 6.0 ms mean, 7.9 p99 | 30 ms, 0.3 seconds after the new day, with neither thread nor the GPU busy. The 266 ms stall didn't come back. First frame 198 ms | 2.8 ms game thread |

**How the baseline is measured.** Package a Development build (`RunUAT BuildCookRun -platform=Win64 -clientconfig=Development -build -cook -stage -pak`), then start `Saved/StagedBuilds/Windows/Vestige.exe` with `-windowed -ResX=1920 -ResY=1080 -csvGpuStats -ExecCmds="scalability 2,r.VSync 0,t.MaxFPS 0,BenchmarkField 20 Base.Turnip,CsvProfile EXITONCOMPLETION,CsvProfile Frames=9000"`. `BenchmarkField` (a console command of `UVestigeCheatManager`) makes the farm a 20 by 20 field of ripe turnips, 400 tiles with a crop each. The game quits after 9000 frames and writes a CSV to `Saved/StagedBuilds/Windows/Vestige/Saved/Profiling/CSV/`; the numbers above leave out its first 10 seconds, except the hitches. `L_Farm`'s day cycle then ran a game hour in about 1.5 seconds, so one capture covered a whole day, the night and a new day. The clock's speed has been a project setting since 2026-11-04 (40 seconds per game hour); for the same capture, add `-ini:Game:[/Script/Vestige.VestigeClockSettings]:RealSecondsPerGameHour=1.5` to the command line.

Since 2026-11-05 the capture runs off screen, so no game window opens on the desktop: `-RenderOffScreen -ResX=1920 -ResY=1080 -ForceRes`, with `r.SetRes 1920x1080w` as the first of the `-ExecCmds`. Off screen the game ignores `-ResX` and `-ResY` on their own and renders at 1280x720, which is why the 2026-11-04 cloud timings off screen were lower than windowed. Check the resolution in the CSV's metadata (`systemresolution.resx`, the last line of the file). The CSV also holds the GPU frame (`GPUTime`) and video memory (`GPUMem/LocalUsedMB`). A console variable or a property of a placed actor can be changed for a comparison run in the same `-ExecCmds` (`r.AllowOcclusionQueries 0`, `set VestigeSkyLighting SunStepDegrees 0`). Before a run, check that no other program uses the GPU (Task Manager, or the `GPU Engine` performance counters).

## 2026-12-12 Landscape displacement

**Rejected and removed.** The 0.02 magnitude, zero-center preview exceeded the [0.10 ms ground allowance](Systems/30-Landscape.md#cost-and-measuring) at every view. Even with `r.Nanite.Tessellation 0`, the preview scene exceeded the old floor by 0.686 ms at Player Start, 1.259 ms at the far corner and 1.195 ms at the west edge. The runtime switch leaves the preview material loaded.

UE 5.8.4 Development editor in off-screen game mode, RTX 4070 Ti Super, D3D12 SM6, 1920×1080 High, day 1 at noon, VSync off. Each CSV covers six seconds after ten seconds of settling. The blockout used the current binaries and assets with the floor map from `10b7b23`. The current run used the local `L_Farm`. Camera XY and angles matched across maps. The camera sat 7.86 cm lower on the Landscape at the corner and 7.85 cm lower at the edge, with less than 0.01 cm difference at Player Start. All three current settings used identical camera transforms within each view.

Median GPU times in ms. Bare means `grass.Enable 0`. Off and On toggle tessellation at runtime with grass enabled. Full is On minus Floor. Grass subtracts the bare comparison from Full. Tessellation is On minus Off. Deltas use unrounded medians.

| View | Floor | Floor bare | Off | On | On bare | Full | Grass | Tessellation |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player Start | 3.101 | 3.107 | 3.787 | 4.254 | 4.276 | 1.154 | -0.016 | 0.467 |
| Far corner | 2.932 | 2.927 | 4.191 | 4.864 | 4.833 | 1.932 | 0.026 | 0.673 |
| West edge | 2.768 | 2.762 | 3.963 | 4.434 | 4.415 | 1.667 | 0.014 | 0.471 |

Pass and game thread deltas in ms. Shadows and Lumen each group the matching CSV pass names per frame before taking medians. These medians need not sum to the GPU frame delta.

| View and comparison | Nanite visibility | Nanite base | Base | Shadows | Lumen | Game thread |
|---|---:|---:|---:|---:|---:|---:|
| Player Start / Full | 0.576 | 0.311 | -0.024 | 0.277 | -0.001 | -0.099 |
| Player Start / Grass | 0.012 | 0.000 | 0.000 | 0.023 | -0.001 | 0.081 |
| Player Start / Tessellation | 0.411 | 0.001 | 0.000 | 0.141 | 0.000 | 0.112 |
| Far corner / Full | 0.644 | 0.311 | -0.001 | 0.591 | -0.001 | 0.216 |
| Far corner / Grass | 0.008 | -0.002 | 0.000 | 0.010 | 0.000 | 0.060 |
| Far corner / Tessellation | 0.500 | 0.005 | 0.000 | 0.252 | 0.000 | 0.148 |
| West edge / Full | 0.604 | 0.285 | 0.000 | 0.327 | 0.011 | 0.116 |
| West edge / Grass | 0.011 | 0.002 | 0.000 | 0.006 | 0.001 | -0.056 |
| West edge / Tessellation | 0.446 | 0.001 | 0.000 | 0.113 | 0.000 | -0.048 |

The tessellation increase is concentrated in Nanite visibility and shadows. The full comparison includes all map differences. Small grass estimates are sensitive to noise, including ordinary background GPU activity. Negative estimates do not establish savings. These stationary captures do not measure walking hitches. Local evidence lives in `Saved/AgentWork/road-gravel-displacement/` under `profile-parent`, `profile-current` and `results-profile-current.json`.

### Committed ground without displacement

A separate run used the actual map and ground assets from `45807ca` in an isolated copy with the same binary, views, settings and timing. It reused the floor captures above. PBR and Bare are median GPU ms. Full, grass and pass deltas in ms use the same definitions as above, with the committed assets replacing the preview. The final six columns compare full scenes.

| View | PBR | Bare | Full | Grass | Nanite visibility | Nanite base | Base | Shadows | Lumen | Game thread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Player Start | 3.592 | 3.628 | 0.491 | -0.031 | 0.154 | 0.296 | -0.024 | 0.080 | -0.001 | -0.268 |
| Far corner | 3.937 | 3.919 | 1.006 | 0.014 | 0.133 | 0.295 | -0.001 | 0.304 | -0.001 | 0.136 |
| West edge | 3.769 | 3.740 | 1.001 | 0.023 | 0.143 | 0.277 | 0.000 | 0.192 | 0.011 | -0.087 |

All three views exceeded the 0.10 ms limit without any displacement branch. Nanite base pass alone rose by 0.277–0.296 ms. The two maps differ in terrain coverage and other content, so this cannot isolate the cost of the texture samples. Compare simpler materials on the same terrain before changing PBR quality. Local evidence is in `profile-head` and `results-profile-head.json` beside the trial captures.

## 2026-12-12 ground material spot-check

An off-screen Development game run of `L_Farm` with the final PBR material graph used 1920x1080 High, an RTX 4070 Ti Super and 1200 CSV frames over 20.47 seconds. Excluding the first 10 seconds left 628 samples: median/p95 `GPUTime` 14.603/21.107 ms, `GPU/NaniteBasePass` 0.263/5.254 ms and `GPU/Basepass` 0.061/0.282 ms. The CSV and log are under `Saved/AgentWork/ground-pbr/gpu-run-final/`.

An earlier off-screen capture of the same PBR sampler graph, before the final Farm Soil normal/roughness scalar values, had median/p95 `GPU/NaniteBasePass` 0.259/5.515 ms and `GPU/Basepass` 0.062/0.581 ms. The scalar-only change added no texture samples. The GPU frame varied between captures, and neither run was paired with the old blockout floor or a grass-disabled run; their whole-scene pass timings cannot be used to calculate the ground's incremental cost. The historic Landscape measurement was +0.07 ms over the floor, leaving 0.03 ms under the 0.10 ms ground budget, but this spot-check does not prove that the final PBR Landscape remains within that increment. The [paired measurements above](#2026-12-12-landscape-displacement) supersede this spot-check.

**What the first baseline says (2026-11-04).**

- **On this PC everything is inside the budget**, with a lot of room on the game thread. Our gameplay code is a small part of the 1.1 ms.
- **The render thread sets the frame time**, at 7 ms, ahead of the GPU at 6 ms. 400 tile actors with two meshes and two dynamic materials each are the likely cause ([CodeReview.md, C2](CodeReview.md#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials)), not yet proven by a run with fewer tiles.
- **On the target the frame is probably over budget.** An RTX 2060 is roughly a third of this GPU, which puts the GPU near 18 ms, and a 2020 six-core CPU would roughly double the render thread. Both are estimates from published comparisons, not measurements.
- **The costliest GPU passes** are volumetric clouds (1.4 ms), shadow depths (0.9 ms, with the sun moving every frame), temporal super resolution (0.6 ms) and Lumen reflections (0.5 ms). Lumen as a whole is about 0.6 ms: the reflections, 0.1 ms of scene updates, and under 0.01 ms on average for its global illumination pass. Hardware ray tracing, then on but unused at High, cost no measurable GPU time and 0.2 MB of ray tracing geometry. The clouds are now cheaper below Epic ([Scalability](Architecture.md#scalability)): in the same build, run off screen from dawn to night, they went from 0.83 ms to 0.31 ms at High. Off screen they cost less than in this windowed run (1.37 ms) because those runs rendered at 1280x720; at 1920x1080 they cost 0.74 ms (2026-11-05, below).
- **Loading:** about 2 seconds from starting the game to `L_Farm` loaded and about 6 seconds to the first finished frame; the first frame alone took 1.9 seconds of shader pipeline compiles on this first run. The build ships no pipeline cache yet.
- **A second, shorter run was disturbed:** 15 seconds in, the GPU took 40 to 100 ms per frame for about 15 seconds, then recovered. The first run had nothing like it over a whole day, so something outside the game probably used the GPU. The 2026-11-05 runs, with no other program on the GPU, had nothing like it.

**What the second run says (2026-11-05).** Six runs of the same build, off screen at 1920x1080 High: the 20 by 20 field and the 8 by 8 field at the benchmark's 1.5 second game hour (a whole day, its night and the next day), the 20 by 20 field at the real 40 seconds per game hour with and without the sun's steps (06:00 to about 07:30), and one with occlusion queries off.

- **The frame waits on the GPU, not on the render thread.** This corrects the first baseline. Of the render thread's 6.7 ms, 3.5 ms is waiting for the visibility tasks (`EventWait/Visibility`), which wait for the GPU's occlusion query results. With `r.AllowOcclusionQueries 0` that wait is gone and the render thread's own work is 3.3 ms. So on this PC the GPU (6.0 ms) sets the frame, and the render thread has about half its time to spare.
- **400 tiles cost the GPU about 0.4 ms and the render thread nothing measurable.** The 8 by 8 field (64 tiles) against the 20 by 20 one: the render thread's own work is the same 3.1 ms, the GPU 5.6 ms against 6.0, video memory the same, and both draw about 100 draw calls, because Nanite draws the meshes together. 64 against 400 tiles is too small a step to show what thousands of tiles cost, so the case for [CodeReview.md, C2](CodeReview.md#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials) rests on a real farm's thousands of tiles and on tile state as data for [Roadmap.md, 4.2](Roadmap.md#42-farming-depth), not on today's frame.
- **The sun's steps save a quarter of the shadow depths.** At 40 seconds per game hour, shadow depths took 0.68 ms with the sun turning in 0.05 degree steps and 0.92 ms with it turning every frame, and the GPU frame 5.72 against 5.95 ms. At the benchmark's 1.5 second game hour the sun crosses a step every frame, so the day-long captures show no gain (0.91 ms); compare shadow costs at the real clock speed.
- **The volumetric clouds cost 0.74 ms at High**, against 1.37 ms with the engine's samples in the first baseline. They are now the third GPU pass, after shadow depths (0.91) and temporal super resolution (0.76), ahead of Lumen reflections (0.56).
- **The 266 ms GPU stall after the new day didn't come back** in two runs that each went through a new day; the slowest GPU frame was 9.6 ms. It was in the shadow depths while the sun turned every frame and ray tracing was on, and both have changed since, so its cause can't be found in this build. Measure again if a stall shows in a later capture.
- **The new day** takes 2.8 ms of game thread in its frame, inside its 100 ms budget.
- **Video memory is 2.6 GB** at 1920x1080 High (the CSV's `GPUMem/LocalUsedMB`), the same with 64 tiles as with 400; the working set is 1.5 GB and the committed memory 4.0 GB. Both are well inside the limits set in the [budget](Architecture.md#budget) from these numbers.
- **Some frames take 25 to 37 ms with neither thread nor the GPU busy,** one or two a second, which puts the 99th percentile at 12 to 15 ms where the windowed baseline had 8.2 ms. Nothing in the frame's own work explains them, and a windowed run of the same build doesn't have them after its first few seconds (7.0 ms mean, 7.4 ms p99), so they come from the off-screen mode, not from the game. Read hitches and the 99th percentile from windowed runs, and the means and GPU passes from either. That windowed run looked at a different part of the scene (its clouds took 0.01 ms), probably because the window had the mouse, so its GPU passes aren't comparable.

**What the instanced tiles changed (2026-11-05).** Two runs each of the packaged build before and after "Draw the farm tiles with instanced meshes", off screen at 1920x1080 High as above, with `BenchmarkField 60 Base.Turnip`: 3,600 tiles with a ripe turnip each.

- **The frame is the same:** 5.1 ms mean, the GPU 4.6 ms, about 100 draw calls and 181,000 primitives before and after. Nanite already drew the tile actors' meshes together, so on this PC drawing them as instances changes nothing per frame.
- **Making the field is ten times faster:** the frame that builds it took 237 to 270 ms of game thread with an actor, two mesh components and two dynamic materials per tile, and 23 to 33 ms with instances. Opening a farm map pays the same cost, so this is the loading time a real farm saves.
- **Memory is the same:** video memory 2.58 GB, working set about 1.55 GB.
- **The new day is slower, still well inside its budget:** its frame took 10.2 to 11.0 ms of game thread before and 12.6 to 13.5 ms after, because the meshes component rebuilds every instance on `OnTilesChanged`, where the actors only changed their components. That is about 13 ms of the 100 ms new-day budget for 3,600 tiles. If a bigger farm needs it, the new day can update the tiles that kept their set in place instead of rebuilding them; measure first.
- Packaging deletes `Saved/StagedBuilds/` with every CSV capture in it, so copy the captures out before packaging again. The 2026-11-04 and 2026-11-05 baseline captures were lost that way; their numbers are above.
