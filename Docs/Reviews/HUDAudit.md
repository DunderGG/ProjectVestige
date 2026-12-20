<!-- SPDX-License-Identifier: CC-BY-NC-SA-4.0 -->
# HUD audit

**Reviewed:** 2026-12-16
**Scope:** A critical review of the HUD redesign: [HUDDesign.md](../HUDDesign.md) and the HUD entries in [GameDesign.md](../GameDesign.md) section 12, [Architecture.md](../Architecture.md) section 13, [DecisionLog.md](../DecisionLog.md) and the [UI guide](../Systems/06-UserInterface.md). It covers the C++, tests, editor scripts and docs from the commit "Improve HUD layout readability" (2026-12-13) to "Add an opt-in UBA detour switch" (2026-12-16), plus the HUD play-test fixes (`Saved/AgentWork/hud-playtest-fixes/`), which were still uncommitted in the working tree when they were reviewed on 2026-12-16 and were committed later that day. The review checks the work against [AGENTS.md](../../AGENTS.md), [CodingGuidelines.md](../CodingGuidelines.md), [Architecture.md](../Architecture.md), [TestStrategy.md](../TestStrategy.md) and Epic's UMG practice. It's a static review. Nothing was built or run, and nothing was changed. Line numbers refer to the working tree on 2026-12-16.

## Executive assessment

**Overall: 6/10.** The HUD is built the right way in the places that matter most for performance and translation. Widgets update from events, never from per-frame bindings or widget ticks. Artwork is soft-referenced and loaded asynchronously, with the load cancelled when it's no longer wanted. All player-facing text is `FText`, with proper plural formatting. The layer order is respected. The next-night growth rule moved into `FFarmTileState::EvaluateNextNightGrowth`, which `AdvanceDay` now reuses, so the HUD doesn't keep a second copy of a game rule.

The weaknesses are in design and maintenance, not in the frame budget. The design document is a pixel specification spread over five documents that already disagree with each other. Four of the six state lamps carry no state. The corner cards cover the bottom quarter of a 1280x800 screen with mostly empty panel. Layout that UMG should own is recomputed in C++ on every resize. The tests pin layout numbers, which the approved test strategy says to delete (resolved since, H-02). The play-test-fix round wasn't verified when it was reviewed; it has been since (H-01).

Scores use a 1–10 scale: 1 means wrong or risky; 5 means it works but needs material changes; 10 means clean, idiomatic and well matched to the project's rules.

| Area | Score | Assessment |
|---|---:|---|
| Player-facing design | 5/10 | Clear target precedence, a careful growth readout and a good zero-stamina cue; oversized cards, decorative lamps and a target card that mostly repeated the prompt (all resolved since, H-04 to H-06). |
| Event-driven performance | 8/10 | No widget tick or bindings; the per-frame compass sampling is justified and recorded, and its slot moves cost no more than render translation would (H-09, closed). |
| UMG and Unreal practice | 5/10 | Common UI layers, async loads and `BindWidgetOptional` parts are right; layout is found by name and rebuilt in C++, and scaling is applied twice. |
| Ownership and architecture | 6/10 | Good use of existing owners for lamps and the growth rule; `AVestigeHUD` keeps growing, and the zone is tied to the HUD class instead of the map. |
| Translation and handheld readiness | 8/10 | `FText` throughout, a wrap budget for longer translations, and 1280x800 captures; card sizes cost too much screen on handheld. |
| Tests | 4/10 | Good behaviour tests for growth text, idle rotation, pause and lamps; many tests copied layout values, against TestStrategy section 6 (resolved since, H-02). |
| Documentation | 4/10 | Thorough and well linked, but over-specified, duplicated across five documents, and already inconsistent (duplicates resolved since, H-10). |
| Process and verification | 5/10 | The lane flow, reviewer and art reviewer were used; the play-test-fix round had failed verification when it was reviewed (resolved since, H-01). |

## Findings

### H-01 — The play-test-fix round is unverified

**Severity: High**

