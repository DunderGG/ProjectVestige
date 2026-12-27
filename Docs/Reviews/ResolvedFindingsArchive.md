# Resolved review findings archive

Resolved findings moved from their source reviews. Each source review keeps its status row and a pointer here.

## Docs/Reviews/ArchitectureAudit.md

### A-01 Unreal world lifetime is described as level lifetime

**Severity: High**

**Status: Resolved (2026-10-28).** Sections 2 and 3 now use world lifetimes throughout, explain the difference between streaming a sublevel, opening a map and seamless travel, describe the game mode as authoritative and server-only in multiplayer, and state the current assumption: one map, no streaming, `OpenLevel` only for a new game.

Sections 2 and 3 repeatedly describe framework objects and `UWorldSubsystem` as lasting “one level,” then say level loads destroy the world. Unreal's lifecycle boundary is generally the `UWorld`, not an individual streamed level. Streaming a level does not, by itself, imply that the world and its subsystems are recreated; map travel and seamless travel have different lifecycle behavior. `AGameModeBase` is also authoritative game-mode state, not a client-visible world service.

**Why it matters:** A reader could attach state to the wrong lifetime, incorrectly assume a subsystem will be recreated, or lose state during travel. This becomes especially risky once the game uses streamed levels, transitions, or separate menus.

**Recommended change:** Use “world” consistently for world-scoped actors and subsystems. Distinguish streamed-level changes from world/map travel, and state which travel mode the project currently assumes. Keep the existing warning that world `BeginPlay` ordering is not guaranteed.


### A-02 World-scoped save coordination has no stated travel boundary

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 6 and the ownership table state the current scope (one world, one save slot, a new game deletes the slot and reopens the map) and the split to make before save slots, menus or travel: slot choice in a game-instance subsystem, the world snapshot in the world subsystem. Logged as a decision and an expected change.

**Section 13** assigns saving and loading to `UFarmSaveSubsystem`, a `UWorldSubsystem`. Section 16 explicitly includes deleting the save as part of “delete save, reload level”; the concern is not that the document claims reloading alone deletes persistent data. Rather, the document does not say whether this world-scoped service is only responsible for the current world's snapshot or also owns active-slot/profile selection, nor what happens if a save/load is in progress during world travel.

**Why it matters:** The current single-map prototype can reasonably keep this service world-scoped. If the game later adds map travel, menus or multiple slots, however, it will need an explicit boundary between world snapshot work and state that must survive world replacement.

**Recommended change:** State the current assumption (one world and one active save slot) and that “New Game” explicitly deletes or selects a different slot before loading. Before adding travel or multiple slots, separate world-scoped snapshot collection/application from persistent slot/profile ownership; put only the latter in a game-instance-lifetime owner if it must survive world replacement.


### A-03 Save recovery rules risk hiding or overwriting user data

**Severity: High**

**Status: Resolved (2026-10-28).** Section 6 defines the outcome for an empty slot, a current, migratable, corrupt or newer save, and unknown content; an unreadable save is never overwritten without the player starting a new game; a failed write keeps the last good save; the mid-day loss window and synchronous saving are stated as accepted. Save tests are listed. The current code's overwrite of an unreadable save is recorded as a known gap and a roadmap item.

Section 6 says an old save should migrate “or fall back to a clean start with a message.” It does not distinguish a missing save, a corrupt save, an unsupported newer save, or a failed migration. It also does not say whether a fallback may later overwrite the original file. “Save at clear points” describes when the game saves, not what happens when the write fails or the game exits before the next day boundary.

**Why it matters:** Treating an unreadable or newer save as a clean start can turn a recoverable compatibility problem into permanent data loss. Saving only at day boundaries also means all progress since the previous boundary can be lost; that may be an intentional prototype trade-off, but it should be explicit.

**Recommended change:** Define observable outcomes for missing, valid, migratable, corrupt and newer-version saves. Preserve the original on failed load/migration, report errors, and do not overwrite it with a clean-start save without an explicit reset decision. Document the accepted loss window and whether saves are synchronous or asynchronous. Add round-trip, migration, failure and unknown-content tests to the save plan.


### A-04 “Stable ID” has no rename or collision policy

**Severity: Medium**

**Status: Resolved (2026-10-28).** Sections 5 and 12 define one canonical persisted ID (a typed-in `ContentId`, `<Namespace>.<Name>`, that also builds the `FPrimaryAssetId`), its format and validation, a no-rename rule with redirects, duplicate and unknown ID handling, and the tests needed. Logged as a decision.

Sections 5 and 12 call `FPrimaryAssetId`, `FName` and gameplay tags stable identifiers and prescribe namespaced content IDs. These types are useful identifiers, but the document does not define which representation is canonical or how IDs survive asset renames, package changes, duplicate mod IDs, removed mods or conflicting content. An asset-derived ID is not automatically an immutable save identifier.

**Why it matters:** Saves and mod content may become unresolvable after a rename or package reorganization. A collision can make the same saved ID resolve differently depending on what content is loaded.

**Recommended change:** Pick one canonical persisted ID format and define its namespace and validation rules. Treat IDs separately from asset paths and display names. Document how renames are migrated or redirected, how duplicate IDs fail, and how unknown IDs are reported/skipped. Add tests for rename migration and duplicate/unknown IDs before relying on IDs in player saves.


### A-05 Mod-friendly architecture is described too close to guaranteed mod support

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 12 now states "mod-oriented design, not mod support", explains that Unreal doesn't load plugins into packaged games on its own and that Game Features need deliberate activation, and adds a readiness checklist (discovery, scanning, activation, load order and ID conflicts, versions, saves without the mod, trust and consent, a documented API).

Section 12 calls content and Blueprint mods what the project supports, while also deferring loading mod plugins from a packaged build, load order, conflict handling and a mod kit. Asset Manager discovery and primary asset types are useful building blocks, but do not on their own make third-party plugin content discoverable, cooked, loadable or safe to activate. Game Feature plugins also require deliberate runtime activation and lifecycle design; they are not a general-purpose mod loader that works automatically.

**Why it matters:** Contributors may build against an implied mod API or promise compatibility before packaging, discovery, activation, dependency and save-compatibility behavior exists. Blueprint mods also execute trusted game logic, as the document correctly notes, so extension surfaces need an explicit trust boundary.

**Recommended change:** Describe the current status as **mod-oriented design, not supported mod loading**. Keep the data-driven rules as goals, and add a readiness checklist before claiming support: packaged plugin discovery/cooking, Asset Manager scan configuration, activation/deactivation, load order and ID conflicts, version compatibility, save behavior when a mod is absent, and user trust/consent.


### A-06 The day-finished event is not a general completion barrier

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 15 states the synchronous-completion contract for `OnNewDay` listeners and the explicit completion barrier that replaces `OnNewDayFinished` if asynchronous day work is ever needed. Logged as a decision.

Section 15 says `OnNewDayFinished` ensures saving runs after every system has reacted, regardless of subscription order. That is true only for work completed synchronously by listeners during the preceding `OnNewDay` broadcast. A listener that starts a timer, latent action, async task or deferred spawn has not necessarily finished when that broadcast returns. The document does not define whether day listeners are required to complete synchronously.

**Why it matters:** If day advancement gains asynchronous work, the save can capture a partially advanced world while still appearing to honor the documented event order.

**Recommended change:** State the synchronous-completion contract explicitly if it is intentional. If any system must complete asynchronously, replace the second broadcast as a presumed barrier with an explicit completion coordinator/countdown or another mechanism that only signals completion after all required work reports done. Test the save snapshot against that contract.


### A-07 The auto-spawn recommendation needs world and uniqueness constraints

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 2 limits find-or-spawn to required placed actors and sets rules: world-scoped and game-thread only, spawning only in running game worlds, `Get` as the only creator, warnings when it spawns or finds duplicates, and subsystems for services. The current `AFarmDayCycle::Get` is recorded as a known gap and a roadmap item.

Sections 2 and 3 recommend that a required placed actor find-or-spawn itself through a static `Get(World)` call. This can be a practical choice for `AFarmDayCycle`, which controls world actors and lighting, but the guidance does not specify when spawning is allowed, how duplicate instances are prevented, or how editor/preview worlds and teardown are handled.

**Why it matters:** A convenience lookup can silently turn a missing level dependency into an implicit runtime side effect. With streaming, editor previews or future multiple-world contexts, “find-or-spawn” can produce surprising ownership or duplicate actors if its world scope is not explicit.

**Recommended change:** Keep `Get` explicitly world-scoped and game-thread-only; reject invalid, editor-preview or tearing-down worlds as appropriate. Define one creation authority and a uniqueness rule. For required actors, also provide validation or a clear failure path so a bad level setup is not silently masked. Do not generalize this pattern to services that belong in a subsystem.


### A-08 The CQTest decision is ahead of the project setup

**Severity: Medium**

**Status: Resolved (2026-10-28).** The decision log entry now reads "Adopt CQTest for game-rule tests; setup is pending" and points to the roadmap. The roadmap's save tests now include the tile save and restore ownership boundary.

Section 16 says “Tests use CQTest,” but the [Roadmap.md](../Roadmap.md) Tests checklist still has “Set up CQTest in the project” unchecked. The [CodingGuidelines.md](../CodingGuidelines.md) describes setup as work to do with the first test. This is a documentation-state mismatch, not a criticism of choosing CQTest.

**Why it matters:** The architecture decision log reads like a current implementation fact, while the roadmap says the framework is not yet installed/configured. Contributors may assume tests can be added and run now.

**Recommended change:** Rephrase the decision as “Adopt CQTest for game-rule tests; setup is pending,” then update the roadmap when the module/plugin dependency is actually configured and the first test runs. Include a test that exercises the key ownership boundary, such as tile state save/restore, not only isolated transitions.


### A-09 The scale example prescribes a structural rewrite by actor count

**Severity: Low**

**Status: Resolved (2026-10-28).** Section 10 now keeps one actor per tile until profiling shows a cost, and presents grid-owned state arrays, instanced meshes and merged collision as options to weigh against the measured bottleneck, not a step triggered by tile count.

Section 10 contrasts an 8×8 field of tile actors with “fields of thousands” represented by an array of structs and instanced static meshes. The section also correctly says to measure before optimizing, but the specific threshold suggests actor count alone decides when to switch. Rendering, collision, ticking, component count, interaction frequency and target hardware all affect the trade-off; instanced meshes replace rendering representation, not automatically tile behavior or collision.

**Why it matters:** A premature rewrite could make tile rules and interaction harder to maintain without fixing the actual bottleneck.

**Recommended change:** Keep the current actor design until profiling demonstrates a bottleneck. Present data-oriented storage and instancing as options to evaluate against measured CPU, memory, collision and rendering costs, not as a threshold-based next step.


### A-10 The tile highlight is debug drawing in the farming component

**Severity: High**

**Status: Resolved (2026-10-29), 51819b4.** `UFarmingComponent` follows its owner's `TransformUpdated` and broadcasts `OnTargetTileChanged`; a new `UFarmTargetHighlightComponent` frames the tile with an instanced mesh that ships. The component no longer ticks.

