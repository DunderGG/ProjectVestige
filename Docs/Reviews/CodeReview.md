# Code and architecture review

**Reviewed:** 2026-11-04  
**Scope:** A critical review of the game's C++ code and architecture, done as a senior Unreal Engine game developer would review a new team's codebase. It judges the code against Unreal practice first, and against this project's own rules ([Architecture.md](../Architecture.md), [CodingGuidelines.md](../CodingGuidelines.md), [Systems.md](../Systems.md)) second, and says where a project rule is itself the problem. Earlier reviews are in [ArchitectureAudit.md](ArchitectureAudit.md) and [CodingGuidelinesAudit.md](CodingGuidelinesAudit.md).

Every fix is a roadmap item in [Roadmap.md, section 4.0](../Roadmap.md#40-structure-from-the-code-review) (finished ones in [RoadmapArchive.md](../RoadmapArchive.md#40-structure-from-the-code-review)), and the changes to project rules are in [section 3](../Roadmap.md#3-housekeeping). When a finding is fixed, add a "**Status: Resolved (date).**" line under it and tick its roadmap item.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [M3 · The strict linear layer order is the wrong shape](#m3--the-strict-linear-layer-order-is-the-wrong-shape) | ✅ Done | Direct folder dependencies are enforced. Rest cleanup and module extraction remain separate. |
| [L1 · Two class prefixes](#low) | ✅ Done | All new types use `Vestige`. Existing names stay. |
| [Rule 1 · Performance budgets](#project-rules-that-are-themselves-wrong) | ✅ Done | Packaged milestone profiles, system budgets and hot-path optimisation. |
| [Rule 3 · Prototyping before a guide](#project-rules-that-are-themselves-wrong) | ✅ Done | Only isolated, disposable prototypes may precede the guide. |
| [Rule 6 · Editor assets](#project-rules-that-are-themselves-wrong) | ✅ Done | Agents create required assets where possible and document remaining editor steps. |
| [Rule 7 · Layers and class prefixes](#project-rules-that-are-themselves-wrong) | ✅ Done | M3 and [L1](#low) are resolved. |
| [H1 · The Gameplay Ability System gates tools but doesn't run them](#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them) | ⚠️ Partial | Tool abilities and effects were migrated. The Blueprint tools also appear under [Architecture Audit’s extension points](ArchitectureAudit.md#decisions-taken-instead-of-a-change) and wait for [mod support](../Roadmap.md#40-structure-from-the-code-review). |
| [H6 · Input is built in C++ with hard-coded keys](#h6--input-is-built-in-c-with-hard-coded-keys) | ⚠️ Partial | Farming input assets are in place. The template’s movement and look inputs still need migration with [M6](#m6--the-template-code-is-load-bearing). |
| [H8 · Rendering is Unreal's maximum feature set, unmeasured on the target](#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target) | ⚠️ Partial | The baseline and rendering changes landed on the development PC. The [target-hardware run](../Roadmap.md#6-before-a-public-release) is also listed in the [Architecture Audit](ArchitectureAudit.md#finding-status). |
| [M6 · The template code is load-bearing](#m6--the-template-code-is-load-bearing) | ⚠️ Partial | The game mode and controller are replaced. Reparenting the character and removing template input and touch assets remain. [H6](#h6--input-is-built-in-c-with-hard-coded-keys) tracks the input migration. |
| [L4 · Synchronous save on the game thread](#low) | ⏸️ Deferred | Measure large saves and revisit asynchronous writes [when saves grow](../Roadmap.md#40-structure-from-the-code-review). |
| [C1 · All game state lives in the level, but the game needs several maps](#c1--all-game-state-lives-in-the-level-but-the-game-needs-several-maps) | ✅ Done | — |
| [C2 · One actor per tile, each with two meshes and two dynamic materials](#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials) | ✅ Done | The earlier tile-scaling guidance is in [Architecture Audit A-09](ArchitectureAudit.md#a-09--the-scale-example-prescribes-a-structural-rewrite-by-actor-count). |
| [H2 · `UFarmingComponent` does seven jobs and can plant only one seed](#h2--ufarmingcomponent-does-seven-jobs-and-can-plant-only-one-seed) | ✅ Done | This continued the ownership split in [Architecture Audit A-13](ArchitectureAudit.md#a-13--ufarmingcomponent-is-collecting-jobs). |
| [H3 · The save subsystem knows every system by name](#h3--the-save-subsystem-knows-every-system-by-name) | ✅ Done | The earlier save and travel boundary is documented under [Architecture Audit A-02](ArchitectureAudit.md#a-02--world-scoped-save-coordination-has-no-stated-travel-boundary). |
| [H4 · Save upgrade code for a game nobody else has played](#h4--save-upgrade-code-for-a-game-nobody-else-has-played) | ✅ Done | — |
| [H5 · F9 deletes both saves with one key in a shipped build](#h5--f9-deletes-both-saves-with-one-key-in-a-shipped-build) | ✅ Done | — |
| [H7 · The HUD is raw Slate written in C++](#h7--the-hud-is-raw-slate-written-in-c) | ✅ Done | The HUD uses UMG. [Common UI](../Systems/06-UserInterface.md) landed with the dialogue box. |
| [M1 · The day cycle is both the clock and the lighting](#m1--the-day-cycle-is-both-the-clock-and-the-lighting) | ✅ Done | — |
| [M2 · A pawn component ends the world's day](#m2--a-pawn-component-ends-the-worlds-day) | ✅ Done | — |
| [M4 · Gameplay code writes the player's text](#m4--gameplay-code-writes-the-players-text) | ✅ Done | — |
| [M5 · Every inventory loads and keeps every item definition](#m5--every-inventory-loads-and-keeps-every-item-definition) | ✅ Done | — |
| [M7 · Game-time events run on real time](#m7--game-time-events-run-on-real-time) | ✅ Done | — |
| [M8 · The documents outweigh the code](#m8--the-documents-outweigh-the-code) | ✅ Done | Ownership documentation was consolidated. The maintainer kept the existing decision-log scope. |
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

The clock is a placed actor (`AVestigeDayCycle`), the farm is a placed actor that spawns tile actors (`AFarmGrid`), and saving and player messages are world subsystems. Opening another map destroys all of it. The design needs a farm, a robot town, wasteland zones and interiors ([Roadmap.md, section 5](../Roadmap.md#the-robot-town): "Separate maps with loading between them"), crops that keep growing while the player is in town, sprinklers and robots that work the farm overnight, and land health for each map computed from its tiles. None of that can work while the farm only exists when its level is loaded. The planned fix in [Architecture.md, section 18](../Architecture.md#18-expected-changes) (move only the active save slot to a game-instance subsystem) is not enough.

**Fix.** Decide the world structure now, as a decision log entry. Recommended: keep the simulation outside the level. A `UGameInstanceSubsystem` owns the clock and each map's farm data (an array of tile states per map) and advances them whether or not the map is loaded. Levels become views: `AFarmGrid` reads the farm data and draws it. This works with separate maps and with a single streamed world, so it doesn't lock in the level layout.

**Status: World structure decided (2026-11-04).** @DunderGG chose separate maps opened with `OpenLevel`. The clock and each map's farm data go into game-instance subsystems, the player's data crosses a map change as an in-memory snapshot built with the save registry (H3), and interiors are part of their outdoor map. Moving the clock and the farm data is the next item in [Roadmap.md, 4.0](../Roadmap.md#40-structure-from-the-code-review). Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

**Status: Clock and farm data moved (2026-11-04).** `UVestigeClockSubsystem` holds the day and the clock and ticks with whichever game world is open, with its speed and hours in `UVestigeClockSettings`. `UFarmFieldSubsystem` holds one `UFarmField` per field ID and grows every field on each new day, loaded or not. `AFarmGrid` and its tile actors are views of their field, and `AVestigeDayCycle` keeps only the lighting (the rest of M1 is its own item). The save holds one entry per field. Loading still happens each time a world begins play, which H3 moves to the game instance before any travel. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### C2 — One actor per tile, each with two meshes and two dynamic materials

`AFarmGrid` spawns a full `AFarmTile` actor for every tile, grass included. Each has a root, two `UStaticMeshComponent`s and two `UMaterialInstanceDynamic`s created in `BeginPlay`, even when real art meshes are used. The 8 x 8 test field is 64 actors, 128 mesh components and 128 unique materials. A real farm ("the biggest map", [GameDesign.md](../GameDesign.md)) is thousands of tiles. Unique dynamic materials also stop Unreal from merging those draws.

[Architecture.md, section 10](../Architecture.md#design-rules) says to change this only when a profile says so. That rule is wrong here: the cost is known in advance, C1 needs tile state as data anyway, and 4.2 (water and radiation on every tile) and 4.5 (placing objects on the grid) are about to build on whatever representation exists. A profile of an 8 x 8 field will always say tiles are fine.

**Fix.** The grid (or the C1 subsystem) owns a `TArray<FFarmTileState>`. Tiles are drawn with one instanced static mesh component per mesh (soil states, crop growth stages), and colour or wetness goes into per-instance custom data instead of dynamic materials. Actors are spawned only for things that need to be actors, such as a placed sprinkler. `FFarmTileState` already keeps the rules apart from the visuals, so the rules and their tests survive unchanged.

**Status: Measured (2026-11-05).** In the packaged build, 400 tile actors with a crop each cost the GPU about 0.4 ms more than 64 and the render thread nothing measurable; the first baseline's slow render thread was waiting for the GPU's occlusion results. As this finding predicted, a field this small doesn't show what thousands of tiles cost, so the fix stands on the reasons above. Numbers in [Architecture.md, section 10](../Architecture.md#measuring).

**Status: Resolved (2026-11-05).** Tiles are data drawn with instances: `UFarmFieldMeshesComponent` on the grid has one instanced static mesh component per mesh and material and puts the placeholder colour in per-instance custom data, with no actor, component or dynamic material per tile. Watered soil stays a separate instance set until 4.2 makes water an amount. Guide in [Systems.md, section 22](../Systems.md#22-farm-fields-and-tiles), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log). On a 60 by 60 field of ripe turnips the frame is unchanged (Nanite already drew the actors together), building the field takes 23 to 33 ms of game thread instead of 237 to 270, and the new day 13 ms instead of 11 ([Architecture.md, section 10](../Architecture.md#measuring)).

## High findings

### H1 — The Gameplay Ability System gates tools but doesn't run them

The farming component activates the use-tool ability by tag, the ability calls back into the farming component (`UseToolOnTarget`), and the component switches on the hard-coded `EFarmToolAction` enum. So the ability system is a cooldown and a cost wrapper around a switch statement, and the two classes know each other in a circle. The project pays the ability system's complexity without its main benefit. It also breaks the modding goal ([Architecture.md, section 12](../Architecture.md#12-designing-for-mods)): a mod can add a hoe with new numbers, but not a tool that does something new, and [GameDesign.md](../GameDesign.md) already plans one (a tool that cleans radiation).

The gameplay effects are C++ classes because editor scripting couldn't author effect modifiers (decision log, 2026-11-01). That was a reason about the agent's tooling, not about the game: designers and modders can't tune C++ effects.

**Fix.** Each tool data asset names the ability that is its behaviour (`TSubclassOf<UGameplayAbility>`), granted while the tool is in hand. The abilities do the tile work through a small interface on the grid. Holding the key to repeat lives inside the ability (wait for the input release, loop) instead of re-activating from the component's `OnAbilityEnded` handler. Tunable effects become `GE_` data assets. `EFarmToolAction` and the switch go away.

**Native tools and effects resolved (2026-11-07).** Each tool asset names its ability (`UFarmGameplayAbility_Till`, `_Plant`, `_Water`, `_Harvest`, on the shared base `UVestigeGameplayAbility_UseTool`), which the farming component grants while the tool is in hand, with the tool asset as the spec's source object. One press is one activation, and the repeat while the key is held, the cost and the use time live inside the ability. The abilities work the tiles through `UFarmField`'s rule functions, which already were the interface, so no new one was added on the grid. The component never calls an ability, which ends the circle, and `EFarmToolAction` and its switch are gone. Design in [Systems.md, section 9](../Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system). The stamina effects are `GE_` Blueprint assets (`GE_StaminaCost`, `GE_StaminaRefill`, `GE_LateNightDrain`, `GE_Exhausted`), named by the global game data asset `DA_GameData` (`UVestigeGameData`) that the asset manager loads at startup; the C++ effect classes are gone (same section, effects as `GE_` assets).

**Blueprint tools remain deferred.** The [2026-11-07 decision](../DecisionLog.md) leaves the choice of which field rules mods may call to the mod support design. The native ability checks `CanUseOn` before locking the tile and checks it again at impact before calling `UseOn`. The [remaining work](../Roadmap.md#40-structure-from-the-code-review) includes exposing that distinction to Blueprint authors. The [ability guide](../Systems/09-AbilitySystem.md) ties the soft class reference to Blueprint support.

### H2 — `UFarmingComponent` does seven jobs and can plant only one seed

In about 450 lines it owns the toolbar, the seed choice, tile targeting, the tool rules, hold-to-repeat, inventory transactions, player messages and the Blueprint events. It plants whatever its one `SeedItemId` names, so the three or four crops of 4.2 can't all be planted.

**Fix.** Split it: a targeting component (the aim and the target tile, which the highlight already listens to), the toolbar folded into the inventory hotbar (already planned in 4.6), and tool behaviour moved into abilities (H1). Planting reads the seed from the item in hand.

**Status: Resolved (2026-11-07).** UFarmTargetingComponent holds the aim and the target tile, which the highlight and the tool abilities follow. The hotbar is the inventory's first nine slots (HotbarSlotCount): one is selected, its item is in hand, and the selection is saved with the bag (Base.Inventory version 2; Base.Farming and FFarmToolbar are gone). Tools are items with a UVestigeToolFragment naming a tool asset, and an empty hand or an item without one uses the hand tool. The plant ability plants the seed item in hand, growing the crop its seed fragment names, and takes the seed from that slot, so any number of seeds can be planted. UFarmingComponent keeps the tool of the item in hand and its ability, the use key and the extension points. Design in [Systems.md, section 8](../Systems.md#8-inventory-and-items) (the hotbar); showing the hotbar as a row of slots waits for the UMG HUD (H7).

### H3 — The save subsystem knows every system by name

`UVestigeSaveSubsystem` finds the farming component, the inventory, the ability system, the rest component, the grid and the day cycle one by one, and `UVestigeSaveGame` has one field per system plus one global version number. Every new system means editing both, raising the version and adding an upgrade step, and a mod can't save anything. Loading also runs after every actor's `BeginPlay`, so the inventory first adds its starting items and then has them replaced.

**Fix.** A save registry. Each saveable owner implements a small interface: a stable key, writing its struct and reading its struct. The save holds a map from key to that owner's data (an `FInstancedStruct` or bytes) with a version per key, and keeps keys it doesn't recognise, so mod data survives. The save is read into a game-instance subsystem before the world starts (C1), and owners pull their part when they initialise. This also removes the reason `Save/` has to sit above every other layer (M3).

**Status: Resolved (2026-11-06).** `UVestigeSaveRegistry`, a game-instance subsystem in `Core/`, holds one record per key; the clock, the fields, the inventory, the stamina, the rest and the tool in hand implement `IVestigeSaveable`, each with its own key and version, and read their part when they register, so the inventory no longer adds its starting items before a save replaces them. Records keep their struct as bytes, so a part nobody reads (a mod's) is written back unchanged. `UVestigeSaveSubsystem` moved to the game instance, reads the file once per game and names no owner; `Save/` now only needs `Time/` for the clock's new day. The player's data crosses a map change through the registry, taken as the old map starts tearing down, with a test. Design and rules in [Systems.md, section 1](../Systems.md#1-saving-and-loading), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### H4 — Save upgrade code for a game nobody else has played

There are five save versions, an upgrade chain, byte-for-byte backups, legacy fields kept on the save class and an empty `UFarmSaveGame` subclass, all so the maintainer's development saves keep loading. That is code to maintain and test for zero players. Compatibility matters from the first public build, not before.

**Fix.** Delete the upgrades, the legacy fields, `EFarmTool` and `UFarmSaveGame`, restart at version 1, and delete the development saves. Turn compatibility on at the first public build ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)). Keep the two alternating slots and the refusal to load or overwrite a save from a newer build; those are right.

**Status: Resolved (2026-11-04).** The upgrades and their backups, the version 0 fields, `EFarmTool`, the version 1 counts, `UFarmSaveGame` and the `[CoreRedirects]` only old saves needed are deleted, and `CurrentVersion` is 1. A save of an older version is refused like a corrupt file and left untouched. Deleting the development saves is a manual step in [PlayTest.md](../PlayTest.md#2-pending-checks).

### H5 — F9 deletes both saves with one key in a shipped build

F9 (new game: delete both slots and reopen the map) and N (skip the day) are in the normal mapping context with no Shipping guard. A playtester who presses F9 loses everything with no confirmation, and F9 already clashes with the editor's screenshot key ([Roadmap.md, Open problems](../Roadmap.md#open-problems)). Moving them to a cheat manager is planned for section 6, which is too late for a key that destroys data.

**Fix.** Now: a `UVestigeCheatManager` with exec functions, compiled out of Shipping and reached from the console. A real "New game" comes with the main menu, behind a confirmation.

**Status: Resolved (2026-11-04).** F9 and N are no longer bound. `UVestigeCheatManager` has the console commands `NewGame` and `SkipDay`, the template player controller sets it as its cheat class outside Shipping, and the engine never creates a cheat manager in Shipping. The New game in the main menu stays with [Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release).

### H6 — Input is built in C++ with hard-coded keys

`AVestigePlayerCharacter::CreateInput` makes the input actions and the mapping context in code, with E, F, N, F9 and 1 to 9 fixed, "so no input assets are needed yet". That blocks key rebinding (Enhanced Input's user settings are built around assets), gamepad and handheld mappings, and accessibility. In Unreal, input assets are the normal way and take minutes to make in the editor.

**Fix.** `IA_` and `IMC_` assets, with a small input config data asset that maps each action to a gameplay tag (the pattern of Epic's Lyra sample), so code binds by tag. Roadmap 4.6 says "decide when": decide now, before more keys arrive.

**Status: Resolved (2026-11-07).** The farming actions are `IA_` assets with `IMC_Farming` in `Content/Vestige/Input`, and `DA_InputConfig_Player` (`UVestigeInputConfig`) names the action for each native `Vestige.Input.*` tag; the character binds by tag and adds the body's contexts (the template's two and `IMC_Farming`) while possessed, instead of the player controller. Every function has a gamepad key, the hotbar steps with the mouse wheel and the shoulders, and every action has player-mappable key settings named after its tag, ready for rebinding with the settings menu. Approved by a reviewer agent after three rounds ([Systems.md, section 5](../Systems.md#5-input), [Architecture.md, decision log](../Architecture.md#16-decision-log)).

### H7 — The HUD is raw Slate written in C++

Slate is the engine's own UI layer; game HUDs are normally UMG widgets, with Common UI for menus and gamepad navigation. Raw Slate means every layout or colour change is a recompile, nobody can lay out the UI in the editor, and mods can't touch it. The event-driven texts in `AVestigeHUD` are good and can stay as the data side.

**Fix.** Before the 4.6 hotbar, move the HUD to UMG with a C++ base class or a view model (the MVVM plugin, which [Systems.md, section 6](../Systems.md#6-user-interface) already names), and adopt Common UI with the first menu.

**Status: HUD resolved (2026-11-08); Common UI waits for the first menu.** The HUD is UMG: `WBP_Hud` on the C++ base `UVestigeHudWidget`, with each feedback message in a reused `WBP_HudMessage` (`UVestigeHudMessageWidget`); `AVestigeHUD` stays the data side and pushes its event-built texts, and `BP_HUD` and `BP_GameMode` name the widget. The widgets fire Blueprint events after each change so a Blueprint can restyle without C++. No MVVM plugin: the HUD has six fields. Design in [Systems.md, section 6](../Systems.md#6-user-interface).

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

`AVestigeDayCycle` owns the game's time (state) and moves the sun, sky light and exposure (presentation): the same mix of jobs that was caught when lighting sat on `AFarmGrid`. It is also found or spawned on demand by a static `Get`, a service locator on a placed actor.

**Fix.** The clock moves to the C1 subsystem; a separate sky actor in each level listens to it and owns the lights.

**Status: Resolved (2026-11-05).** The clock moved with C1 (2026-11-04), and the static `Get` went with it. The actor that is left is renamed `AVestigeSkyLighting` for its job, with a class redirect for `L_Farm`, and the hours of sunrise and sunset moved to the clock's settings, so every map's sky follows the same day. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### M2 — A pawn component ends the world's day

`UVestigeRestComponent`, on the player's pawn, handles `OnDayEndReached` and calls `StartNextDay`. If there is no pawn at 06:00 (a cutscene, a knock-out respawn, a menu, later co-op), the clock stops and the day never ends. It also sits in `Farming/`, though it has nothing to do with farming (M3).

**Fix.** The day transition is a world rule, so the game mode (or the clock subsystem) owns it. The rest component asks for sleep and applies the stamina effects.

**Status: Resolved (2026-11-06).** The clock says when a day has ended (`OnDayEnded`, at 06:00 or early through `EndDay`) and keeps how it ended; `AVestigeGameMode` starts the next day, with or without a pawn (test `Vestige.GameMode.TheNextDayStartsAtTheDayEndWithoutAPlayer`). The rest component goes to bed through `EndDay` and wakes the player on `OnNewDay`. The rest component then moved to the player state, so a night without a pawn still refills stamina and sets exhaustion (test `Vestige.Rest.ANightWithoutABodyStillRefillsStaminaAndSetsExhaustion`). Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### M3 — The strict linear layer order is the wrong shape

Ten folders in one fixed order ([Architecture.md, section 14](../Architecture.md#14-dependencies)) mean every folder may use everything below it and nothing above it. That forces odd placements: rest in `Farming/` because it needs `Time/`, interaction below content, and saving above everything, which is why it has to know every system (H3). Real dependencies form a tree, not a line. The source-reading test `Vestige.Architecture.IncludeDirection` is clever, but it rebuilds, weakly, what Unreal modules give for free, and it only checks includes.

**Fix.** Let each feature folder depend on `Core/` plus the features it declares, and when a boundary has settled, make it a real module (a `VestigeCore` runtime module is the obvious first one).

**Status: Resolved (2026-12-20).** @DunderGG approved the [direct dependency rules](../Architecture.md#14-dependencies). `Vestige.Architecture.IncludeDirection` checks declarations for cycles and source files for undeclared includes. The modules and gameplay classes stay in place.

#### M3 follow-up (2026-12-20)

**Recommendation.** Keep one runtime module. Replace the ordering rule with a list of direct dependencies for each folder. We can do that without moving any gameplay classes.

**What the source shows.** At `f7f18c8`, the [include test](../../Source/Vestige/Tests/VestigeArchitectureTests.cpp) orders 13 runtime folders. That permits 78 directed pairs of folders (13 × 12 ÷ 2). Counting each distinct pair once across direct quoted includes in `.h` and `.cpp` files, excluding `Tests/` and `Template/`, gives 56. The other 22 are permissions the code doesn't use. For example, the test would accept an inventory rule that reached into the clock or a save routine that included farming code.

| Folder | Direct includes from other runtime folders, omitting `Core/` |
|---|---|
| Interaction | AbilitySystem |
| Content | AbilitySystem |
| Time | Content |
| Inventory | AbilitySystem, Content |
| Farming | AbilitySystem, Content, Interaction, Inventory, Time |
| Save | AbilitySystem, Content, Time |
| Audio | Characters, Content, Time |

Time and Inventory both use Content. Neither needs the other. Farming uses both. That makes a **directed acyclic graph** a better fit than a tree. The line prevents cycles, but whichever sibling comes later gets permission to use the other.

Two examples from the original finding deserve a second look.

- **Saving.** The registry in `Core/` already addressed H3. Owners register their own data. [The save subsystem](../../Source/Vestige/Save/VestigeSaveSubsystem.cpp) includes gameplay tags, the calendar and the clock alongside Core services. Leave that design in place.
- **Resting.** The current order could already accommodate a separate `Rest/` folder. The bed, rest component and rest save data depend on no other farming header except `FarmLog.h`. Consider moving them together and sorting out the log category in a separate cleanup.

**Proposed implementation, in order**

1. Review the observed pairs as a starting list. Allow a folder to use itself and `Core/` by default. Require an explicit entry for each other direct dependency. For example, Farming using Inventory and Inventory using Content would give Farming no automatic permission to include Content.
2. Update `Vestige.Architecture.IncludeDirection` to reject undeclared includes, unknown folders and cycles in the declarations, even before an include uses the cycle. Test a shared dependency, a forbidden sibling include and an indirect cycle. Keep the header path, test and editor checks. Spell out the template exception instead of computing it from position. Keep gameplay independent of presentation. An include scan still misses forward declarations and runtime calls, so review those separately.
3. With approval, update [Architecture §14](../Architecture.md#14-dependencies), [Coding Guidelines §14.1](../CodingGuidelines.md#141-source), the agent rules and the decision log alongside the test. Leave other folder moves for cases where ownership is unclear.

**When to reconsider modules.** Follow the [2026-10-30 decision](../DecisionLog.md). Revisit `VestigeCore` when a stable boundary has a concrete use, such as a mod API, reuse or a measured build bottleneck. A module gives build-time enforcement but needs public and private headers, exports and build dependencies. Moving reflected types changes their `/Script/` paths and can require redirects and asset and save compatibility tests. Review which services belong in that API before moving the whole folder.

### M4 — Gameplay code writes the player's text

The farming component posts "Tilled the soil." and "Watered." on every successful use, the stamina attribute set posts the out-of-stamina message, and saving posts "Game saved." every morning. Holding E fills the five message boxes in a few seconds.

**Fix.** Gameplay reports results and failure reasons (a gameplay tag or an enum); presentation turns them into text, sound or effects. Successes get a sound and an animation, not a sentence.

**Status: done (2026-11-08).** Gameplay reports a `Vestige.Feedback.*` tag with named values through `UVestigeFeedbackSubsystem::Report`, and the HUD shows the text `DA_FeedbackResponses` (`UVestigeFeedbackResponses`, on `BP_HUD`) gives it. Tool abilities give their reason from `CanUseOn`, reported on the press only; a use that worked reports nothing, the morning save shows "Game Saved!", a text @DunderGG set in the asset, and the missing grid is a log warning only ([Systems.md, section 15](../Systems.md#15-visual-effects-and-feedback)). Sounds and animations for successes wait for audio and tool animations, through gameplay cues.

### M5 — Every inventory loads and keeps every item definition

`UVestigeInventoryComponent::LoadItems` loads all items synchronously and keeps its own map. Chests, the shipping bin and robot inventories would each do it again, and once items have icons, every icon loads at start.

**Fix.** One content catalogue, loaded once (in `UVestigeAssetManager` or a game-instance subsystem), with icons in their own bundle, loaded when a UI needs them.

**Status: Resolved (2026-11-08).** `UVestigeContentCatalog`, a game-instance subsystem in `Content/`, loads every content definition (crops, tools, items: every primary asset type with a `UVestigeContentData` base class) with its `Visuals` bundle once per game, before the first map, through a preload handle it owns and releases when the game ends. The inventory, the farming component, the plant ability, the field subsystem and `BenchmarkField` find content there and load nothing, so a chest or the shipping bin will share the same definitions; `LoadWithVisuals` is gone. Icons go in an `Icons` bundle the catalogue never loads; the icon property and its loading come with the hotbar row, which is their first reader (L2). Design in [Systems.md, section 2](../Systems.md#2-content-and-the-asset-manager), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### M6 — The template code is load-bearing

`AVestigeGameMode` (which sets the HUD and the player state) and `AVestigeCharacter` (the player's base class, with Epic's camera, style and mobile touch controls) live in `Template/` under Epic's licence terms. M2 needs a game mode of our own anyway.

**Fix.** Our own game mode and player controller in a `Game/` folder now; reparent the character to `ACharacter` when the template animations are replaced.

**Status: Game mode and player controller done (2026-11-06).** `AVestigeGameMode` and `AVestigePlayerController` are ours, in `Game/`, with new Blueprints `BP_GameMode` and `BP_PlayerController`; the template's game mode and controller code, their Blueprints and `Content/ThirdPerson/` are deleted, and the touch controls are gone. `AVestigeCharacter` stays in `Template/` until the template animations are replaced.

### M7 — Game-time events run on real time

[Systems.md, section 4](../Systems.md#4-time-days-and-seasons) says timers must not drive game-time events, but the late-night drain is a periodic effect whose amount is converted from `RealSecondsPerGameHour` when it starts. A time skip, a clock speed change or a pause that doesn't pause the world makes it drift.

**Fix.** Drain on the clock's own minute or hour events.

**Status: Resolved (2026-11-11).** The clock broadcasts `OnMinuteStarted` for every whole game minute, and the rest component applies `GE_LateNightDrain`, now an instant effect, on each minute after midnight with a minute's share of the drain per game hour. Skips drain as if the time had passed, a stopped clock drains nothing, and the drain keeps no state. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

### M8 — The documents outweigh the code

`Docs/` is about 508 KB against about 273 KB of source (7,800 lines). [Architecture.md](../Architecture.md) alone is 119 KB; its ownership table restates the class comments, and its decision log records tweaks such as Details panel category names and a Visual Studio plugin flag. From 24 October to this review, 41 commits touched `Docs/` and 15 touched `Source/`. Every change can update five documents, which slows work and invites drift. See rule 5 below.

**Status: Resolved (2026-11-12).** @DunderGG chose one ownership list, section 13 of [Architecture.md](../Architecture.md) as a one-page system map with the detail in the class comments and the guides, and decision log entries of about 100 words with the same scope, so he can still overrule any agent's choice. The documents the agents read were restructured at the same time: one file per system guide, passed play-test checks archived, replaced decisions marked where they stand ([Roadmap.md, section 3](../Roadmap.md#3-housekeeping)).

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