**Status: Resolved (2026-12-16).** The round was committed as "Refine HUD illustrations", "Add safe widget root wrapping" and "Improve HUD presentation after play-test", after the code and art reviewers had approved it and the integrated captures had been taken. On the committed revision, `Tools/Verify-Vestige.ps1 -GameTarget` built both targets with no source warnings and passed all 1,420 tests, and the off-screen game runs of `Vestige.BagInput`, `Vestige.SettingsInput` and `Vestige.PlayerPause` passed. The compiler errors needed no code change: the same three module files compiled cleanly with the default build settings. They had appeared in a sandboxed session, in the compiler and the linker alike, so the build environment is the likely cause. The commits PlayTest.md names for this round, "Refine HUD illustrations" and "Improve HUD presentation after play-test", both exist.

The play-test fixes (lamps, compass width, vignette and panorama layout, new artwork) were uncommitted and hadn't passed verification. The independent code review in `Saved/AgentWork/hud-playtest-fixes/final-code-review.md` said CHANGES NEEDED. `Tools/Verify-Vestige.ps1` had stopped on MSVC internal compiler errors and LNK1000. Only a direct `-NoUBA` diagnostic build had run: no full `Vestige` suite, no `-GameTarget` build and no final integrated captures. [PlayTest.md](../PlayTest.md) named a commit, "Fix HUD presentation after play-test", that didn't exist.

**Why it mattered:** AGENTS.md step 6 requires a clean verifier summary, including `-GameTarget` for C++ changes, before any commit. A pending check that names a missing commit can't be mapped to its change.

**Recommended change:** Keep the round uncommitted until `Tools/Verify-Vestige.ps1 -GameTarget` passes after the last source and test change, and the reviewer re-approves. Commit the round as a short series of small commits, and name in PlayTest.md the commit that actually lands.

### H-02 — Tests pin layout numbers, against the approved test strategy

**Severity: High**

**Status: Resolved (2026-12-17).** The value copies were deleted under TestStrategy section 6, case 2: `Compass.ViewportInsetsAndLampRailsStaySeparated`, five `HudComposition` tests (`HasSeparateCardsAndClippedCompass`, `AuthoredCardsKeepEqualQuarterViewportBounds`, `RuntimeFramesScaleBelowTheReferenceSize`, `ZoneVignetteTracksCardWidthAndMargin`, `LongTargetNameWrapsWithinTheClearanceAtMinimumCardWidth`) and three `UIScale` tests (`CardsKeepReadableBoundsAtLargeScale`, `FramesFollowTheScaleBelowOneHundredPercent`, `CompassFrameWidthScalesBelowOneHundredPercent`). The three `Vestige.HudLayout.ThePartsNeverOverlap` tests (at 1280x800, at 1920x1080 and at 150% on 1280x800) replace them: each lays a fresh HUD out in a virtual window with `Tests/VestigeWidgetLayout.h` (painting works under `-nullrhi`) and checks that the cards, hotbar and compass stay on screen and apart at 1280x800 and 1920x1080 at 100% and at 1280x800 at 150%, each size on a fresh HUD. The lamp-state tests are removed with the lamps, and the 60% case and the message list are added when the cards are laid out in `WBP_Hud` (H-03, H-04).

[TestStrategy.md](../TestStrategy.md) section 6, case 2, says to delete a test that pins "a tuning value, a layout number or an asset setting with no rule behind it". Many new HUD tests did exactly that. For example, `Tests/VestigeCompassTests.cpp:90-151` (`ViewportInsetsAndLampRailsStaySeparated`) asserted viewport insets of 44/16/44/12, ZOrders -1/0/1/2, label offsets 20/24 and an 8-unit lamp gap. `Tests/VestigeHudCompositionTests.cpp:149` onwards asserted widget names, ZOrders and texture names. The HUD work added about 2,500 test lines for about 1,100 lines of UI code, about 1,100 of them in the play-test-fix round alone.

**Why it mattered:** Each such test was a second copy of a designer value. Every visual tweak would have had to change it, which is the token and maintenance cost the strategy was written to stop, and it caught no bug.