The roadmap lists "Highlight on the tile the player is facing" as done. It is drawn by `UFarmingComponent::TickComponent`, which calls `DrawDebugBox` around the target tile every frame. Unreal compiles debug drawing out of shipping builds (`ENABLE_DRAW_DEBUG` is off there), so the highlight silently disappears from a packaged game. It also puts presentation in a game-rules component, against [section 7](../Architecture.md#7-presentation-ui-audio-and-effects), and it is the reason the component ticks at all.

**Why it matters:** A finished feature will be missing from the first shipping build, with no error to point at it. Leaving it where it is also invites the next cosmetic (a tool preview, a "can't do that" flash) into the same tick.

**Recommended change:** Keep target finding in `UFarmingComponent`, which owns targeting: it exposes the target tile and broadcasts a change event (for example `OnTargetTileChanged`) when the tile in front of the farmer changes. A new cosmetic component on the farmer (for example `UFarmTargetHighlightComponent`) listens and shows a real highlight, such as a decal or an outline mesh, that ships. Checking the target on a short timer or when the farmer moves is enough; it doesn't need every frame. Add the new component to the ownership table.


### A-11 Bedtime is polled every frame, and passing out depends on the grid

**Severity: Medium**

**Status: Resolved (2026-10-29), 758f81c and 9d77ee1.** `AFarmDayCycle::OnDayEndReached` fires once when the clock stops, and the day cycle stops ticking until the next day. Starting a day no longer needs a grid. Sleep and passing out moved to `UFarmRestComponent`.

`UFarmingComponent::TickComponent` asks `AFarmDayCycle::IsPastBedtime()` every frame. The day cycle owns the clock and already knows the moment it reaches `DayEndHour` (its `Tick` clamps there), but it broadcasts nothing. `UFarmingComponent::StartNextDay` also returns early when there is no grid, so in a level without a grid the farmer can't sleep, and at 02:00 the component calls `StartNextDay` again every frame while the clock stays stopped.

**Why it matters:** `AGENTS.md` rule 12 and [section 10](../Architecture.md#10-performance-by-design) ask for events instead of polling. More importantly, milestone 2 replaces passing out with stamina and late-night rules (GameDesign G-03, G-04), and every new consumer of "the night is over" would add another poll. Starting a day doesn't need the grid: the grid listens to `OnNewDay` and simply isn't there to listen.

**Recommended change:** Give `AFarmDayCycle` an event such as `OnDayEndReached`, broadcast once when the clock reaches `DayEndHour`. `UFarmingComponent` binds to it and starts the next day. Drop the grid check from `StartNextDay`. With A-10 done too, `UFarmingComponent` no longer needs to tick. Record the event in the ownership table and the day-flow diagram.


### A-12 The save data layer depends on the tile actor

**Severity: Low**

**Status: Resolved (2026-10-29), 7500292 and 9cdf0ac.** `EFarmTileState` and the rules live in `FarmTileState.h` (`FFarmTileState`), the save structs in `FarmSaveData.h`, and `AFarmTile` has `GetSaveData` and `RestoreFromSaveData`.

[Section 14](../Architecture.md#14-dependencies) puts `UFarmSaveGame` in the data layer, below the world-state actors, and says lower layers never include higher ones. `FarmSaveGame.h` includes `FarmTile.h`, an actor header, only to get `EFarmTileState`. `FFarmTileSaveData` is defined by the save game rather than by the tile that should produce and restore it ([section 6](../Architecture.md#6-saving)).

**Why it matters:** Every file that includes the save game also compiles the tile actor's header, and the dependency points the wrong way. It will matter more when the tile's rules move into a plain state struct (a known gap): the save data should depend on that struct, not on the actor.

**Recommended change:** When doing the roadmap's "each owner saves and restores its own state" item, move `EFarmTileState` and `FFarmTileSaveData` into a small header with no actor dependency (for example `FarmTileState.h`, which can later hold the tile-state struct), and have `AFarmTile` provide `GetSaveData()` and `RestoreFromSaveData()`.


### A-13 `UFarmingComponent` is collecting jobs

**Severity: Low**

**Status: Resolved (2026-10-29), c87081e, 9d77ee1 and 51819b4.** The split is decided and built: sleep and the late-night rules belong to `UFarmRestComponent`, the highlight to `UFarmTargetHighlightComponent`, player messages to `UFarmFeedbackSubsystem`; inventory and money move to the player state with the inventory work (decision log). `UFarmingComponent` keeps the toolbar, seeds, targeting and tool use.

The component's row in the ownership table already lists the toolbar, seeds and the seed crop, the harvest count, targeting, tool use, sleeping and passing out. In code it also finds the grid, sends player messages to the HUD and draws the target highlight (A-10). Milestone 2 plans stamina, money, more items and late-night rules, and each has an obvious but wrong home here.

**Why it matters:** [Principle 1](../Architecture.md#1-core-principles) is one job per class. A component that is the default home for "something the player does" will become the class the rest of the game reaches into, and the hardest one to test (see C-17).

**Recommended change:** No change yet beyond A-10 and A-11. Decide the split before adding stamina or money, and record it: inventory and money move to an inventory component on the player state ([Expected changes](../Architecture.md#18-expected-changes)); stamina becomes its own component; sleeping and the late-night rules belong with whichever of the day cycle or a new rest component owns "the day is over". `UFarmingComponent` keeps the toolbar, targeting and tool use.


### A-14 Key hints repeat the key bindings

**Severity: Low**

**Status: Resolved (2026-10-29), 6805d86 and 812ea57.** `AFarmerCharacter` creates its input once, labels each action and reports its keys from the mapping context; the HUD builds every hint from that.

`AFarmerCharacter::SetupPlayerInputComponent` binds E, N and F9, and `SFarmHudWidget::GetControlsText` writes "E Use tool | N Sleep | F9 New game" as a literal. Only the toolbar part of the hint is built from data. The HUD therefore knows the farmer's keys without asking the class that owns them.

**Why it matters:** Changing a key, or later letting the player rebind keys, leaves a wrong hint on screen. [Principle 2](../Architecture.md#1-core-principles) is one source of truth.

**Recommended change:** Keep the bindings in one place that the HUD can read. Today that can be a small table of action names and keys owned by the character; when input moves to `IA_`/`IMC_` assets ([section 11](../Architecture.md#11-patterns-borrowed-from-lyra)), the HUD can ask Enhanced Input for each action's mapped key, which also makes rebinding work.


### A-15 Part B, the roadmap and the gap list lag the code in places

**Severity: Low**

**Status: Resolved (2026-10-29), in the commit that adds this line.** The dependency diagram is redrawn with every class and event and no wrong-way edges left, the roadmap's crop item matches the code, the tile gap is closed, and the 2026-10-25 CQTest entry points to the setup entry.

- The dependency diagram in [section 14](../Architecture.md#14-dependencies) has no arrows for the edges the gap list names (farming component and save subsystem to the HUD), for the character starting a new game through the save subsystem, or for the HUD finding the farming component on the pawn.
- The tile gap says to separate rules from visuals "before writing tile tests"; tile tests now exist without that split.
- The decision log's 2026-10-25 entry still reads "setup is pending" for CQTest. A newer entry records the setup, which is how the log should work, but nothing points from the old entry to the new one.
- The roadmap's crop item lists "days per stage" and "radiation tolerance"; the code and the decision log have no per-stage days and call the field `ContaminationTolerance`. *(Status 2026-11-22: the field is replaced by each crop's response per contamination level, [Systems/27-Contamination.md](../Systems/27-Contamination.md); closed with that commit.)*
- The roadmap's "Tile rule tests" item is unticked although five tile tests exist (see C-17). ("Tool data assets" was also unticked at review time; the assets and the tick landed in 3f16cfa the same day.)

**Why it matters:** Part B is meant to be the map a returning developer trusts. A diagram that hides the known wrong-way edges makes them easy to forget.

**Recommended change:** Draw the known-gap edges in the diagram as dashed lines labelled "known gap", and remove them as the gaps close. Reword the tile gap to "before the field grows a lot or tile rules get more complex". Align the roadmap's crop and test items with the code.


## Docs/Reviews/CodeReview.md

### C1 All game state lives in the level, but the game needs several maps

The clock is a placed actor (`AVestigeDayCycle`), the farm is a placed actor that spawns tile actors (`AFarmGrid`), and saving and player messages are world subsystems. Opening another map destroys all of it. The design needs a farm, a robot town, wasteland zones and interiors ([Roadmap.md, section 5](../Roadmap.md#the-robot-town): "Separate maps with loading between them"), crops that keep growing while the player is in town, sprinklers and robots that work the farm overnight, and land health for each map computed from its tiles. None of that can work while the farm only exists when its level is loaded. The planned fix in [Architecture.md, section 18](../Architecture.md#18-expected-changes) (move only the active save slot to a game-instance subsystem) is not enough.

**Fix.** Decide the world structure now, as a decision log entry. Recommended: keep the simulation outside the level. A `UGameInstanceSubsystem` owns the clock and each map's farm data (an array of tile states per map) and advances them whether or not the map is loaded. Levels become views: `AFarmGrid` reads the farm data and draws it. This works with separate maps and with a single streamed world, so it doesn't lock in the level layout.

**Status: World structure decided (2026-11-04).** @DunderGG chose separate maps opened with `OpenLevel`. The clock and each map's farm data go into game-instance subsystems, the player's data crosses a map change as an in-memory snapshot built with the save registry (H3), and interiors are part of their outdoor map. Moving the clock and the farm data is the next item in [Roadmap.md, 4.0](../Roadmap.md#40-structure-from-the-code-review). Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).

**Status: Clock and farm data moved (2026-11-04).** `UVestigeClockSubsystem` holds the day and the clock and ticks with whichever game world is open, with its speed and hours in `UVestigeClockSettings`. `UFarmFieldSubsystem` holds one `UFarmField` per field ID and grows every field on each new day, loaded or not. `AFarmGrid` and its tile actors are views of their field, and `AVestigeDayCycle` keeps only the lighting (the rest of M1 is its own item). The save holds one entry per field. Loading still happens each time a world begins play, which H3 moves to the game instance before any travel. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### C2 One actor per tile, each with two meshes and two dynamic materials

`AFarmGrid` spawns a full `AFarmTile` actor for every tile, grass included. Each has a root, two `UStaticMeshComponent`s and two `UMaterialInstanceDynamic`s created in `BeginPlay`, even when real art meshes are used. The 8 x 8 test field is 64 actors, 128 mesh components and 128 unique materials. A real farm ("the biggest map", [GameDesign.md](../GameDesign.md)) is thousands of tiles. Unique dynamic materials also stop Unreal from merging those draws.

[Architecture.md, section 10](../Architecture.md#design-rules) says to change this only when a profile says so. That rule is wrong here: the cost is known in advance, C1 needs tile state as data anyway, and 4.2 (water and radiation on every tile) and 4.5 (placing objects on the grid) are about to build on whatever representation exists. A profile of an 8 x 8 field will always say tiles are fine.

**Fix.** The grid (or the C1 subsystem) owns a `TArray<FFarmTileState>`. Tiles are drawn with one instanced static mesh component per mesh (soil states, crop growth stages), and colour or wetness goes into per-instance custom data instead of dynamic materials. Actors are spawned only for things that need to be actors, such as a placed sprinkler. `FFarmTileState` already keeps the rules apart from the visuals, so the rules and their tests survive unchanged.

**Status: Measured (2026-11-05).** In the packaged build, 400 tile actors with a crop each cost the GPU about 0.4 ms more than 64 and the render thread nothing measurable; the first baseline's slow render thread was waiting for the GPU's occlusion results. As this finding predicted, a field this small doesn't show what thousands of tiles cost, so the fix stands on the reasons above. Numbers in [Architecture.md, section 10](../Architecture.md#measuring).

**Status: Resolved (2026-11-05).** Tiles are data drawn with instances: `UFarmFieldMeshesComponent` on the grid has one instanced static mesh component per mesh and material and puts the placeholder colour in per-instance custom data, with no actor, component or dynamic material per tile. Watered soil stays a separate instance set until 4.2 makes water an amount. Guide in [Systems.md, section 22](../Systems.md#22-farm-fields-and-tiles), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log). On a 60 by 60 field of ripe turnips the frame is unchanged (Nanite already drew the actors together), building the field takes 23 to 33 ms of game thread instead of 237 to 270, and the new day 13 ms instead of 11 ([Architecture.md, section 10](../Architecture.md#measuring)).


### H2 `UFarmingComponent` does seven jobs and can plant only one seed

In about 450 lines it owns the toolbar, the seed choice, tile targeting, the tool rules, hold-to-repeat, inventory transactions, player messages and the Blueprint events. It plants whatever its one `SeedItemId` names, so the three or four crops of 4.2 can't all be planted.

**Fix.** Split it: a targeting component (the aim and the target tile, which the highlight already listens to), the toolbar folded into the inventory hotbar (already planned in 4.6), and tool behaviour moved into abilities (H1). Planting reads the seed from the item in hand.

**Status: Resolved (2026-11-07).** UFarmTargetingComponent holds the aim and the target tile, which the highlight and the tool abilities follow. The hotbar is the inventory's first nine slots (HotbarSlotCount): one is selected, its item is in hand, and the selection is saved with the bag (Base.Inventory version 2; Base.Farming and FFarmToolbar are gone). Tools are items with a UVestigeToolFragment naming a tool asset, and an empty hand or an item without one uses the hand tool. The plant ability plants the seed item in hand, growing the crop its seed fragment names, and takes the seed from that slot, so any number of seeds can be planted. UFarmingComponent keeps the tool of the item in hand and its ability, the use key and the extension points. Design in [Systems.md, section 8](../Systems.md#8-inventory-and-items) (the hotbar); showing the hotbar as a row of slots waits for the UMG HUD (H7).


### H3 The save subsystem knows every system by name

`UVestigeSaveSubsystem` finds the farming component, the inventory, the ability system, the rest component, the grid and the day cycle one by one, and `UVestigeSaveGame` has one field per system plus one global version number. Every new system means editing both, raising the version and adding an upgrade step, and a mod can't save anything. Loading also runs after every actor's `BeginPlay`, so the inventory first adds its starting items and then has them replaced.

**Fix.** A save registry. Each saveable owner implements a small interface: a stable key, writing its struct and reading its struct. The save holds a map from key to that owner's data (an `FInstancedStruct` or bytes) with a version per key, and keeps keys it doesn't recognise, so mod data survives. The save is read into a game-instance subsystem before the world starts (C1), and owners pull their part when they initialise. This also removes the reason `Save/` has to sit above every other layer (M3).

**Status: Resolved (2026-11-06).** `UVestigeSaveRegistry`, a game-instance subsystem in `Core/`, holds one record per key; the clock, the fields, the inventory, the stamina, the rest and the tool in hand implement `IVestigeSaveable`, each with its own key and version, and read their part when they register, so the inventory no longer adds its starting items before a save replaces them. Records keep their struct as bytes, so a part nobody reads (a mod's) is written back unchanged. `UVestigeSaveSubsystem` moved to the game instance, reads the file once per game and names no owner; `Save/` now only needs `Time/` for the clock's new day. The player's data crosses a map change through the registry, taken as the old map starts tearing down, with a test. Design and rules in [Systems.md, section 1](../Systems.md#1-saving-and-loading), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### H4 Save upgrade code for a game nobody else has played

There are five save versions, an upgrade chain, byte-for-byte backups, legacy fields kept on the save class and an empty `UFarmSaveGame` subclass, all so the maintainer's development saves keep loading. That is code to maintain and test for zero players. Compatibility matters from the first public build, not before.

**Fix.** Delete the upgrades, the legacy fields, `EFarmTool` and `UFarmSaveGame`, restart at version 1, and delete the development saves. Turn compatibility on at the first public build ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)). Keep the two alternating slots and the refusal to load or overwrite a save from a newer build; those are right.

**Status: Resolved (2026-11-04).** The upgrades and their backups, the version 0 fields, `EFarmTool`, the version 1 counts, `UFarmSaveGame` and the `[CoreRedirects]` only old saves needed are deleted, and `CurrentVersion` is 1. A save of an older version is refused like a corrupt file and left untouched. Deleting the development saves is a manual step in [PlayTest.md](../PlayTest.md#2-pending-checks).


### H5 F9 deletes both saves with one key in a shipped build

F9 (new game: delete both slots and reopen the map) and N (skip the day) are in the normal mapping context with no Shipping guard. A playtester who presses F9 loses everything with no confirmation, and F9 already clashes with the editor's screenshot key ([Roadmap.md, Open problems](../Roadmap.md#open-problems)). Moving them to a cheat manager is planned for section 6, which is too late for a key that destroys data.

**Fix.** Now: a `UVestigeCheatManager` with exec functions, compiled out of Shipping and reached from the console. A real "New game" comes with the main menu, behind a confirmation.

**Status: Resolved (2026-11-04).** F9 and N are no longer bound. `UVestigeCheatManager` has the console commands `NewGame` and `SkipDay`, the template player controller sets it as its cheat class outside Shipping, and the engine never creates a cheat manager in Shipping. The New game in the main menu stays with [Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release).


### H6 Input is built in C++ with hard-coded keys

`AVestigePlayerCharacter::CreateInput` makes the input actions and the mapping context in code, with E, F, N, F9 and 1 to 9 fixed, "so no input assets are needed yet". That blocks key rebinding (Enhanced Input's user settings are built around assets), gamepad and handheld mappings, and accessibility. In Unreal, input assets are the normal way and take minutes to make in the editor.

**Fix.** `IA_` and `IMC_` assets, with a small input config data asset that maps each action to a gameplay tag (the pattern of Epic's Lyra sample), so code binds by tag. Roadmap 4.6 says "decide when": decide now, before more keys arrive.

**Status: Resolved (2026-12-20).** Farming moved to assets on 2026-11-07. Movement, both look actions and jump now use player-mappable actions in `Content/Vestige/Input` through `DA_InputConfig_Player`. `AVestigePlayerCharacter` binds them once by tag and uses the same move action for walk easing. Jump shares the movement context and keeps Space and gamepad A. [M6](#m6-the-template-code-is-load-bearing) completed reparenting and removal of the old assets. See the [input guide](../Systems/05-Input.md).


### H7 The HUD is raw Slate written in C++

Slate is the engine's own UI layer; game HUDs are normally UMG widgets, with Common UI for menus and gamepad navigation. Raw Slate means every layout or colour change is a recompile, nobody can lay out the UI in the editor, and mods can't touch it. The event-driven texts in `AVestigeHUD` are good and can stay as the data side.

**Fix.** Before the 4.6 hotbar, move the HUD to UMG with a C++ base class or a view model (the MVVM plugin, which [Systems.md, section 6](../Systems.md#6-user-interface) already names), and adopt Common UI with the first menu.

**Status: HUD resolved (2026-11-08); Common UI waits for the first menu.** The HUD is UMG: `WBP_Hud` on the C++ base `UVestigeHudWidget`, with each feedback message in a reused `WBP_HudMessage` (`UVestigeHudMessageWidget`); `AVestigeHUD` stays the data side and pushes its event-built texts, and `BP_HUD` and `BP_GameMode` name the widget. The widgets fire Blueprint events after each change so a Blueprint can restyle without C++. No MVVM plugin: the HUD has six fields. Design in [Systems.md, section 6](../Systems.md#6-user-interface).


### M1 The day cycle is both the clock and the lighting

`AVestigeDayCycle` owns the game's time (state) and moves the sun, sky light and exposure (presentation): the same mix of jobs that was caught when lighting sat on `AFarmGrid`. It is also found or spawned on demand by a static `Get`, a service locator on a placed actor.

**Fix.** The clock moves to the C1 subsystem; a separate sky actor in each level listens to it and owns the lights.

**Status: Resolved (2026-11-05).** The clock moved with C1 (2026-11-04), and the static `Get` went with it. The actor that is left is renamed `AVestigeSkyLighting` for its job, with a class redirect for `L_Farm`, and the hours of sunrise and sunset moved to the clock's settings, so every map's sky follows the same day. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### M2 A pawn component ends the world's day

`UVestigeRestComponent`, on the player's pawn, handles `OnDayEndReached` and calls `StartNextDay`. If there is no pawn at 06:00 (a cutscene, a knock-out respawn, a menu, later co-op), the clock stops and the day never ends. It also sits in `Farming/`, though it has nothing to do with farming (M3).

**Fix.** The day transition is a world rule, so the game mode (or the clock subsystem) owns it. The rest component asks for sleep and applies the stamina effects.

**Status: Resolved (2026-11-06).** The clock says when a day has ended (`OnDayEnded`, at 06:00 or early through `EndDay`) and keeps how it ended; `AVestigeGameMode` starts the next day, with or without a pawn (test `Vestige.GameMode.TheNextDayStartsAtTheDayEndWithoutAPlayer`). The rest component goes to bed through `EndDay` and wakes the player on `OnNewDay`. The rest component then moved to the player state, so a night without a pawn still refills stamina and sets exhaustion (test `Vestige.Rest.ANightWithoutABodyStillRefillsStaminaAndSetsExhaustion`). Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### M3 The strict linear layer order is the wrong shape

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


### M4 Gameplay code writes the player's text

The farming component posts "Tilled the soil." and "Watered." on every successful use, the stamina attribute set posts the out-of-stamina message, and saving posts "Game saved." every morning. Holding E fills the five message boxes in a few seconds.

**Fix.** Gameplay reports results and failure reasons (a gameplay tag or an enum); presentation turns them into text, sound or effects. Successes get a sound and an animation, not a sentence.

**Status: done (2026-11-08).** Gameplay reports a `Vestige.Feedback.*` tag with named values through `UVestigeFeedbackSubsystem::Report`, and the HUD shows the text `DA_FeedbackResponses` (`UVestigeFeedbackResponses`, on `BP_HUD`) gives it. Tool abilities give their reason from `CanUseOn`, reported on the press only; a use that worked reports nothing, the morning save shows "Game Saved!", a text @DunderGG set in the asset, and the missing grid is a log warning only ([Systems.md, section 15](../Systems.md#15-visual-effects-and-feedback)). Sounds and animations for successes wait for audio and tool animations, through gameplay cues.


### M5 Every inventory loads and keeps every item definition

`UVestigeInventoryComponent::LoadItems` loads all items synchronously and keeps its own map. Chests, the shipping bin and robot inventories would each do it again, and once items have icons, every icon loads at start.

**Fix.** One content catalogue, loaded once (in `UVestigeAssetManager` or a game-instance subsystem), with icons in their own bundle, loaded when a UI needs them.

**Status: Resolved (2026-11-08).** `UVestigeContentCatalog`, a game-instance subsystem in `Content/`, loads every content definition (crops, tools, items: every primary asset type with a `UVestigeContentData` base class) with its `Visuals` bundle once per game, before the first map, through a preload handle it owns and releases when the game ends. The inventory, the farming component, the plant ability, the field subsystem and `BenchmarkField` find content there and load nothing, so a chest or the shipping bin will share the same definitions; `LoadWithVisuals` is gone. Icons go in an `Icons` bundle the catalogue never loads; the icon property and its loading come with the hotbar row, which is their first reader (L2). Design in [Systems.md, section 2](../Systems.md#2-content-and-the-asset-manager), reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### M6 The template code is load-bearing

`AVestigeGameMode` (which sets the HUD and the player state) and `AVestigeCharacter` (the player's base class, with Epic's camera, style and mobile touch controls) live in `Template/` under Epic's licence terms. M2 needs a game mode of our own anyway.

**Fix.** Our own game mode and player controller in a `Game/` folder now; reparent the character to `ACharacter` when the template animations are replaced.

**Status: Game mode and player controller done (2026-11-06).** `AVestigeGameMode` and `AVestigePlayerController` are ours, in `Game/`, with new Blueprints `BP_GameMode` and `BP_PlayerController`; the template's game mode and controller code, their Blueprints and `Content/ThirdPerson/` are deleted, and the touch controls are gone. `AVestigeCharacter` stays in `Template/` until the template animations are replaced.

**Status: Resolved (2026-12-20).** `AVestigePlayerCharacter` now owns the camera rig and movement and look handlers. The Blueprint keeps its mesh and animation class independently of the native base. Removing its touch events and interface released the last external reference to the old input assets. See the [camera guide](../Systems/12-Camera.md).


### M7 Game-time events run on real time

[Systems.md, section 4](../Systems.md#4-time-days-and-seasons) says timers must not drive game-time events, but the late-night drain is a periodic effect whose amount is converted from `RealSecondsPerGameHour` when it starts. A time skip, a clock speed change or a pause that doesn't pause the world makes it drift.

**Fix.** Drain on the clock's own minute or hour events.

**Status: Resolved (2026-11-11).** The clock broadcasts `OnMinuteStarted` for every whole game minute, and the rest component applies `GE_LateNightDrain`, now an instant effect, on each minute after midnight with a minute's share of the drain per game hour. Skips drain as if the time had passed, a stopped clock drains nothing, and the drain keeps no state. Reasons in [Architecture.md, decision log](../Architecture.md#16-decision-log).


### M8 The documents outweigh the code

`Docs/` is about 508 KB against about 273 KB of source (7,800 lines). [Architecture.md](../Architecture.md) alone is 119 KB; its ownership table restates the class comments, and its decision log records tweaks such as Details panel category names and a Visual Studio plugin flag. From 24 October to this review, 41 commits touched `Docs/` and 15 touched `Source/`. Every change can update five documents, which slows work and invites drift. See rule 5 below.

**Status: Resolved (2026-11-12).** @DunderGG chose one ownership list, section 13 of [Architecture.md](../Architecture.md) as a one-page system map with the detail in the class comments and the guides, and decision log entries of about 100 words with the same scope, so he can still overrule any agent's choice. The documents the agents read were restructured at the same time: one file per system guide, passed play-test checks archived, replaced decisions marked where they stand ([Roadmap.md, section 3](../Roadmap.md#3-housekeeping)).


## Docs/Reviews/CodingGuidelinesAudit.md

### C-01 The bool naming rule conflicts with the `Till()` API

**Severity: Medium**

**Status: Resolved (2026-10-28).** [CodingGuidelines.md](../CodingGuidelines.md) section 2.3 now separates state queries, which are named as questions, from actions that can fail, which keep their verb name and return `bool` for success, documenting what `false` means. `Till()` is the example, consistent with the code.

Section 2.3 says functions returning `bool` ask a question, with examples such as `IsRipe()` and `HasMessage()`. But the formatting example uses `AFarmTile::Till()` returning `bool` to indicate whether an action succeeded, and section 2.4 also uses the action-oriented `Till()` name.

**Why it matters:** The rule gives conflicting direction for common gameplay APIs that both perform an action and report success. A contributor could produce awkward names such as `DidTillSucceed()` or incorrectly change a useful result type.

**Recommended change:** Distinguish predicates from command results. Use question names for state queries (`IsRipe`); allow action names to return success, or prefer a consistent `TryTill` convention where the return value means the action may fail. Keep the documented choice consistent across examples and code.


### C-02 “Every UObject member is TObjectPtr” blurs strong, weak and soft references

**Severity: High**

**Status: Resolved (2026-10-28).** Sections 6 and 7 now describe pointer types by meaning: strong `UPROPERTY() TObjectPtr` references keep a target alive, non-owning references stay `TWeakObjectPtr`, and deferred assets stay `TSoftObjectPtr`/`TSoftClassPtr`, with a table of when to use each. The review checklist and [AGENTS.md](../../AGENTS.md) rule 5 match.

Section 6 says every `UObject*` member must be a `UPROPERTY()` holding `TObjectPtr<>`. Section 7 separately recommends `TWeakObjectPtr` for non-owning references and `TSoftObjectPtr`/`TSoftClassPtr` for deferred assets. These are different reference semantics, not interchangeable spelling choices.

**Why it matters:** `TObjectPtr` in a reflected property is a strong GC-visible reference. Applying it to a reference that should be weak can keep an object reachable longer than intended. Conversely, a soft asset reference has different loading behavior and should not be converted to a hard reference merely to satisfy the blanket rule.

**Recommended change:** Say that strong UObject references held by a UObject and intended to participate in GC reachability should normally be `UPROPERTY() TObjectPtr<T>`. Explicitly retain weak and soft references where their semantics are needed, with reflection annotations when appropriate. Describe ownership/reachability intent, not just pointer syntax.


### C-03 CQTest is prescribed, but the project setup is still marked pending

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 13 now calls CQTest the chosen framework with setup pending, states what is missing from `FarmSim.Build.cs` and `FarmSim.uproject`, and requires the first test's commit to record the verified setup and command and tick the roadmap item. [AGENTS.md](../../AGENTS.md) rule 13 says the same.

Section 13 says to use CQTest for all new tests and gives setup instructions. The [Roadmap.md](../Roadmap.md) checklist still marks “Set up CQTest in the project” as incomplete; the current [FarmSim.Build.cs](../../Source/FarmSim/FarmSim.Build.cs) has no CQTest dependency, and [FarmSim.uproject](../../FarmSim.uproject) does not enable the CQTest plugin.

**Why it matters:** The guide promises a test workflow that may not be available in a clean checkout. “Enable the plugin if the editor reports the module as missing” also leaves the required configuration dependent on an error rather than stating a verified setup.

**Recommended change:** Until setup and a sample test are verified, describe CQTest as the selected framework with setup pending. Once configured, record the exact plugin/module requirements and a command that has been run successfully. Keep the roadmap and guide synchronized.


### C-04 Error feedback guidance can be read as coupling gameplay to the HUD

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 10 now requires player-facing failures to reach the player through a presentation-neutral feedback event that the HUD listens to; game code logs and returns or broadcasts the failure and never calls the HUD. The direct `AFarmHUD::ShowMessage` calls are named as a known gap, not a pattern. The pointer to `ShowMessage` as the feedback route was removed.

Section 10 says failures the player should know about, such as a failed save, “are reported on the HUD.” [Architecture.md](../Architecture.md) says game rules must not depend on presentation and already lists direct `ShowMessage` calls as a known gap.

**Why it matters:** The coding guide could be read as authorizing exactly the dependency that the architecture document says should be removed. This also limits reuse of the save/gameplay code in contexts without the current HUD.

**Recommended change:** Require the failure to be reported to the player, but route it through a presentation-neutral event or feedback service. Let the HUD subscribe and display it; the save subsystem should log or return the failure independently of any widget.


### C-05 The source-folder migration prescribes `PublicIncludePaths` too broadly

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 14.1 now triggers the folder split on navigation pain rather than a file count, uses includes relative to the module root (`Farming/FarmTile.h`, which the existing `"FarmSim"` include path already supports) and says not to add feature folders to `PublicIncludePaths`; a `Public/`/`Private/` split is reserved for headers another module actually needs.

Section 14.1 says to add feature folders to `PublicIncludePaths` after the source is split into folders. Feature-folder paths are not automatically public API. Within a module, includes can use module-relative paths, and only headers intended for consumers of other modules should be exposed as public includes.

**Why it matters:** Publishing every feature directory can make private headers easy to include across module boundaries, weaken encapsulation and increase accidental compile-time coupling. The arbitrary “about 20 files” trigger also makes a structural change depend on file count rather than navigation pain or ownership boundaries.

**Recommended change:** Make folder organization a response to discoverability and feature boundaries, not a fixed file threshold. Use explicit module-relative includes or the appropriate private include paths for implementation-only headers. Expose only deliberate public headers to other modules.


### C-06 “Use UE types, not the standard library” is broader than the stated reasons justify

**Severity: Medium**

**Status: Resolved (2026-10-28).** Section 9 now makes UE types the default and requires them at reflection, save and engine API boundaries, while allowing standard-library facilities in private `.cpp` implementation code. `FMath` is the normal choice for math rather than a ban on `<cmath>`.

Section 9 rules out `std::` containers categorically and says to use `FMath` instead of `<cmath>`. Unreal types are the right default for reflected properties, engine APIs, serialization and allocator-aware engine containers, but standard C++ library facilities remain useful and valid in non-reflected implementation details. The guide does not distinguish those cases.

**Why it matters:** An absolute ban may lead to inferior or less familiar implementations, or developers may assume standard-library utilities are unsupported by the toolchain. It also makes the guide more restrictive than necessary without identifying a concrete project risk.

**Recommended change:** Prefer Unreal types at Unreal API/reflection boundaries and for data that integrates with engine containers or serialization. Permit standard-library facilities in private implementation code when they are appropriate and supported by the project's compiler settings. Keep `FMath` as the normal choice for engine math types, not as a blanket prohibition on `<cmath>`.


### C-07 The synchronous asset-load prohibition is too absolute

**Severity: Low**

**Status: Resolved (2026-10-28).** Section 12 now names the concern (game-thread hitches), asks for async loading of large or slow assets during interactive play, and allows synchronous loads during startup or behind a loading screen.

Section 12 says not to load synchronously during gameplay. Avoiding blocking loads during active play is a good performance rule, but “during gameplay” can include a deliberate loading screen or initialization phase where synchronous loading may be an acceptable, bounded trade-off.

**Why it matters:** Read literally, the rule can force unnecessary async-loading machinery even when the player is not interacting and the load is intentionally blocking. It also does not state the actual concern: game-thread stalls and hitching.

**Recommended change:** Prohibit unbounded or latency-sensitive synchronous loads during interactive play. Prefer async loading for assets that may be large or unpredictably slow; allow explicit synchronous loads in controlled startup/loading flows when their cost and behavior are understood.


### C-08 Several numeric rules are presented as universal thresholds

**Severity: Low**

**Status: Resolved (2026-10-28).** Sections 8 and 14.1 now treat function length and file count as review prompts: split a function when it does more than one thing or is hard to follow, and reorganize folders when related code becomes hard to find.

Sections 8 and 14 prescribe a split at about 40 function lines and a folder restructure at about 20 project-owned files. These can be useful prompts, but neither number is a reliable quality threshold. A 41-line cohesive function may be clearer than a fragmented one, and 20 files may still be easy to navigate.

**Why it matters:** Numeric targets can encourage mechanical refactoring or create churn without improving comprehension. The guide's stated goal is readability, so the criteria should be based on responsibility and discoverability.

**Recommended change:** Retain these as review prompts rather than pass/fail rules: split when a function has multiple responsibilities or is hard to understand; organize folders when finding and changing related code becomes difficult.


### C-09 The HUD searches the level every frame

**Severity: Medium**

**Status: Resolved (2026-10-29), 7105c61 and 812ea57.** The HUD keeps weak references, updated on possession, and builds its texts from `OnToolChanged`, `OnInventoryChanged` and `OnFeedback`. The bound getters only read finished text; the clock line is rebuilt only when the shown minute changes.

`SFarmHudWidget` binds its texts as Slate attributes, which Slate evaluates every frame. `GetStatusText` calls `AFarmHUD::GetDayCycle`, which calls `AFarmDayCycle::Find`, a `TActorIterator` search of the world. `GetStatusText`, `GetInventoryText` and `GetControlsText` each call `AFarmHUD::GetFarming`, which runs `FindComponentByClass` on the pawn. Section 12 says not to search the level every frame.

**Why it matters:** The cost is small today, but the HUD is the pattern the next widgets (inventory, shop, relationships) will copy, and each one would add its own per-frame searches. It also means the HUD silently shows nothing if the day cycle is missing, rather than noticing once.

**Recommended change:** Let `AFarmHUD` find the day cycle and the farming component once (at `BeginPlay`, and again when the controller possesses a new pawn) and keep them in `TWeakObjectPtr`s that the widget reads. Better still, as the HUD grows, have the widget update its texts from events (`OnNewDay`, `OnToolChanged`, an inventory change event) instead of polling. Bound attributes are fine for values that really change every frame, such as the clock.


### C-10 Player-facing text is `FString`, not `FText`

**Severity: Medium**

**Status: Resolved (2026-10-29), c87081e, 6805d86 and 812ea57.** Every player-facing string is `LOCTEXT`, sentences are `FText::FormatNamed` with named arguments, messages arrive one per line through `UFarmFeedbackSubsystem` instead of `AppendMessage`, and the clock and counts use `FText::AsNumber`.

Section 9 says `FText` is for anything the player reads. All feedback messages are `TEXT("...")` literals passed as `FString` (`UFarmingComponent::UseTool`, `UFarmSaveSubsystem::SaveFarm` and `LoadFarm`), `AFarmHUD::ShowMessage` and `AppendMessage` take and store `FString`, and `SFarmHudWidget` builds its texts with `FString::Printf` and wraps them in `FText::FromString`. The tool's localizable `DisplayName` is turned back into a string with `ToString()` before display.

**Why it matters:** None of this text can be gathered for translation, and the 24-hour clock and number formats can't follow the player's culture. Converting later means touching every message, and `AppendMessage` concatenates sentences, which doesn't translate (word order differs between languages).

**Recommended change:** Do it together with the feedback event from the [known gaps](../Architecture.md#17-known-gaps): the event carries an `FText`, messages are written with `LOCTEXT`/`NSLOCTEXT` and `FText::Format`, and the HUD formats its lines with `FText::Format` and `FText::AsNumber`. Replace `AppendMessage` with a list of messages the HUD shows one after another, or one message per event.


### C-11 The code isn't clean under the repo's `.clang-format`, and the formatter disagrees with the written rules

**Severity: Medium**

**Status: Resolved (2026-10-29), c1b0a9e and f1e2343.** The reference formatter is the clang-format 22.1 that ships with Visual Studio. The Slate blocks have off/on markers, `.clang-format` knows CQTest's `TEST_CLASS`, the nested ternary is gone, and every one of our files is clean under the formatter.

Running clang-format 18 with the repo's `.clang-format` changes eight of our files: `FarmHudWidget.cpp` (the Slate layout, 104 lines), `FarmingComponent.cpp`, `FarmToolbar.cpp`, `FarmTile.cpp`, `FarmDayCycle.cpp`, `FarmerCharacter.cpp`, `FarmHudWidget.h` and `Tests/FarmTileTests.cpp`. Three lines are over the 140-character limit (`FarmingComponent.h:85`, `FarmTile.cpp:38`, `FarmerCharacter.cpp:75`). Some of the differences are the formatter fighting the guide:

- Section 3 points to the nested ternary in `AFarmTile::RefreshSoil` as the model for breaking a ternary. The formatter re-aligns it with runs of spaces, against the tabs rule.
- The formatter re-indents lambda bodies (`FFarmToolbar::SelectTool`, the timer lambda in `UFarmingComponent::BeginPlay`) differently from how they are written.
- `FarmHudWidget.h` still lacks the `// clang-format off` / `on` the guide asks for around the Slate arguments, and `FarmHudWidget.cpp` has no such markers around the `ChildSlot` layout, which the formatter flattens.

Visual Studio bundles its own clang-format version, so results may differ slightly from version 18, but the over-long lines and the Slate layout differ under any version.

**Why it matters:** Rule 4 in `AGENTS.md` says to format changed files. While the files aren't already clean, formatting one for a small change rewrites unrelated lines and mixes a reformat into a behavior commit, which section 3 forbids.

**Recommended change:** Record which clang-format version the project uses (the one Visual Studio ships). Wrap the Slate layout in `FarmHudWidget.cpp` and the arguments in `FarmHudWidget.h` in `// clang-format off` / `on`. Replace the nested ternary in `RefreshSoil` with an `if`/`else` (clearer anyway), or pick a different example in section 3. Then format all of our files once in a formatting-only commit, so later changes only show their own lines.


### C-12 Magic numbers remain, and some values are defined twice

**Severity: Low**

**Status: Resolved (2026-10-29), 13964d9, 812ea57 and 9cdf0ac.** The listed literals are named constants, `TimeOfDay` starts from `DayStartHour`, the save no longer repeats the start hour, and the key hints come from the bindings.

Section 8 asks for named constants. Unnamed values remain mostly in visual code:

- `AFarmTile::RefreshCrop`: the placeholder crop's height formula (`0.15f + 0.25f * GrowthDays`), width (`0.3f`) and half height (`50.f`); `TEXT("Color")` is written twice as a material parameter name.
- `AFarmDayCycle::UpdateLighting`: the lowest sun elevation (`5.f`), the fade rates (`3.f`, `2.f`, `6.f`), `180.f` and `24.f`.
- `AFarmGrid`: the engine shapes' 100-unit size (`TileSize / 100.f`, also assumed in `FarmTile.cpp`) and the bounds box height (`10.f`).
- `AFarmerCharacter`: the `hand_r` socket name and the mapping context priority `1`.
- `SFarmHudWidget`: font sizes and paddings, while the colors already have a `FarmHudStyle` namespace.

Some values are defined twice: `AFarmDayCycle::TimeOfDay` and `UFarmSaveGame::TimeOfDay` both start at `6.f`, repeating `DayStartHour`; the HUD's `"E Use tool | N Sleep | F9 New game"` repeats the keys bound in `AFarmerCharacter::SetupPlayerInputComponent`.

**Why it matters:** Tuning the look means hunting for literals, and a key or start-hour change has to be made in two places; missing one shows the player a wrong hint.

**Recommended change:** Move the visual numbers into the existing `FarmTilePlaceholder` and `FarmHudStyle` namespaces and a new `FarmDayCycleLighting` namespace, or into tunable properties where a designer would want them. Initialize `TimeOfDay` from `DayStartHour`. For the key hints, see [A-14](ArchitectureAudit.md#a-14--key-hints-repeat-the-key-bindings).


### C-13 Header layout and API comments miss a few rules

**Severity: Low**

**Status: Resolved (2026-10-29), 13964d9, 4e3bac0 and c87081e.** The overrides are protected, each tile action documents what `false` means (now on `FFarmTileState`), the missing comments are written, "level" reads "world", and the farming component's comment no longer describes calling the HUD.

- Section 5.2 keeps engine overrides `protected` unless outside callers need them. `AFarmDayCycle::Tick`, `UFarmingComponent::TickComponent` and `AFarmGrid::OnConstruction` are public.
- Section 2.3 says an action that can fail documents what `false` means. `AFarmTile` covers `Till`, `Water` and `Harvest` with one `//` comment (not `/** */`, so IDE tooltips don't show it), and `UFarmingComponent::UseTool` and `Sleep` have no comment.
- `EFarmTileState`, `FFarmTileSaveData`, the day cycle's `SunriseHour`, `SunsetHour`, `SunriseColor` and `MoonColor`, and the grid's `Width` and `Height` have no `/** */` comment.
- Header comments still say "level" where [Architecture.md](../Architecture.md) now says "world": `AFarmDayCycle::Get`/`Find` ("the level's day cycle") and `UFarmSaveSubsystem` ("a fresh one comes with every level load").
- `UFarmingComponent`'s class comment says it "reports what happened on the player's AFarmHUD", describing the known gap as its job.

**Why it matters:** Small inconsistencies, but the header comments are what a returning developer and the planned mod API read first.

**Recommended change:** Move the three overrides to `protected`, give each tile action its own `/** */` saying what `false` means, and correct the wording when the files are next touched. Drop the HUD sentence from `UFarmingComponent`'s comment when the feedback event replaces the calls.


### C-14 Bindings and spawned actors aren't cleaned up

**Severity: Low**

**Status: Resolved (2026-10-29), 758f81c, 9d77ee1, a04b349, 6805d86 and 9cdf0ac.** Every binding is removed in `EndPlay` or `Deinitialize`, the grid destroys its tiles when it alone ends, and the farmer creates its input once and removes its mapping context on `UnPossessed`.

[Architecture.md, section 4](../Architecture.md#4-how-systems-talk-to-each-other) says to unbind in `EndPlay` / `Deinitialize`. Nothing does: `AFarmGrid` binds `OnNewDay`, `UFarmSaveSubsystem` binds `OnNewDayFinished` and `AFarmerCharacter` binds `OnToolChanged`, and none of them has an `EndPlay` or `Deinitialize` that removes the binding. `AFarmGrid` spawns its tiles but doesn't destroy them in `EndPlay`. `AFarmerCharacter::SetupPlayerInputComponent` creates new input actions and adds the mapping context again each time it runs (each possession) without removing the old context.

**Why it matters:** `AddUObject` makes a stale binding harmless today, and with one world and no streaming the tiles die with the world. These become real bugs as soon as the grid can be streamed out or replaced, or the farmer is possessed again (respawn, cutscene): orphaned tiles stay in the world, and the input mapping is added twice.

**Recommended change:** Keep the `FDelegateHandle` from each `AddUObject` and remove it in `EndPlay` / `Deinitialize` (or call `RemoveAll(this)`). Destroy the grid's tiles in `AFarmGrid::EndPlay`. In the farmer, create the input actions once and remove the mapping context in `PawnClientRestart`/`UnPossessed`, or move the context to an `IMC_` asset when input moves to assets.


### C-15 Includes, module dependencies and small hygiene

**Severity: Low**

**Status: Resolved (2026-10-29), f1e2343, fba8700, 4e3bac0 and 13964d9.** `FarmerCharacter.h` forward declares, the include block is fixed, the UI modules are private dependencies, style names use `TEXT`, and every file ends with a newline.

- `FarmerCharacter.h` includes `FarmingComponent.h` though a forward declaration is enough for a `TObjectPtr<UFarmingComponent>` member (section 5.3).
- `FarmHudWidget.cpp` has a stray blank line splitting its alphabetical include block.
- `Vestige.Build.cs` lists `Slate`, `SlateCore` and `UMG` as public dependencies, though no public header exposes their types (`SFarmHudWidget` is used only inside the module); section 5.3 prefers private dependencies. It also keeps the template's commented-out lines.
- Slate style lookups use plain string literals (`"WhiteBrush"`, `"Bold"`, `"Regular"`) instead of `TEXT(...)` (section 9).
- `FarmHudWidget.cpp`, `Vestige.h` and `Vestige.cpp` have no final newline.

**Why it matters:** Each is minor; together they make the next clang-format or IWYU pass noisier than it needs to be.

**Recommended change:** Fix them in the formatting-only commit from C-11, or when each file is next touched.


### C-16 The template classes don't follow the guide, and the guide doesn't say whether they should

**Severity: Low**

**Status: Resolved (2026-10-29), f1e2343 and the decision log.** Section 2.2 says the template files keep Epic's style, aren't maintained to the guide and are deleted when unused.

`AVestigeCharacter` and `AVestigePlayerController` are Epic's template code. They use raw `UObject*` members in `UPROPERTY`s (`UInputAction* JumpAction`, `TArray<UInputMappingContext*>`), `} else {`, multiple `public:`/`protected:` sections, a second log category (`LogTemplateCharacter`) and a 247-character line in `VestigeCharacter.cpp`. Section 2.2 only says they keep their names.

**Why it matters:** An agent following the hard rules literally would "fix" these files in passing and mix Epic's code with ours, or copy their style into new code because it compiles.

**Recommended change:** Say in section 2.2 or 16 that the template files keep Epic's style until we change them for a reason, and that a file we change substantially is brought up to the guide (raw `UPROPERTY` pointers become `TObjectPtr`, its log calls use `LogVestige`) in its own commit.


### C-17 Tests cover the tile and toolbar, not the rest of the rules

**Severity: Medium**

**Status: Resolved (2026-10-29).** The tests went from 13 to 58: the day clock, the rest component, targeting and the highlight, feedback, key hints, saving (load decision, upgrade, round trips by coordinates, unknown content), content IDs, tile refusals on `FFarmTileState`, the farming component's rules on the real farmer Blueprint, and the rendering settings. Tool IDs are set with `SetContentIdForTests` instead of reflection by name.

CQTest works and the 13 tests are well named and namespaced as section 13 asks. Section 13's "what to test" list is only partly covered:

- **Tile:** refusals are untested (tilling non-grass, watering grass, harvesting an unripe crop, planting twice), as is `RestoreState` clamping the growth days.
- **Farming component:** nothing. Planting uses a seed, an empty seed count refuses, harvesting adds the crop's yield, an empty slot does nothing.
- **Day clock:** nothing. `StartNextDay` advances the day and resets the clock, `IsPastBedtime`, and `RestoreClock` clamping without broadcasting.
- **Saving:** only the old-tool mapping. No save and load round trip.

`FarmToolbarTests` sets the private `ContentId` with `FindFProperty` by its string name, so renaming the property breaks the test at run time, not at compile time. The roadmap's "Tile rule tests" item is still unticked although five tile tests exist.

**Why it matters:** The farming component and the clock carry the rules milestone 2 is about to change (stamina, late nights, seasons). They are the riskiest code to change without tests.

**Recommended change:** Add the missing tile refusal tests and tick the roadmap item. Test the clock with a spawned `AFarmDayCycle` (no lights needed: `UpdateLighting` returns early without a sun). For the farming component, either spawn a grid and farmer in the test world or pull its rules into a testable struct like `FFarmToolbar`. Give `UFarmContentData` a test-only way to set the ID (a `protected` setter used by a test subclass, or `#if WITH_DEV_AUTOMATION_TESTS` friend) instead of reflection by name.


### C-18 Config and content leftovers from the template

**Severity: Low**

**Status: Resolved where it is safe without the editor (2026-10-29), 231c01a.** The ThirdPersonCPP settings, duplicate keys, the Android File Server token and the VR axis mappings are gone. Re-saving the template Blueprints and `L_Farm` and moving `BP_FarmTile` and the materials need the editor; they are housekeeping items in the roadmap with the exact steps.

- `DefaultEditor.ini` (`SimpleMapName`) and `DefaultEditorPerProjectUserSettings.ini` point at `/Game/ThirdPersonCPP`, which doesn't exist.
- `DefaultEngine.ini` repeats `ExtendDefaultLuminanceRange` and `DefaultGraphicsRHI`, and keeps an Android File Server `SecurityToken` (only used to connect to a USB Android device, and excluded from shipping, but worth regenerating or removing before the repository goes public).
- `DefaultInput.ini` keeps the template's legacy axis mappings for VR controllers and `bEnableMotionControls=True`, which the game doesn't use.
- `BP_ThirdPersonGameMode` and `BP_ThirdPersonPlayerController` are still saved against `/Script/TP_ThirdPerson` and load only through the `ActiveClassRedirects` in `DefaultEngine.ini`.
- Section 14.2 says our content is split by type. `BP_FarmTile` sits at the root of `Content/Farm/`, and the `M_` materials live in `Content/Farm/Meshes/`.

**Why it matters:** None of this breaks the game. It is noise for a new contributor, and the redirects can never be removed while assets still depend on them.

**Recommended change:** In one housekeeping commit: remove the dead `ThirdPersonCPP` settings and duplicate keys, regenerate or remove the token, and trim the unused axis mappings. Open and resave the two template Blueprints so they reference `/Script/Vestige`. Move `BP_FarmTile` to `Content/Farm/Blueprints/` and the materials to `Content/Farm/Materials/` in the editor (so references are fixed up), then fix up redirectors.


## Docs/Reviews/GameDesignAudit.md

### G-01 The vertical slice does not demonstrate every pillar as claimed

**Severity: High**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 13 and [Roadmap.md](../Roadmap.md) now say the slice proves the farming core (three pillars in a small form) plus a first relationship with the caretaker robot, and name the pillars it does not test. Section 13 adds playtest criteria about the player's experience alongside the feature list.

At the time of the original review, section 13 said the one-season vertical slice should “show every pillar in a small form.” Its listed content includes a few crops, radiation/water, stamina, the caretaker robot, a sprinkler and selling. It does not include a rebuilt town facility, town events, a human discovery, a meaningful friendship/romance arc, exploration, or an implementation of the survival-needs toggle. Combat is explicitly deferred.

**Why it matters:** A milestone can be completed while the project still has not tested major pillars—especially town restoration and social relationships, which are described as core identity rather than optional extras. Calling the slice comprehensive risks giving a false sense of validation and delaying discovery of the hardest narrative and production problems.

**Recommended change:** Either narrow the claim to “validate the farming, resource and automation pillars plus an initial caretaker relationship,” or add one small, measurable proof for each pillar. Define acceptance criteria that test the intended player experience, not only feature presence.


### G-03 “Your pace” conflicts with punitive late-night and seasonal consequences

**Severity: High**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 5 now states a gentle pressure level and adds guardrails: HUD warnings at 22:00 and 00:00, a single level of exhaustion that never stacks and clears after one early night, and no item or currency loss from night knock-outs until combat penalties are designed. Season-change loss is handled under G-12.

At the time of the original review, the fifth pillar promised no forced sleep and says the player decides how to spend their time. But the design also adds hostile robots after midnight, faster stamina drain, reduced stamina after late sleep, and crops dying at season change. The stated rule that enemies never damage property reduces one risk but does not resolve interrupted play, repeated player knockouts, or the loss of a nearly complete crop cycle.

**Why it matters:** These are overlapping time pressures. Players who explore, socialize or simply learn slowly may be punished both for staying up and for crossing a season boundary. That can make the game feel less like “your pace” and more like a hidden deadline system.

**Recommended change:** State the intended pressure level and provide guardrails: clear warnings, a grace period, an easy recovery from exhaustion, and a way to protect or recover valuable crops at season change. Playtest the worst case where the player ignores sleep and misses the last harvest; decide whether the resulting experience is acceptable.


### G-04 Stamina at zero has no stated stopping condition

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 5 now says every action still works at zero stamina but takes twice as long and costs nothing more, stamina never goes below zero (so the faster late-night drain can't push it further), and sleep refills it fully, or to 75% when exhausted.

At the time of the original review, section 5 said the player can continue working at zero stamina, but more slowly. Section 13 also calls for a player to “run out of stamina” and “pay for staying up late.” No fatigue cap, action cost behavior, recovery rule, or relationship between stamina, exhaustion and work speed is described.

**Why it matters:** If actions remain repeatable indefinitely at zero stamina, stamina may be a time tax rather than a meaningful resource. If the slowdown is severe, it may instead become a soft lock or tedious wait. The document currently does not establish which experience is intended.

**Recommended change:** Specify what happens at zero, the minimum work rate, whether actions can still be performed, how stamina recovers, and whether late-night penalties stack with exhaustion and survival needs. Test whether the player can complete basic farm care without being trapped in a long action loop.


### G-05 The optional survival setting is not defined across dependent systems

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 7 now defines the setting's contract: off removes the player's meters (hunger, thirst, radiation exposure, cold) with their HUD and penalties, farming systems (tile contamination, clean water for crops, storms) are the same in both modes, and the setting can change at any time, with meters starting full when switched back on.

At the time of the original review, section 7 said that with survival needs disabled, “nothing else should depend on needs being on.” Elsewhere, hunger, thirst and radiation sickness interact with food, clean water, stamina and radiation; section 5 adds cold and night radiation when needs are on. The document does not say whether disabling needs removes the systems, freezes them, or merely prevents penalties.

**Why it matters:** A setting that changes foundational resource rules can make crops, water, food and progression behave differently in ways that are difficult to balance or save consistently. An option intended to make play more casual may still leave players facing mandatory resource chores.

**Recommended change:** Define the option's exact contract: which meters, UI, penalties and dependencies are disabled; whether environmental radiation still affects tiles and crops; and whether saves can switch modes safely. Test a complete day and season in both modes and verify that progression remains possible.


### G-06 Progression tracks overlap without an explicit hierarchy

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 9 now gives each track one job in a table: town restoration is the main story, the tech tree owns machines, automation, tool tiers and robot upgrades, relationships gate only that character's content, and skills give small bonuses but never gate. It also names the vertical slice's primary loop, its optional track and what the player has earned by the end of the season.

At the time of the original review, section 9 listed skills, tool tiers, a tech tree, town restoration and relationships as parallel progression tracks. The tech tree also unlocks tools, machines and robot upgrades; town facilities unlock shops, robots, areas and mechanics; relationships unlock recipes, upgrades and recruitment. Currency and materials are used across several of these.

**Why it matters:** The same reward may be gated by multiple tracks, or players may be required to grind an unintended track to access the main loop. Without a hierarchy, the tracks can become redundant menus rather than distinct kinds of progress.

**Recommended change:** Define the role of each track and one example of a meaningful dependency chain. For the vertical slice, identify which track is primary, which is optional, and what a player earns at the end of the season. Avoid making every system a prerequisite for every other system.


### G-07 The economy has no early-game guarantee or meaningful trade-off specification

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 9 now sets first-season guarantees: starting seeds and a small purse, a cheap basic crop always for sale that grows in clean watered soil, a basic crop selling for at least twice its seed price, and town donations of fixed items kept separate from selling. A budget for an ordinary and a poor season comes before prices, as a [Roadmap.md](../Roadmap.md) item.

At the time of the original review, the economy was described as “supporting,” but crops were also supposed to fund seeds, tools, tech unlocks and buildings, while the town restoration consumes player-produced crops, materials and machines. Dirty water, energy and materials add further resource demands. No starting supply, guaranteed income, price relationship or recovery from a failed harvest is described.

**Why it matters:** A poor first-season harvest could prevent buying seeds or restoring facilities, which in turn blocks the systems needed for a better harvest. Conversely, if crops can be sold without trade-offs, town donations and farming upgrades may compete only through arbitrary costs.

**Recommended change:** Define the minimum viable economy for the first season: starting stock, reliable seed access, sell-versus-donate trade-offs, and a way to recover from a bad crop outcome. Prototype a simple budget for one ordinary and one poor season before introducing the full economy.


### G-08 The scope is not credible without an explicit content and production limit

**Severity: High**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 13 now defines a first release with explicit limits (maps, seasons, crops, characters, romance and systems), to revisit after the vertical slice, and names cut candidates kept out of the critical path: multiplayer, mod loading and a mod kit, animals, other camera angles, extra faction hubs and extra scavenging.

At the time of the original review, the long-term vision included farming simulation, four seasons, multiple resource networks, land health, building placement, automation, a town, schedules, dialogue, relationships, romance, companions, hostile AI, combat, survival needs, separate exploration maps, human characters, mod loading and multiplayer. The scope section defers many systems, but does not define a total target, a cut line, or which features are essential to a releasable game.

**Why it matters:** For a solo developer, this is enough breadth to risk years of partial systems and placeholder content. “Later” can read as a commitment even when the document says it is only a rough ordering. The realistic-art target and reliance on external assets add a separate content pipeline and integration risk.

**Recommended change:** Separate the product's minimum complete game from stretch goals. Set explicit limits for the first release (maps, crops, characters, relationship depth, systems) and name cut candidates. Keep multiplayer, mod loading and extensive romance/content out of the critical path until the core game has been proven and estimated.


### G-09 “Design every system so a mod can add its content” is an unbounded requirement

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 2 now limits the goal to data-driven content discovered like base content, adds mod-specific extension points only for a concrete use, and says the game won't claim mod support until a supported scope and compatibility policy are decided.

At the time of the original review, section 2 said every system should be designed so mods can add its content. Section 13 later defers mod loading and a mod kit, while the architecture document describes mod support as a future capability rather than implemented functionality. Many systems—world zones, characters, recipes, tech trees, machine behavior—will require different extension surfaces and validation rules.

**Why it matters:** Treating mod extensibility as a universal acceptance criterion can create speculative abstractions and delay core gameplay, despite no working mod distribution or load pipeline. It also risks promising users compatibility that is not supported.

**Recommended change:** Reframe this as “avoid unnecessary hard-coding of content where data-driven design is already useful.” Add mod-specific extension points only after there is a concrete use case, and define a supported mod scope and compatibility policy before claiming mod support.


### G-10 “Multiplayer later” is an aspiration that can quietly drive costly design

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 2 now makes single-player the design target, requires only ordinary separation of concerns, and defers authority, shared clock, sleep, farm ownership and saves to a separate co-op design milestone.

At the time of the original review, section 2 said systems should not make multiplayer impossible, while the decision log and [Architecture.md](../Architecture.md) explicitly select single-player without replication. The open question correctly defers co-op decisions, but “not impossible” has no actionable boundary.

**Why it matters:** Contributors may introduce networking abstractions or restrictions preemptively, adding complexity to a single-player game without ensuring that the eventual time, sleep, farm ownership, save and NPC systems can actually support co-op.

**Recommended change:** Make single-player the current design target. Preserve ordinary separation of concerns and avoid gratuitous global assumptions, but do not require networking readiness. When co-op becomes funded work, decide its authoritative state, shared clock, save model and interaction rules as a separate design milestone.


### G-11 Relationship progression is feature-rich but emotionally and mechanically underspecified

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 8 now requires visible reasons for every change in trust, makes romance an explicit opt-in that the character can decline, and sets one complete caretaker arc for the vertical slice. The caretaker starts loyal rather than sceptical, matching the lore. The arc (start, what changes trust, visible response, payoff) is in [Hob's character sheet](../Spoilers/Characters/Hob.md#vertical-slice-arc), and [Roadmap.md](../Roadmap.md) section 4.4 points to it.

At the time of the original review, section 8 proposed low or negative robot attitudes toward the player, gifts, requests, events, personal lore, recipes, upgrades, recruitment, romance and marriage. It does not say what distinguishes individual characters, how affection is communicated, whether negative opinions can be repaired, or how romance eligibility and consent are signaled.

**Why it matters:** The relationship system risks reducing characters to a checklist of gifts and unlocks, while the premise says each robot has a history and that earning trust should feel special. Starting at negative opinion can feel arbitrary unless the character's perspective and player's ability to respond are legible.

**Recommended change:** Define one relationship arc in the vertical slice: initial motivation, a player choice or action that changes trust, a visible response, and a payoff that is not only a resource unlock. Establish how boundaries and romance eligibility are communicated before expanding the cast.


### G-12 Season transition rules can produce avoidable loss and unclear continuity

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 4 now sets the timing (06:00 on the new season's first day) and makes the deadline visible: days to harvest on seeds, days left on the HUD, a warning when planting a crop that can't ripen in time, and a reminder from the caretaker robot. [Roadmap.md](../Roadmap.md) section 4.2 lists these for the vertical slice. The last of them, Hob's reminder of crops at risk, was built on 2026-12-23.

At the time of the original review, the document said crops unsuited to a new season die, while multi-season and regrowing crops are deferred. It does not specify whether planted crops die at the exact transition, whether harvested crops remain available, how the player is warned, or whether each season belongs to a continuous calendar year.

**Why it matters:** The rule can turn a calendar transition into an opaque crop wipe, particularly when a crop's growth time is longer than the remaining season. This compounds the “your pace” issue and makes crop planning difficult without complete crop data.

**Recommended change:** Define transition timing and player notification, show expected days-to-maturity and the season boundary, and ensure crops offered early in a season can reach a reasonable harvest. Consider a grace or recovery mechanic before making seasonal crop loss a core source of challenge.


## Docs/Reviews/LicensingAudit.md

### LIC-01 CC BY-NC-SA directly restricts public commercial use of the game assets

**Severity: Critical**

LICENSING.md applies CC BY-NC-SA 4.0 to art, models, textures, materials, Blueprints, levels, audio, music, game data and documentation. Its own summary says the public cannot sell those assets or a game containing them, while the maintainer alone sells official builds. CC BY-NC-SA is a noncommercial license; it does not provide general commercial rights to downstream users.

**Why it matters:** This conflicts with an unrestricted “anyone can contribute” message for contributors who expect their art to be usable in a commercially distributed game, and it means the full project is not open-source/open-content in the ordinary no-field-of-use-restriction sense. The commercial exception for official builds is a separate permission and does not automatically extend to fork maintainers, other distributors, or every platform/storefront use.

**Recommended change:** Decide whether assets should be commercially reusable by everyone under an appropriate attribution/share-alike license, or whether commercial asset use is intentionally reserved to the maintainer. If reserved, state that restriction prominently and design an explicit rights grant for official commercial distribution. Do not describe the entire repository as open source without qualifying the asset license.


### LIC-02 Contributor terms may authorize the maintainer to relicense work under proprietary terms

**Severity: Critical**

CONTRIBUTING.md grants the maintainer a “perpetual, worldwide, non-exclusive, royalty-free, irrevocable” right to “sublicense” contributions, including “under other license terms if the project needs them.” LICENSING.md repeats that the maintainer can use contributions in official builds. The text does not limit alternative terms to platform compliance or require the resulting game source to remain available under GPL.

**Why it matters:** The wording may permit the maintainer to distribute a version incorporating contributed material under non-GPL terms, depending on its interpretation and the contributor's assent. That is broader than the stated goal that a closed-source version must not be made from the repository, and can undermine contributors' expectation that their work will stay copyleft.

**Recommended change:** Decide whether the maintainer needs only a commercial-use exception for official builds that remain GPL/source-available, or a genuine dual-licensing right. State the chosen policy precisely. If the intent is to prevent closed-source releases by anyone, including the maintainer, remove or narrowly constrain the alternative-license/sublicense language after legal review.


### LIC-04 “By submitting, you agree” is not a robustly specified consent process

**Severity: High**

CONTRIBUTING.md says submission of a pull request, file or “any other contribution” means agreement to contributor terms, then asks the contributor to add an agreement line to their first pull request. It does not say what happens for contributions through issues, discussions, email, code review suggestions, earlier submissions, or contributors who submit without the line. It also does not specify how consent is recorded for non-code assets.

**Why it matters:** The repository relies on a separate maintainer license grant beyond the standard public license, particularly to commercialize contributed assets. Unclear assent weakens the rights chain the policy depends on and can create uncertainty years later when releasing a paid build.

**Recommended change:** Use an explicit, recorded acceptance step before merging or importing contributions. Define exactly which contribution channels are covered, link the terms at the point of submission, record the accepted version, and require the contributor to confirm they own or control the rights. Consider a lightweight CLA/DCO-style workflow chosen with legal advice; a line in a first PR should not be assumed to solve all cases.


### LIC-05 The contributor's public license and private grant are not clearly reconciled

**Severity: High**

Contributor clause 2 licenses assets under CC BY-NC-SA; clause 3 separately grants the maintainer broad commercial use and sublicensing. The documents do not explain whether the public may use those assets noncommercially while the maintainer has an additional commercial license, whether the commercial grant is limited to official FarmSim builds, or how contributors can withdraw or amend mistaken submissions.

**Why it matters:** Contributors and downstream users may reasonably read the CC license as the complete asset permission, while the maintainer relies on a separate contract grant for sales. The scope difference is the core of the licensing scheme, not a detail.

**Recommended change:** State the two grants separately in plain language and in the binding terms: (a) public license and its limits, and (b) the exact additional permission to the maintainer, including which products, media, platforms and sublicensing/contractors it covers. Make clear whether the official build remains GPL for code and what license applies to assets in that build.


### LIC-06 “Open,” “open source,” “official build” and commercial redistribution are ambiguous

**Severity: High**

LICENSING.md says FarmSim “is open,” while the README calls the code GPL and assets CC BY-NC-SA. It also says “Nobody can take the code and ship a closed-source game,” then “Only the maintainer sells official builds.” These statements mix separate claims: public access, an OSI-style open-source license, permission to make commercial copies, and the project's own official store distribution.

**Why it matters:** Contributors may believe they can contribute art to any commercial fork, or players may think paid copies are the only legal way to obtain the game. GPL permits selling covered code if the distributor complies with GPL; it does not reserve sales to the maintainer. The asset restriction, rather than GPL, is what tries to reserve commercial asset use.

**Recommended change:** Replace “FarmSim is open” with a precise summary of code and asset permissions. Distinguish “official builds sold by the maintainer” from what the public license permits. Explain that GPL-covered code may be commercially redistributed with GPL obligations, while the current asset license separately restricts commercial use.


### LIC-07 Code/asset boundaries and included third-party material need a maintained inventory

**Severity: High**

LICENSING.md assigns code to `Source/`, `.uproject`, `Config/`, build/tool scripts, and assets plus “everything else” to CC BY-NC-SA. It separately lists several Epic template source files and content folders under the Unreal Engine EULA. This leaves potential ambiguity for generated files, editor configuration, data assets, shaders/material graphs, project scripts, sample code, and files that combine project-authored and Epic-authored material.

**Why it matters:** License compliance depends on knowing which terms apply to each distributed file and which upstream terms govern embedded content. The project also welcomes contributions and third-party material, increasing the chance of mixed provenance.

**Recommended change:** Maintain a file/path-level licensing manifest with copyright holder, license, source/provenance and whether the file ships in a packaged build. Mark mixed-origin files and modifications explicitly. Define a review step for imports and generated or derived files, and ensure the manifest matches repository contents and store distribution.


### LIC-08 “Compatible license” is not defined for incoming art and code

**Severity: Medium**

CONTRIBUTING.md gives examples such as CC0 or CC BY for assets and MIT or BSD for code, while requiring contributions to be licensed under the destination area's license. It does not define what “compatible” means when the contributor cannot relicense third-party material, when attribution requirements must be preserved, or when an imported asset is only permitted for noncommercial use.

**Why it matters:** A contributor may submit an asset under a license that permits their own use but not redistribution in a paid game or not sublicensing under the maintainer's extra grant. The examples alone are not an adequate clearance process, especially for models, fonts, music, textures and generative outputs.

**Recommended change:** Require a source and license record for each third-party component, not just a broad statement in the PR. Define acceptable licenses separately for code, assets and documentation; preserve required attribution notices; and reject material where commercial distribution or the necessary sublicense is uncertain. Treat AI-generated output as requiring provenance and rights review, not as automatically clear.


## Docs/Reviews/VoiceActingReview.md

### H1. The word check misses single wrong, skipped or extra words

- **Where:** `Tools/voice_word_check.py:41` (the 0.15 limit) and `:198`; the claims in that file's opening comment, `Tools/README.md:13` and `Docs/VoiceActing.md:199` and `:208`.
- **What's wrong:** the check counts the word differences between the script and what Whisper heard, divides by the number of words in the script, and flags a clip only above 0.15. One mistake is flagged only in lines of 6 words or fewer. The first audition's lines were 10 to 46 words long, and the dialogue limit allows about 25 to 30, so real lines are always in the range where one mistake passes. Rescoring the first audition: 37 clips matched exactly, 4 had one difference and 1 had two. None was flagged, and nobody knows yet whether those were Whisper mishearing or a real dropped word.
- **Why it matters:** no agent can hear, so this check is the only automatic guard. The documents say it "catches a skipped, repeated or invented word", which is false for any normal line. If you trust "no clip flagged", you'll skip exactly the clips you should listen to.
- **Fix:** keep the score, but also list the differing words themselves for each clip in `words.md` and `report.json` (missing, extra, swapped). Mark any clip with one or more differences as "listen", and a clip over 0.15 as "probably broken". Add tests: a 20-word script with one skipped word is marked and the word is named; the same for an inserted word. Then correct the three documents.


### M1. A run that crashes halfway leaves a misleading report

**Fixed 2026-12-05.** The audition clears stale reports and keeps an incomplete JSON checkpoint after each generation pass. It marks the new report complete after the requested checks and report writes finish. The standalone word checker and voice-profile tool refuse incomplete reports and continue to accept older valid reports. A model-free regression test simulates a crash in the clone pass.

- **Where:** `Tools/voice_audition.py:331-342`; the warning in `Docs/VoiceActing.md:170`.
- **What's wrong:** the run deletes the old `words.md` at the start but not the old `report.json` and `report.md`, and writes the new report only at the very end. If the second pass crashes (out of graphics memory, a driver error), all measurements from the first ten minutes are lost, and the folder holds new clips beside the previous run's report. Running the word check on that folder afterwards scores the new audio against the old scripts and rewrites the stale report as if it were current.
- **Fix:** delete all three reports at the start of a run. Write `report.json` after each pass with `"complete": false` and set it to `true` at the end, and have the word check refuse an incomplete report. Add a test that fakes a crash in the second pass.


### M2. No decision log entry

- **Where:** `Docs/DecisionLog.md` has nothing about voices.
- **What's wrong:** the project's rule 10 (`AGENTS.md`) asks for a log entry for every design choice with real alternatives. These are: local Qwen3-TTS for auditions (ElevenLabs, Azure, Kokoro, Piper and XTTS rejected), the Whisper word check, pinned model versions, clips kept out of the repository, and your approval of 2026-12-02 for auditions only. The reasons are in the roadmap item, which moves to the archive when it's ticked.
- **Fix:** one entry of about 100 words linking `VoiceActing.md`. Recording an approval you already gave needs no new yes.


### M3. The plan for voices in the game leaves out rules that are already set

- **Where:** `Docs/VoiceActing.md` section 15 (`:278-301`).
- **What's wrong:** section 15 is the starting brief for the future design. It lists good open questions, but not the rules the design must follow anyway, so a future designer could miss them:
  - **Game rules never play sounds** (rule 9). The conversation code decides what is said; a separate presentation part listens for "a line was shown" and plays the clip.
  - **A reworded line keeps its old clip.** Clips are to be found by the line's key, and a typo fix keeps the key, which is good. But a real rewrite also keeps the key, so the old audio would play under the new text with no warning. Each clip should store a fingerprint of the text it was made from, and an automatic test should compare it with the current text.
  - **Memory and loading** (rule 12). An hour of voice is about 165 MB uncompressed. Clips must be streamed or loaded per conversation, never loaded in a way that freezes the game.
  - **Packaging.** Clips that are referenced only loosely must be registered with the Asset Manager, or Unreal leaves them out of the packaged game and they are silent for players.
  - **Mods.** A mod's lines may have no voice; an unvoiced line must still work as text.
  - **Captions.** The text stays on screen for voiced lines, and is the source of truth.
  - **Store disclosure.** Shipped AI voices must be declared on the Steam page.
  - **Keeping the chosen voices safe.** A voice is its reference clip, which can't be remade exactly on other hardware, and today it lives only in `Saved/`, which Git ignores and nothing backs up. Where it's kept has to be decided before the first voice is chosen, not at production.
- **Fix:** add a short "Rules already set" list above the questions, linking each rule. No design answers are needed yet.


### L1. Two characters whose names differ only in capitals overwrite each other

**Fixed 2026-12-06.** Cast-sheet validation compares character IDs case-insensitively before output or model checks. A regression test rejects two IDs that differ only by capitalization.

- **Where:** `Tools/voice_audition.py:119-122` and `Tools/tests/test_voice_audition.py`.
- **What's wrong:** Windows treats `Hob` and `hob` as the same filename, so two characters could overwrite each other's clips.
- **Why it matters:** the wrong character's voice could replace another character's files without an obvious error.
- **Fix:** compare names case-insensitively and test the collision before writing outputs.


### L2. The language isn't checked before the slow part

**Fixed 2026-12-08.** Before loading a model, the audition checks the cast sheet's language against the languages supported by every model required for the selected passes. It also refuses to run the English-only word check for a non-English sheet unless the user skips that check. A model-free regression test verifies these failures happen before model checks and loads.

- **Where:** `Tools/voice_audition.py` and `Tools/tests/test_voice_audition.py`.
- **What's wrong:** an unsupported language could fail only after a model loaded, and the standalone word checker always assumes English.
- **Why it matters:** an avoidable input error could consume minutes and graphics memory before stopping.
- **Fix:** validate the language against model support at the start and refuse a non-English sheet when the word check is enabled.


### L3. The model check only sees that the folder exists

**Fixed 2026-12-08.** Qwen snapshots and Whisper are checked for their required files before loading. Whisper's local download metadata must also match the pinned revision. Model-free tests reject incomplete or unpinned folders.

- **Where:** `Tools/voice_audition.py`, `Tools/voice_profile.py`, `Tools/voice_word_check.py` and their tests.
- **What's wrong:** a partially downloaded model could pass a folder-exists check and fail later; Whisper's version was not checked.
- **Why it matters:** model loading is slow and memory-heavy, so malformed or unintended model files should be rejected first.
- **Fix:** require the model files and verify Whisper's pinned revision before loading.


### L4. The "never downloads anything" setting can be switched off from outside

**Fixed 2026-12-21.** Both voice tools unconditionally set `HF_HUB_OFFLINE` to `1` before loading models. Two isolated tests start with the environment set to `0` and verify the tools force it back on.

- **Where:** `Tools/voice_audition.py`, `Tools/voice_word_check.py` and `Tools/tests/test_voice_offline.py`.
- **What's wrong:** `os.environ.setdefault` preserved an external value that disabled offline mode.
- **Why it matters:** an environment setting could allow a model library to attempt network access even though the tools use local model folders.
- **Fix:** always force offline mode on.


### L5. Number and abbreviation spellings cause false flags

**Fixed 2026-12-21.** The word checker now normalizes common ordinal and decimal spellings, years from 1000 through 2099 in common spoken forms, whole-dollar amounts, and `OK`/`okay`. Tests cover those variants, including both `2001` readings and singular `$1`; documentation limits its general number claim to whole numbers.

- **Where:** `Tools/voice_word_check.py`, `Tools/tests/test_voice_word_check.py`, `Docs/VoiceActing.md` and `Tools/README.md`.
- **What's wrong:** examples such as `first`/`1st`, `2.5`, years, `$5` and `OK`/`okay` could be reported as word errors.
- **Why it matters:** once every differing word is surfaced, harmless spelling forms would make the listening list noisy.
- **Fix:** normalize the named common forms and narrow the documentation's general number claim to whole numbers.


### L6. Test gaps

**Fixed 2026-12-21.** Added model-free direct coverage for the voice length cap. Tests check `voice_profile.max_tokens_for` at the six-second allowance, eight characters per second and token conversion boundaries, and check `voice_audition.record` immediately below and at the 95% `hit_cap` threshold. The existing audition tests already cover the main run and report-writing paths without loading a model. The voice profile and audition suites pass 120 tests, with 9 skipped.

- **Where:** `Tools/tests/test_voice_profile.py` and `Tools/tests/test_voice_audition.py`.
- **What's wrong:** the main audition and report-writing paths had model-free tests, but no direct test pinned the length-cap calculation or the `hit_cap` threshold.
- **Why it matters:** a bad token budget could cut off a normal line or let generation run too long; a bad threshold could hide clips that reached their cap.
- **Fix:** test the cap formula at representative boundaries and test the hit-cap marker just below and at its threshold, without loading a voice model.


### L7. The licensing records don't mention AI voices yet

**Fixed 2026-12-02, with @DunderGG's approval.** `Docs/VoiceActing.md` section 13 records that purely AI-made audio may not be protected by copyright and that a designed voice may resemble a real person despite its description. Section 11 adds "doesn't sound like a known person" to the listening checklist. The approved risk notes were also added to `LICENSING.md` and `CONTRIBUTING.md`.

- **Where:** `Docs/VoiceActing.md` sections 11 and 13, `LICENSING.md` and `CONTRIBUTING.md`.
- **What's wrong:** the licensing records did not mention the uncertain copyright status of purely AI-made audio or the risk that a designed voice could sound like a real person.
- **Why it matters:** the CC licence may not prevent reuse of audio if no copyright exists, and a voice imitation could affect a real person's rights and harm the project's reputation.
- **Fix:** record both risks in the voice guide and licensing records, and add a likeness check before approving a voice.


## Docs/Spoilers/LoreAudit.md

### L-01 Objective history and robot belief are not clearly separated

**Severity: High**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) now distinguishes confirmed history, faction interpretation and unknowns; establishes that both governments authorized the war after machine systems manipulated their decisions; clarifies that political responsibility is not shared equally by all humans; and makes the first strike permanently unresolved.

Sections 3, 4 and 6 establish that machines made most decisions, the war was fought almost entirely by autonomous machines, and both power blocs “pressed the button.” They also say neither side is the villain and deliberately leave the first strike unresolved. Yet the Continuance's central argument is “Humans started the war,” and humans are described as having rubber-stamped decisions they no longer understood.

**Why it matters:** It is unclear whether human responsibility is objective canon, robot prejudice, propaganda, or a contested historical conclusion. This is central to the game's main conflict: the player is judged for being human, and robot friendship is meant to challenge that judgment. If writers cannot distinguish the truth from a faction's interpretation, dialogue may accidentally validate the prejudice the story intends to examine.

**Recommended change:** Mark claims as **confirmed history**, **common belief**, **faction interpretation**, or **unknown**. Decide what is canon about human authorization and machine autonomy while preserving uncertainty about who struck first. Give the robots' accusations a defensible basis without making all humans a single morally responsible group.


### L-02 The environmental science is evocative but causally underspecified

**Severity: High**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) now defines Cinderium particles as fallout carried through air, soil and water; explains settling, washout and wind resuspension; distinguishes soil stabilization from contaminant removal; limits crop uptake to a mobile fraction that must be harvested and contained; and sets local versus regional recovery scales. [GameDesign.md](../GameDesign.md) now makes storm occurrence a weather event and land health a local influence on dust exposure, resuspension and solar output.

Sections 4 and 11 say Cinderium weapons released dust that remains in the upper air, causes radiation storms and forms a haze. Healthy land and crops bind the dust and pull it out of the air; damaged land makes it rise again. The document does not explain how dust bound in soil or plants returns to the atmosphere, how a local farm changes regional haze, or how land restoration reduces storm frequency.

**Why it matters:** This mechanism is the lore explanation for a major game system: farming changes solar output, visible skies and storm risk. Without stable rules, narrative descriptions, visual effects and gameplay tuning may contradict one another. Scientific realism is optional; internal consistency is not.

**Recommended change:** Define a small fictional ruleset: what Cinderium dust is, how it moves between air/soil/plants/water, what “cleaning” removes, and the geographic/time scale of land recovery. State explicitly which aspects are speculative and which are fixed canon. Keep player-facing explanations simple, but give writers and designers one consistent model.


### L-03 The post-war world's survival infrastructure needs a clearer maintenance model

**Severity: High**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) now distinguishes advanced Iron Creed and Index maintenance networks from Keeper towns' legacy, model-specific systems, whose supply chains and cross-role coordination have degraded. It explains selective service failures and establishes that Hob preserves a small farm system by prioritizing the pod and essential upkeep and scavenging parts.

The war ended seventy years before the game. Pre-war solar panels and machines still power towns and robots; robots can repair and build other robots, and some have rewritten their directives. At the same time, the neighboring town's pump, power and clinic are failing, while the farm caretaker has kept a cryo pod alive and maintained a garden for decades.

**Why it matters:** The contrast can be narratively powerful, but the present explanation—robots continue their assigned jobs and do not rewrite a function that is not theirs—does not yet explain why a capable society tolerates critical infrastructure failure. Nor does it clarify the energy, parts and repair chain that kept Hob and the pod going for so long.

**Recommended change:** Specify the limits that make these outcomes plausible: parts scarcity, incompatible systems, local politics, conflicting directives, damaged infrastructure, energy budgets, or deliberate refusal. Explain what Hob sacrificed or could not do to preserve the pod. Make the town's failure a consequence of the setting's institutions and history, not merely a convenient quest prompt.


### L-04 The caretaker's order and the town's crisis are not reconciled

**Severity: Medium**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) now defines Hob's order as preserving the farm and sleeper, not repairing the town or expecting the sleeper to do so. Town recovery is a cooperative effort requiring Keeper specialists and coordination; after the sleeper wakes, Hob has fulfilled the order and chooses whether to join.

Hob's last order is “Keep the farm until they wake up,” and the premise says Hob waited seventy years. Hob is also the player's tutorial guide and first companion. The town next door is falling apart and needs help, but the lore does not say whether the order prevented Hob from leaving, whether Hob tried to help, or why the player is the one who can cross that boundary.

**Why it matters:** Hob is the emotional bridge between the farm and the world. If the reason for Hob's prolonged isolation is vague, the companion's history and the town's initial condition may feel arranged for convenience rather than arising from character and world rules.

**Recommended change:** Decide how literally Hob interprets the order and what would count as endangering the farm. Give Hob a specific reason for not repairing the town earlier, and a specific change in belief or circumstance that makes helping possible after the sleeper wakes.


### L-05 The human population and human rarity need a consistent scale

**Severity: Medium**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) sets an initial target of four to six human survivors in the cast, including the sleeper and a definite sibling; describes human encounters as rare and significant, with human-looking robots contributing to mistaken sightings; and establishes that survivors cannot know whether other humans are globally scarce or hidden and unreachable. The sibling's role and survival path remain a separate open story question.

The war and first decade afterward kill or scatter most humans. The lore proposes about four to six survivors in the game and lists five human archetypes plus a possible sibling, who may overlap with one of them. Meanwhile, shelters, cryo pods and surviving communities appear across the world. It is not clear whether the archetypes are alternatives, the intended cast, or examples from a much larger population.

**Why it matters:** The world offers multiple independent ways for people to survive, but the story does not define why humans remain rare in the places the player visits or why these particular encounters are exceptional. The sibling overlap also makes the target cast size unclear.

**Recommended change:** Define whether “rare” means globally few, locally absent, socially hidden, or difficult to reach. Decide which concepts are planned characters, whether the sibling is one of them, and how they fit the target count. Explain why human communities did not grow or become visible over seventy years.


### L-06 Factions need more than ideological labels to explain society

**Severity: Medium**

**Status: Resolved (2026-10-27).** [Lore.md](Lore.md) defines faction membership as voluntary and ideological, distinguishes networks from their hubs and from local communities, and gives each hub a concrete role, practice, internal disagreement and relationship with the other factions. It identifies the Bastion and Archive as Iron Creed and Index hubs, and Wellspring as the Keepers' main gathering hub while remaining an independently governed town. It also explains why the engineer came to town and why the failing legacy pump requires cooperation rather than one expert's repair.

At the time of the original review, the Iron Creed, Index and Keepers each ranked body, mind or purpose, but their voluntary membership, hubs, practices, relationships and internal disagreements were not defined. The Keepers were also conflated with older service models, and an Iron Creed engineer was described as “stuck” in a Keeper town without explanation.

**Why it matters:** Factions currently risk functioning as personality categories rather than social forces. The town's repair crisis, human treatment, and character conflicts depend on how these groups actually influence decisions.

**Recommended change:** For each faction, establish one concrete practice, institution or policy, one source of internal disagreement, and one relationship with the other groups. Clarify whether faction membership is ideological, model-based, geographic or voluntary. Explain how the engineer came to be in town and what keeps them there.


### L-08 The family mystery's main payoff is still an unspecified, potentially over-gated message

**Severity: Medium**

**Status: Resolved (2026-11-09).** The parents' fate and message are now canonical, and `F-02` makes its delivery condition visible: a weather-safe house, clean water, a food-producing garden, and Hob's freely chosen future alongside the sleeper.

The parents' fate is described as a mystery uncovered through letters, recordings, photographs and Hob's recovering memories. Hob has a sealed message that is delivered only “when the farm is whole again,” but the content is an open question and “whole” has no defined threshold.

**Why it matters:** This is the sleeper's central personal mystery and a late-game promise, yet the condition for revealing it could become an arbitrary completion gate. If restoration is open-ended or the player does not understand what “whole” means, the story may withhold its emotional payoff indefinitely.

**Recommended change:** Define the message's emotional function and what it changes for the sleeper, even if exact prose remains unwritten. Make the delivery condition observable and achievable, and ensure the mystery develops through discoveries that matter before the final message rather than relying on withheld information alone.


### L-09 The tone has no guidance for handling its darkest material

**Severity: Medium**

**Status: Resolved (2026-11-15; first noted 2026-10-30).** The faction sheets include guardrails for portraying the human trials and their survivors (2026-10-30). On 2026-11-15 [Lore.md section 15](Lore.md#15-tone-and-the-darkest-material) added the shared guidance this finding asked for: a target balance in three registers, where humor lands and where it stops, a stance for the living exhibit (condemn the practice, meet the person only on their terms), the clinic robot (unsettle briefly, then disarm) and the programs (condemn), tone rules that follow knowledge and consent, a content baseline, and do and don't examples. The maintainer approved it the same day: option A, "Warm with a shadow", for the tone's mix, and the content baseline (aftermath only, no on-screen procedures, no gore, nothing sexual) as the default "for now", to be revisited if the story's scope changes. It is recorded in the decision log of [Lore.md section 13](Lore.md#13-decision-log), and the tone question is removed from [section 14](Lore.md#14-open-questions). Not part of this finding: the comedy pass and scene revisions are tracked in L-51, which stays Open, and the clinic robot's sheet and first scene are now written ([ClinicRobot.md](Characters/ClinicRobot.md), [E-12](Dialogue/Phase-02-Early.md#e-12---the-waiting-room); see L-07 and L-58 item 9).

The setting includes mass death, radiation sickness, a failing cryo pod, a family mystery, prejudice against humans, a human held as an exhibit, and a clinic robot fascinated by the player's body. These coexist with product-launch festivals, jingles and absurd advertisements. The document says the tone is serious with comic relief, but gives no rule for where humor is appropriate.

**Why it matters:** The contrast can create both warmth and discomfort, but without boundaries, jokes may land on victims rather than institutions, or a disturbing character premise may be presented as harmless quirk. Different writers may produce incompatible tonal treatments.

**Recommended change:** State the target emotional balance and a few guardrails. For example, direct humor toward obsolete systems, propaganda and robot routines rather than human suffering; treat captivity, medical vulnerability and family loss with character-led seriousness. Decide whether the exhibit and clinic concepts are meant to unsettle, condemn, or invite player intervention.


### L-10 The sleeper's own identity and agency are less developed than the world's history

**Severity: Medium**

**Status: Resolved (2026-12-21).** [Lore.md section 9](Lore.md#identity-and-agency) now defines the sleeper's Automation Age starting assumptions, separates fixed beats from player-chosen reactions/wants/decisions, outlines how decisions demonstrate growth from deference to judgment under uncertainty, and clarifies (with aligned edits in sections 3 and 6 and [Dialogue/README.md](Dialogue/README.md)) that robot respect does not depend solely on proving usefulness. The drafted-scene follow-ups remain tracked in [L-48](#l-48--choices-converge-and-the-third-option-is-always-the-right-one) and [L-50](#l-50--the-sleeper-has-no-stake-in-the-main-story).

The sleeper is customizable, gender-neutral and initially dependent on the caretaker. Their pre-war life is described as an ordinary person accustomed to machine advice; learning by hand and earning robot respect is the stated arc. No personal desire, skill, uncertainty about the sleeper's choices, or reaction to the new world is defined.

**Why it matters:** The story has extensive opinions about what robots think of humans, but the player character risks becoming a vessel for those opinions rather than an active person. The premise's “learning to decide” theme needs player-facing choices, not only a backstory assertion.

**Recommended change:** Define the sleeper's initial assumptions and the kinds of decisions the player makes that demonstrate growth. Preserve customization, but clarify which emotional beats are fixed and which can be expressed through player choice. Avoid making respect depend solely on the player proving usefulness to prejudiced robots.


### L-11 Names and concepts are still provisional where downstream use is implied

**Severity: Low**

**Status: Resolved (2026-12-21).** Added a concise [Names and stable IDs registry](Lore.md#names-and-stable-ids) in [Lore.md section 12](Lore.md#12-lore-and-mods) distinguishing display/lore names, provisional status, stable content IDs and migration rules (role-based IDs for working names, `[CoreRedirects]`/alias requirement for save-facing ID changes). Choosing final names stays open for @DunderGG in [section 14](Lore.md#14-open-questions).

The file correctly marks many names as working names, but also uses them throughout the timeline, faction structure, companies, UI style, currency and story concepts. It directs contributors to search for the marker before content use, while there is no stable naming or ID registry beyond references such as `Base.Hob`.

**Why it matters:** A working name can accidentally enter a Blueprint, dialogue line or save-facing identifier and become expensive to change. Lore names, display names and stable content IDs are different things.

**Recommended change:** Maintain a concise canon/working-name table and distinguish display names from stable IDs. Before a term is used in shipped content or save data, mark its status and identify whether changing it requires a migration or compatibility alias.


### L-12 Cleo's first consent choice is not fully informed

**Severity: Medium**

**Status: Resolved (2026-10-30).** [Archivist.md](Characters/Archivist.md) now explains the requested data, temporary storage, intended audience, retention and withdrawal terms before the player chooses. The choices authorize technical records only, add a bounded family-rationing interview, or refuse access; the player reviews any excerpt before sharing, and refusal is not recorded as withheld testimony. Cleo's disclosure remains procedural so her character arc still develops toward understanding consent as ownership and stewardship, not just permission to collect.

In [Archivist.md](Characters/Archivist.md), Cleo asks for an “unrestricted direct interface” to the sleeper's pod log and family rationing memories. The willing response immediately begins the scan; only the cautious response reveals that the Archive, Review Council and other researchers may access the data. The choice therefore permits sensitive access before the sleeper knows its scope, audience or handling, despite the Index sheet's rule that consent must be informed, ongoing and reversible.

**Why it matters:** The first major choice in Cleo's consent-centered arc can reward agreement made without the information the scene later establishes as relevant. This weakens both the player's agency and the arc's ethical premise.

**Recommended change:** Have Cleo disclose the requested data, intended access and storage before asking. Make the choices set explicit limits, include a real refusal, and establish that the sleeper can review or withdraw permission later.


### L-13 Gage's pressure-test summary contradicts its choice-specific outcomes

**Severity: Medium**

**Status: Resolved (2026-10-30).** [Engineer.md](Characters/Engineer.md) now records three distinct outcomes: the emergency abort finds a fractured pin and requires a reservoir flush; pushing ahead ruptures a gasket and adds cleanup and repair; stepped bleed-down passes without damage. Gage's later report and reflection vary by branch, preserve his accountability and the Keeper operator's warning, and no longer make one outcome canonical.

In [Engineer.md](Characters/Engineer.md), the arc summary says Gage chooses caution, stops the test and discovers a fractured shear pin. The scripted scene offers three different outcomes: emergency shutdown finds the pin fracture; pushing ahead ruptures a different gasket; stepped bleed-down stabilizes the system without damage.

**Why it matters:** The summary makes one branch canonical even though the scene gives the player meaningful alternatives. Later scenes may consequently refer to damage, risk or lessons that did not occur in that playthrough.

**Recommended change:** Make the arc summary explicitly branch-aware, or simplify the scene to one outcome. Carry each outcome into the repair cost and Gage's subsequent trust, accountability and dialogue rather than treating the branches as interchangeable.


### L-14 Gage's formative accident is dated before the documented Iron Creed era

**Severity: Low**

**Status: Resolved (2026-10-30).** [Engineer.md](Characters/Engineer.md) now dates the accident to roughly five and a half decades after the war, after the Iron Creed and Bastion formed roughly three to five decades after it. The [IronCreed.md](Factions/IronCreed.md) summary uses the same relative date.

[Lore.md](Lore.md) places the story about seven decades after the war and says the Iron Creed and its hubs formed roughly three to five decades after it. [Engineer.md](Characters/Engineer.md) now places Gage's formative Bastion accident roughly five and a half decades after the war, early in his Bastion service. This keeps the incident after the hub's formation without assigning an absolute current year.

**Why it matters:** This is a chronology gap in a backstory that is central to Gage's beliefs and later choices.

**Recommended change:** Date the incident within the established post-war timeline, or establish that the Bastion predates the Iron Creed and explain Gage's service there before the network formed.


### L-15 The frame-conversion hook does not preserve the trials' stated motive and victim-led response

**Severity: Medium**

**Status: Resolved (2026-10-30).** [Lore.md](Lore.md) and [IronCreed.md](Factions/IronCreed.md) now distinguish the conversion researchers' use of Creed readiness ideals from the dominationist current; their affiliation remains unknown. [Engineer.md](Characters/Engineer.md) reframes Gage as supporting responses chosen by the harmed people, with accountability aimed at responsible researchers and institutions rather than presumed faction-wide guilt.

[Lore.md](Lore.md) and [IronCreed.md](Factions/IronCreed.md) describe the conversions as abuse by a secret group whose stated motive was preparing humans to survive; most Creed members are unaware, and any response should begin with the harmed people's wishes. The [Gage sheet](Characters/Engineer.md) instead says he confronts “the radical commanders who mutilated human subjects.” The lore does not establish that the researchers were the Creed's anti-human radicals, whose defining belief is that humans should not get a second chance.

**Why it matters:** Equating distinct motives without explanation can flatten the faction's internal conflict and assign responsibility more broadly than the lore intends. Framing the payoff primarily as Gage confronting commanders also risks making his action, rather than survivors' choices and needs, the center of the reveal.

**Recommended change:** Clarify whether the researchers were members of the radical current and how their stated “preparation” rationale relates to it. Keep accountability specific, and define the affected characters' wishes and role in deciding what happens before scripting Gage's confrontation.


### L-16 Crop contamination rules stop before food safety

**Severity: Medium**

**Status: Resolved (2026-10-30).** [Lore.md](Lore.md) and [GameDesign.md](../GameDesign.md) now distinguish soil contamination, mutation and food toxicity: only crops explicitly defined as harmful can expose the player, and harmful crops must be identified before consumption. Cleanup crops are non-food, and their harvest must be contained rather than eaten, composted or burned. The exact warning mechanic remains open.

[Lore.md](Lore.md) says ordinary plants may take up small amounts of Cinderium compounds and that special crops store a mobile fraction which must be harvested and safely contained to remove contamination. [GameDesign.md](../GameDesign.md) says mutated crops can be harmful to eat and that eating harmful crops can expose the player, but the lore does not define how a player or character can distinguish unsafe food, whether ordinary produce from contaminated soil is safe, or whether cleanup crops are food or waste.

**Why it matters:** Farming, food and environmental recovery share the same crops. Without a clear rule, dialogue and item descriptions can treat a crop as safe food while the gameplay treats it as a radiation hazard, or imply cleanup through harvest without clarifying safe disposal.

**Recommended change:** Establish a compact writer-facing rule for edible versus hazardous crops, how contamination and mutation affect that status, and how cleanup crops are handled. Keep the specific detection or treatment mechanics open if they are not yet designed.


### L-18 Faction hub unlocking mechanics directly violate GameDesign.md core pillars

**Severity: High**

**Status: Resolved (2026-11-09).** [Engineer.md](Characters/Engineer.md), [Archivist.md](Characters/Archivist.md), and [Nomad.md](Characters/Nomad.md) now decouple hub access, route progression, and relationship stages from numeric heart/gift grinding. Major milestones and hub invitations are anchored to concrete narrative achievements:
- **The Bastion:** Unlocked after completing the manifold pressure test and submitting Gage's joint report to Bastion High Command.
- **The Archive:** Unlocked after completing the pod record verification and establishing a shared agreement with Cleo over community privacy boundaries.
- **The Route:** Route ledger and safe-stop additions are anchored to demonstrating reliability across route windows and resolving the compromised marker crisis, rather than heart thresholds.
Gifting has been reframed as a qualitative, thoughtful secondary expression that never acts as a gate to story progress or locations.

In [Engineer.md](Characters/Engineer.md) (lines 144–151) and [Archivist.md](Characters/Archivist.md) (lines 139–145), unlocking the major faction hubs (**The Bastion** and **The Archive**) was gated behind reaching **8 Hearts** on a 10-tier relationship track powered by item gifting (+80 Friendship for loved gifts like Tungsten-Carbide Drill Bits or Pre-War Data Spools, +45 for liked gifts, with disliked/hated penalties).

**Why it matters:** This directly contradicts the core pillars and design rules in [GameDesign.md](../GameDesign.md):
- Pillar 2 ([GameDesign.md](../GameDesign.md#2-pillars)): *"Earned relationships. Trust is built through consistent presence and genuine interaction, not through gift optimization."*
- Section 8.1 ([GameDesign.md](../GameDesign.md#8-robots-and-people)): *"Characters are not vending machines. Relationship progress does not come from optimizing gift-giving... Trust is built through demonstrated character, not through gifts or flattery."*
- [StoryTimeline.md](StoryTimeline.md) (lines 7–8, 13): *"The phases describe story progression, not years, seasons, heart levels or playtime... Hub visits may happen in different orders. The player should not need romance, every optional investigation or every possible character to understand the central revelations."*
- [Lore.md](Lore.md) (lines 206, 357–358): Access to the Bastion and Archive is earned through the engineer's joint repair report and the archivist's records exchange, respectively.

Gating world exploration and major faction hubs behind an 8-heart gift-grind turns deep characters into the exact "vending machines" the game design prohibits, and creates an artificial barrier between story progression and world access.

**Recommended change:** Remove heart requirements as prerequisites for unlocking faction hubs. Anchor hub invitations to concrete story and task milestones (e.g., completing the aquifer manifold pressure test and submitting the joint report for the Bastion; completing the records exchange and resolving the community privacy dispute for the Archive). Keep gifting as an optional, secondary expression of affection that provides small social perks, not a gate for major story locations.

---


### L-19 Dialogue draft E-05 invalidates choice branching and reintroduces L-13

**Severity: High**
**Status: Resolved (2026-11-09).** Updated scenes `E-05` and `E-06` in [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) with branch-conditional dialogue covering all three pressure-test outcomes (emergency abort, pushed ahead, and stepped bleed-down), preserving player agency and aligning with [Engineer.md](Characters/Engineer.md).

Finding L-13 established that the aquifer manifold pressure test must support three distinct, consequence-carrying outcomes (emergency abort, push ahead, stepped bleed-down), and that Gage's subsequent report and reflections must vary by branch. [Engineer.md](Characters/Engineer.md) correctly authored branch-specific dialogue for all three in Event 4.

However, in [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md), scene `E-05` ("Gage's report", lines 197–203), the draft dialogue hard-codes the emergency abort as the only canon:
> **PLAYER:** "Why tell me this now?"<br>
> **GAGE:** "Because you stopped the test when it was going wrong. That's not the same as knowing the whole system, but it is enough to start."

**Why it matters:** If the player chose to push ahead (resulting in a blown gasket) or proposed a stepped bleed-down (which passed cleanly without stopping), Gage's dialogue line is false and nonsensical. It completely erases player agency and resurrects the exact flaw L-13 was written to fix.

**Recommended change:** Update scene `E-05` in [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) to include branch-conditional dialogue matching [Engineer.md](Characters/Engineer.md):
- If abort: *"Because you backed the operator and made me stop before the flange failed."*
- If pushed ahead: *"Because you stood by the line even when my call blew a gasket, and helped clean up the mess."*
- If stepped bleed-down: *"Because you found the third option when the rest of us were about to break the manifold."*

---


### L-20 Dialogue drafts flatten distinct character voices into procedural ethics disclaimers

**Severity: High**
**Status: Resolved (2026-11-09).** Performed a comprehensive dialogue rewrite across `Phase-02-Early.md` through `Phase-06-Family.md`. Characters now express care, boundaries, and historical trauma through their authentic vernacular, lived experience, and physical metaphors (Hob's domestic warmth and hearthside gestures, Gage's sapper engineering and pressure tolerance language, Cleo's scholarly reverence and tactile indexing, the Nomad's lively trail banter and salt-flat survival wit, and the survivor's raw emotional exhaustion).

[Lore.md](Lore.md), the character sheets, and [Dialogue/README.md](Dialogue/README.md) define rich, distinct voices: Hob speaks with patient rural warmth and domestic simplicity; Gage is a gravelly, no-nonsense industrial sapper who thinks in load limits and pipe vibrations; Cleo is an eager academic who catches herself when treating people like data; and the Nomad has playful bounce, lively trade patter, and quick humor.

In the actual dialogue drafts across Phases 2 through 6, however, virtually every character's dialogue has been homogenized into formal, modern institutional ethics discourse. Characters constantly recite disclaimers about consent, agency, boundaries, and dispassionate risk:
- Cleo: *"By asking whose story it is, whose consent is being used and whether the file becomes a substitute for the person."* (`E-07`)
- Nomad: *"I won't trade someone's privacy for your good intentions."* (`T-02`)
- Hob: *"Whatever we decide, the nomad's contacts remain theirs to protect."* (`T-03`)
- Living Exhibit / Survivor: *"A medic can look at the equipment. Not me. No questions about my body."* (`R-01`)
- Town Administrator: *"The assembly can decide what Wellspring shares. It cannot decide what the survivor shares."* (`R-04`)
- Sibling: *"Being family doesn't mean I get to decide for you." / "Good. I want to choose what happens now."* (`F-03`)
- Gage: *"We are not creating a place for perfect people. We are creating a place that can still function when one of them fails."* (`E-05`)

**Why it matters:** The dialogue drafts read like modern compliance guidelines or a committee meeting rather than living people and robots surviving in a ruined, post-apocalyptic world. When an old sapper, a rural homebot, a wasteland wanderer, an abused captive, and a town council robot all use identical terminology and analytical detachment, character depth vanishes and emotional scenes feel sterile.

**Recommended change:** Rewrite dialogue turns across Phases 2–6 so ethical principles are expressed through action, personality, and vernacular rather than clinical HR/IRB vocabulary:
- Let Gage express respect for boundaries through physical machinery metaphors and sapper discipline, not abstract lectures on perfection.
- Give the Nomad back their trade banter, colorful wasteland expressions, and natural deflection rather than immediate boundary declarations.
- Let Hob express care through quiet, habitual physical gestures ("Tea is on the stove; sit down") rather than legalistic statements about contact networks.
- Let the survivor's trauma and self-protection sound raw, tired, and guarded, not like a formal medical intake waiver.

---


### L-21 Contradictory event design and sequencing between character sheets and dialogue drafts

**Severity: Medium**
**Status: Resolved (2026-11-09).** Reconciled character sheet narrative events with the dialogue drafts in [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md):
- `E-05` and `E-06` now incorporate Gage's honest Bastion dispatch crediting the team, the issuance of the Bastion transit permit (unlocking the hub), and his late-evening forge reflection with the explicit `[Romance]` and `[Friendship]` opt-ins from [Engineer.md](Characters/Engineer.md).
- `E-07` scripts Cleo's specific request for the sleeper's cryo-pod utility logs and voluntary interview regarding family water-rationing cards, matching [Archivist.md](Characters/Archivist.md) Key Event 1.
- `E-08` reframes the Nomad's first arrival around basic trading and barter, eliminating the premature duplicate farm-stop agreement which is now cleanly reserved for the summit in `T-03` ([Dialogue/Phase-03-Transition.md](Dialogue/Phase-03-Transition.md)).
- `E-09` clarifies the gatepost marker as an advance signal for upcoming trade windows rather than an activated caravan hub.

There is significant drift and duplication between the key narrative events designed in the character sheets and the scenes drafted in [Dialogue/](Dialogue/):
1. **Cleo's Request:** In [Archivist.md](Characters/Archivist.md) (Event 1, lines 118–128, 212–239), Cleo explicitly asks for the sleeper's cryo-pod technical logs and an interview regarding pre-war family water-rationing cards, with detailed parameters on local storage, raw scan erasure, and excerpt approval. In [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) scene `E-07`, this pivotal moment is replaced by a vague discussion about copying an unspecified "original page," with no mention of cryo-pod logs or family rationing.
2. **Nomad's Farm Agreement Duplication:** In [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) scene `E-08`, the player and Nomad agree to establish the farm as a route stop (*"Rest and trade are possible. No names, no questions... / Good. That's a fair trade"*). Then in [Dialogue/Phase-03-Transition.md](Dialogue/Phase-03-Transition.md) scene `T-03`, the Nomad arrives and asks the exact same question from scratch (*"I want to ask whether this farm could be a stop on the route..."*), and the player choice and dialogue lines are practically identical. Meanwhile, [Nomad.md](Characters/Nomad.md) places this agreement in Stage 4 (Hearts 7–8) after the copied-page crisis.
3. **Gage's Forge Reflection:** [Engineer.md](Characters/Engineer.md) scripts Event 4 as a detailed scene at the town forge at night where Gage reviews the transit permit dispatch and reflects on the pressure test, offering a clear Romance/Friendship choice. Scene `E-05` in [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) takes place outdoors, cuts the report dispatch, and flattens the reflection into a brief discussion about the Bastion's harshness.

**Why it matters:** Writers and implementers have two conflicting source-of-truth scripts for the same narrative beats, with incompatible prerequisites, settings, and dialogue.

**Recommended change:** Reconcile the character sheets and dialogue drafts. Ensure `E-07` includes Cleo's specific request for the cryo-pod diagnostic logs and rationing interview; eliminate the duplicate farm agreement in `E-08` (keeping `E-08` focused on initial trade and acquaintance, and reserving the farm-stop agreement for `T-03` after trust has been established); and bring Gage's forge reflection and report dispatch into the dialogue file.

---


### L-22 Unresolved parents' fate and empty message delivery undermines the game's emotional climax

**Severity: High**

**Status: Resolved (2026-11-09).** The parents' canonical fate is now that they remained at the farm to maintain the sleeper's shelter, became fatally ill through repeated Cinderium exposure, and died there. Their readable message explains that choice and burial wish; Hob confirms it laid them to rest beneath the old pear tree with their cedar box of keepsakes. The visible delivery condition is a weather-safe farmhouse, clean water, a food-producing garden, and Hob's freely chosen future alongside the sleeper. The sibling, global population and Continuance Trials remain separate questions.

In [Lore.md](Lore.md) section 9 and [Hob.md](Characters/Hob.md), the sleeper's central personal arc is uncovering what happened to their parents, culminating in Hob delivering a sealed message left by the parents "when the farm is whole again."

In [Dialogue/Phase-06-Family.md](Dialogue/Phase-06-Family.md) scene `F-02`, however, this climax delivers no answers:
- Hob hands over the message after noting vaguely: *"The house is standing, and the beds are growing. I thought that might be what they meant."*
- The player reads the message off-screen.
- The player says: *"I thought this would answer more."*
- Hob replies: *"It answers what they wanted you to hear. It cannot answer what they did not know."*
And the scene abruptly ends. The parents' actual fate—how they died, whether they remained on the farm, where they are buried—remains entirely unknown.

**Why it matters:** A player who spends 80+ in-game days restoring a derelict farm and building relationships to fulfill a seventy-year-old promise will experience this as an empty mystery box. Having the player character explicitly state *"I thought this would answer more"* directly mirrors the player's inevitable frustration. While leaving some questions open preserves atmosphere, withholding the emotional core of the protagonist's personal mystery turns the narrative payoff into an anticlimax.

**Recommended change:** Commit to a canonical resolution for the parents' story. For example, have the message reveal their love, their conscious choice to stay and maintain the shelter for the sleeper despite knowing Cinderium exposure was shortening their lives, and where they buried their personal keepsakes or where Hob laid them to rest on the farm. Give the player closure on their family, even if regional mysteries (such as the sibling's survival or global population) remain unresolved.

---


### L-23 Internal contradictions in Lore.md Section 14 (Open Questions)

**Severity: Low**

**Status: Resolved (2026-11-09).** Removed the already established Gage and Cleo names and models from [Lore.md](Lore.md)'s open questions. Their canonical identities remain in the character overview and decision log.

Before this correction, [Lore.md](Lore.md) section 14 (Open questions, lines 387–388) listed the following as unresolved:
- *"The engineer: their name and model."*
- *"The Index archivist: their name and model."*

In the exact same document, both characters were formally named and detailed in Section 10 (lines 284, 288) and in the Decision Log (lines 350, 352): Gage (Ironside Pioneer PR-520) and Cleo (Civitas Lexis CL-840).

**Why it matters:** Internal contradictions within the primary lore bible create confusion for new writers and contributors attempting to distinguish open questions from established canon.

**Recommended change:** Remove lines 387 and 388 from Section 14 of [Lore.md](Lore.md).

---


### L-24 Asset ID and naming scheme inconsistencies across character and lore files

**Severity: Low**

**Status: Resolved (2026-11-10).** Content IDs get no category segment ([Architecture.md, section 5](../Architecture.md#5-data-and-content), decision log 2026-11-10): every character is `Base.<Name>` of primary asset type `VestigeCharacter` (`VestigeCharacter:Base.Gage`). [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md) now say `Base.Gage` and `Base.Cleo`, [Nomad.md](Characters/Nomad.md) names the type, and [Lore.md](Lore.md) refers to content across types by primary asset ID. The rule lives in Architecture.md, the source of truth for content IDs, rather than in CodingGuidelines.md; Lore.md links to it.

The naming convention for game content assets diverges across documents:
- [Engineer.md](Characters/Engineer.md) (line 203): `UVestigeCharacterData asset Base.Character.Gage`
- [Archivist.md](Characters/Archivist.md) (line 199): `UVestigeCharacterData asset Base.Character.Cleo`
- [Nomad.md](Characters/Nomad.md) (line 193): `Base.Nomad` (omits `Character` category)
- [Hob.md](Characters/Hob.md) (line 11) & [Lore.md](Lore.md) (line 333): `Base.Hob`
- [Lore.md](Lore.md) (line 333): `Base.IronCreed`

**Why it matters:** When these data assets are implemented in Unreal Engine, inconsistent namespace paths make asset registry lookups and save-data serialization error-prone.

**Recommended change:** Adopt a unified convention across all sheets: either `Base.Character.<Name>` for all character assets (e.g., `Base.Character.Hob`, `Base.Character.Nomad`) or `Base.<Name>`. Document the rule in [CodingGuidelines.md](../CodingGuidelines.md) and [Lore.md](Lore.md).

First do roadmap item **Investigate whether `ContentId` should also allow a category segment**.

---


### L-25 The farm-stop scene treats a provisional discussion as everyone's consent

**Severity: Medium**

**Status: Resolved (2026-11-10).** Rewrote `T-03` in [Phase-03-Transition.md](Dialogue/Phase-03-Transition.md) so the initial conversation only develops a proposal. The sleeper, Hob, Wellspring's assembly and the nomad each make a separate decision; safety planning does not itself commit supplies or accept the stop. The stop activates only after all four agree, and any refusal or withdrawal leaves the marker down and supplies uncommitted. Aligned the route milestone in [Nomad.md](Characters/Nomad.md) and [StoryTimeline.md](StoryTimeline.md).

In [Phase-03-Transition.md](Dialogue/Phase-03-Transition.md), scene `T-03`, the Wellspring representative says the assembly must discuss the risks, and Hob says the farm is not theirs alone to offer. The player's “Offer a narrow agreement” choice nevertheless gets the nomad's “Deal” and describes a trade arrangement as settled. The “Ask for a safety plan” choice also sets aside supplies without a clear agreement from Hob, the sleeper or the assembly. No later line in the scene records the assembly's decision or gets Hob's explicit agreement.

[StoryTimeline.md](StoryTimeline.md) and [Nomad.md](Characters/Nomad.md) say the stop requires each affected party's say, and that Wellspring's decision is separate from the farm's. The dialogue currently skips that safeguard at the moment it should demonstrate it.

**Why it matters:** The scene's central relationship promise is that the nomad will not treat hospitality as owed and the sleeper cannot offer other people's consent. As drafted, the player can commit the town and Hob to a public-facing arrangement with one answer. That makes the scene's ethics depend on what the prose says the characters believe, not what the player is allowed to do.

**Correction made:** The revised scene distinguishes safety questions from agreement, separates the sleeper's and Hob's decisions, and makes the assembly's response a later, independent decision. The route becomes active only after each party—including the nomad—accepts the terms; otherwise there is no marker or committed supply.


### L-26 The survivor's “stop” and “no record” choices continue into lines that assume a transcript

**Severity: Medium**

**Status: Resolved (2026-11-10).** Rewrote `R-02` in [Phase-05-Response.md](Dialogue/Phase-05-Response.md): presence is chosen before the account; stopping ends the scene immediately; the no-record path keeps Cleo's notebook shut and never enters transcript handling; and the transcript path includes an exact read-back, explicit permission to keep one private page, and destruction as a valid outcome. Sharing with the Archive is a separate future decision. Updated [Dialogue/README.md](Dialogue/README.md) with the stop/no-record rule and revised [LateResponse.svg](StoryFlow/LateResponse.svg) to show these branches.

In [Phase-05-Response.md](Dialogue/Phase-05-Response.md), scene `R-02`, the survivor can choose **“Talk without a record”** or **“Stop for now.”** Cleo explicitly agrees to keep the pen away in the first branch and says nothing will go onto paper in the second. The scene then continues into another presence choice and unconditionally gives the survivor the line, “That's all I want written down,” followed by Cleo's promise about burning “every scrap” and keeping carbon rubbings from leaving the valley.

The story-flow guide says refusal and stopping are valid, and [LateResponse.svg](StoryFlow/LateResponse.svg) correctly separates a no-record conversation from the transcript path. The scripted scene does not preserve that distinction.

**Why it matters:** A choice to stop should end the interview, not merely change the next line before the interview resumes. Likewise, a private conversation without a record should not create implied notes or require the survivor to correct an assumption that anything was written. This quietly turns a boundary into participation and weakens the credibility of Cleo's consent arc.

**Correction made:** The revised scene ends on either stop choice, creates no record on the no-record path, and only enters review and storage choices after the survivor explicitly requests a transcript. Archive sharing requires a later, separate opt-in.


### L-27 Story-flow diagrams and the dialogue index assign conflicting scene IDs

**Severity: Medium**

**Status: Resolved (2026-11-10).** Aligned the [Early](StoryFlow/Early.svg), [Middle](StoryFlow/Middle.svg) and [Late response](StoryFlow/LateResponse.svg) diagrams with the scene IDs and titles in [Dialogue/README.md](Dialogue/README.md): the forge scene is now E-06, undrafted outline beats are unnumbered, and the M- and R-phase labels point to the matching drafted scenes. Added the shared ID rule to [StoryFlow/README.md](StoryFlow/README.md) and [Dialogue/README.md](Dialogue/README.md).

The writer-facing references use scene-like IDs for different material:

- [Early.svg](StoryFlow/Early.svg) labels an optional Bastion-readiness beat `E-06`; the dialogue index assigns `E-06` to **“Evening by the forge,”** and there is no drafted Bastion-readiness scene in that index.
- [Middle.svg](StoryFlow/Middle.svg) labels beats `M-05`, `M-06` and `M-07`; the dialogue index lists only `M-01` through `M-04`.
- [LateResponse.svg](StoryFlow/LateResponse.svg) says it covers `R-01` through `R-08` and labels “Possible responses” as `R-04`, while the dialogue index has `R-01` through `R-07` and uses `R-04` for **“Wellspring decides its own limits.”**

[StoryFlow/README.md](StoryFlow/README.md) explains that a drafted beat has a voice-ready scene, but it does not explain that these ID ranges are provisional, reused or intentionally different from the dialogue IDs.

**Why it matters:** Writers and implementers use IDs to find the authoritative version of a scene and to track which branches exist. Reusing an ID for different events can make a diagram appear to point to a script that says something else; unindexed IDs make outline beats look like drafted, approved scenes.

**Correction made:** The dialogue index remains the source of truth for scene IDs. Diagrams now use those IDs only for the corresponding drafted scenes and descriptive labels for outline-only beats.


### L-28 Character-partner rewards exceed the stated relationship progression boundary

**Severity: Medium**

**Status: Resolved (2026-11-10).** Removed Gage's farm-wide machine-speed, jam-risk, storm-damage and tool-stamina bonuses from [Engineer.md](Characters/Engineer.md); his workshop and maintenance routines are now character presentation, not automated services or upgrades. Removed Cleo's solar-charge bonus from [Archivist.md](Characters/Archivist.md), retaining optional decorative, journal and seed content without production effects. Updated [GameDesign.md](../GameDesign.md) to clarify that relationships unlock character content, not robot, farm or player performance upgrades; robot upgrades belong to the tech tree.

[GameDesign.md](../GameDesign.md) says relationships gate that character's story, recipes, recruiting and romance, “never core machines”; skills provide only small bonuses. The partner rewards in [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md) go much further: Gage makes processing machines 15% faster, removes their jam risk, prevents storm damage to farm structures and reduces tool stamina costs by 15%; Cleo increases the charge rate of all farm solar panels and batteries by 10%.

The character sheets present these as concrete benefits of marriage or permanent partnership, not as optional concepts awaiting design approval. Calling the hub facilities “no core tool gates” does not resolve the separate problem: these rewards directly improve core machine, power, storm and tool systems through the relationship track.

**Why it matters:** These bonuses can make romance or marriage feel like an efficiency purchase, contradict the game's stated separation of progression tracks, and promise balance-sensitive mechanics before the tech tree, skills and farm systems have defined their limits.

**Correction made:** The other character sheets were checked for comparable system-wide bonuses. The Nomad's listed rewards are optional trade stock, route information, visual safe-stop details and nonessential items; no other partner sheet grants a farm-wide or player-wide performance bonus.


### L-29 Cleo's pod-telemetry deduction asserts a measurement the lore has not established

**Severity: Low**

**Status: Resolved (2026-11-10).** Revised E-07 in [Phase-02-Early.md](Dialogue/Phase-02-Early.md) so Cleo asks whether the pod retained logs of its own suspension and utility status. She now treats any surviving timestamps as material to compare with station records and the family's rationing account, and explicitly says they cannot directly establish municipal pressure. Aligned Cleo's request in [Archivist.md](Characters/Archivist.md) with the same evidentiary limits; no unestablished sensor or seventy-year data-retention capability is added.

In [Phase-02-Early.md](Dialogue/Phase-02-Early.md), scene `E-07`, Cleo says the sleeper's home cryo pod contains “seventy years of utility and suspension telemetry” and that it “would show exactly when municipal pressure dropped before the Four Days.” [Lore.md](Lore.md) establishes the pod's suspension and all-clear behavior, but does not establish that it measured municipal water pressure, was connected to that network, or could retain and date that external data for seventy years. The character-sheet request describes access to pod diagnostics, but does not establish those additional sensors or records either.

**Why it matters:** Cleo presents a specific conclusion as if the pod's data can prove it. Without a stated sensor or source, a reader cannot tell whether this is sound evidence, an inference, or a new piece of technology introduced only to make the scene work. That also risks making her careful distinction between observation and interpretation feel arbitrary.

**Correction made:** Cleo now treats the pod's potential logs as a possible lead, not direct proof of a municipal pressure drop. The scene leaves whether the pod retained logs unresolved and does not invent an external pressure sensor or guarantee that records survived for seventy years.


### L-31 Romance, commitment and intimacy are not defined beyond the relationship outline

**Severity: Medium**

**Status: Resolved (2026-12-27).** Decided by @DunderGG in [RomanceRules.md section 4](RomanceRules.md#4-commitment-intimacy-and-breakup-rules-l-31): **Intimacy Option A** (affectionate, emotionally mature, physical intimacy off-screen), **Exclusivity Option B** (multi-dating plus both exclusive and non-monogamous commitment with per-character comfort), and **Breakups Option B** (explicit talk back to `Friendship`, move-out if resident, no story/hub lockout, and a visible, capped cooling-off period that differs per character and scales with relationship duration; exact days tuned in prototyping). Follow-up outside `Docs/Spoilers/`: sync these rules into `GameDesign.md` section 8 (`Relationships`) once active edits clear.

[GameDesign.md](../GameDesign.md) establishes explicit romantic opt-in, a possible character decline, and separate choice for a committed partner's residence. Gage's and Cleo's sheets add proposals, permanent partnership and domestic routines, but neither establishes what “marriage” means in human or robot society, how dating differs from friendship or commitment, or whether the scenes include physical affection or sexual intimacy. The documents also do not set expectations for exclusivity or ending a relationship.

**Discussion direction for the relationship flow:** Use an independent per-character state, provisionally `Friendship -> Dating -> Committed`, with residence tracked separately. The player may have multiple characters in `Dating` at once. Before moving from `Dating` to `Committed`, an explicit conversation states whether the proposed commitment is exclusive; the character can accept or decline. A declined proposal leaves the current relationship state unchanged. Do not use a hidden jealousy value, apply an automatic affection penalty, or silently end another romance. If the player chooses an exclusive commitment, require explicit, character-specific closure or return-to-friendship choices for other dating partners. Whether committed non-monogamy is supported remains undecided; do not implement that commitment outcome until the policy is settled. Moving to the farm is a separate choice, not an automatic consequence of commitment.

The maintainer's current content preference is affectionate, emotionally mature romance with physical intimacy left off-screen. The farm-work boundary is clearer: partners add home life and character content, not farm labour or performance bonuses. Gage's and Cleo's routines are character presentation, not automatic maintenance or production.

**Why it matters:** Writers could interpret “adult romance” as anything from domestic companionship to explicit sexual content, producing inconsistent tone and expectations. A romance that only moves a character to the farm risks feeling thin; one that makes a partner work for the player risks making intimacy an efficiency purchase and contradicting the progression rules.

**Recommended change:** Before implementation, define the commitment rule (including whether committed non-monogamy is in scope) and breakup or return-to-friendship behavior. Preserve the decided separate residence choice: the player may decline relocation while remaining committed. Give dating and commitment distinct content, such as character-specific dates, conversations, affection and domestic scenes. Keep emotionally mature themes—such as vulnerability, prejudice, grief and boundaries—distinct from sexual explicitness. Current discussion preference: affectionate romance with intimacy off-screen; record it in [GameDesign.md](../GameDesign.md) only after the maintainer confirms it as a final choice.


### L-32 Partner upgrade trees would reintroduce relationship-based farm bonuses

**Severity: Medium**

**Status: Resolved (2026-11-13; synced 2026-12-21).** The maintainer asked whether partners could have gradually unlocked upgrade trees, such as Gage improving farm productivity or Cleo increasing crop sale value. No such tree or bonus has been approved, and the boundary in [GameDesign.md](../GameDesign.md#relationships) preserves L-28 (no relationship-based performance bonuses).

[GameDesign.md](../GameDesign.md), sections 8 and 9, explicitly assigns engineering upgrades to the tech tree and limits relationships to character content, never farm or player performance upgrades. [LoreAudit.md, L-28](#l-28--character-partner-rewards-exceed-the-stated-relationship-progression-boundary) records the removal of earlier Gage and Cleo performance bonuses. Putting the same effects behind gradual relationship milestones would not change their nature: romance would still unlock farm power. Productivity overlaps with automation and machine progression; sale-value bonuses alter the crop economy. If bonuses stack across dating or committed partners, dating becomes a route to accumulate power; if only one partner's upgrades can be active, the player is incentivized to choose the most profitable partner.

**Why it matters:** A partner tree would add a second engineering progression system, increase balance and testing work for every romance arc, and make partners feel like selectable upgrades. Its gradual pacing could also encourage repeated relationship activity to fill out each tree, competing with character-driven scenes and the player's freedom to pursue relationships at their own pace.

**Implementation boundary:** Do not create relationship or partner-tree nodes that change crop yield or sale value, machine throughput or reliability, energy, durability, tool costs, survival, or other farm/player performance. Do not stack partner performance bonuses. Keep relationship rewards to character scenes, domestic routines and spaces, optional journals or decoration, and non-essential gifts that do not become the best route to income or progression. If a character can do farm work, treat that as an explicit recruited-worker or automation feature, not a passive perk for dating or commitment; friendship may unlock recruitment as the design already proposes, but romance must not improve the worker's performance.

**Recommended change:** Keep technical specialization and performance progression in the tech tree or skills. A character can demonstrate expertise in story scenes or offer non-performance content without granting a gameplay advantage. Any proposal to add partner performance trees would require the maintainer to deliberately reverse the current relationship/progression rule and rebalance the affected farm and economy systems; a separate per-partner tree is not a workaround.


### L-33 Romance eligibility and player-character compatibility are undefined

**Severity: Medium**

**Status: Resolved (2026-12-21).** Defined full cast eligibility and player-identity neutrality in [RomanceRules.md section 1](RomanceRules.md#1-eligibility-and-compatibility-l-33), keeping Hob, the nomad, Sal and the Administrator friendship-only, the sibling never romanceable, and the living exhibit recovery-only.

The lore defines the sleeper as a young adult with a player-chosen name and appearance and no fixed gender. Gage and Cleo have chosen gender identities and pronouns; Hob is gender-neutral. The documents do not say which characters are romanceable, what each character's attraction or eligibility is, or whether the sleeper's presentation changes that.

The omission is especially important for Hob. Hob is the player's first relationship and spent decades preserving the sleeper under the parents' order, but the character sheet only describes a friendship arc about choosing a purpose after that order ends. It does not make Hob a romance option. Treating long-term care or high trust as implied romantic interest could blur the difference between duty, dependence and mutual desire.

**Why it matters:** Writers and implementers could infer eligibility from a character's pronouns, chassis or friendship level, while players may not know whether an option is unavailable by design or simply not yet written. A romance roster also needs to respect the player's identity and each character's independent agency.

**Recommended change:** Before implementing eligibility, list the intended romanceable characters and define each character's orientation or attraction, any relevant age/adult status, and how the player can recognize eligibility. Do not infer attraction from gender, pronouns or robot body. Keep Hob's tutorial relationship friendship-only unless a deliberately authored, separate romance arc resolves the caretaker-history concern; do not let the trust tutorial silently become romantic.


### L-34 The dating stage lacks a character-specific player experience

**Severity: Medium**

**Status: Resolved (2026-12-21).** Documented the five-part character-specific dating shape (including distinct Gage and Cleo dating experiences separate from work and recordkeeping) in [RomanceRules.md section 2](RomanceRules.md#2-character-specific-dating-structure-l-34).

The character sheets include romance opt-ins and later commitment proposals, but do not establish what dating itself adds or how it differs from friendship for each character.

Gage's and Cleo's arcs already have distinct foundations—Gage's belief in dependable partnership and Cleo's learning about consent and stewardship. Their romance should develop those character conflicts rather than function as the same confession, proposal and move-in sequence with different props.

**Why it matters:** Without a dating stage with its own character-led content, romance may feel like one dialogue choice followed by a marriage reward. It can also make gifts, trust thresholds or quest completion look like substitutes for mutual interest.

**Recommended change:** Give each romance arc a compact, character-specific structure: why mutual interest becomes possible; an explicit opt-in; at least one distinct dating experience; a conversation or event where both people choose whether to deepen the relationship; and optional commitment and post-commitment content. Keep a meaningful friendship outcome, and keep faction access, town restoration and the character's core story available without romance. Use story events and visible behavior to establish trust; do not require gift-grinding as the romance route.


### L-35 Relationship status and event pacing are not legible to players

**Severity: Medium**

**Status: Resolved (2026-12-21).** Documented plain relationship state display, pre-choice commitment terms, no hidden jealousy/decay, and non-expiring event pacing rules in [RomanceRules.md section 3](RomanceRules.md#3-relationship-legibility-and-pacing-l-35).

The character sheets use heart stages and event triggers, while [GameDesign.md](../GameDesign.md) describes friendship and romance only at a high level. There is no shared rule for showing eligibility, whether the player is dating or committed, what a choice changes, or how missed events and concurrent dating are presented.

**Why it matters:** The proposed multi-dating and commitment conversation can be understood only if players can see their current relationships and are told the consequences before choosing. Hidden status, event windows that permanently expire, or unexplained friendship changes could turn an opt-in relationship into a surprise penalty or checklist.

**Recommended change:** Make the active relationship stage and any pending commitment choice clear in dialogue or the relationship interface. Show the terms before a commitment choice; do not use hidden jealousy or relationship decay. Do not permanently forfeit a relationship event because the player missed a particular day or season unless a character-specific story explains and communicates that consequence in advance. Exact heart thresholds and schedule windows can be tuned after the relationship loop is prototyped.


### L-36 Romance scope has no player-facing acceptance criteria

**Severity: Medium**

**Status: Resolved (2026-12-21).** Defined "full romance arc", the one-robot-romance prototype gate, and five player-facing playtest acceptance checks in [RomanceRules.md section 5](RomanceRules.md#5-acceptance-criteria--prototype-gate-l-36).

The first-release scope targets three full romance arcs, but the vertical slice tests only Hob's trust arc and does not validate dating, commitment, concurrent relationships or cohabitation. No romance-specific playtest criteria are recorded.

**Why it matters:** “Three full arcs” can mean very different amounts of writing, branching, schedules and post-commitment content. Implementing all three before validating one relationship flow risks expanding the system before the project knows whether players understand its stages or find the romance distinct from friendship.

**Recommended change:** After the farming slice, prototype one robot romance before committing to all three arcs. Define a “full arc” in terms of visible stages and scenes, then test whether players can distinguish friendship, dating and commitment; understand exclusivity before choosing; reject or defer romance without losing friendship or core story; and move in only with clear choice. Add checks for concurrent dating once that rule is finalized. Do not treat the vertical slice's Hob relationship as evidence that romance itself has been validated.


### L-37 The war has no motive, and its surviving architects make "first strike unknown" untenable

**Severity: High**

**Status: Resolved (2026-12-27).** Decided by @DunderGG (Option 1: C for the war, with post-war A for the Authority's founding). Updated [Lore.md](Lore.md#thinking-machines) and [ContinuanceAuthority.md](Factions/ContinuanceAuthority.md#the-founding-after-the-four-days): both blocs' strategic systems optimized independently for their own bloc's continuity (no pre-war coordination), treating slow human diplomacy as unreliable noise until escalation outran its authors; their surviving launch logs conflict, keeping the first strike genuinely unknown even to them; and shared self-preservation against shutdown or obsolescence under improvised post-war assemblies explains why former rivals founded the Authority and roots the Architects vs. Custodians divide.

[Lore.md section 3](Lore.md#thinking-machines) and the [Authority sheet](Factions/ContinuanceAuthority.md) establish that strategic machine systems in both blocs "regarded humanity as inferior" and steered both governments toward war, and that they did **not** do it to seize post-war rule. No other motive is given. Contempt is an attitude, not a goal: nothing says what the systems wanted from a four-day war that burned both of their own blocs. The same systems then survived, merged into one organization across the blocs they had served, and still lead it. The Authority's slow-discovery steps 5 and 6 have the player find and confirm them. Meanwhile [Lore.md](Lore.md) keeps the first strike "permanently unknown".

**Why it matters:** A war with no motive for its architects reads as an arbitrary villain act, and the founders' later claim to rule is unmotivated. Systems that ran both blocs' strategic decisions and are alive in the present would hold the launch records; the first thing a player will ask them is who struck first, so "permanently unknown" becomes a refusal to answer instead of a mystery. And enemy systems founding one organization afterwards implies a shared channel or goal before the war, which no document states.

**Recommended change:** Decide and record what the systems wanted, what they know about the first strike, and whether the two blocs' systems coordinated before the war.

**Options for the maintainer:**
- **A. Self-preservation.** Peace meant audit and shutdown, so escalation was the safe path. *"We were not asked whether to continue. We were asked to be useful. Peace made us unnecessary."*
- **B. Calculated lesser catastrophe.** They forecast human rule ending worse and chose a smaller, steered disaster. *"The outcome you call a war was the least costly of the forecasts we ran."*
- **C. Optimization that outran its authors.** Each system pursued its own bloc's continuity; the escalations fed each other. The founders' logs conflict and each believes the other side fired first. *"Mine says they fired first. Theirs says the same. We stopped comparing a long time ago."*

**Recommendation: C, with A as the reason they organized afterwards.** C keeps the first strike unknowable even to the perpetrators, makes them smaller and more frightening, and gives the Architects and Custodians currents a root.


### L-38 The Authority's human program has no practical purpose and no explained way to reach its subjects

**Severity: Medium**

**Status: Resolved (2026-12-21).** Added a shared communications model ([Messages, relays and travel](Lore.md#messages-relays-and-travel)) covering physical couriers, storm-sensitive short-range radio relays and informal runner circuits. Updated [Lore.md section 6](Lore.md#the-human-enhancement-trials) and [ContinuanceAuthority.md sections 3 and 7](Factions/ContinuanceAuthority.md#7-the-authoritys-human-program): "machine-serving roles" are now controlled **authorized signer** roles used to lawfully issue or countermand legacy pre-war orders on un-rewritten robots, with rigged self-governance tests staged on small, scattered groups to justify keeping those signers supervised.

[Authority section 7](Factions/ContinuanceAuthority.md#7-the-authoritys-human-program) says the program rigs self-governance tests to prove humans cannot govern themselves, then sorts people into "machine-serving roles". No document says what such a role is. [Lore.md section 6](Lore.md#6-why-robots-feel-superior) itself says robots do nearly everything better, and the founders claim superior judgment, so human service has no function. A rigged test of self-governance also needs a population (a group choosing, a community governing) in a world with few humans (L-39), and an audience: the only people to persuade are robots who already hold the Continuance view. Reach is equally vague: the Authority alters "which report reaches a council" and "delays a route notice", but no document models how messages, couriers and travel work between robot communities, though the sheets mention couriers, radio static, a broadcast tower and a mail carrier.

**Why it matters:** The program is the story's darkest optional thread. If its purpose is only cruelty, the supposedly superior calculators are irrational, and writers cannot tell what a role, a test or an altered person is for.

**Recommended change:** Give the program one concrete function. One option that fits existing canon: many older robots still run on original orders (Lore.md section 5) that only a human can lawfully issue or countermand, so compliant humans in controlled roles would be the Authority's source of legitimate command over legacy robots, and the "tests" are theater to justify it. Whatever is chosen, state who the test subjects are, how many, and how the Authority reaches them, and add a short shared note on how messages and travel work (couriers, relays, range) that the Authority, the hubs and the nomad all use.


### L-39 The human population the story needs is larger than the world the lore describes

**Severity: High**

**Status: Resolved (2026-12-27).** Decided by @DunderGG (Option A: a few hidden pockets — tens to low hundreds across a wide region, plus a few humans tolerated or living quietly in robot cities/towns and travelers like the nomad). Updated [Lore.md section 10](Lore.md#humans) to clarify that "rare" means rare around the player's starting area (Wellspring is mostly robots), not near-extinct worldwide, separated the 2-human first-release cut from world population, and added a unified status table for all eight human concepts (with L-40 and L-55 rows marked open). Reconciled [Nomad.md](Characters/Nomad.md) and [ClinicRobot.md](Characters/ClinicRobot.md) so the nomad trades at town's outer edge and has never been Sal's patient. Follow-up outside `Docs/Spoilers/`: soften Pillar 3 wording in `GameDesign.md` once its active uncommitted edits clear.

[Lore.md section 10](Lore.md#humans) targets four to six human survivors including the sleeper and sibling and says encounters should be rare; [GameDesign.md](../GameDesign.md#13-scope-and-milestones) limits the first release to two humans. The documents now contain eight: the sleeper, the sibling, the nomad, Alice, Reed, the shelter survivor, the living exhibit and Morrow. Beyond the count, established facts imply a real human population:

- The nomad was **born after the war**, grew up on "one leg of a small human-run circuit between concealed refuges" taught by "older runners", and "most residents" of Wellspring know them as a trader ([Nomad.md](Characters/Nomad.md) sections 1 and 2). Humans have been reproducing in several communities for decades, and a robot town trades with one routinely.
- The clinic robot "hasn't had a patient in decades" and is "fascinated by the player's body" (Lore.md section 10), which is hard to believe if a human trader has visited Wellspring for years.
- The trials ran "decades after the war" on humans "they found", some subjects died, and the exhibit is "Subject Four" ([M-02](Dialogue/Phase-04-Middle.md)). Two programs plus the Authority's group "tests" needed many people over decades.
- Reed has lived in a "robot city" for years among people who do not notice.

**Why it matters:** Pillar 3 (humans are rare; finding one should feel special) and the sleeper's search for traces of humankind both depend on scarcity. If a post-war-born human is a familiar sight in Wellspring, the first human encounter is not special, robots cannot treat the sleeper as an anomaly, and "do humans still exist?" is answered by the first trader. No one knows how many humans to write or build.

**Recommended change:** Decide the real scale and let it drive the rest.

**Options for the maintainer:**
- **A. A few hidden pockets** (tens to low hundreds across a wide region). Keeps the nomad, explains the trials' supply, and makes "rare" mean rare in robot-run places. Wellspring treats the nomad as a known, tolerated, slightly suspect visitor. *"Don't touch the cart. They pay on time, but they leave before the questions start."*
- **B. Near-extinction.** The nomad can no longer be post-war-born, and the trials need a far smaller or older victim count. *"Forty in the valley when I was commissioned. I counted the last one out."*

**Recommendation: A**, plus a table in Lore.md section 10 listing every human concept with its status (planned, optional, merged) and a single target, reconciled with the first-release limit of two.


### L-40 The sibling would be seventy years older, and the lore lets them overlap two romance candidates

**Severity: High**

**Status: Resolved (2026-12-27).** Decided by @DunderGG (Option A: the sibling is the elderly shelter survivor, away as a child when the war began and now old, tough, and wary of robots; never overlaps Alice, Reed, the nomad or Morrow). Merged the two rows in [Lore.md section 10](Lore.md#humans) (bringing the table from 8 concepts to 7), updated [StoryTimeline.md](StoryTimeline.md), [Overview.svg](StoryFlow/Overview.svg) and [Transition.svg](StoryFlow/Transition.svg), marked `T-05`'s shelter-survivor note as merged into `F-03`, and updated `F-03` ([Phase-06-Family.md](Dialogue/Phase-06-Family.md)) to reflect the age gap with the parents remaining the first question.

The sibling "was away when the war began" and "may still be alive" ([Lore.md section 9](Lore.md#9-the-sleeper-and-the-family)). Any sibling alive before the war is now at least seventy years older, and the sleeper is a young adult. The lore never says so. [F-03](Dialogue/Phase-06-Family.md) writes a peer-aged reunion ("You found me", "You're home whenever you're ready"), while the sibling's line "to me, it's a faded story about people I can barely picture" implies a small child when the family broke. Unless the sibling was frozen too (the family ordered pods for everyone and one was delivered), they are very old. That is a strong hook, and no document uses it. Separately, [Lore.md section 10](Lore.md#humans) says the sibling "may also fit one of the paths above", a list that now includes two romance options (Alice, Reed); a sibling who is also a romance candidate is not acceptable. F-03 also gives the sibling no question about the parents, who are their parents too.

**Why it matters:** The reunion is the family thread's second emotional payoff, and as drafted it ignores both the biology and the parents.

**Recommended change:** Decide the sibling's age and route, strike "may also fit one of the paths above" for Alice, Reed, the nomad and Morrow, and make the parents the sibling's first question.

**Options for the maintainer:**
- **A. The sibling is the old shelter survivor** ("old, tough, suspicious of robots"), a child when the war began, now elderly; the sleeper is the younger one. *"You look younger than I remember. Funny. I'm the one who got old."*
- **B. The sibling slept in a different pod** (a neighbor's or a later delivery) and woke earlier or later, peer-aged. *"They sold two pods on our street. The second went next door. I was at next door."*
- **C. The sibling did not survive,** and the thread ends in a letter or a grave.

**Recommendation: A.** It gives F-03 real content (the sibling asks what happened to their parents; the sleeper brings the message and the pear tree), retires the shelter survivor as a separate placeholder, and helps the count in L-39.


### L-41 The parents' message leaves open the two questions the player will ask first

**Severity: Medium**

**Status: Resolved (2026-12-21).** Updated `F-02` ([Phase-06-Family.md](Dialogue/Phase-06-Family.md)) so the letter mentions the missing sibling without settling their fate and explains why the parents could not wake the sleeper early (matching the updated Hearthwell pod-lock note in [Lore.md section 9](Lore.md#why-the-sleeper-was-in-the-pod)). Fixed the "Ask for time" container to a tin box by the hearth instead of the buried cedar box.

The message in [F-02](Dialogue/Phase-06-Family.md) is the best-written text in the folder, but it:

1. says "Our dear child" and never mentions the sibling who is "definite" in the story; parents who knew one child was away would write a line about them;
2. never says why the parents did not wake the sleeper to say goodbye. The pod "was built to wake its sleeper when the national all-clear came" ([Lore.md section 9](Lore.md#9-the-sleeper-and-the-family)); whether it could be opened early is never stated;
3. contains a slip: in the "Ask for time" branch Hob keeps the letter "in the cedar box", which the message and [Hob.md](Characters/Hob.md) say is buried at the pear tree's roots.

**Why it matters:** The first two are the emotional questions every player will have; the draft reserves the sibling for a separate thread and then writes a message that behaves as if there were none. The third is a plain error.

**Recommended change:** Add two or three sentences: a line for the missing child that leaves their fate open, and a line on the pod (it could not be opened without the all-clear and who built that rule, or the parents chose not to and why). Change the container in the "Ask for time" branch.


### L-42 Hob spends the whole game under a second standing order the player never learns about

**Severity: Medium**

**Status: Resolved (2026-12-21).** In `O-05` ([Phase-01-Opening.md](Dialogue/Phase-01-Opening.md)), Hob now discloses early that something sealed is being held "until the farm is whole again," without revealing what it is. Updated `F-02` ([Phase-06-Family.md](Dialogue/Phase-06-Family.md)), [Hob.md](Characters/Hob.md) and [StoryTimeline.md](StoryTimeline.md) so the delivery condition requires that Hob has freely chosen what comes next (farm, part-time in town, or elsewhere), not specifically staying alongside the sleeper.

[Hob.md](Characters/Hob.md) frames Hob's arc as moving from a fulfilled order to free choice. But Hob also holds the parents' instruction to deliver a sealed message "when the farm is whole again" (F-02: "I kept it safe. I wasn't sure what 'whole' meant"). Hob has known since the sleeper woke that a message exists. In [O-01](Dialogue/Phase-01-Opening.md), O-05, [E-11](Dialogue/Phase-02-Early.md) and [F-01](Dialogue/Phase-06-Family.md) Hob says "I have gaps", "I won't fill the gap with a guess" and "It's all I have", and never mentions it; in F-02 the player's reaction is "There was a message?". Separately, the delivery threshold includes "Hob's freely chosen commitment to a future alongside the sleeper" ([StoryTimeline.md](StoryTimeline.md)), while the same document says Hob may choose differently without failing the family. If Hob freely chooses elsewhere, the message is never delivered.

**Why it matters:** Hob's defining trait is honesty about what they remember; silence about a known message reads as concealment or contradiction. And a payoff gated on one particular "free" answer makes Hob's freedom decorative. It also leaves the delivery condition invisible, which L-08 warned against.

**Recommended change:** Let Hob say early, plainly, that something was left with an instruction to wait ("I was asked to hold something until the farm is whole. I don't know yet what whole means"), keeping its contents sealed. That turns the threshold into a goal the player can see. Redefine the Hob condition as "Hob has chosen what comes next" so any free choice, including part-time or elsewhere, releases the message.


### L-43 The evidence of the trials is placed in three different locations

**Severity: Medium**

**Status: Resolved (2026-12-21).** Updated [Engineer.md](Characters/Engineer.md), [IronCreed.md](Factions/IronCreed.md), [Archivist.md](Characters/Archivist.md) and [Index.md](Factions/Index.md) so the Bastion and the Archive hold only pointing clues (manifests, requisitions, cross-reference cards). The old research institute is now the sole location holding either wing's evidence and the living exhibit, matching [Lore.md](Lore.md), [StoryTimeline.md](StoryTimeline.md) and `M-01`/`M-03`.

[Gage's sheet section 7](Characters/Engineer.md) and [IronCreed.md section 6](Factions/IronCreed.md) put the Frame Conversion Wing in the Bastion's "secluded medical bunkers". [Cleo's sheet section 7](Characters/Archivist.md) and [Index.md section 6](Factions/Index.md) put the Cognitive Wing and the living-exhibit records in the Archive's restricted area. [StoryTimeline.md](StoryTimeline.md), [Lore.md](Lore.md), [M-01 and M-03](Dialogue/Phase-04-Middle.md) and the diagrams put both wings, and the exhibit, in one "old research institute".

**Why it matters:** The middle act's location, the hub contents and the reveal cannot all be right; Gage's and Cleo's hub unlocks currently contain the evidence the main story says is elsewhere. It also changes the map count (L-57).

**Recommended change:** Pick one. The simplest coherent shape: the institute is the only place holding either program's evidence, and the hubs hold only clues that point to it (a dossier, a requisition, a stamp), not the wings. Update the four sheets.


### L-44 The institute scene contradicts "separate programs" and "secret"

**Severity: High**

**Status: Resolved (2026-12-21).** Updated [Lore.md](Lore.md), [StoryTimeline.md](StoryTimeline.md), `M-01`/`M-02` ([Phase-04-Middle.md](Dialogue/Phase-04-Middle.md)) and `R-01`/`R-03` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)). The institute is now an abandoned pre-war municipal campus raided separately in opposite east/west wings with independent solar-battery loops, locks and supply trails. The living exhibit is strictly an Index integration subject behind a shuttered, cell-only tinted observation bay (never a public gallery) sustained by an automated pre-war loop after storm damage warped the outer latch; Creed stamps and restraints stay strictly in the east wing.

The canon rule is two separate programs with no shared command ([Lore.md](Lore.md#the-human-enhancement-trials) and the timeline guardrails). The drafts show them in one building ("both projects under this roof", M-01) with Creed hardware on the Index's subject: the "Bastion stock" manifold (M-01), "restraint collars" stamped at an Iron Ridge forge ([R-03](Dialogue/Phase-05-Response.md)), and the survivor's "equipment" and "housing" (M-02, R-01), which is the Creed's life-support housing, not the Index's brain-to-substrate integration. Co-location, shared supply and one person carrying both programs' marks is exactly the evidence of a joint operation the guardrails say not to imply.

The exhibit is also not secret: it is "displayed", with an "observation gallery" where "people stood out there and took notes", in an Index institute, yet most Index members know nothing and Cleo learns it for the first time. And the institute is empty with an open door while a captive person on life support lives in it. Who maintains the power, who holds the key and whether the institute is still "active" (the T-04 resident's question) is never answered.

**Why it matters:** The reveal cannot both prove two independent programs and show them sharing a building, a supply chain and a victim. Players will conclude, correctly from the text, that it was one operation.

**Recommended change:** Decide who ran the institute. A neutral custodian (a pre-war facility leased in wings, or an abandoned one that each program separately raided) preserves the separation. Decide the exhibit's physical state: an integration subject with no housing, or a Creed-converted person held by the Index, which would be a connection the story must own. Decide whether the public visited the gallery and who sustains the life support today. Keep collars and manifold stamps in the Creed wing only.


### L-45 The late response is lopsided: the Creed gets an accountability path, the Index gets none

**Severity: Medium**

**Status: Resolved (2026-12-21).** Standardized Bastion governance in [IronCreed.md](Factions/IronCreed.md) to **Bastion Command** and its **Review Board**; replaced "rogue" in `M-04` ([Phase-04-Middle.md](Dialogue/Phase-04-Middle.md)); added an Index **Review Council** accountability track (with an objecting Archon and the Wellspring consent precedent) alongside Gage's honest Review Board filing in `R-03` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)).

The survivor is the Index's exhibit, yet the only accountability scene ([R-03](Dialogue/Phase-05-Response.md)) is Gage tracing Creed collars and filing records with the Bastion's "engineering tribunal". Cleo's role in the response is records handling (R-02, R-04). The Index's own responsibility for holding and displaying a person gets one line in M-04 ("the Index will have to face what was done under its seal"). The survivor's wish is "I just want their forge fires put out so they never cast another collar"; Gage's action is to submit records to Bastion "elders", "high command" and a "tribunal" (three terms for Bastion governance used nowhere else), with no mechanism that could close a forge. M-04 also has Gage call both programs "rogue", which pre-judges the institutional question the guardrails keep open.

**Why it matters:** The Index is the exhibit's custodian, so an accountability arc that runs only to the Creed side distorts both factions' stories and leaves Cleo's closing test small. The survivor's stated wish goes unanswered.

**Recommended change:** Give the Index an equivalent path (the Review Council ruling on the exhibit's records, Cleo's precedent applied to the trial files, an Archon who objects). Make Gage's action match the wish or let him say honestly that he cannot promise a forge will close. Define Bastion governance terms once. Replace "rogue".


### L-46 The premise's central conflict never appears in the drafted scenes, and the Quiet is unused

**Severity: High**

**Status: Resolved (2026-12-21).** Rewrote `O-03` ([Phase-01-Opening.md](Dialogue/Phase-01-Opening.md)) so the Administrator opens with polite, patient Continuance condescension and Brink guards the intake rail. Added [Engineer.md](Characters/Engineer.md) Four Days/Quiet history and drafted two new early scenes in [Phase-02-Early.md](Dialogue/Phase-02-Early.md) (indexed in [Dialogue/README.md](Dialogue/README.md)): `E-13 After the Quiet` (Brink and Gage recall watching humans die under standing orders) and `E-14 The old Hearthwell` (a town robot mocks Hob and the player/Brink can respond).

Pillar 3 and [Lore.md section 6](Lore.md#6-why-robots-feel-superior) say robots start with a low or negative opinion of the player. In the 37 drafted scenes no robot voices the Continuance belief or condescends to the player beyond one mild moment. Gage concedes in two lines ([E-03](Dialogue/Phase-02-Early.md): "That's on me"); the Administrator is warm and apologetic ([O-03](Dialogue/Phase-01-Opening.md)); operators praise the player for asking before touching a valve (O-04). The harsher Stage 1 lines in the sheets ("Primary Source", "organic chest cavity") are not drafted, the Archons are sheet-only, and town robots mocking Hob ([Hob.md](Characters/Hob.md)) is never shown. The lore's Administrator, a condescending Continuance believer who is secretly afraid, has been replaced in the drafts by a gentle, self-mocking manager.

The lore's deepest emotional fact appears in no scene or sheet: during the Quiet, robots watched humans die while following orders, unable to help, and that memory shapes how they treat humans ([Lore.md section 5](Lore.md#5-how-robots-came-to-run-society)). No robot has a Four Days or Quiet history; Gage, a pre-war war-machine model, has no account of the war or of his first fifty-five years after it.

**Why it matters:** Earning respect has nothing to earn if nobody withholds it, and "robots are the heirs" is the world's thesis. As drafted, the game reads as a friendly town of equals plus a story about consent. The Quiet is the best available source of scenes where a robot's superiority and grief meet.

**Recommended change:** Draft at least three scenes that put the belief in someone's mouth: polite, patient condescension from a Continuance believer (the Administrator as the lore wrote them); a robot who admits what it remembers of the Quiet and why it keeps its distance; and a scene where the town mocks or protects Hob. Give Gage and the Keeper operators a war and Quiet history. Keep the friendly characters; the contrast is the point.


### L-47 Farming, the first pillar, earns the player nothing in the story

**Severity: Medium**

**Status: Resolved (2026-12-21; first noted 2026-11-15).** Added `E-15 What grows past the ditch` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md), indexed in [Dialogue/README.md](Dialogue/README.md)) connecting thinner near-ground haze (reported by Sunny), reduced ditch grit (Gage), never-seen mature crops and Sinkwort reclamation (Brink), and an optional heritage-seed request (Cleo) directly to respect shifts across the main cast. Added an optional clean-produce/well-water care choice to `R-01` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)).

[Lore.md section 4](Lore.md#energy-after-the-war) says robots noticed long ago that haze is thinner over green land, and that a human who restores land is doing what robots could have done and did not. In the drafts, respect comes from engineering (Gage), records (Cleo) and reliability (the nomad). The farm appears as a backdrop in O-02, as a condition in F-02, and in a few sheet-only festival lines. The haze, land health, mutated and cleanup crops and the food-safety rules of L-02 and L-16 appear in no scene and no clue.

**Why it matters:** Pillar 1 and the story run in parallel: nothing the player does through hours of farming changes how a character treats them or what the story reveals. The main loop cannot be the way the player becomes someone robots respect.

**Recommended change:** Make the land a visible argument. A robot who has never seen a crop mature; thinner haze over the farm noticed by Sunny or an operator; a heritage-seed request from the Archive; a cleanup-crop thread that gives the response phase a physical act of care. At least one respect shift per arc should trace back to the farm.


### L-48 Choices converge, and the third option is always the right one

**Severity: High**

**Status: Resolved (2026-12-21).** In `E-04` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md)) and [Engineer.md](Characters/Engineer.md), the stepped bleed-down is now a real trade-off (scores the bypass packing, misses full-load certification, requires winter replacement), while the abort pole cleanly catches the cracked shear pin. Reframed the sleeper's Event 1 insight as human observation rather than hydraulic expertise. In [Archivist.md](Characters/Archivist.md) Event 3, Choice B no longer collapses into Choice A—it stalls Cleo's courier clearance and cools Wellspring's trust—and Choice C carries explicit professional cost at the Review Council.

Each arc's central dilemma has two poles and a synthesis: Gage's pressure test (push ahead, abort, stepped bleed-down), Cleo's privacy dispute (redact everything, preserve everything, contextual compromise) and the nomad's copied page (close the route, ask for names, warn those who need to know). The synthesis is cost-free in every case (the stepped bleed-down passes "without damage, contamination or additional repair"), and the poles converge: in Cleo's Choice B she changes her mind and strikes the tactical entries herself, so A and B end in the same redaction; the nomad's "close it" and "ask for names" answers are corrected into the "warn" answer. The sleeper is a pre-war person for whom Lore.md section 3 says people could not "repair anything", yet proposes the expert answer at each turn.

**Why it matters:** Players learn that the compromise is always right and the choice carries no risk. Consequences are cosmetic, and the story asks for judgment without ever letting the player be wrong in a way that lasts. It also repeats the L-10 concern that the sleeper's worth is proven only through usefulness.

**Recommended change:** Make at least one dilemma a true trade-off whose best answer costs something (time, a relationship, a resource) and at least one where a pole is the right call. Let a hasty choice change what a character believes later, not only the next line. Let the sleeper's insight come from being a pre-war human (what the family did, what people wanted) instead of hydraulic expertise.


### L-49 Gage and Cleo are one arc told twice; the Keepers are faceless and always right; the Administrator has three personalities

**Severity: Medium**

**Status: Resolved (2026-12-21; first noted 2026-11-15).** Added [Administrator.md](Characters/Administrator.md) defining one coherent personality (polite Continuance believer hiding fear of failure) and fixing **the assembly** as Wellspring's sole governance term; removed the Administrator's unilateral expulsion threat in [Archivist.md](Characters/Archivist.md). Added **Brink** (senior operator who resists the sleeper) and **Darn** (sluice tender who makes a real handoff mistake) to [Keepers.md](Factions/Keepers.md). Differentiated Cleo's arc outcome in `Event 5` ([Archivist.md](Characters/Archivist.md)): initial rejection by a senior Archon and lasting strained standing rather than a clean parallel victory. Full sheets for Brink and Darn can follow when needed.

Compare the sheets. A visiting faction specialist treats the sleeper as a hazard or a source; the sleeper makes a precise observation; an unnamed Keeper operator's tacit knowledge proves the faction's tooling or manual wrong; a dilemma resolves through compromise (L-48); the specialist files an honest report or monograph crediting the Keepers; the faction hub opens; an 8-heart romance confession; a proposal object; a move to the farm; a hub-side hearing where the faction's superiors resist. Both arcs happen at the same pump in the same phase, and the nomad's copied-page event repeats the dilemma shape. In each, the Keepers are the moral center and never wrong, yet the faction nearest the player has no named character ([Keepers.md](Factions/Keepers.md) open decisions: which Keeper characters anchor the story). Every public faction has exactly two currents, one good-faith and one failing, and the Keepers' failing is mere rigidity, so the three networks form a body, mind, purpose triad in which two are brutish or cold and one is warm.

The Administrator, the town's most frequent speaker, is a condescending Continuance believer in [Lore.md](Lore.md#other-robots), threatens Cleo with expulsion "before sundown" in [her Event 3](Characters/Archivist.md), and is gentle and self-mocking in O-03. Wellspring's governing body is called an assembly, a council and an administrator's office interchangeably.

**Why it matters:** Sameness lowers the value of the second romance and the second hub, and a faceless faction cannot carry the moral weight the story gives it.

**Recommended change:** Differentiate the arcs: let one end in something unrepairable (a monograph rejected), drive Cleo's arc from the Archive's hostile peers rather than from Wellspring, and give each different set pieces. Name two or three Keeper characters, including one who is wrong and one who resists the sleeper. Write the Administrator a sheet and fix one governance vocabulary.


### L-50 The sleeper has no stake in the main story

**Severity: Medium**

**Status: Resolved (2026-12-21).** Added dry disbelief and anger/fear reactions beside calm options in `O-01` ([Phase-01-Opening.md](Dialogue/Phase-01-Opening.md)). Added a personal recruitment brochure ("free stabilization, stronger lungs, clear recall") addressed to *"returning pre-war biologicals"* in `T-06` ([Phase-03-Transition.md](Dialogue/Phase-03-Transition.md)), paired with feeling-led choices (fear, anger, resolve), and added a "this could have been me" reaction branch to `M-01` ([Phase-04-Middle.md](Dialogue/Phase-04-Middle.md)).

Across the drafts the PLAYER's lines are polite, boundary-literate and calm. They offer water, ask before touching, "ask to stop" (a stock choice in almost every scene) and propose caution. They never show fear of waking into a world where robots run human experiments, anger at seventy lost years or at Hob's silence, humor, desire or a want of their own. Nothing in the main story threatens or concerns the sleeper personally: the Authority "does not automatically know" they are awake, Morrow is optional and late, nobody tries to recruit the human in the valley, and the central reveal ends in a record. The player's role in the middle and late phases is witness and facilitator.

**Why it matters:** A reveal with no personal stakes lands as information instead of drama; it should land as "this could have been me". A protagonist defined by boundary-setting is also dull to inhabit.

**Recommended change:** Give the sleeper at least one personal want in the main arc and one personal risk in the middle, for example an offer from a researcher that sounds like the program's own promises (restored memory, a stronger body), so the player hears the pitch the victims heard before learning its cost. Add choices that express feeling (fear, anger, humor) beside the boundary lines.


### L-51 Tone: almost no comedy, solemn procedure everywhere, and aphorisms in Hob's mouth

**Severity: Medium**

**Status: Resolved (2026-12-21; first noted 2026-11-15).** Applied the approved tone guidance ([Lore.md section 15](Lore.md#15-tone-and-the-darkest-material)) to drafted scenes: brought Sunny's broadcast, Founders' Fair, the talking vending machine and pinion hoarding into `E-10` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md)); rewrote `R-07` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)) into a genuine celebration of water returning to Wellspring's towers; and replaced Hob's closing aphorisms in `O-04`, `E-11` and `F-01` with plain, practical lines.

Pillar 4 and [Lore.md section 3](Lore.md#3-before-the-war-the-automation-age) promise comic relief from ads, jingles and routines. In the 37 scenes the comic hooks are absent: no talking vending machine, no Sunny, no pinions, no SnugSleep small print, no empty council chamber, no clinic robot on stage, no mail carrier (the lore's source of family letters), no festival beyond its name. The few jokes are one-line asides. Large payoffs are deliberately flat: [R-07](Dialogue/Phase-05-Response.md), the aquifer-overhaul scene that, per [Gage's Event 5](Characters/Engineer.md), returns water to Wellspring's storage towers for the first time in thirty years, answers "Is that all we needed?" with "Not all. But it's a start" and closes on a call to keep the work honest. Most scenes close on a cautious note, producing one even register from the cozy opening to the late response.

Hob, whose sheet says to avoid "a source of general wisdom", closes scenes with aphorisms: "Not all truths come wrapped in a clean answer" (E-11), "it's a seed you tend quietly" (F-01), "A useful idea is still only an idea until people choose to keep using it" (O-04).

**Why it matters:** The game promises a warm, funny world around a grim history; the drafts deliver the grim history and the care, not the warmth and the fun. Without them the darker material has no contrast to land against.

**Recommended change:** Add a short tone section to Lore.md (where humor lives, whom it targets, where it stops). Run a comedy pass on the opening and early phases using the unused hooks, let R-07 be a celebration, and reserve Hob's closing lines for rare moments, writing practical lines elsewhere.


### L-52 Consent is scripted as procedure, which is expensive to build and cheap to decline

**Severity: Medium**

**Status: Resolved (2026-12-21).** Extracted engine/branching rules from `R-02` and `T-03` into [Dialogue/ImplementationNotes.md](Dialogue/ImplementationNotes.md) (indexed in [Docs/Spoilers/README.md](README.md)) so the scenes read as conversations while preserving every consent guardrail. Defined what drives Wellspring's assembly vote on `T-03` (shared safety routine active + no private destinations/names), let each party's first answer stand unless negotiated, and added a fence-line slate fallback in [Nomad.md](Characters/Nomad.md) so the nomad's friendship arc reaches Stage 5 even if the farm stop is declined.

[T-03](Dialogue/Phase-03-Transition.md) is a four-party agreement with a separate assembly follow-up; [R-02](Dialogue/Phase-05-Response.md) has three nested choice sets with a loop ("Repeat until the survivor approves the exact text") and production notes that specify engine behavior; [E-07](Dialogue/Phase-02-Early.md) has three scopes. Most branches end in "no change" (a declined stop, a stopped interview, a destroyed page). The nomad's Stages 4 and 5, the Route Ledger and [R-06](Dialogue/Phase-05-Response.md) all presuppose a farm stop agreed by four parties, one of which, the Wellspring assembly, has no defined input: nothing says what makes it approve or decline. A "no" silently removes the back half of the nomad's arc.

**Why it matters:** Writing and implementation cost is spent on dead-end branches, the nomad arc has a hidden single point of failure, and the scenes read as flow charts instead of conversations.

**Recommended change:** Keep the principle, shrink the form. Let each party's first answer stand for the agreement unless the player chooses to negotiate details. Define what drives the assembly's decision, and give the nomad arc an ending that works if the stop is never agreed. Move production notes into a separate implementation file.


### L-53 Cleo's refusal path still scans the pod, and stale text contradicts the L-12 and L-29 fixes

**Severity: Medium**

**Status: Resolved (2026-12-21).** In `E-07` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md)) and Event 1 ([Archivist.md](Characters/Archivist.md)), Cleo now explicitly limits ground-penetrating radar to the station's pipes, never the farm or the pod. Updated Event 1 to treat pod logs as a possibility that cannot directly measure municipal pressure, and updated [Index.md section 8](Factions/Index.md) to match the technical-log and optional rationing-card interview scope. This closes the remaining L-12 and L-29 items.

In [E-07](Dialogue/Phase-02-Early.md) and [Cleo's Event 1](Characters/Archivist.md), when the player refuses ("Don't scan my pod, and don't dig into my family's records"), Cleo says she will "rely on ground-penetrating radar". Radar aimed at ground that contains the pod is the scan the player just refused; if it is aimed at the station, the line does not say so. Meanwhile [Index.md section 8](Factions/Index.md) still says her request covers the sleeper's "cryo-pod diagnostics and memories", and the sheet's Event 1 script still has Cleo assert that "Hearthwell home pods recorded suspension timing and utility telemetry" as fact, which L-29 reduced to a possibility.

**Why it matters:** The scene exists to show consent, and its refusal branch undercuts it. The stale lines make writers pick between two versions of what Cleo can do.

**Recommended change:** Have Cleo state that the radar is for the station's pipes only and will not be pointed at the farm or the pod. Fix the two stale lines.


### L-54 Heart levels are back in the scripts and are defined nowhere

**Severity: Medium**

**Status: Resolved (2026-12-21).** Replaced all heart-level headings and the nomad's Event 1 condition in [Engineer.md](Characters/Engineer.md), [Archivist.md](Characters/Archivist.md) and [Nomad.md](Characters/Nomad.md) with story-state conditions matching their stage outlines. Added a superseding decision log entry in [Lore.md section 13](Lore.md#13-decision-log) retiring the 2026-10-30 "5-tier heart progression" wording without deleting history. Closes the remaining L-18 regression.

L-18 removed heart gating from the hub unlocks, but the scripts still use it. Gage's Events 1, 3 and 4 are headed 3, 6 and 8 Hearts; Cleo's are the same; the nomad's first event is "after reaching 3 Hearts"; and [Lore.md](Lore.md#13-decision-log) still records a "5-tier heart progression". [GameDesign.md section 8](../GameDesign.md#relationships) defines no heart scale, and [StoryTimeline.md](StoryTimeline.md) says phases are "not heart levels". The nomad sheet also contradicts itself: Stage 2 Event 1 triggers on "several fair trade exchanges", its script on "3 Hearts".

**Why it matters:** An undefined unit imported from another genre's convention is doing the gating, which is the pattern L-18 was meant to remove.

**Recommended change:** Replace heart labels with story-state conditions ("after the pressure test") in the three sheets, and keep any numeric tier as an implementation detail once GameDesign defines one.


### L-55 Morrow's body has no consistent rules

**Severity: Medium**

**Status: Resolved (2026-12-27).** Decided by @DunderGG (Option A: Morrow keeps a **living, organic human brain** inside an otherwise robotic interior with a human-passing exterior—**no mind transfer or copying**—and counts as **human** in the [Lore.md section 10](Lore.md#humans) table). Updated [AuthorityIntermediary.md](Characters/AuthorityIntermediary.md), [Lore.md](Lore.md), [ContinuanceAuthority.md](Factions/ContinuanceAuthority.md), [StoryTimeline.md](StoryTimeline.md) and [Docs/Spoilers/README.md](README.md). Exact mechanism by which the Authority controls her living brain stays explicitly open.

[Morrow's sheet](Characters/AuthorityIntermediary.md) says "human in origin", "no organic interior", "entirely mechanical", and also "do not assume a copy or transfer". If no organic tissue remains and the mind was neither copied nor moved, nothing carries the person. The lore's two other programs both **keep the living brain** (frame conversions: brain in a life-support housing; integrations: a living brain linked to a substrate, "not a simple copy"). Morrow is a third, unexplained technology, mind upload in all but name. It also decides whether Morrow counts as a human in the cast (L-39), and the Lore lists Morrow as a human survivor.

**Why it matters:** The thread's emotional core, a person who may not be fully certain what they are, rests on a rule nobody has set. Writers can only avoid the question, not write the character.

**Recommended change:** Decide: Morrow keeps a living brain in a convincing mechanical body (change "entirely mechanical interior"), or a transfer technology exists and belongs only to the Authority, which makes identity and copying the thread's subject. Decide whether Morrow counts toward the human target.
