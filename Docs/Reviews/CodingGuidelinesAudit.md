# Coding guidelines audit

**Reviewed:** 2026-10-26 (the guide), 2026-10-29 (the code against the guide, then again after the clean-up)  
**Scope:** A critical review of [CodingGuidelines.md](../CodingGuidelines.md) as practical C++ and Unreal Engine 5.7 guidance for FarmSim. This assesses correctness, consistency, clarity and fit for this project. The first review (C-01 to C-08) did not check the code. The second review (C-09 onward, [Code review findings](#code-review-findings-2026-10-29)) checks the code in `Source/Vestige/`, `Config/` and the project's Blueprints against the guide and general Unreal C++ practice.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [C-01 · The bool naming rule conflicts with the `Till()` API](#c-01--the-bool-naming-rule-conflicts-with-the-till-api) | ✅ Done | Archived: [resolved finding C-01](ResolvedFindingsArchive.md) |
| [C-02 · “Every UObject member is TObjectPtr” blurs strong, weak and soft references](#c-02--every-uobject-member-is-tobjectptr-blurs-strong-weak-and-soft-references) | ✅ Done | Archived: [resolved finding C-02](ResolvedFindingsArchive.md) |
| [C-03 · CQTest is prescribed, but the project setup is still marked pending](#c-03--cqtest-is-prescribed-but-the-project-setup-is-still-marked-pending) | ✅ Done | Archived: [resolved finding C-03](ResolvedFindingsArchive.md) |
| [C-04 · Error feedback guidance can be read as coupling gameplay to the HUD](#c-04--error-feedback-guidance-can-be-read-as-coupling-gameplay-to-the-hud) | ✅ Done | Archived: [resolved finding C-04](ResolvedFindingsArchive.md) |
| [C-05 · The source-folder migration prescribes `PublicIncludePaths` too broadly](#c-05--the-source-folder-migration-prescribes-publicincludepaths-too-broadly) | ✅ Done | Archived: [resolved finding C-05](ResolvedFindingsArchive.md) |
| [C-06 · “Use UE types, not the standard library” is broader than the stated reasons justify](#c-06--use-ue-types-not-the-standard-library-is-broader-than-the-stated-reasons-justify) | ✅ Done | Archived: [resolved finding C-06](ResolvedFindingsArchive.md) |
| [C-07 · The synchronous asset-load prohibition is too absolute](#c-07--the-synchronous-asset-load-prohibition-is-too-absolute) | ✅ Done | Archived: [resolved finding C-07](ResolvedFindingsArchive.md) |
| [C-08 · Several numeric rules are presented as universal thresholds](#c-08--several-numeric-rules-are-presented-as-universal-thresholds) | ✅ Done | Archived: [resolved finding C-08](ResolvedFindingsArchive.md) |
| [C-09 · The HUD searches the level every frame](#c-09--the-hud-searches-the-level-every-frame) | ✅ Done | Archived: [resolved finding C-09](ResolvedFindingsArchive.md) |
| [C-10 · Player-facing text is `FString`, not `FText`](#c-10--player-facing-text-is-fstring-not-ftext) | ✅ Done | Archived: [resolved finding C-10](ResolvedFindingsArchive.md) |
| [C-11 · The code isn't clean under the repo's `.clang-format`, and the formatter disagrees with the written rules](#c-11--the-code-isnt-clean-under-the-repos-clang-format-and-the-formatter-disagrees-with-the-written-rules) | ✅ Done | Archived: [resolved finding C-11](ResolvedFindingsArchive.md) |
| [C-12 · Magic numbers remain, and some values are defined twice](#c-12--magic-numbers-remain-and-some-values-are-defined-twice) | ✅ Done | Archived: [resolved finding C-12](ResolvedFindingsArchive.md) |
| [C-13 · Header layout and API comments miss a few rules](#c-13--header-layout-and-api-comments-miss-a-few-rules) | ✅ Done | Archived: [resolved finding C-13](ResolvedFindingsArchive.md) |
| [C-14 · Bindings and spawned actors aren't cleaned up](#c-14--bindings-and-spawned-actors-arent-cleaned-up) | ✅ Done | Archived: [resolved finding C-14](ResolvedFindingsArchive.md) |
| [C-15 · Includes, module dependencies and small hygiene](#c-15--includes-module-dependencies-and-small-hygiene) | ✅ Done | Archived: [resolved finding C-15](ResolvedFindingsArchive.md) |
| [C-16 · The template classes don't follow the guide, and the guide doesn't say whether they should](#c-16--the-template-classes-dont-follow-the-guide-and-the-guide-doesnt-say-whether-they-should) | ✅ Done | Archived: [resolved finding C-16](ResolvedFindingsArchive.md) |
| [C-17 · Tests cover the tile and toolbar, not the rest of the rules](#c-17--tests-cover-the-tile-and-toolbar-not-the-rest-of-the-rules) | ✅ Done | Archived: [resolved finding C-17](ResolvedFindingsArchive.md) |
| [C-18 · Config and content leftovers from the template](#c-18--config-and-content-leftovers-from-the-template) | ✅ Done | Archived: [resolved finding C-18](ResolvedFindingsArchive.md) |

## Executive assessment

**Overall: 6/10.** The guide is well organized, concrete, and tailored to the project's Unreal workflow. Its emphasis on ownership, UObject lifetime, IWYU, formatting, tests and explicit error handling gives a solo developer a useful review checklist.

The main weakness is that several rules are absolute where Unreal and C++ need context, and some rules contradict either their own examples or [Architecture.md](../Architecture.md). The biggest risks are in pointer ownership language, bool-returning action naming, test setup status, and guidance that could encourage presentation dependencies. The guide is a good local style baseline, but some rules should be clarified before treating it as a source of truth.

Scores use a 1–10 scale: 1 means misleading or absent; 5 means usable but has material gaps; 10 means accurate, specific and actionable for this project's scope.

| Area | Score | Assessment |
|---|---:|---|
| C++ and Unreal correctness | 6/10 | Many sound defaults, but pointer, loading and framework rules need qualifications. |
| Internal consistency | 5/10 | A few contradictions between naming rules and examples, plus a cross-document presentation mismatch. |
| Memory, reflection and lifetime guidance | 6/10 | Strong awareness of GC and weak references, but the blanket `TObjectPtr` rule obscures reference semantics. |
| Naming and formatting | 7/10 | Specific and mostly enforceable; some naming rules are too rigid for action APIs. |
| Build and module guidance | 5/10 | IWYU is good, but the proposed folder/include-path migration is over-prescriptive. |
| Testing and verification | 4/10 | Useful test intent, but CQTest is described as the standard before setup is complete. |
| Error handling and diagnostics | 6/10 | Good distinction between programmer errors and runtime failures; HUD advice needs to respect dependency direction. |
| Maintainability and usability | 7/10 | Strong layout and checklist; numeric thresholds and absolutes need rationale or softer language. |

### Code conformance (2026-10-29)

**Overall: 7/10.** The code is small, readable and mostly follows the guide: every class has one job and a header comment, names and prefixes are consistent, UObject references use the right pointer types, content uses soft references with asset bundles, and the newest code (`FFarmToolbar`, `UFarmContentData`) is tested and cleanly separated. The gaps are concentrated in a few places: the three known deviations from section 16 are still open, the code isn't clean under the repo's own `.clang-format`, player-facing text isn't `FText`, the HUD searches the level every frame, and tests cover the tile and toolbar but not the farming component, clock or saving.

| Area | Score | Assessment |
|---|---:|---|
| Naming, headers and comments | 8/10 | Prefixes, `Farm` prefix, SPDX headers and class comments are consistent. A few engine overrides are public and some action results are undocumented. |
| Formatting | 6/10 | Hand-formatted code is close to the rules, but eight files change under clang-format and three lines exceed 140 characters. |
| Memory, pointers and lifetime | 8/10 | Strong, weak and soft references are used as section 7 describes. Delegate bindings and spawned tiles are never cleaned up in `EndPlay`. |
| Encapsulation | 5/10 | Seed and harvest counts and many tunables are still public mutable members, as section 16 already records. |
| Functions, constants and duplication | 7/10 | Functions are short with early returns. Magic numbers remain in visual code, and key hints duplicate the key bindings. |
| Errors, logging and player text | 6/10 | Good warnings for content mistakes. Player-facing strings are `FString`, and gameplay still calls the HUD. |
| Performance and ticking | 6/10 | Ticking is off by default, but the HUD searches the level every frame and the farming component polls the clock and draws debug shapes every frame. |
| Tests | 6/10 | CQTest is set up and 13 tests pass. The farming component, clock and save round trip have none. |

## Findings

### C-01 — The bool naming rule conflicts with the `Till()` API

Archived as [resolved finding C-01](ResolvedFindingsArchive.md#c-01-the-bool-naming-rule-conflicts-with-the-till-api).
### C-02 — “Every UObject member is TObjectPtr” blurs strong, weak and soft references

Archived as [resolved finding C-02](ResolvedFindingsArchive.md#c-02-every-uobject-member-is-tobjectptr-blurs-strong-weak-and-soft-references).
### C-03 — CQTest is prescribed, but the project setup is still marked pending

Archived as [resolved finding C-03](ResolvedFindingsArchive.md#c-03-cqtest-is-prescribed-but-the-project-setup-is-still-marked-pending).
### C-04 — Error feedback guidance can be read as coupling gameplay to the HUD

Archived as [resolved finding C-04](ResolvedFindingsArchive.md#c-04-error-feedback-guidance-can-be-read-as-coupling-gameplay-to-the-hud).
### C-05 — The source-folder migration prescribes `PublicIncludePaths` too broadly

Archived as [resolved finding C-05](ResolvedFindingsArchive.md#c-05-the-source-folder-migration-prescribes-publicincludepaths-too-broadly).
### C-06 — “Use UE types, not the standard library” is broader than the stated reasons justify

Archived as [resolved finding C-06](ResolvedFindingsArchive.md#c-06-use-ue-types-not-the-standard-library-is-broader-than-the-stated-reasons-justify).
### C-07 — The synchronous asset-load prohibition is too absolute

Archived as [resolved finding C-07](ResolvedFindingsArchive.md#c-07-the-synchronous-asset-load-prohibition-is-too-absolute).
### C-08 — Several numeric rules are presented as universal thresholds

Archived as [resolved finding C-08](ResolvedFindingsArchive.md#c-08-several-numeric-rules-are-presented-as-universal-thresholds).
## Code review findings (2026-10-29)

Findings from checking the code against the guide. Design-level findings from the same review are in [ArchitectureAudit.md](ArchitectureAudit.md) (A-10 onward). Problems already listed in the guide's [known deviations](../CodingGuidelines.md#16-known-deviations-to-clean-up) or the architecture's [known gaps](../Architecture.md#17-known-gaps) are not repeated as findings; their status is in [Status of earlier findings and known deviations](#status-of-earlier-findings-and-known-deviations-2026-10-29).

### C-09 — The HUD searches the level every frame

Archived as [resolved finding C-09](ResolvedFindingsArchive.md#c-09-the-hud-searches-the-level-every-frame).
### C-10 — Player-facing text is `FString`, not `FText`

Archived as [resolved finding C-10](ResolvedFindingsArchive.md#c-10-player-facing-text-is-fstring-not-ftext).
### C-11 — The code isn't clean under the repo's `.clang-format`, and the formatter disagrees with the written rules

Archived as [resolved finding C-11](ResolvedFindingsArchive.md#c-11-the-code-isnt-clean-under-the-repos-clang-format-and-the-formatter-disagrees-with-the-written-rules).
### C-12 — Magic numbers remain, and some values are defined twice

Archived as [resolved finding C-12](ResolvedFindingsArchive.md#c-12-magic-numbers-remain-and-some-values-are-defined-twice).
### C-13 — Header layout and API comments miss a few rules

Archived as [resolved finding C-13](ResolvedFindingsArchive.md#c-13-header-layout-and-api-comments-miss-a-few-rules).
### C-14 — Bindings and spawned actors aren't cleaned up

Archived as [resolved finding C-14](ResolvedFindingsArchive.md#c-14-bindings-and-spawned-actors-arent-cleaned-up).
### C-15 — Includes, module dependencies and small hygiene

Archived as [resolved finding C-15](ResolvedFindingsArchive.md#c-15-includes-module-dependencies-and-small-hygiene).
### C-16 — The template classes don't follow the guide, and the guide doesn't say whether they should

Archived as [resolved finding C-16](ResolvedFindingsArchive.md#c-16-the-template-classes-dont-follow-the-guide-and-the-guide-doesnt-say-whether-they-should).
### C-17 — Tests cover the tile and toolbar, not the rest of the rules

Archived as [resolved finding C-17](ResolvedFindingsArchive.md#c-17-tests-cover-the-tile-and-toolbar-not-the-rest-of-the-rules).
### C-18 — Config and content leftovers from the template

Archived as [resolved finding C-18](ResolvedFindingsArchive.md#c-18-config-and-content-leftovers-from-the-template).
## Status of earlier findings and known deviations (2026-10-29)

*This section is the state at the code review. The state after the clean-up is in [Re-audit after the clean-up](#re-audit-after-the-clean-up-2026-10-29).*

C-01 to C-08 were documentation findings and stay resolved; the guide still says what their status paragraphs describe. Two follow-ups:

- **C-03:** CQTest is now set up as section 13 describes (developer-tools-only dependency, no plugin), the first tests run, and the roadmap item is ticked. The finding is fully closed.
- **C-04:** the guide is right, but the code it names as a known gap is unchanged: `UFarmingComponent` and `UFarmSaveSubsystem` still call `AFarmHUD::ShowMessage` and `AppendMessage`.

The guide's [known deviations](../CodingGuidelines.md#16-known-deviations-to-clean-up), checked against the code: (at the time of the code review; all three are fixed now, see below)

| Deviation | Status |
|---|---|
| `UFarmingComponent::Seeds` and `HarvestedCrops` are public and written by the save subsystem | **Open.** Also read directly by `SFarmHudWidget::GetInventoryText`. |
| Tunables on `AFarmTile`, `AFarmGrid` and `AFarmDayCycle` are public | **Open.** The same holds for `UFarmingComponent::ReachDistance` and `AFarmHUD::MessageDuration`, which the list doesn't name. The newer classes (`UFarmContentData`, `UFarmCropData`, `UFarmToolData`) follow the rule. |
| `FarmHudWidget.h` needs `// clang-format off` / `on` | **Open.** See C-11. |

## Positive foundations to preserve

- The ownership guidance and links to the architecture document make code placement a deliberate decision rather than a convenience.
- The warnings about UObject lifetime, `IsValid`, safe delegate binding and not capturing `this` in long-lived lambdas address common Unreal failure modes.
- The IWYU and forward-declaration guidance supports faster, more reliable builds when applied with Unreal Header Tool requirements in mind.
- The guide treats game-rule tests and bug-regression tests as normal work, rather than optional polish.
- The error-handling section distinguishes programmer invariants (`check`/`ensure`) from recoverable runtime conditions and designer mistakes.
- The review checklist and known-deviation list are practical tools for a small project, provided they stay synchronized with the actual build and architecture.

Seen in the code on 2026-10-29:

- `FFarmToolbar` keeps rules in a plain struct the component owns, so they're tested without a level. It is the model for the tile-state struct and for testing the farming component.
- `UFarmContentData` puts the content ID, primary asset ID and bundle loading in one place, and the newest classes (`UFarmContentData`, `UFarmCropData`, `UFarmToolData`) follow the encapsulation rule with private `AllowPrivateAccess` tunables and getters.
- Content mistakes degrade with a clear warning (a missing crop or tool asset, an empty toolbar, a restored planted tile without a crop) instead of crashing.
- Lambdas that can outlive their object capture a `TWeakObjectPtr`, as section 9 asks.
- Every one of our source files carries the SPDX header, and every one of our classes has a class comment.

## Recommended correction order

1. [x] Clarify strong, weak and soft UObject reference rules (C-02; resolved 2026-10-28).
2. [x] Resolve the bool naming contradiction and HUD feedback dependency (C-01, C-04; resolved 2026-10-28).
3. [x] Reconcile CQTest documentation with the actual project configuration (C-03; resolved 2026-10-28). The roadmap item stays open until the first test runs.
4. [x] Tighten module include-path guidance before source folders are reorganized (C-05; resolved 2026-10-28).
5. [x] Qualify the standard-library and synchronous-load rules; soften numeric thresholds (C-06 through C-08; resolved 2026-10-28).

From the 2026-10-29 code review:

6. [x] Make the code clean under `.clang-format` in one formatting-only commit, after settling the formatter version and the ternary and Slate exceptions (C-11, C-15).
7. [x] Add the missing tile, clock and farming tests, and tick the roadmap's tile test item (C-17).
8. [x] Cache the HUD's references instead of searching every frame (C-09).
9. [x] Move player-facing text to `FText` together with the feedback event (C-10).
10. [x] Clean up bindings and spawned tiles in `EndPlay` / `Deinitialize` (C-14).
11. [x] Name the remaining magic numbers, fix the header details and decide the template code rule (C-12, C-13, C-16).
12. [x] Clear the template leftovers in config and content (C-18). The editor-only steps are in the roadmap.

## Re-audit after the clean-up (2026-10-29)

Every code review finding above was worked through, then all of `Source/Vestige` was checked again against the guide and its [review checklist](../CodingGuidelines.md#17-review-checklist): formatting under the reference clang-format, includes (a non-unity build without precompiled headers compiles every file on its own), `UObject` pointer types, encapsulation, magic numbers, ticking and per-frame work, trace scopes, comments and SPDX headers. The editor target, the non-unity build and the Shipping game target build without warnings, and the 58 `Vestige` tests pass.

**Code conformance: 9/10.** The guide's [known deviations](../CodingGuidelines.md#16-known-deviations-to-clean-up) list is empty: the counts became private with a save struct (812ea57), the tunables are private (a04b349, with `ReachDistance` in 812ea57 and the HUD's settings in c87081e), and the Slate markers are in (f1e2343). The last fix of the re-audit turned off overlap events on meshes nothing overlaps (6c45ece).

Left as they are, on purpose, and recorded in [Architecture.md, decision log](../Architecture.md#16-decision-log) or the [architecture re-audit](ArchitectureAudit.md#re-audit-after-the-clean-up-2026-10-29): `UFarmSaveGame` keeps public members because it is a plain data container; crops and the held tool keep their shadows; the day cycle searches for its lights once in `BeginPlay`; and Epic's template files aren't brought up to the guide.

## Review limits

The first review (C-01 to C-08) is a documentation audit, not a compiler or static-analysis audit. Project configuration was checked for the CQTest setup claim, and the architecture document was checked for the HUD dependency rule. No C++ build, tests or formatter were run because no code changed. Those findings assess the coding guide as guidance and do not claim that every rule is violated in the implementation.

The code review (C-09 onward) read every file in `Source/` and `Config/` on `main` at commit `d9f10d7` (2026-10-28, tools as data assets). @DunderGG's PC wasn't reachable, so uncommitted local work (the tool data assets themselves) wasn't seen. clang-format 18.1 was run with the repo's `.clang-format`; Visual Studio's bundled version may differ in details. Blueprints and data assets were checked only through the asset and class references stored in the `.uasset` files, not opened in the editor, so their graphs weren't reviewed. Nothing was compiled and no tests were run: the cloud environment has no Unreal Engine.