**Recommended change:** Keep the behaviour tests: lamps follow their state, bearing wrap at 0/360, idle rotation and the pause restart, the next-night growth text, and cards never overlapping the hotbar at 1280x800, 1920x1080 and at 60% and 150% scale. Keep the off-screen captures for looks. Delete the value copies, citing case 2 in the commit body.

### H-03 — Layout is computed in C++ instead of authored in UMG

**Severity: Medium**

**Status: Resolved (2026-12-18).** `SetUpHudCards.py` authors the cards, the hotbar and the status card (the vignette slot included) in `WBP_Hud`; `UVestigeHudWidget` binds `StatusCardSize`, `TargetCardSize`, `HotbarSize` and `TargetCard` and only stacks the cards above the hotbar, reading every size and margin from them. `ReferenceScale`, `CalculateCardLayout` and the vignette sizing are gone. The key hints box, which had the last two string lookups, is gone (see H-12).

`UI/VestigeHudWidget.cpp:92-113` finds the cards, hotbar tray and hints with `WidgetTree->FindWidget(TEXT("StatusCard"))` and similar string lookups, not `BindWidgetOptional`. Lines 188-286 then rewrite the anchors, alignment and offsets of both cards, the vignette, the hints and the hotbar tray on every viewport resize and scale change. `ReferenceScale` multiplies viewport-fraction sizes by the UI scale on top of `UUserInterfaceSettings::ApplicationScale`, which already scales the whole layout. The two are made to cancel out below 100%.

**Why it matters:** Renaming a widget in the designer silently breaks the layout, because no compile-time binding catches it. Anything set in the designer is overwritten at runtime, so the WBP no longer shows what the game draws. Two scaling mechanisms working against each other are hard to reason about, and each tweak needs C++.

**Recommended change:** Author anchors and sizes in `WBP_Hud`, in layout units, and let the DPI curve and `ApplicationScale` do all the scaling. Bind any part C++ still needs with `BindWidgetOptional`. Keep C++ only for the one case anchors can't express: moving the cards above the hotbar when the side space is too narrow.

### H-04 — The corner cards cover too much of the farm

**Severity: Medium**

