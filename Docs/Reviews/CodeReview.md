# Code and architecture review

**Reviewed:** 2026-11-04  
**Scope:** A critical review of the game's C++ code and architecture, done as a senior Unreal Engine game developer would review a new team's codebase. It judges the code against Unreal practice first, and against this project's own rules ([Architecture.md](../Architecture.md), [CodingGuidelines.md](../CodingGuidelines.md), [Systems.md](../Systems.md)) second, and says where a project rule is itself the problem. Earlier reviews are in [ArchitectureAudit.md](ArchitectureAudit.md) and [CodingGuidelinesAudit.md](CodingGuidelinesAudit.md).

Every fix is a roadmap item in [Roadmap.md, section 4.0](../Roadmap.md#40-structure-from-the-code-review) (finished ones in [RoadmapArchive.md](../RoadmapArchive.md#40-structure-from-the-code-review)), and the changes to project rules are in [section 3](../Roadmap.md#3-housekeeping). When a finding is fixed, add a "**Status: Resolved (date).**" line under it and tick its roadmap item.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [M3 · The strict linear layer order is the wrong shape](#m3--the-strict-linear-layer-order-is-the-wrong-shape) | ✅ Done | Archived: [resolved finding M3](ResolvedFindingsArchive.md) |
| [L1 · Two class prefixes](#low) | ✅ Done | All new types use `Vestige`. Existing names stay. |
| [Rule 1 · Performance budgets](#project-rules-that-are-themselves-wrong) | ✅ Done | Packaged milestone profiles, system budgets and hot-path optimisation. |
| [Rule 3 · Prototyping before a guide](#project-rules-that-are-themselves-wrong) | ✅ Done | Only isolated, disposable prototypes may precede the guide. |
| [Rule 6 · Editor assets](#project-rules-that-are-themselves-wrong) | ✅ Done | Agents create required assets where possible and document remaining editor steps. |
| [Rule 7 · Layers and class prefixes](#project-rules-that-are-themselves-wrong) | ✅ Done | M3 and [L1](#low) are resolved. |
| [H1 · The Gameplay Ability System gates tools but doesn't run them](#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them) | ⚠️ Partial | Tool abilities and effects were migrated. The Blueprint tools also appear under [Architecture Audit’s extension points](ArchitectureAudit.md#decisions-taken-instead-of-a-change) and wait for [mod support](../Roadmap.md#40-structure-from-the-code-review). |
| [H6 · Input is built in C++ with hard-coded keys](#h6--input-is-built-in-c-with-hard-coded-keys) | ✅ Done | Archived: [resolved finding H6](ResolvedFindingsArchive.md) |
| [H8 · Rendering is Unreal's maximum feature set, unmeasured on the target](#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target) | ⚠️ Partial | The baseline and rendering changes landed on the development PC. The [target-hardware run](../Roadmap.md#6-before-a-public-release) is also listed in the [Architecture Audit](ArchitectureAudit.md#finding-status). |
| [M6 · The template code is load-bearing](#m6--the-template-code-is-load-bearing) | ✅ Done | Archived: [resolved finding M6](ResolvedFindingsArchive.md) |
| [L4 · Synchronous save on the game thread](#low) | ⏸️ Deferred | Measure large saves and revisit asynchronous writes [when saves grow](../Roadmap.md#40-structure-from-the-code-review). |
| [C1 · All game state lives in the level, but the game needs several maps](#c1--all-game-state-lives-in-the-level-but-the-game-needs-several-maps) | ✅ Done | Archived: [resolved finding C1](ResolvedFindingsArchive.md) |
| [C2 · One actor per tile, each with two meshes and two dynamic materials](#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials) | ✅ Done | Archived: [resolved finding C2](ResolvedFindingsArchive.md) |
| [H2 · `UFarmingComponent` does seven jobs and can plant only one seed](#h2--ufarmingcomponent-does-seven-jobs-and-can-plant-only-one-seed) | ✅ Done | Archived: [resolved finding H2](ResolvedFindingsArchive.md) |
| [H3 · The save subsystem knows every system by name](#h3--the-save-subsystem-knows-every-system-by-name) | ✅ Done | Archived: [resolved finding H3](ResolvedFindingsArchive.md) |
| [H4 · Save upgrade code for a game nobody else has played](#h4--save-upgrade-code-for-a-game-nobody-else-has-played) | ✅ Done | Archived: [resolved finding H4](ResolvedFindingsArchive.md) |
| [H5 · F9 deletes both saves with one key in a shipped build](#h5--f9-deletes-both-saves-with-one-key-in-a-shipped-build) | ✅ Done | Archived: [resolved finding H5](ResolvedFindingsArchive.md) |
| [H7 · The HUD is raw Slate written in C++](#h7--the-hud-is-raw-slate-written-in-c) | ✅ Done | Archived: [resolved finding H7](ResolvedFindingsArchive.md) |
| [M1 · The day cycle is both the clock and the lighting](#m1--the-day-cycle-is-both-the-clock-and-the-lighting) | ✅ Done | Archived: [resolved finding M1](ResolvedFindingsArchive.md) |
| [M2 · A pawn component ends the world's day](#m2--a-pawn-component-ends-the-worlds-day) | ✅ Done | Archived: [resolved finding M2](ResolvedFindingsArchive.md) |
| [M4 · Gameplay code writes the player's text](#m4--gameplay-code-writes-the-players-text) | ✅ Done | Archived: [resolved finding M4](ResolvedFindingsArchive.md) |
| [M5 · Every inventory loads and keeps every item definition](#m5--every-inventory-loads-and-keeps-every-item-definition) | ✅ Done | Archived: [resolved finding M5](ResolvedFindingsArchive.md) |
| [M7 · Game-time events run on real time](#m7--game-time-events-run-on-real-time) | ✅ Done | Archived: [resolved finding M7](ResolvedFindingsArchive.md) |
| [M8 · The documents outweigh the code](#m8--the-documents-outweigh-the-code) | ✅ Done | Archived: [resolved finding M8](ResolvedFindingsArchive.md) |
| [L2 · Fields nobody reads](#low) | ✅ Done | — |
| [L3 · Home-made ability idioms](#low) | ✅ Done | — |
| [L5 · No CI](#low) | ✅ Done | — |
| [Rule 2 · Structural profiling rule](#project-rules-that-are-themselves-wrong) | ✅ Done | Known structural costs can inform upfront choices. |
| [Rule 4 · Save compatibility timing](#project-rules-that-are-themselves-wrong) | ✅ Done | The pre-release migration code was removed under [H4](#h4--save-upgrade-code-for-a-game-nobody-else-has-played). |
| [Rule 5 · Ownership and decision records](#project-rules-that-are-themselves-wrong) | ✅ Done | Decided and handled under [M8](#m8--the-documents-outweigh-the-code). |

## Summary

The line-level code is good, better than most indie Unreal code: small classes, rules in plain structs, 181 behaviour-named tests, content as data assets with validated IDs, and events instead of ticking. The problems are structural, and two of them get more expensive with every feature built on top. The game's whole state lives inside one level while the design needs several maps (C1), and the farm is one actor per tile while roadmap 4.2 is about to add water and radiation to every tile (C2). Both should be settled before more farming features go in.

The second theme is that effort is pointed at the wrong level. A lot of care goes into micro rules (a 5 Hz scan, cached HUD strings, save upgrades for saves only the maintainer has) and into documents that are now about twice the size of the code, while the big decisions (world structure, tile representation, rendering budget, how tools work) have been deferred. Several choices were also shaped by what an AI agent can make from code (input, the HUD and gameplay effects all built in C++ to avoid editor assets) rather than by normal Unreal practice.

| ID | Finding | Severity | Fix when |
|---|---|---|---|
| [C1](#c1--all-game-state-lives-in-the-level-but-the-game-needs-several-maps) | All game state lives in the level, but the game needs several maps | Critical | Before 4.2 |
| [C2](#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials) | One actor per tile, each with two meshes and two dynamic materials | Critical | Before 4.2 |
| [H1](#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them) | The Gameplay Ability System gates tools but doesn't run them; tool actions are a fixed enum | High | Before more tools |
| [H2](#h2--ufarmingcomponent-does-seven-jobs-and-can-plant-only-one-seed) | `UFarmingComponent` does seven jobs and can plant only one seed | High | With the 4.2 crops |
| [H3](#h3--the-save-subsystem-knows-every-system-by-name) | The save subsystem knows every system by name | High | With C1 |
| [H4](#h4--save-upgrade-code-for-a-game-nobody-else-has-played) | Save upgrade code for a game nobody else has played | High | Now |
| [H5](#h5--f9-deletes-both-saves-with-one-key-in-a-shipped-build) | F9 deletes both saves with one key in a shipped build | High | Now |
| [H6](#h6--input-is-built-in-c-with-hard-coded-keys) | Input is built in C++ with hard-coded keys | High | Before 4.6 |
| [H7](#h7--the-hud-is-raw-slate-written-in-c) | The HUD is raw Slate written in C++ | High | Before 4.6 |
| [H8](#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target) | Rendering is Unreal's maximum feature set, unmeasured on the target hardware | High | Before the art scales up |
| [M1 to M8](#medium) | The day cycle mixes clock and lighting, a pawn component ends the world's day, the linear layer rule, gameplay code writing UI text, per-inventory item loading, template code still load-bearing, real-time timers for game time, the documentation load | Medium | Milestone 2 |
| [L1 to L5](#low) | Two class prefixes, unused data fields, home-made GAS idioms, synchronous saving, no CI | Low | When working nearby |

Severity says how expensive a problem gets if it is left: **Critical** gets more expensive with every feature built on top, **High** should be fixed in milestone 2, **Medium** when working nearby, **Low** is a judgement call.

## Critical findings

### C1 — All game state lives in the level, but the game needs several maps

Archived as [resolved finding C1](ResolvedFindingsArchive.md#c1-all-game-state-lives-in-the-level-but-the-game-needs-several-maps).
### C2 — One actor per tile, each with two meshes and two dynamic materials

Archived as [resolved finding C2](ResolvedFindingsArchive.md#c2-one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials).
## High findings

### H1 — The Gameplay Ability System gates tools but doesn't run them

The farming component activates the use-tool ability by tag, the ability calls back into the farming component (`UseToolOnTarget`), and the component switches on the hard-coded `EFarmToolAction` enum. So the ability system is a cooldown and a cost wrapper around a switch statement, and the two classes know each other in a circle. The project pays the ability system's complexity without its main benefit. It also breaks the modding goal ([Architecture.md, section 12](../Architecture.md#12-designing-for-mods)): a mod can add a hoe with new numbers, but not a tool that does something new, and [GameDesign.md](../GameDesign.md) already plans one (a tool that cleans radiation).

The gameplay effects are C++ classes because editor scripting couldn't author effect modifiers (decision log, 2026-11-01). That was a reason about the agent's tooling, not about the game: designers and modders can't tune C++ effects.

**Fix.** Each tool data asset names the ability that is its behaviour (`TSubclassOf<UGameplayAbility>`), granted while the tool is in hand. The abilities do the tile work through a small interface on the grid. Holding the key to repeat lives inside the ability (wait for the input release, loop) instead of re-activating from the component's `OnAbilityEnded` handler. Tunable effects become `GE_` data assets. `EFarmToolAction` and the switch go away.

**Native tools and effects resolved (2026-11-07).** Each tool asset names its ability (`UFarmGameplayAbility_Till`, `_Plant`, `_Water`, `_Harvest`, on the shared base `UVestigeGameplayAbility_UseTool`), which the farming component grants while the tool is in hand, with the tool asset as the spec's source object. One press is one activation, and the repeat while the key is held, the cost and the use time live inside the ability. The abilities work the tiles through `UFarmField`'s rule functions, which already were the interface, so no new one was added on the grid. The component never calls an ability, which ends the circle, and `EFarmToolAction` and its switch are gone. Design in [Systems.md, section 9](../Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system). The stamina effects are `GE_` Blueprint assets (`GE_StaminaCost`, `GE_StaminaRefill`, `GE_LateNightDrain`, `GE_Exhausted`), named by the global game data asset `DA_GameData` (`UVestigeGameData`) that the asset manager loads at startup; the C++ effect classes are gone (same section, effects as `GE_` assets).

**Blueprint tools remain deferred.** The [2026-11-07 decision](../DecisionLog.md) leaves the choice of which field rules mods may call to the mod support design. The native ability checks `CanUseOn` before locking the tile and checks it again at impact before calling `UseOn`. The [remaining work](../Roadmap.md#40-structure-from-the-code-review) includes exposing that distinction to Blueprint authors. The [ability guide](../Systems/09-AbilitySystem.md) ties the soft class reference to Blueprint support.

### H2 — `UFarmingComponent` does seven jobs and can plant only one seed

Archived as [resolved finding H2](ResolvedFindingsArchive.md#h2-ufarmingcomponent-does-seven-jobs-and-can-plant-only-one-seed).
### H3 — The save subsystem knows every system by name

Archived as [resolved finding H3](ResolvedFindingsArchive.md#h3-the-save-subsystem-knows-every-system-by-name).
### H4 — Save upgrade code for a game nobody else has played

Archived as [resolved finding H4](ResolvedFindingsArchive.md#h4-save-upgrade-code-for-a-game-nobody-else-has-played).
### H5 — F9 deletes both saves with one key in a shipped build

Archived as [resolved finding H5](ResolvedFindingsArchive.md#h5-f9-deletes-both-saves-with-one-key-in-a-shipped-build).
### H6 — Input is built in C++ with hard-coded keys

Archived as [resolved finding H6](ResolvedFindingsArchive.md#h6-input-is-built-in-c-with-hard-coded-keys).
### H7 — The HUD is raw Slate written in C++

Archived as [resolved finding H7](ResolvedFindingsArchive.md#h7-the-hud-is-raw-slate-written-in-c).
### H8 — Rendering is Unreal's maximum feature set, unmeasured on the target

`Config/DefaultEngine.ini` turns on hardware ray tracing project-wide, Lumen for lighting and reflections, virtual shadow maps, mesh distance fields and Substrate, and the default performance level stays at Maximum. The target is an RTX 2060 at 60 fps, 1080p High ([Architecture.md, section 10](../Architecture.md#budget)). On top of that the sun moves every frame (`AVestigeDayCycle::Tick`), and a moving directional light makes virtual shadow maps redraw their cached shadows every frame, one of the most expensive things to do with them. The first performance baseline is still an open item.

**Fix.** Measure a packaged build of `L_Farm` with a few hundred crop meshes on the hardware closest to the target now, not after the art. Move the sun in small steps (for example every 0.25 degrees) instead of every frame. Turn off `r.RayTracing` unless the Epic tier is a real product goal, because it costs memory and build time even when High doesn't use it. Then decide whether High uses Lumen at all.

**Status: Baseline measured (2026-11-04).** A packaged Development build with a 20 by 20 field of ripe turnips (the console command `BenchmarkField 20 Base.Turnip`) runs at 7.05 ms per frame at 1080p High on an RTX 4070 Ti Super, with the render thread ahead of the GPU; on an RTX 2060 the GPU alone is estimated near 18 ms. The numbers, the method and what they say are in [Architecture.md, section 10](../Architecture.md#measuring). The ray tracing decision is recorded below.

**Status: Sun steps done (2026-11-04).** `AVestigeDayCycle` turns the sun only once the clock has moved it `SunStepDegrees` (0.25 degrees, tuned to 0.05 on 2026-11-05 because larger steps showed as jumps), so virtual shadow maps keep their cached shadows between turns; brightness, colour and exposure still change every frame, because the engine's shadow cache only resets on a change of the light's direction. The shadow depths are measured again in the follow-up baseline item.

**Status: Ray tracing off, Lumen kept at High (2026-11-04).** @DunderGG decided hardware ray tracing isn't needed while the game is being developed: `r.RayTracing` is off for the whole project and Lumen runs in software at every level. The baseline showed ray tracing cost nothing measurable at runtime at High (0 ms, 0.2 MB of geometry), so the gain is in shader compiles, cook time and package size, not frame time. High keeps Lumen, about 0.6 ms of the 6.0 ms GPU frame; the volumetric clouds (1.4 ms) are the next GPU item in [Roadmap.md, 4.0](../Roadmap.md#40-structure-from-the-code-review). Whether Epic gets it back is decided with the final art ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)). Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

**Status: Clouds cheaper below Epic (2026-11-04).** The engine's scalability levels don't touch volumetric clouds, so they cost the same at every level. `Config/DefaultScalability.ini` now caps their samples at High (48 along the view ray and 5 toward the sun, against the engine's 96 and 10), and lower at Medium and Low; Epic is unchanged. In the packaged build, off screen, the cloud pass fell from 0.83 ms to 0.31 ms at High, and screenshots of mornings and evenings show the same clouds with slightly grainier edges. The level's clouds stay volumetric. The windowed baseline measured them at 1.37 ms, so the next windowed run in [Roadmap.md, 4.0](../Roadmap.md#40-structure-from-the-code-review) measures them again. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

**Status: Baseline finished (2026-11-05).** A second set of runs of the same scene, now off screen at 1920x1080 High: the frame is 6.65 ms and waits on the GPU (6.0 ms), not on the render thread as the first reading said. The clouds cost 0.74 ms at High (1.37 before; the off-screen runs had rendered at 1280x720), and the sun's steps cut the shadow depths from 0.92 to 0.68 ms at the real clock speed. The 266 ms stall after the new day didn't come back. Video memory is 2.6 GB, and the budget now sets 4 GB of video memory and 8 GB of memory. Measuring on target-class hardware is still open ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)). Numbers in [Architecture.md, section 10](../Architecture.md#measuring).

## Medium

### M1 — The day cycle is both the clock and the lighting

Archived as [resolved finding M1](ResolvedFindingsArchive.md#m1-the-day-cycle-is-both-the-clock-and-the-lighting).
### M2 — A pawn component ends the world's day

Archived as [resolved finding M2](ResolvedFindingsArchive.md#m2-a-pawn-component-ends-the-worlds-day).
### M3 — The strict linear layer order is the wrong shape

Archived as [resolved finding M3](ResolvedFindingsArchive.md#m3-the-strict-linear-layer-order-is-the-wrong-shape).
### M4 — Gameplay code writes the player's text

Archived as [resolved finding M4](ResolvedFindingsArchive.md#m4-gameplay-code-writes-the-players-text).
### M5 — Every inventory loads and keeps every item definition

Archived as [resolved finding M5](ResolvedFindingsArchive.md#m5-every-inventory-loads-and-keeps-every-item-definition).
### M6 — The template code is load-bearing

Archived as [resolved finding M6](ResolvedFindingsArchive.md#m6-the-template-code-is-load-bearing).
### M7 — Game-time events run on real time

Archived as [resolved finding M7](ResolvedFindingsArchive.md#m7-game-time-events-run-on-real-time).
### M8 — The documents outweigh the code

Archived as [resolved finding M8](ResolvedFindingsArchive.md#m8-the-documents-outweigh-the-code).
## Low

- **L1 — Two class prefixes.** `Vestige` and `Farm` in one module make every new class a judgement call, and have already cost two renames. Use `Vestige` for everything new, and stop renaming existing `Farm` classes. **Resolved (2026-12-20).** @DunderGG approved this for all new C++ types ([section 2.2](../CodingGuidelines.md#22-the-vestige-project-prefix)).
- **L2 — Fields nobody reads.** `UFarmCropData` has `Seasons`, `WaterNeed` and `ContaminationTolerance`, and items have `SellPrice`, all marked "not used yet". Design them with 4.2 and 4.5 instead of guessing their shape now.
  **Status: Resolved (2026-11-22).** `ContaminationTolerance` is removed: a single 0-to-1 value couldn't say "half speed on light soil", so each crop now states how it grows on each contamination level ([Systems/27-Contamination.md](../Systems/27-Contamination.md)). `Seasons` and `SellPrice` are read, and `WaterNeed` went with tile water (2026-11-20).
- **L3 — Home-made ability idioms.** The use-tool ability waits on an `FTimerManager` timer instead of a wait-delay or montage task, to avoid one small task object per use. The saving is negligible, and standard ability tasks are what other Unreal developers and contributors expect to read. **Status: Resolved (2026-11-07)** with H1: the tool abilities wait with `WaitDelay` and `WaitMovementModeChange`, an exception recorded in [CodingGuidelines.md, section 12.3](../CodingGuidelines.md#123-memory-and-allocation).
- **L4 — Synchronous save on the game thread.** Fine at today's size. When saves grow, serialise on the game thread and write with `AsyncSaveGameToSlot`.
- **L5 — No CI.** The 181 tests only run when someone runs them on the maintainer's PC. A script that builds and runs them before each commit is enough for a solo project.
  **Status: Resolved (2026-11-26).** `Tools/Verify-Vestige.ps1` builds `VestigeEditor` and runs the whole suite in one call, and the workflow in `AGENTS.md` runs it before every commit that changes source or tests. No Git hook: it would make every docs commit wait minutes.

## Project rules that are themselves wrong

These are project rules this review would change. Each is a recommendation with its reason; the maintainer decides, and the roadmap items are marked *(decide)*.

1. **Strict performance is aimed at the wrong level.** The rule has produced careful micro work (every tick justified, cached HUD strings, a 5 Hz scan treated as a cost to defend) while the big costs are deferred: an actor per tile, the rendering feature set, a sun that invalidates shadows every frame. A game's performance is mostly decided by structure and content budgets, and found by profiling regularly. Better rule: a frame budget per system, a packaged-build profile at every milestone, and micro rules only for code that runs per tile or per frame.
   **Status: Resolved (2026-12-20).** @DunderGG approved [system budgets and packaged profiling at each milestone](../Architecture.md#budget). [Section 12](../CodingGuidelines.md#12-performance) focuses micro-optimisations on hot paths and retains the safeguards.
2. **"Change structure only when a profile says so"** ([Architecture.md, section 10](../Architecture.md#design-rules)) is right for small optimisations and wrong for structural choices whose cost is known up front, like C2.
3. **"No system code without an approved guide"** ([Systems.md](../Systems.md#how-to-use-this-document)) is waterfall. Games find their design by playing, so a guide written before anything runs guesses at answers a one-day prototype would give. Better: prototype on a branch, play it, then write the guide and the clean version. Keep the approval step for adopting an engine framework (the Gameplay Ability System, Common UI, StateTree, Mass), where a wrong choice is expensive.

   **Status: Resolved (2026-12-20).** @DunderGG approved [isolated, disposable prototypes](../Systems.md#how-to-use-this-document) before the guide. Production code, integration and engine framework adoption require an approved guide and design review.
4. **Save compatibility from the first commit** (H4). Turn it on at the first public build.
5. **Every change updates Architecture.md in the same commit, and every choice gets a decision log entry** (M8). Keep `Architecture.md` to principles and a one-page system map, keep ownership in the class comments (already thorough), and log only decisions that are hard to undo.
6. **Avoiding editor assets because the agent can't make them.** Input in code "so no input assets are needed", a Slate HUD "so it needs no widget assets", C++ gameplay effects because scripting can't author modifiers, `BlueprintType` on fragments so Python can create them. Each made sense for an AI working through scripts, and each goes against normal Unreal practice. Better rule: build what is right for the game; when an asset is needed, the maintainer makes it in the editor or the agent writes exact steps for it.

   **Status: Resolved (2026-12-20).** @DunderGG approved the [editor assets rule](../../AGENTS.md#how-work-is-done). Choose the design the game needs. The responsible agent creates the assets where possible and gives exact instructions for any remaining manual work. Existing implementations are unchanged.
7. **Strict linear layers** (M3) and **two class prefixes** (L1).

   **Resolved (2026-12-20).** Runtime folders declare [direct dependencies](../Architecture.md#14-dependencies). The include test rejects cycles and undeclared dependencies. All new C++ types use the [`Vestige` project prefix](../CodingGuidelines.md#22-the-vestige-project-prefix). Existing `Farm` names stay.

## Positive foundations to keep

- **Rules in plain structs.** `FFarmTileState`, `FVestigeInventory` and `FFarmToolbar` hold the rules apart from actors, so they are tested without a level and survive the C2 change unchanged.
- **Tests.** 181 CQTest methods named for behaviour (`AFullBagLeavesTheCropInTheGround`), with the rules and save round trips covered.
- **Content as data.** Primary data assets with namespaced IDs, ID format checks in `IsDataValid`, a startup duplicate-ID check that reads registry tags without loading, soft references with a `Visuals` bundle, and item fragments.
- **The player's data on the player state.** The inventory and the ability system outlive the pawn, and the pawn hands out the ability system through `IAbilitySystemInterface`.
- **Event-driven code with clean teardown.** Almost nothing ticks, delegates are removed in `EndPlay`, and weak pointers are used where the other side can go first.
- **Interaction.** A Blueprint-implementable interface, a dedicated collision channel and a cheap timed scan, as experienced teams do it.
- **Saving basics.** Two alternating slots and refusing to load or overwrite a newer save; keep them when H4 deletes the rest.
- **Localisation-ready text and profiling scopes.** `FText` with `LOCTEXT` throughout, and `TRACE_CPUPROFILER_EVENT_SCOPE` on the bulk work.

## Recommended correction order

The order of [Roadmap.md, section 4.0](../Roadmap.md#40-structure-from-the-code-review):

1. Quick wins: H5, H4, then the H8 measurement and sun steps.
2. Before 4.2: decide C1, then C1 with M1, C2, H3, and M2 with M6.
3. Before more tools and 4.6: H1, H2, H6, H7, M4, M5, M7.
4. The rule changes (M3, M8 and the rules above) as housekeeping decisions.
5. The low findings when working nearby.

## Review limits

The review read every non-test source file in `Source/Vestige/` (about 7,800 lines), skimmed the tests and the config, and read the relevant parts of the design documents, on `main` at commit `c78fcee` (2026-11-03, "Update the class names in the lore drafts"), which includes the 4.3 late-night rules, the logging split and the section 3 housekeeping. Blueprints, levels and other binary assets were not opened, and nothing was built or run.
