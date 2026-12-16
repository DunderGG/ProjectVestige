# Project Vestige performance baseline

The measurements [Architecture.md, section 10](Architecture.md#measuring) asks for at the end of each milestone, against the [budget](Architecture.md#budget): the table of runs, how they are measured and what each run found. Moved from that section on 2026-11-11, unchanged. Since 2026-12-05 the runs are read against the measuring PC's scaled limits, and each milestone also gets rows from the laptop ([Architecture.md, section 10](Architecture.md#checking-the-budget-without-the-target-hardware)).

| Date | Build | Hardware | Scene | Frame | Game thread | GPU | Worst hitch | New day |
|---|---|---|---|---|---|---|---|---|
| 2026-11-04 | Packaged Development, UE 5.8.4 | RTX 4070 Ti Super, Ryzen 7 9800X3D, 64 GB (about three times the target's GPU) | Benchmark field, 1920x1080 windowed, High, dawn to the next morning | 7.05 ms mean, 8.2 p99 (142 fps); the render thread (7.0 ms) sets the pace | 1.1 ms mean, 2.6 p99 | 6.0 ms mean, 7.4 p99 | 266 ms, a GPU stall 2 seconds after the new day, not explained yet. First-run shader pipeline compiles: 1.9 s on the first frame, then up to 222 ms | About 2.5 ms (that frame's game thread 3.5 ms; the save 2 ms) |
| 2026-11-05 | Packaged Development, UE 5.8.4; ray tracing off, cheaper clouds, sun in 0.05 degree steps | Same PC | Benchmark field, 1920x1080 off screen, High, dawn to the next evening | 6.65 ms mean, 15.3 p99 (150 fps); waiting on the GPU, which sets the pace | 0.9 ms mean, 1.5 p99 | 6.0 ms mean, 7.9 p99 | 30 ms, 0.3 seconds after the new day, with neither thread nor the GPU busy. The 266 ms stall didn't come back. First frame 198 ms | 2.8 ms game thread |

**How the baseline is measured.** Package a Development build (`RunUAT BuildCookRun -platform=Win64 -clientconfig=Development -build -cook -stage -pak`), then start `Saved/StagedBuilds/Windows/Vestige.exe` with `-windowed -ResX=1920 -ResY=1080 -csvGpuStats -ExecCmds="scalability 2,r.VSync 0,t.MaxFPS 0,BenchmarkField 20 Base.Turnip,CsvProfile EXITONCOMPLETION,CsvProfile Frames=9000"`. `BenchmarkField` (a console command of `UVestigeCheatManager`) makes the farm a 20 by 20 field of ripe turnips, 400 tiles with a crop each. The game quits after 9000 frames and writes a CSV to `Saved/StagedBuilds/Windows/Vestige/Saved/Profiling/CSV/`; the numbers above leave out its first 10 seconds, except the hitches. `L_Farm`'s day cycle then ran a game hour in about 1.5 seconds, so one capture covered a whole day, the night and a new day. The clock's speed has been a project setting since 2026-11-04 (40 seconds per game hour); for the same capture, add `-ini:Game:[/Script/Vestige.VestigeClockSettings]:RealSecondsPerGameHour=1.5` to the command line.

Since 2026-11-05 the capture runs off screen, so no game window opens on the desktop: `-RenderOffScreen -ResX=1920 -ResY=1080 -ForceRes`, with `r.SetRes 1920x1080w` as the first of the `-ExecCmds`. Off screen the game ignores `-ResX` and `-ResY` on their own and renders at 1280x720, which is why the 2026-11-04 cloud timings off screen were lower than windowed. Check the resolution in the CSV's metadata (`systemresolution.resx`, the last line of the file). The CSV also holds the GPU frame (`GPUTime`) and video memory (`GPUMem/LocalUsedMB`). A console variable or a property of a placed actor can be changed for a comparison run in the same `-ExecCmds` (`r.AllowOcclusionQueries 0`, `set VestigeSkyLighting SunStepDegrees 0`). Before a run, check that no other program uses the GPU (Task Manager, or the `GPU Engine` performance counters).

## 2026-12-12 Matched Landscape materials

**The material accounts for part of the gap.** On identical terrain, adding Brown Mud and Gravel Floor to the last procedural material cost 0.098–0.106 ms in the Nanite base pass. Nanite visibility changed by at most 0.001 ms. Even the procedural surface exceeded the former 0.10 ms old-floor allowance at every camera.

UE 5.8.4 Development editor in off-screen game mode, RTX 4070 Ti Super, D3D12 SM6, 1920×1080 High, VSync and frame cap off. After `scalability 2` the engine reported **87%** screen percentage. We set `sg.ResolutionQuality 100` and `r.ScreenPercentage 100` and checked the readback and CSV output resolution. Use the matched controls below for comparisons. The [earlier measurements](#2026-12-12-landscape-displacement) checked output size alone.

The Landscape runs used byte-identical copies of `07ddca9`'s `L_Farm`, Nanite enabled, tessellation off, grass enabled at 0.8 density. The December 11 control used `2780629`'s material, instance and noise texture. The last pre-PBR control substituted only `c2e867a`'s material. All other assets, including tilled soil, stayed current. We checked camera transforms, sun rotation and the grass components' meshes and bounds across materials. At the far corner, grass streaming removed two distant components between the screenshot and capture, consistently across runs.

Day 1, `SkipToTime 1200`, with the farm clock slowed to 600000 real seconds per game hour to hold noon while exposure settled. Horizontal FOV 90°, farmer hidden. World camera positions in cm, pitch and yaw in degrees were (−120, 1506.41, 291.65), (−30, −90) at Player Start, (5845.79, 4525.79, 228.45), (−20, −135) at the far corner and (−3028.74, 1060, 174.81), (−12, 180) at the west edge. Six seconds of CSV after ten seconds at each camera. Other programs had light GPU use during captures.

Median GPU frame in ms. The **floor** column alone uses the map from `10b7b23`. Its 62 × 37 m floor covers the foreground at Player Start. At the corner it appears as a distant platform and at the west edge the camera sees only sky. The floor comparison includes the cost of filling those views with terrain.

| View | Floor | Dec 11 | Last pre-PBR | PBR at `07ddca9` | PBR − floor |
|---|---:|---:|---:|---:|---:|
| Player Start | 3.582 | 3.982 | 3.980 | 4.190 | +0.608 |
| Far corner | 3.195 | 4.483 | 4.453 | 4.601 | +1.406 |
| West edge | 3.036 | 4.235 | 4.175 | 4.359 | +1.323 |

Differences between unrounded medians in ms. Shadows sum depth and projection per frame before taking the median. Pass medians need not add to the frame delta. The game thread column uses `GameThreadTime`.

| View and comparison | GPU | Nanite visibility | Nanite base | Base | Shadows | Game thread |
|---|---:|---:|---:|---:|---:|---:|
| Start, pre-PBR − floor | +0.398 | +0.160 | +0.220 | −0.035 | +0.068 | +0.039 |
| Corner, pre-PBR − floor | +1.258 | +0.124 | +0.213 | −0.001 | +0.345 | −0.007 |
| West, pre-PBR − floor | +1.139 | +0.140 | +0.187 | 0.000 | +0.222 | +0.093 |
| Start, PBR − pre-PBR | +0.210 | 0.000 | +0.098 | 0.000 | +0.027 | +0.097 |
| Corner, PBR − pre-PBR | +0.148 | 0.000 | +0.105 | 0.000 | +0.016 | +0.059 |
| West, PBR − pre-PBR | +0.185 | −0.001 | +0.106 | 0.000 | +0.001 | +0.029 |

### 2026-12-13 Gravel sampling

**Keep both normals.** The current graph samples Brown Mud and Gravel Floor separately and blends their normals once. The selected change biases all three gravel reads toward coarse mips only where `PathDirt` is zero. It keeps both 2K sets and adds three arithmetic nodes. The six matched screenshots include the three timing views and close looks at the service pad, road shoulder and doorway.

Median Nanite base pass in ms on the same saved terrain. The first three timing columns ran December 12 and the last three December 13. The prototype and the saved material use the same bias calculation.

| View | Original PBR | Gravel roughness in diffuse alpha | Mud normal only | Bias prototype | Original PBR repeat | Saved material |
|---|---:|---:|---:|---:|---:|---:|
| Player Start | 0.409 | 0.400 | 0.392 | 0.393 | 0.402 | 0.392 |
| Far corner | 0.413 | 0.404 | 0.398 | 0.392 | 0.409 | 0.391 |
| West edge | 0.382 | 0.376 | 0.366 | 0.364 | 0.379 | 0.363 |

Packing removed a texture read and saved 0.006–0.010 ms in this pass, with an extra step to generate the packed texture. Removing the gravel normal saved 0.015–0.017 ms but put mud ridges across the gravel. The bias preserved the stones and the soft path edge. The saved material reduced Nanite base pass time by 0.010–0.019 ms compared with the repeat control. Whole-frame and game thread differences varied in both directions. Neither shows a reliable speedup.

Saved material minus the December 13 PBR control in ms. The final two columns compare with the original December 12 floor and subtract the former 0.10 ms allowance respectively.

| View | GPU | Nanite visibility | Nanite base | Base | Shadows | Game thread | GPU over floor | Above former allowance |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Player Start | −0.029 | 0.000 | −0.010 | 0.000 | −0.004 | −0.012 | +0.579 | +0.479 |
| Far corner | −0.065 | +0.001 | −0.019 | 0.000 | +0.008 | −0.034 | +1.295 | +1.195 |
| West edge | +0.043 | +0.001 | −0.015 | 0.000 | +0.002 | +0.112 | +1.349 | +1.249 |

**Two west-edge captures measured about +0.075 ms for grass.** With the saved material, grass on minus off cost +0.062, −0.085 and +0.075 ms at Start, corner and west. Reversing the capture order gave +0.030, +0.051 and +0.074 ms. Both west readings exceeded the former 0.05 ms grass share. Nanite visibility rose by 0.003–0.008 ms across the six pairs. These stationary captures did not measure walking hitches.

**Floor coverage diagnostic.** In a separate copy of the old map we extended the same floor to the Landscape's 504 × 504 m footprint, keeping its height and material. GPU medians rose to 3.827, 4.100 and 4.178 ms, up 0.245, 0.905 and 1.141 ms respectively. The optimized Landscape still cost 0.334, 0.390 and 0.207 ms more than that enlarged floor. This comparison includes geometry, grass, shading and other map differences.

Local logs, CSVs, camera readbacks and screenshots are under `Saved/AgentWork/ground-isolation/`. In table order the material trials are `pbr`, `pack`, `single`, `bias`, `repeat` and `final`. The controls are `block`, `old` and `pre`. The reverse grass run is `reverse` and the enlarged floor is `coverage`. Use `compare.html` for the screenshots.

### 2026-12-13 Landscape shadow casting and west-edge grass

The off-screen game used a fresh copy of the saved `L_Farm` at `70b66a9` and the optimized material. It reused the three cameras and settled noon above at 1920×1080 High and 100% render scale, with Nanite and virtual shadow maps enabled and tessellation off. The temporary override toggled Cast Shadow on the 16 regular Landscape components and the one Nanite terrain component. The grass meshes, their bounds and shadow flags, the terrain material assignments, and shadow flags on the other 126 primitives matched within each shadow pair. The west-edge grass comparison used the production terrain shadow flags. Eight grass components were present with grass on and zero with grass off.

**Keep Landscape shadow casting enabled.** The shadow passes got cheaper in both capture orders. Depth and projection together dropped by about 0.02 ms at the Player Start and west edge and 0.12 ms at the far corner. Whole-frame GPU time saved 0.009–0.024 ms at Player Start and changed sign at both outward views. Nanite visibility, base passes and median game thread time show no consistent response. These small or inconsistent frame savings leave the budget gap open.

Each timing window ran for six seconds after at least ten seconds stationary. The shadow order was on, off, off, on at each view. Values are differences between unrounded capture medians in ms, always **shadow off minus on**, with negative values indicating savings. Pass medians need not add to the frame delta.

| View | Order | GPU | Nanite visibility | Nanite base | Regular base | Shadow depth | Shadow projection | Game thread |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Player Start | On then off | −0.024 | 0.000 | 0.000 | 0.000 | −0.011 | −0.010 | +0.020 |
| Player Start | Off then on | −0.009 | 0.000 | −0.001 | 0.000 | −0.010 | −0.012 | −0.025 |
| Far corner | On then off | −0.024 | 0.000 | +0.001 | 0.000 | −0.070 | −0.052 | +0.008 |
| Far corner | Off then on | +0.039 | 0.000 | +0.001 | 0.000 | −0.068 | −0.052 | +0.005 |
| West edge | On then off | −0.079 | 0.000 | 0.000 | 0.000 | −0.014 | −0.006 | −0.028 |
| West edge | Off then on | +0.087 | 0.000 | 0.000 | 0.000 | −0.014 | −0.007 | +0.008 |

**The stationary grass repeat returned a smaller, variable delta.** Grass ran on, off, on, off, on. Each off capture is compared with its two neighbouring on captures, so the four deltas share captures. Whole-frame results range from −0.046 to +0.035 ms, compared with the earlier +0.075 and +0.074 ms. Nanite visibility and the Nanite base pass each rose a few microseconds with grass. These stationary captures did not measure walking hitches or grass build spikes during traversal.

| Neighbouring captures | GPU | Nanite visibility | Nanite base | Regular base | Shadow depth | Shadow projection | Game thread |
|---|---:|---:|---:|---:|---:|---:|---:|
| On 1 − off 2 | +0.035 | +0.003 | +0.003 | 0.000 | 0.000 | 0.000 | +0.018 |
| On 3 − off 2 | −0.012 | +0.004 | +0.003 | 0.000 | +0.001 | 0.000 | +0.040 |
| On 3 − off 4 | −0.024 | +0.003 | +0.001 | 0.000 | 0.000 | −0.001 | +0.030 |
| On 5 − off 4 | −0.046 | +0.003 | +0.002 | 0.000 | 0.000 | −0.002 | +0.009 |

During the 17 timing windows, sampled external 3D engine use was at most 3% in aggregate, with up to 8% on Brave's video decode engine and one 3% copy sample during grass off. The GPU clock was 2745 MHz during shadow captures and stepped to 2730 MHz during the last three grass captures. These results describe this monitored session. Use the paired pass timings and capture medians with that variability in mind.

The eight screenshots in `Saved/AgentWork/ground-isolation/shadow-grass-visual/Saved/Screenshots/` and the `shadow-grass-visual.png` contact sheet show no clear loss of terrain shading in these three noon views. The farmhouse and object shadows are still visible. Removing the grass exposes the bare road shoulders and leaves the painted colour variation. The shadow look check covers the current terrain at noon.

The timing CSVs are in `Saved/AgentWork/ground-isolation/shadow-grass-timing/Saved/Profiling/CSV/`. The `shadow-grass-timing.log`, `shadow-grass-timing.gpu`, `shadow-grass-timing-summary.txt` and `shadow-grass-timing-counters.txt` in the parent work folder hold the capture tags, readbacks, raw GPU engine samples and summaries.

## 2026-12-13 Home Farm ground budget review

The December 11 Landscape design (`ee8265c`) allotted +0.10 ms over the original floor, including +0.05 ms for grass, assuming the floor already covered the same pixels. The later +0.07 ms uncooked comparison covered Player Start alone and did not verify noon. The separate grass check also covered only Player Start. The three matched cameras show why that comparison is useful for tracking scene growth and poor at assigning cost to surface art.

All values below are GPU milliseconds. These are medians from the [matched stationary editor-build captures](#2026-12-12-matched-landscape-materials) at native 1920×1080 High.

| View | Optimized scene | Optimized − old floor | Enlarged − old floor | Optimized − enlarged floor | Optimized above 3.7 ms |
|---|---:|---:|---:|---:|---:|
| Player Start | 4.161 | +0.579 | +0.245 | +0.334 | +0.461 |
| Far corner | 4.490 | +1.295 | +0.905 | +0.390 | +0.790 |
| West edge | 4.385 | +1.349 | +1.141 | +0.207 | +0.685 |

Most of the original-floor gap at the outward cameras was reproduced by extending the plain floor into pixels that previously showed sky. The remaining +0.21–0.39 ms includes terrain geometry, grass, shading, shadows and map differences. On identical terrain, the PBR set added about 0.10 ms in the Nanite base pass. The off-path gravel mip change saved 0.010–0.019 ms in that pass, with no repeatable whole-frame saving. The procedural material alone exceeded the former gate at all three views. The [shadow and grass repeats](#2026-12-13-landscape-shadow-casting-and-west-edge-grass) support keeping terrain shadows and measuring grass separately. The available evidence does not justify a texture cut.

The confirmed target is 60 fps at native 1080p High on an RTX 2060 or RX 5600 XT class desktop with a six-core CPU, 16 GB of RAM and an SSD. The GPU gets 14 ms of the 16.6 ms frame. The RTX 4070 Ti Super and 9800X3D desktop uses a 3.7 ms GPU guardrail derived from synthetic scaling and a 20% margin. The Arc 140V laptop supplies a second milestone estimate at 1080p High and a provisional 800p Low/30 fps handheld check. A validated minimum spec and actual target-class pass scaling remain open. See [Architecture section 10](Architecture.md#checking-the-budget-without-the-target-hardware).

The December captures show 0.96–1.16 ms game thread and 2.85–4.36 ms render thread, including visibility waits. Scene-wide Nanite visibility and the two base passes total about 0.65–0.75 ms when summing their medians, against a 0.75 ms share. TSR, shadows and clouds are over their own shares in some views. The last packaged baseline predates the current lighting and terrain and averaged 5.1 ms frame and 4.6 ms GPU with 3,600 ripe crops. The backdrop has 0.15 ms allocated within the existing pass shares. The settled noon views omit the costs of traversal, streaming and changing shadows and leave headroom for unfinished farmhouse dressing, effects, and more demanding gameplay unmeasured. See the [rendering pass budget](Systems/29-Lighting.md#the-performance-budget-for-lighting).

The [approved policy](Systems/30-Landscape.md#cost-and-measuring) uses the optimized art as a provisional regression reference beside the unchanged whole-frame budget. Equal-coverage material and separate grass pairs provide attribution. The [packaged workload](Roadmap.md#46-interface-and-input) must confirm the regression triggers and identify savings before a permanent ground allocation is made.

## 2026-12-13 Packaged Home Farm ground benchmark

Win64 Development package, UE 5.8.4, RTX 4070 Ti Super and Ryzen 7 9800X3D. D3D12 SM6 at 1920×1080 High and 100% render scale, off screen with audio disabled, VSync and frame cap off. The package used the saved production `L_Farm` and optimized `M_Landscape` byte for byte. The capture driver and both control maps lived in a scratch copy. Each launch used its own profile directory for settings and saves.

The stationary test used the three cameras and settled noon above. Each timing window ran for six seconds after at least eleven seconds stationary. The plain material uses constant base colour and roughness on the same Landscape, with the same 16 components, Nanite representation and shadow flags. Both material variants ran with grass off. The flat floor uses the same home farm scene and a 504 × 504 m cube with the old blockout material and shadow flags. It is a coverage comparison with different geometry, relief and shading. The 62 × 37 m historical floor still tracks scene growth.

The ground material adds 0.110–0.122 ms to the Nanite base pass across the six matched comparisons. Nanite visibility and the regular base pass changed by at most 0.005 ms each. Whole-frame results are less stable, especially at the west edge, where reversing the order flipped the sign of the plain-material and flat-floor comparisons. All plain Landscape and equal-area floor captures still exceeded the 3.7 ms desktop guardrail.

| View | Order | Optimized GPU | Plain GPU | Flat floor GPU | Optimized − plain Nanite base | Optimized − floor GPU |
|---|---|---:|---:|---:|---:|---:|
| Player Start | Forward | 4.209 | 4.139 | 3.901 | +0.110 | +0.307 |
| Player Start | Reverse | 4.173 | 4.050 | 3.895 | +0.113 | +0.277 |
| Far corner | Forward | 4.570 | 4.447 | 4.120 | +0.119 | +0.451 |
| Far corner | Reverse | 4.492 | 4.438 | 4.179 | +0.122 | +0.313 |
| West edge | Forward | 4.292 | 4.190 | 4.132 | +0.114 | +0.160 |
| West edge | Reverse | 4.187 | 4.296 | 4.226 | +0.113 | −0.039 |

Values are median milliseconds, with deltas taken before rounding. Forward ran optimized, plain, flat floor in Player Start, far corner, west order. Reverse ran flat floor, plain, optimized in west, far corner, Player Start order. The capture logs confirm the material bound to Nanite in each Landscape. The matched screenshots show comparable coverage in the three views.

With production grass and shadows, the noon GPU frame exceeded 3.7 ms by **0.481, 0.813 and 0.576 ms** at Player Start, far corner and west. Against the [desktop pass shares](Systems/29-Lighting.md#the-performance-budget-for-lighting), shadow depths are over 0.48 ms at Start and corner, clouds are over 0.40 ms at west, and TSR is over 0.53 ms at all three. Nanite visibility and the two base passes total about 0.75, 0.72 and 0.65 ms per view, close to the 0.75 ms share at Start. These times leave no demonstrated headroom for a permanent ground allowance. Clouds and directional shadows remain the next tests under the approved policy.

| Production view | GPU | Nanite visibility | Nanite base | Regular base | Shadow depth | Shadow projection | Direct lights | Clouds | TSR | Game thread | Render thread |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Player Start | 4.181 | 0.297 | 0.396 | 0.059 | 0.508 | 0.290 | 0.206 | 0.016 | 0.617 | 0.755 | 4.589 |
| Far corner | 4.513 | 0.284 | 0.394 | 0.044 | 0.609 | 0.283 | 0.209 | 0.403 | 0.574 | 0.758 | 4.836 |
| West edge | 4.276 | 0.273 | 0.364 | 0.011 | 0.400 | 0.147 | 0.057 | 0.547 | 0.573 | 0.787 | 3.062 |

The named Lumen scene buffer update, scene update and screen-probe gather passes totalled 0.081, 0.082 and 0.078 ms respectively. The GPU frame column is the budget measure.

**Steady west-edge grass stayed below the provisional 0.1 ms investigation trigger in this session.** The two sequences alternated on/off/on/off/on and off/on/off/on/off. Eight grass components were present when enabled and none when disabled. Grass-on minus grass-off GPU medians for adjacent windows were 0.000, +0.010, +0.029 and +0.020 ms in the first sequence and +0.002, +0.031, +0.042 and +0.035 ms in the second. Adjacent pairs share captures. Nanite visibility rose 0.002–0.003 ms and Nanite base 0.002–0.005 ms. The stationary west frame had spikes over 16 ms with both grass states and on the flat floor. The traversal below tests the walking workload separately.

The walking test used normal character movement, the production camera collision and the normal clock speed of 40 real seconds per game hour. It started with 400 ripe turnips and followed the same eight waypoints through the field, into and out of the farmhouse and along the west grass edge. The primary grass-on and grass-off walks used no Insights trace. Separate traced walks checked grass generation.

**All four normal walks stayed below the 16 ms desktop hitch threshold.** The 107.5 m route took about 23.8 seconds per run. Grass-on minus grass-off changed median GPU time by −0.007 ms at low sun and +0.011 ms at night. The walks still exceeded the 3.7 ms GPU guardrail even with grass disabled.

| Walk time | Grass | Median GPU | Median game thread | Median render thread | Frame p99 | Worst frame | Frames over 16 ms |
|---|---|---:|---:|---:|---:|---:|---:|
| 19:12–19:48 | On | 4.904 | 0.943 | 5.236 | 8.044 | 10.079 | 0 |
| 19:12–19:48 | Off | 4.911 | 0.937 | 5.243 | 8.164 | 9.564 | 0 |
| 22:12–22:48 | Off | 4.974 | 0.953 | 5.326 | 8.275 | 10.639 | 0 |
| 22:12–22:48 | On | 4.985 | 0.967 | 5.350 | 8.327 | 10.490 | 0 |

The warm low-sun trace recorded grass updates during the walk, with no new grass-map generation starts. In a separate stress run we enabled grass at the first recorded movement frame. Insights showed four new map-generation starts during the route. The worst frame in that run was 9.316 ms. Both traced processes returned exit code 777003 during shutdown after logging successful capture completion. The CSVs and traces were readable through the route end, and all four untraced walks exited successfully.

Sampled external GPU-engine activity was at most 3% 3D, 8% video decode and 2% copy during the recorded windows. The GPU clock was 2730–2745 MHz. This is a desktop Development benchmark of the current route and scene. The laptop milestone check and target-class confirmation remain open.

Local evidence is under `Saved/AgentWork/ground-packaged/`. The `package-final.log` records the successful build, cook, stage and archive. Use `packaged-ground-controls.png` for the matched screenshots and `captures-summary.txt`, `comparisons-summary.txt`, `counters-summary.txt` and `traces-summary.txt` for the 37 capture windows. Each folder under `Runs/` holds its command arguments, game and GPU logs, and raw CSVs under `Saved/Profiling/CSV/`. The two traced runs also hold their Insights trace and exported events.

## 2026-12-12 Landscape displacement

**Rejected and removed.** The 0.02 magnitude, zero-center preview exceeded the former 0.10 ms ground allowance at every view. Even with `r.Nanite.Tessellation 0`, the preview scene exceeded the old floor by 0.686 ms at Player Start, 1.259 ms at the far corner and 1.195 ms at the west edge. The runtime switch leaves the preview material loaded.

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

All three views exceeded the former 0.10 ms allowance without any displacement branch. Nanite base pass alone rose by 0.277–0.296 ms. The two maps differ in terrain coverage and other content, so this cannot isolate the cost of the texture samples. The [matched material captures](#2026-12-12-matched-landscape-materials) isolate the material change. Local evidence is in `profile-head` and `results-profile-head.json` beside the trial captures.

## 2026-12-12 ground material spot-check

An off-screen Development game run of `L_Farm` with the final PBR material graph used 1920x1080 High, an RTX 4070 Ti Super and 1200 CSV frames over 20.47 seconds. Excluding the first 10 seconds left 628 samples: median/p95 `GPUTime` 14.603/21.107 ms, `GPU/NaniteBasePass` 0.263/5.254 ms and `GPU/Basepass` 0.061/0.282 ms. The CSV and log are under `Saved/AgentWork/ground-pbr/gpu-run-final/`.

An earlier off-screen capture of the same PBR sampler graph, before the final Farm Soil normal/roughness scalar values, had median/p95 `GPU/NaniteBasePass` 0.259/5.515 ms and `GPU/Basepass` 0.062/0.581 ms. The scalar-only change added no texture samples. The GPU frame varied between captures. These unpaired passes describe the whole scene. The [matched captures](#2026-12-12-matched-landscape-materials) supersede this spot-check.

**What the first baseline says (2026-11-04).**

- **On this PC everything is inside the budget**, with a lot of room on the game thread. Our gameplay code is a small part of the 1.1 ms.
- **The render thread sets the frame time**, at 7 ms, ahead of the GPU at 6 ms. 400 tile actors with two meshes and two dynamic materials each are the likely cause ([CodeReview.md, C2](Reviews/CodeReview.md#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials)), not yet proven by a run with fewer tiles.
- **On the target the frame is probably over budget.** An RTX 2060 is roughly a third of this GPU, which puts the GPU near 18 ms, and a 2020 six-core CPU would roughly double the render thread. Both are estimates from published comparisons, not measurements.
- **The costliest GPU passes** are volumetric clouds (1.4 ms), shadow depths (0.9 ms, with the sun moving every frame), temporal super resolution (0.6 ms) and Lumen reflections (0.5 ms). Lumen as a whole is about 0.6 ms: the reflections, 0.1 ms of scene updates, and under 0.01 ms on average for its global illumination pass. Hardware ray tracing, then on but unused at High, cost no measurable GPU time and 0.2 MB of ray tracing geometry. The clouds are now cheaper below Epic ([Scalability](Architecture.md#scalability)): in the same build, run off screen from dawn to night, they went from 0.83 ms to 0.31 ms at High. Off screen they cost less than in this windowed run (1.37 ms) because those runs rendered at 1280x720; at 1920x1080 they cost 0.74 ms (2026-11-05, below).
- **Loading:** about 2 seconds from starting the game to `L_Farm` loaded and about 6 seconds to the first finished frame; the first frame alone took 1.9 seconds of shader pipeline compiles on this first run. The build ships no pipeline cache yet.
- **A second, shorter run was disturbed:** 15 seconds in, the GPU took 40 to 100 ms per frame for about 15 seconds, then recovered. The first run had nothing like it over a whole day, so something outside the game probably used the GPU. The 2026-11-05 runs, with no other program on the GPU, had nothing like it.

**What the second run says (2026-11-05).** Six runs of the same build, off screen at 1920x1080 High: the 20 by 20 field and the 8 by 8 field at the benchmark's 1.5 second game hour (a whole day, its night and the next day), the 20 by 20 field at the real 40 seconds per game hour with and without the sun's steps (06:00 to about 07:30), and one with occlusion queries off.

- **The frame waits on the GPU, not on the render thread.** This corrects the first baseline. Of the render thread's 6.7 ms, 3.5 ms is waiting for the visibility tasks (`EventWait/Visibility`), which wait for the GPU's occlusion query results. With `r.AllowOcclusionQueries 0` that wait is gone and the render thread's own work is 3.3 ms. So on this PC the GPU (6.0 ms) sets the frame, and the render thread has about half its time to spare.
- **400 tiles cost the GPU about 0.4 ms and the render thread nothing measurable.** The 8 by 8 field (64 tiles) against the 20 by 20 one: the render thread's own work is the same 3.1 ms, the GPU 5.6 ms against 6.0, video memory the same, and both draw about 100 draw calls, because Nanite draws the meshes together. 64 against 400 tiles is too small a step to show what thousands of tiles cost, so the case for [CodeReview.md, C2](Reviews/CodeReview.md#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials) rests on a real farm's thousands of tiles and on tile state as data for [Roadmap.md, 4.2](Roadmap.md#42-farming-depth), not on today's frame.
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