**Status: Resolved (2026-12-18).** The cards are 416 wide and at least 176 high (about 16% of the viewport's height at both reference sizes) and grow upward with their text. A card taller than its minimum is expected only for the states HUDDesign.md names: the status card when date and clock wrap, and a growing crop on contaminated soil.

The design gives each corner card a quarter of the viewport's width and height (320x200 at 1280x800). In the 1280x800 capture `Saved/AgentWork/hud-playtest-fixes/capture-target-1280/.../HudTarget_1280x800.png`, the two cards and the hotbar cover the bottom quarter of the screen. Most of that is empty cream panel: the target card shows two short lines in a 320x200 box.

**Why it matters:** With the camera behind and above the farmer, the tiles beside and behind the farmer sit in the lower part of the screen. Opaque, mostly empty panels cost the most view on the handheld target, for no information.

**Recommended change:** Size the cards to their content with a maximum width, at about half the current height, and keep equal widths for symmetry. This is a reversible presentation call, made under the maintainer's 2026-12-03 instruction to decide for him. Record it in GameDesign.md section 12 so he can overrule it.

### H-05 — Four of the six lamps carry no state

**Severity: Medium**

**Status: Resolved (2026-12-17).** The compass and hotbar tubes are painted into the frame art and the target card's lamp is a static bezel with a steady glow ("Remove the compass, hotbar and target lamp states"); only the status card's lamp is live.

HUDDesign.md says the lights "have meaning" and rejects always-lit bulbs as decoration. But the compass lamps are lit exactly when the compass is visible: `UVestigeCompassWidget::UpdateVisibility` (`UI/VestigeCompassWidget.cpp:223-238`) collapses the whole widget whenever the lamps would be dark. The hotbar lamps mean "the selected slot isn't empty". That's nearly always true, and the selection frame and the item label already show it. Only the stamina and target-card lamps report a state the player would otherwise miss or have to read.

**Why it matters:** A light that looks like a signal but never says anything teaches players to ignore the lights, which weakens the stamina warning and the future red danger cue. The four lamps also add bindings, an editor root-wrapping helper (`WrapRootWidget`), a hotbar root change and tests for no player benefit.

**Recommended change:** Paint the compass and hotbar tubes into the frame art in a steady glow, to match the concept, and remove their bindings, code and tests. Keep stamina and target as the HUD's only state lamps until a system supplies a real state for more.

### H-06 — The target card mostly repeats the action prompt, and its names are hard-coded

**Severity: Medium**

**Status: Resolved (2026-12-19).** The bed, well, shipping bin and seed dispenser have an editable `DisplayName`; Hob's name was already character data. The shipping bin's card says what its contents will pay ("Pays 250 in the morning.") and follows the shipment while the player faces the bin. The bed, well, dispensers and Hob show the name and the prompt only; a dispenser's price stays in its prompt. The card's fallback without filler was done on 2026-12-18. `Tools/Verify-Vestige.ps1 -GameTarget` passed all 1,510 tests, and the off-screen `Vestige.Smoke` game run passed.

The target-card texts added to the interactables mostly restated the prompt. The well showed its option text, the bed "Sleep until morning.", the shipping bin "Ships the item in your hand." and Hob "Talk.". The names ("Well", "Shipping bin", "Seed dispenser") were `LOCTEXT` in actor C++ (`Farming/FarmWell.cpp`, `Farming/FarmShippingBin.cpp`, `Farming/FarmShopDispenser.cpp`).

**Why it mattered:** The card earns its screen space only by saying what the prompt doesn't. Hard rule 11 ("design for mods") expects player-facing content to be data: a Blueprint or mod subclass can't rename a C++ literal.

**Recommended change:** Give each interactable an editable `FText` display name (an `EditAnywhere` property or its data asset). Show state the prompt lacks, such as a dispenser's price or the bin's pending payout for the night. When there's nothing more, show only the name instead of filler.

### H-07 — The zone is chosen by the HUD class, not by the map

**Severity: Medium**

**Status: Resolved (2026-12-19).** `ZoneId` is gone from `AVestigeHUD`. `BeginPlay` asks `UVestigeZoneData::FindForMap` for the catalogued zone that names the current map; a map without one gets a HUD with no compass, vignette or idle texts, and one Log line. Two zones naming one map fail data validation, and in play the first by ID is used, with a warning. `Tools/Verify-Vestige.ps1 -GameTarget` passed all 1,494 tests, and an off-screen run of `L_Farm` showed the farm's compass, vignette and idle tip with no warning from `BP_HUD`, which therefore wasn't resaved.

`AVestigeHUD` had an `EditDefaultsOnly` `ZoneId` (`UI/VestigeHUD.h`), set on `BP_HUD`. `BeginPlay` resolved it and logged an error if the zone didn't name the current map. `UVestigeZoneData` already stored its map and had `MatchesMapPackage`.

**Why it mattered:** One HUD class could serve only one map. The first second map, such as an interior or a town, would have logged an error and lost its compass and vignette unless someone made a second HUD Blueprint per map. Changing it was cheap with one map; with more it wouldn't have been.

**Recommended change:** Find the zone whose `Map` matches the current world through the content catalogue (or the Asset Manager's registry), and remove `ZoneId` from the HUD. Record the change in the decision log.

### H-08 — `AVestigeHUD` keeps gaining jobs

**Severity: Medium**

**Status: Resolved (2026-12-19).** `AVestigeHUD` owns two small types that tests can use without a HUD. `FVestigeTargetCardPresenter` (2026-12-18) builds the target card's content from the focused actor, option and tile, with the tile formatting. `FVestigeIdleRotation` (`UI/VestigeIdleRotation.h`) runs the idle notes: the current note, the neutral text, the world timer and what holds it (a target, a talk, the bag, the settings, pause). The HUD still finds the target, follows the events and samples the camera for the compass. `Tools/Verify-Vestige.ps1 -GameTarget` passed all 1,504 tests.

`UI/VestigeHUD.cpp` was 967 lines. On top of the status line, prompts, key hints, messages, screens, voice and navigation config, it resolved the target card, formatted farm tiles, ran the idle-note rotation and its timer, listened for pause, and sampled the camera for the compass every frame. Its row in Architecture.md section 13 had become a paragraph.

**Why it mattered:** Hard rule 1 gives every class one job. A presentation class that collects every HUD concern becomes the place every HUD change lands, and every test has to build it.

**Recommended change:** Move target resolution, tile formatting and idle rotation into a small target-card presenter the HUD owns (a plain struct or `UObject`), and test it without a HUD. Update the ownership table in the same commit.

### H-09 — The compass relays out canvas slots every frame

**Severity: Low**

**Status: Closed without a code change (2026-12-19).** The recommendation rests on a wrong premise. In UE 5.8 `SWidget::PrivateRegisterAttributes` registers the render transform as `Layout | RenderTransform`, and `FWidgetProxy::ProcessLayoutInvalidation` then invalidates the parent's layout as well, so `SetRenderTranslation` doesn't skip layout. The HUD is under no invalidation panel and global invalidation is off, so Slate lays the HUD out every frame either way. The render-translation version was built, then dropped because it saves nothing. The UV-offset material isn't worth its parts: since 2026-12-17 each strip also holds the tick marks. This was read from the engine source, not measured; the [decision log](../DecisionLog.md) has the entry.

The per-frame sampling is justified and recorded in the decision log (the camera can turn while the pawn stands still). But `UVestigeCompassWidget::UpdateLayout` (`UI/VestigeCompassWidget.cpp:198-221`) calls `SetOffsets` or `SetPosition` on 11 canvas slots each time the view changes, and each call invalidates the canvas layout. The panorama is drawn as two images, A and B, to cover the seam.

**Why it matters:** The cost is small but recurs every frame the camera turns. Epic's way to move widgets each frame is the render transform, which skips layout.

**Recommended change:** Move the labels and marker with `SetRenderTranslation`. Draw the panorama as one image with a material whose UV offset comes from a scalar parameter, which makes the A/B seam copies unnecessary. This is simpler as well as cheaper, so it needs no measurement under hard rule 12.

### H-10 — HUD pixel values are duplicated across five documents and already disagree

**Severity: Low**

**Status: Resolved (2026-12-19).** The [UI guide](../Systems/06-UserInterface.md) is the only document with the HUD's current sizes, next to the scripts, C++ defaults and Widget Blueprints that set them. The other documents, the editor scripts' README included, say what each part is for; HUDDesign.md, GameDesign.md section 12 and the settings guide link to the UI guide for the sizes. The design documents keep the rules about reading, such as the 12 px minimum text height. Both decision logs keep the numbers of their day: their introductions say so, and the GameDesign.md entries that were still unmarked, the 9 px vignette inset among them, now say what replaced them. The 12 px inset in DecisionLog.md was already marked replaced. One copy is left in a code comment, in `UI/VestigeHudWidget.h`, for the next change that builds that file.

HUDDesign.md (about 3,800 words) specifies pixel sizes, insets, ZOrders and percentages. The same numbers are repeated in GameDesign.md sections 12 and 14, DecisionLog.md, Architecture.md Part B and the UI guide. They already drift: the 2026-12-16 entry at the top of DecisionLog.md says the vignette is "anchored 12 px from the lower-right card edges", while GameDesign.md and HUDDesign.md say 9 px from the bottom.

**Why it matters:** Every tweak has to touch five files, and a reader can't tell which value is current.

**Recommended change:** Keep the design documents to intent and player-facing rules (what each card shows, what a lamp means, minimum text size). Keep exact numbers only in the code constants or the WBP, and the UI guide. Fix the existing contradiction when the docs are next edited.

### H-11 — Colours and settings sit in the wrong place

**Severity: Low**

**Status: Resolved (2026-12-20).** The `VestigeEditor` module applies the UI scale when Play in Editor begins, right after it saves the editor's own scale, and `UVestigeHudWidget` no longer does ("Apply the UI scale in Play in Editor from the editor module"). `Vestige.PlayInEditor` tests it in a real Play in Editor session. The water and contamination colours, with the text colour, have been `EditDefaultsOnly` Style properties of `UVestigeTargetCardWidget` (`TextColor`, `WateredColor`, `ContaminatedColor`) since 2026-12-18; `TextColor` colours every card text but the contamination line.

`UVestigeHudWidget::SetTileStatus` (`UI/VestigeHudWidget.cpp:488,494`) uses literal `FLinearColor`s for the water and contamination text, while the stamina colours are Style properties. `UVestigeHudWidget::NativeConstruct` (lines 79-84) applies the UI scale setting in PIE.

**Why it matters:** Hard rule 8 asks for named constants, and look settings belong in the WBP. Applying a user setting isn't the HUD's job: if the HUD class changes, the setting stops applying in PIE.

**Recommended change:** Make the two colours `EditDefaultsOnly` Style properties. Apply the UI scale when PIE starts from the editor module or the settings object, not from a widget.

### H-12 — Smaller code and doc issues

**Severity: Low**

**Status: Resolved (2026-12-20).** Every item below is done, each with its date.

- `SetStamina` sets the "No stamina" and "Exhausted" texts on every call (`UI/VestigeHudWidget.cpp:333,339`). Set them once in `NativeConstruct` or the WBP. *(Done 2026-12-19: set once in `NativeOnInitialized`.)*
- `AVestigeHUD::RefreshTileText` now builds the whole target card and idle note, and `RefreshPromptText` calls it. Rename it to `RefreshTargetCard` so the coupling is visible. *(Done 2026-12-18.)*
- `VestigeCompass::SetDirectionSlot` hard-codes the label height `20.f` (`UI/VestigeCompassWidget.cpp:46`). Use a named constant or the WBP slot's own value. *(Done 2026-12-17: the compass rebuild keeps the WBP slot's own vertical position and size.)*
- The dark key-hints box doesn't match the enamel frames in the 1280x800 capture. *(Done 2026-12-18: the box is removed; the hotbar's use key, the bag tab and the target card's prompt show its keys.)*
- AGENTS.md gained about 19 lines of sandbox build workarounds. Every agent reads AGENTS.md on every task, so move them to [Setup.md](../Setup.md) or the `Tools/VerifyVestige` README and leave a one-line pointer. *(Done 2026-12-20: they are in Setup.md, section 13.)*

**Recommended change:** Fix each when the code or doc is next touched.

## Positive foundations to preserve

- Event-driven updates throughout: no UMG bindings, no widget tick, timers for the idle notes, and early-outs when values haven't changed.
- `FFarmTileState::EvaluateNextNightGrowth` is the single source for overnight growth, used by both the farm and the HUD.
- Soft references and async loads for the panorama and vignette, with cancelled handles and stale-load checks.
- Target precedence (focused interactable first, aimed tile second) matches the interaction component, and a valid target without authored info keeps its fallback instead of falling back to idle.
- The zero-stamina cue pairs colour with a label, the number and an empty meter, so colour is never the only signal.
- The pause interface (`IVestigePauseStateSource`) keeps the UI layer from including the game layer.
- Data validation on `UVestigeZoneData` checks assets through the registry without loading them.

## Recommended correction order

1. [x] Verify the play-test-fix round and commit it in small commits (H-01).
2. [x] Delete the layout-value tests (H-02).
3. [x] Shrink the corner cards (H-04) and make the compass and hotbar tubes static frame art (H-05).
4. [x] Choose the zone from the map (H-07) and extract the target-card presenter and the idle rotation (H-08).
5. [x] Move the static layout into `WBP_Hud` (H-03). The compass keeps its slots (H-09, closed 2026-12-19 without a code change).
6. [x] Improve the target-card content and make interactable names data (H-06).
7. [x] Collapse the duplicated HUD numbers in the docs (H-10).
8. [x] Fix the remaining small items (H-11, H-12).

## Review limits

This is a static review. Nothing was built, tested or played, and how the HUD feels in motion is left to the milestone play-test in [PlayTest.md](../PlayTest.md). Visual judgements rest on the concept image, the off-screen captures in `Saved/AgentWork/hud-playtest-fixes/` and the art reviews there. The play-test-fix round was read while it was still in progress, so later edits may already address some findings.
