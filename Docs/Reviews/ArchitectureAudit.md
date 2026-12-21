# Architecture document audit

**Reviewed:** 2026-10-26 (the document), 2026-10-29 (the code against the document, then again after the clean-up)  
**Scope:** A critical review of [Architecture.md](../Architecture.md) as guidance for a C++ / Unreal Engine 5.7 game project. The first review (A-01 to A-09) assesses the document's accuracy, completeness, internal consistency and usefulness as an implementation guide, and does not check the code. The second review (A-10 onward, [Code review findings](#code-review-findings-2026-10-29)) checks the code in `Source/Vestige/`, `Config/` and the project's Blueprints against the document's design and Unreal practice. Code-style findings from the same review are in [CodingGuidelinesAudit.md](CodingGuidelinesAudit.md) (C-09 onward).

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [Target hardware baseline](#still-open) | ⚠️ Partial | The development-PC baseline exists. Track the target-hardware run under [Code Review H8](CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target). |
| [Content ID redirects](#decisions-taken-instead-of-a-change) | ⏸️ Deferred | Add support and a test when a persisted ID first needs to change. |
| [Blueprint extension points](#decisions-taken-instead-of-a-change) | ⏸️ Deferred | Add the remaining hooks when a mod or content Blueprint needs them. [Code Review H1](CodeReview.md#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them) tracks the tool ability portion. |
| [A-01 · Unreal world lifetime is described as level lifetime](#a-01--unreal-world-lifetime-is-described-as-level-lifetime) | ✅ Done | Archived: [resolved finding A-01](ResolvedFindingsArchive.md) |
| [A-02 · World-scoped save coordination has no stated travel boundary](#a-02--world-scoped-save-coordination-has-no-stated-travel-boundary) | ✅ Done | Archived: [resolved finding A-02](ResolvedFindingsArchive.md) |
| [A-03 · Save recovery rules risk hiding or overwriting user data](#a-03--save-recovery-rules-risk-hiding-or-overwriting-user-data) | ✅ Done | Archived: [resolved finding A-03](ResolvedFindingsArchive.md) |
| [A-04 · “Stable ID” has no rename or collision policy](#a-04--stable-id-has-no-rename-or-collision-policy) | ✅ Done | Archived: [resolved finding A-04](ResolvedFindingsArchive.md) |
| [A-05 · Mod-friendly architecture is described too close to guaranteed mod support](#a-05--mod-friendly-architecture-is-described-too-close-to-guaranteed-mod-support) | ✅ Done | Archived: [resolved finding A-05](ResolvedFindingsArchive.md) |
| [A-06 · The day-finished event is not a general completion barrier](#a-06--the-day-finished-event-is-not-a-general-completion-barrier) | ✅ Done | Archived: [resolved finding A-06](ResolvedFindingsArchive.md) |
| [A-07 · The auto-spawn recommendation needs world and uniqueness constraints](#a-07--the-auto-spawn-recommendation-needs-world-and-uniqueness-constraints) | ✅ Done | Archived: [resolved finding A-07](ResolvedFindingsArchive.md) |
| [A-08 · The CQTest decision is ahead of the project setup](#a-08--the-cqtest-decision-is-ahead-of-the-project-setup) | ✅ Done | Archived: [resolved finding A-08](ResolvedFindingsArchive.md) |
| [A-09 · The scale example prescribes a structural rewrite by actor count](#a-09--the-scale-example-prescribes-a-structural-rewrite-by-actor-count) | ✅ Done | Archived: [resolved finding A-09](ResolvedFindingsArchive.md) |
| [A-10 · The tile highlight is debug drawing in the farming component](#a-10--the-tile-highlight-is-debug-drawing-in-the-farming-component) | ✅ Done | Archived: [resolved finding A-10](ResolvedFindingsArchive.md) |
| [A-11 · Bedtime is polled every frame, and passing out depends on the grid](#a-11--bedtime-is-polled-every-frame-and-passing-out-depends-on-the-grid) | ✅ Done | Archived: [resolved finding A-11](ResolvedFindingsArchive.md) |
| [A-12 · The save data layer depends on the tile actor](#a-12--the-save-data-layer-depends-on-the-tile-actor) | ✅ Done | Archived: [resolved finding A-12](ResolvedFindingsArchive.md) |
| [A-13 · `UFarmingComponent` is collecting jobs](#a-13--ufarmingcomponent-is-collecting-jobs) | ✅ Done | Archived: [resolved finding A-13](ResolvedFindingsArchive.md) |
| [A-14 · Key hints repeat the key bindings](#a-14--key-hints-repeat-the-key-bindings) | ✅ Done | Archived: [resolved finding A-14](ResolvedFindingsArchive.md) |
| [A-15 · Part B, the roadmap and the gap list lag the code in places](#a-15--part-b-the-roadmap-and-the-gap-list-lag-the-code-in-places) | ✅ Done | Archived: [resolved finding A-15](ResolvedFindingsArchive.md) |
| [Editor cleanup and source folders](#still-open) | ✅ Done | The source folders were split. The archived editor cleanup is also tracked under [Coding Guidelines C-18](CodingGuidelinesAudit.md#c-18--config-and-content-leftovers-from-the-template). |

## Executive assessment

**Overall: 6/10.** The document has a strong foundation for a small single-player prototype: ownership is explicit, lifecycle hazards are called out, presentation is meant to stay separate from game rules, and known gaps are not hidden. Those are meaningful strengths.

The score is held back by guidance that is too absolute or underspecified in areas where mistakes are costly: Unreal world and level lifetimes, save ownership and recovery, content identity, and the claims around future mod support. Some statements could lead a future contributor to implement behavior that the document itself does not intend. The architecture is therefore a useful direction-setting document, but it should not yet be treated as a reliable contract for persistence or mods.

Scores use a 1–10 scale: 1 means misleading or absent; 5 means usable but has material gaps; 10 means accurate, specific and actionable for this project's scope.

| Area | Score | Assessment |
|---|---:|---|
| Ownership and separation of concerns | 8/10 | Clear responsibilities and a useful ownership table. Some class/layer rules are stated as universal laws rather than design tests. |
| Unreal framework and lifecycle accuracy | 5/10 | Good warnings about initialization order, but “level” and “world” are conflated and actor auto-creation needs tighter lifecycle constraints. |
| Dependencies and event flow | 7/10 | Good direction-of-dependency rules. The day-completion guarantee needs a synchronous-work boundary. |
| Persistence and save safety | 4/10 | Good intent around owner-produced save data and versioning, but ownership, failure recovery and data-loss behavior are not sufficiently specified. |
| Content identity and mod extensibility | 5/10 | Data-driven direction is sound; stable IDs and plugin-based mod support are presented more confidently than the defined mechanisms justify. |
| Testability and verification | 5/10 | Testing principles exist in the coding guide, but the architecture decision log and roadmap disagree about whether CQTest is set up. |
| Performance and growth guidance | 6/10 | Event-driven defaults and measurement are good; the actor-count transition example is an arbitrary threshold and an overly direct optimization prescription. |
| Decision traceability and known gaps | 8/10 | The decision log and gap list are unusually useful. They would benefit from priority, risk and completion criteria. |

### Code conformance (2026-10-29)

**Overall: 6/10.** The code follows the ownership table closely, and the newest work is the best example of the design: crops and tools are discovered data assets with typed-in IDs and soft-loaded visuals, the toolbar's rules sit in a testable struct, and old saves keep loading. The score is held back by the known gaps, which are all still open (gameplay calls the HUD, the save subsystem writes other classes' state, no save version, an unreadable save gets overwritten), and by a few problems the gap list doesn't name: the tile highlight is debug drawing that disappears from shipping builds, bedtime is polled every frame, and the farming component is collecting jobs.

| Area | Score | Assessment |
|---|---:|---|
| Ownership and separation of concerns | 7/10 | Matches the ownership table. The farming component also draws the target highlight and checks the clock every frame, which aren't its jobs. |
| Dependency direction | 5/10 | Gameplay and saving call the HUD (known gap), and the save data header includes the tile actor. |
| Events instead of polling | 6/10 | New days are event driven; bedtime and the HUD are polled every frame. |
| Lifetimes and initialization | 6/10 | `Get`/`Find` and the one-tick load wait are known gaps; nothing unbinds in `EndPlay`. |
| Saving | 4/10 | Works for the prototype, but none of section 6's safety rules are implemented yet; all are tracked as known gaps and roadmap items. |
| Content and mod readiness | 7/10 | Crops and tools follow section 12. ID validation, duplicates and extension points are still missing (known gaps). |

## Findings

### A-01 — Unreal world lifetime is described as level lifetime

Archived as [resolved finding A-01](ResolvedFindingsArchive.md#a-01-unreal-world-lifetime-is-described-as-level-lifetime).
### A-02 — World-scoped save coordination has no stated travel boundary

Archived as [resolved finding A-02](ResolvedFindingsArchive.md#a-02-world-scoped-save-coordination-has-no-stated-travel-boundary).
### A-03 — Save recovery rules risk hiding or overwriting user data

Archived as [resolved finding A-03](ResolvedFindingsArchive.md#a-03-save-recovery-rules-risk-hiding-or-overwriting-user-data).
### A-04 — “Stable ID” has no rename or collision policy

Archived as [resolved finding A-04](ResolvedFindingsArchive.md#a-04-stable-id-has-no-rename-or-collision-policy).
### A-05 — Mod-friendly architecture is described too close to guaranteed mod support

Archived as [resolved finding A-05](ResolvedFindingsArchive.md#a-05-mod-friendly-architecture-is-described-too-close-to-guaranteed-mod-support).
### A-06 — The day-finished event is not a general completion barrier

Archived as [resolved finding A-06](ResolvedFindingsArchive.md#a-06-the-day-finished-event-is-not-a-general-completion-barrier).
### A-07 — The auto-spawn recommendation needs world and uniqueness constraints

Archived as [resolved finding A-07](ResolvedFindingsArchive.md#a-07-the-auto-spawn-recommendation-needs-world-and-uniqueness-constraints).
### A-08 — The CQTest decision is ahead of the project setup

Archived as [resolved finding A-08](ResolvedFindingsArchive.md#a-08-the-cqtest-decision-is-ahead-of-the-project-setup).
### A-09 — The scale example prescribes a structural rewrite by actor count

Archived as [resolved finding A-09](ResolvedFindingsArchive.md#a-09-the-scale-example-prescribes-a-structural-rewrite-by-actor-count).
## Code review findings (2026-10-29)

Findings from checking the code against this document. Problems already listed in [Known gaps](../Architecture.md#17-known-gaps) aren't repeated here; their status is in [Status of earlier findings and known gaps](#status-of-earlier-findings-and-known-gaps-2026-10-29).

### A-10 — The tile highlight is debug drawing in the farming component

Archived as [resolved finding A-10](ResolvedFindingsArchive.md#a-10-the-tile-highlight-is-debug-drawing-in-the-farming-component).
### A-11 — Bedtime is polled every frame, and passing out depends on the grid

Archived as [resolved finding A-11](ResolvedFindingsArchive.md#a-11-bedtime-is-polled-every-frame-and-passing-out-depends-on-the-grid).
### A-12 — The save data layer depends on the tile actor

Archived as [resolved finding A-12](ResolvedFindingsArchive.md#a-12-the-save-data-layer-depends-on-the-tile-actor).
### A-13 — `UFarmingComponent` is collecting jobs

Archived as [resolved finding A-13](ResolvedFindingsArchive.md#a-13-ufarmingcomponent-is-collecting-jobs).
### A-14 — Key hints repeat the key bindings

Archived as [resolved finding A-14](ResolvedFindingsArchive.md#a-14-key-hints-repeat-the-key-bindings).
### A-15 — Part B, the roadmap and the gap list lag the code in places

Archived as [resolved finding A-15](ResolvedFindingsArchive.md#a-15-part-b-the-roadmap-and-the-gap-list-lag-the-code-in-places).
## Status of earlier findings and known gaps (2026-10-29)

*This section is the state at the code review. The state after the clean-up is in [Re-audit after the clean-up](#re-audit-after-the-clean-up-2026-10-29).*

A-01 to A-09 were documentation findings and stay resolved: the document still says what their status paragraphs describe. A-08's follow-up is done: CQTest is set up and the roadmap item is ticked.

The [known gaps](../Architecture.md#17-known-gaps), checked against the code. All are still open; none of them has been made worse by the crop and tool work.

| Known gap | Status |
|---|---|
| Game logic calls the HUD | **Open.** `UFarmingComponent::ShowMessage` and `UFarmSaveSubsystem` (`AppendMessage`, `ShowMessage`) still call `AFarmHUD`. |
| The save subsystem reads and writes other classes' state | **Open.** It writes `Seeds` and `HarvestedCrops` directly and reads tile fields one by one. The tool now goes through `RestoreCurrentTool`, which is the right pattern. |
| Content IDs aren't checked | **Open.** No `IsDataValid`, duplicate check or redirect list. |
| No extension points | **Open.** Nothing is `BlueprintCallable` or Blueprint-assignable. |
| The toolbar is fixed per farmer Blueprint | **Open**, as designed for now. |
| Saves don't record a tile's crop | **Open.** Tracked by the `TODO` in `UFarmSaveSubsystem::LoadFarm`. |
| Tiles are saved by grid position | **Open.** |
| No save version number | **Open.** An empty `CurrentToolId` is the only marker of an older save. |
| An unreadable save gets overwritten | **Open.** `SaveFarm` runs on the next new day whether or not loading failed. |
| `AFarmDayCycle::Get` doesn't follow the find-or-spawn rules | **Open.** It is called from both `AFarmGrid::BeginPlay` and `UFarmingComponent::BeginPlay`, so whichever runs first spawns the fallback. |
| Load waits a tick | **Open.** |
| The grid is found with `TActorIterator` in several places | **Open.** Still in `UFarmingComponent::BeginPlay` and `UFarmSaveSubsystem::BindAndLoad`. |
| Tile rules and visuals live in the same class | **Open.** See A-15 for the wording. |

## Positive foundations to preserve

- The ownership table and “ask the owner to change its state” rule are strong; preserve them as systems are added.
- The initialization section correctly warns against relying on cross-actor `BeginPlay` order and discourages constructor-time world access.
- The distinction between game rules and presentation is sound, and the known-gap section clearly records current violations.
- The save-data direction—plain values/IDs, owner-provided serialization and restore without replaying gameplay—is a good target once the ownership boundary is implemented.
- The decision log and explicit “not adopted yet” entries prevent unnecessary framework adoption. Keep documenting choices, but distinguish decisions, current implementation and future intent.

Seen in the code on 2026-10-29:

- Crops and tools follow the mod rules: discovered by the Asset Manager, typed-in `ContentId`s that build the primary asset ID, soft-referenced meshes in a `Visuals` bundle loaded at play start, and no list of content in code.
- Each content and data change was recorded in the decision log in the same commit, including why `EFarmToolAction` is an enum and tools aren't.
- Old saves keep loading across the tool change through a small, tested mapping, and the restore goes through the owner's own function (`RestoreCurrentTool`), the pattern section 6 asks for.
- `AFarmTile::RestoreState` refuses impossible states (a planted tile without a crop), in line with principle 7.
- The farmer's input reaches the toolbar only through `SelectToolbarSlot`, and the held mesh follows `OnToolChanged`, so commands go down and events come up as principle 8 says.

## Recommended correction order

1. [x] Correct world-versus-level lifetime wording and the save subsystem/new-game description (A-01, A-02).
2. [x] Define save load/write failure behavior and the accepted save-loss window (A-03).
3. [x] Choose a canonical persisted content ID and rename/collision policy before adding more content or mods (A-04).
4. [x] Recast mod support as a future capability with explicit readiness requirements (A-05).
5. [x] Specify the synchronous day-event contract and constrain find-or-spawn behavior (A-06, A-07).
6. [x] Align the CQTest decision log with the roadmap, then revisit the actor-scale example (A-08, A-09).

From the 2026-10-29 code review:

7. [x] Replace the debug tile highlight with a shipping cosmetic component fed by a target-changed event (A-10).
8. [x] Broadcast the end of the day from the day cycle instead of polling it, and let sleeping work without a grid (A-11).
9. [x] Decide how `UFarmingComponent` splits before stamina, money or late-night rules are added (A-13).
10. [x] Move the tile's save types out of the actor header with the owner-saves-itself roadmap item (A-12).
11. [x] Give key hints one source of truth (A-14), and bring the diagram, roadmap and gap wording up to date (A-15).

## Re-audit after the clean-up (2026-10-29)

Every finding from the code review (A-10 to A-15, and C-09 to C-18 in [CodingGuidelinesAudit.md](CodingGuidelinesAudit.md)) and every known gap was worked through on `main`, then the whole of `Source/Vestige` was checked again against [Architecture.md](../Architecture.md) and the review checklist in [CodingGuidelines.md](../CodingGuidelines.md#17-review-checklist). The code was built (`VestigeEditor` Development, a non-unity build without precompiled headers, and the `Vestige` Shipping game target, all without warnings) and the 58 `Vestige` tests pass. An existing version 0 save was loaded headless and upgraded correctly.

### Code conformance after the clean-up

**Overall: 9/10.** Every known gap is closed or recorded as a deliberate decision. What keeps it from 10 is work that needs the editor or a measurement: the content moves, re-saving the template Blueprints, and the first performance baseline.

| Area | Score | Assessment |
|---|---:|---|
| Ownership and separation of concerns | 9/10 | One job per class. Sleep, the highlight and player messages have their own owners; the farming component keeps tools, seeds and targeting. |
| Dependency direction | 10/10 | No wrong-way edges: game code raises messages through `UFarmFeedbackSubsystem`, and the save data layer includes no actor. |
| Events instead of polling | 9/10 | Only the day cycle ticks, and only while the clock runs. Bound HUD getters read finished text; the clock line is rebuilt only when the shown minute changes. |
| Lifetimes and initialization | 9/10 | Every binding is removed in `EndPlay` or `Deinitialize`. Loading waits for the world's begin-play broadcast instead of a tick. |
| Saving | 9/10 | Everything in [section 6](../Architecture.md#6-saving) is built and tested. Saving stays synchronous, which is fine while saves are small. |
| Content and mod readiness | 8/10 | IDs are validated and duplicates reported. Extension points and the ID redirect list are deferred on purpose (decision log). |

### Status of the known gaps

| Known gap at the code review | Status |
|---|---|
| Game logic calls the HUD | **Closed**, c87081e: `UFarmFeedbackSubsystem` |
| The save subsystem reads and writes other classes' state | **Closed**, 812ea57 and 9cdf0ac: each owner has `GetSaveData` and `RestoreFromSaveData` |
| Content IDs aren't checked | **Closed**, 139e88d: `IsDataValid` and `UFarmAssetManager`. The redirect list is a deferral (decision log) |
| No extension points | **Decision**, 2026-10-29: added with the systems they expose |
| The toolbar is fixed per farmer Blueprint | **Decision**, 2026-10-29: intentional until items exist |
| Saves don't record a tile's crop | **Closed**, 9cdf0ac |
| Tiles are saved by grid position | **Closed**, 9cdf0ac |
| No save version number | **Closed**, 9cdf0ac |
| An unreadable save gets overwritten | **Closed**, 9cdf0ac: two alternating slots; saving turns off |
| `AFarmDayCycle::Get` doesn't follow the find-or-spawn rules | **Closed**, 7105c61 |
| Load waits a tick | **Closed**, 9cdf0ac (the grid's `OnTilesReady` came in 7105c61) |
| The grid is found with `TActorIterator` in several places | **Closed**, 7105c61: `AFarmGrid::Find` on `FarmActorLookup` |
| Tile rules and visuals live in the same class | **Closed**, 7500292: `FFarmTileState` |
| The farming component ticks every frame (added with A-10, A-11) | **Closed**, 758f81c and 51819b4 |
| The HUD searches the world every frame ([Coding Guidelines C-09](CodingGuidelinesAudit.md#c-09--the-hud-searches-the-level-every-frame)) | **Closed**, 7105c61 and 812ea57 |
| No trace scopes on new-day, load and save code | **Closed**, 9cdf0ac and e12cd18 |
| Rendering settings aren't set for a target | **Closed**, 42f3a44 |

### Decisions taken instead of a change

Each is in the [decision log](../Architecture.md#16-decision-log) with its reason.

- **The default performance level stays Maximum.** On desktop, Scalable only switches off auto-exposure, motion blur and anti-aliasing; the dark nights depend on auto-exposure, and cost is set by the scalability levels.
- **`LoadWithVisuals` stays synchronous.** It runs only at play start (the farmer's `BeginPlay` and loading a save), which the performance rules allow.
- **The grid's `OnTilesReady` doesn't drive loading.** It doesn't say the farmer's toolbar is loaded; the world's begin-play broadcast covers both.
- **`EFarmTool` stays**, confined to the version 0 save upgrade that needs it.
- **Crops and the held tool keep their shadows.** Guide section 12.5 allows it when they visibly need them, and turning them off would change the look without a measurement.
- **The day cycle's light search stays.** `FindLights` uses `TActorIterator` once in `BeginPlay` to find the level's sun and sky light when none is set, which the lookup rule allows.
- **Deferred:** Blueprint extension points, the content ID redirect list, inventory and money on the player state, the per-Blueprint toolbar, and maintaining Epic's template code.

### Still open

- Editor steps, listed in [RoadmapArchive.md, Housekeeping](../RoadmapArchive.md#3-housekeeping): re-save the template Blueprints and `L_Farm` off the old module names, move `BP_FarmTile` and the materials with redirectors fixed, and regenerate the Android File Server token if it was ever used.
- A project material for the tile highlight (`M_TileHighlight`): done 2026-10-31, after the engine material drew as the default grey material in Unreal Engine 5.8 ([Architecture.md, decision log, 2026-10-31](../Architecture.md#16-decision-log)).
- The first performance baseline on the target hardware ([Architecture.md, section 10](../Architecture.md#10-performance-by-design)).
- Whether to split `Source/Vestige` into feature folders now that there are 20 of our own headers ([CodingGuidelines.md, section 14.1](../CodingGuidelines.md#141-source)). @DunderGG's call.

### Play in Editor checklist (2026-10-29)

The checks for this clean-up moved to [PlayTest.md, Pending checks](../PlayTest.md#2-pending-checks), the one place for manual testing in the editor.

## Review limits

The first review (A-01 to A-09) is a document audit, not a code audit or a certification against every Epic recommendation. The codebase was not traced to confirm each implementation statement. The CQTest status was cross-checked against the project roadmap and coding guidelines; other findings evaluate the claims and omissions in the architecture document itself. Revisit the audit when save migration, packaged mod loading, or world travel becomes an implemented feature.

The code review (A-10 onward) read every file in `Source/` and `Config/` on `main` at commit `d9f10d7` (2026-10-28, tools as data assets) and traced each known gap to the code. @DunderGG's PC wasn't reachable, so uncommitted local work (the tool data assets themselves) wasn't seen. Blueprints and data assets were checked only through the class and asset references stored in the `.uasset` files, not opened in the editor. Nothing was compiled or run: the cloud environment has no Unreal Engine. The shipping-build claim in A-10 follows from how the engine defines `ENABLE_DRAW_DEBUG`; confirm it by packaging a Shipping build.
