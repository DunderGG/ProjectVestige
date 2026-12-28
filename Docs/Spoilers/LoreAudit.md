# Lore document audit

**Reviewed:** 2026-10-26  
**Scope:** A critical review of [Lore.md](Lore.md) as a narrative source of truth and a guide for writing characters, dialogue and world content. It assesses coherence, causal logic, character depth, tone, usability and fit with [GameDesign.md](../GameDesign.md). It does not assess the quality of prose that has not yet been written or replace player testing.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [L-59 · Live vertical-slice text mismatches, opening-tree ambiguity and a public-devlog spoiler leak](#l-59--live-vertical-slice-text-mismatches-opening-tree-ambiguity-and-a-public-devlog-spoiler-leak) | ⚠️ Partial | `Contamination.md`, `IdleCardPool.md`, `vestige-devlog/PUBLISHING.md`, `Art/README.md` fixed, and one shared pear tree + 3 guardrails locked (2026-12-28). Pending: run `SetUpItemDescriptions.py` and update live idle-card data. |
| [L-60 · RomanceRules.md is not propagated to GameDesign.md or character sheets, and Archivist.md retains farm-partner perks](#l-60--romancerulesmd-is-not-propagated-to-gamedesignmd-or-character-sheets-and-archivistmd-retains-farm-partner-perks) | ⚠️ Partial | Synced to `RomanceRules.md`, `Hob.md`, `Alice.md`, `Reed.md`, `Engineer.md` and `Archivist.md` (Cleo's section 6 perks removed, 2026-12-28). Pending: sync L-31 & L-57 to `Docs/GameDesign.md`. |
| [L-61 · StoryFlow diagrams have drifted out of sync with the dialogue drafts](#l-61--storyflow-diagrams-have-drifted-out-of-sync-with-the-dialogue-drafts) | ✅ Done | Re-synced all 7 `StoryFlow/*.svg` diagrams against `Dialogue/README.md` and Phase 1–6 scripts (2026-12-28), resolving the `Transition.svg` ID collision and adding `E-12`–`E-15`. |
| [L-62 · Stale canon leftovers from December 2026 decisions across lore, faction, region and roadmap docs](#l-62--stale-canon-leftovers-from-december-2026-decisions-across-lore-faction-region-and-roadmap-docs) | ⚠️ Partial | Cleaned all `Docs/Spoilers/` leftovers across `StoryTimeline.md`, `Lore.md`, `Index.md`, `Archivist.md`, `Engineer.md`, `Reed.md`, `Region.md`, `Items/Farm.md`, `Brands.md`, `ClinicRobot.md` and `Dialogue/README.md` (2026-12-28). Pending: `Docs/Roadmap.md` & `Docs/GameDesign.md` pronoun/stale-ref cleanup. |
| [L-63 · Vertical-slice Hob dialogue collides with Phase 1 opening scenes](#l-63--vertical-slice-hob-dialogue-collides-with-phase-1-opening-scenes) | ✅ Done | Aligned `O-02`/`O-06` (kept `"I'd like to"` for `H-06`), sequenced `O-05` after `H-07`, reconciled player-name rule and added retirement plan in `Hob-Trust.md` (2026-12-28). |
| [L-64 · Cleo's Event 1 consent script contradicts her arc, and Gage and Cleo remain structural twins](#l-64--cleos-event-1-consent-script-contradicts-her-arc-and-gage-and-cleo-remain-structural-twins) | ✅ Done | Rewrote Cleo's Event 1 (`Archivist.md` & `E-07`) so public-preservation bias precedes Events 3–5, wired Event 3 A/B/C into Stage 5, updated `ClinicRobot.md`, and diverged Cleo's staging, pass and romance beat from Gage's (2026-12-28). |
| [L-65 · Broken scene logic, privacy breaches and knowledge leaks in Phases 2 to 6 and Engineer.md](#l-65--broken-scene-logic-privacy-breaches-and-knowledge-leaks-in-phases-2-to-6-and-engineermd) | ✅ Done | Fixed `R-02` privacy cut & non-player tags, `T-02` sequence, `M-01`/`M-03`, `R-03` wing separation & public-release line, `E-05`/`Engineer.md` tense/lines, `R-07` callback, `O-01`/`T-06`/`F-03` exits, `O-03`, `E-06`, `R-01`, and `Nomad.md` (2026-12-28). |
| [L-66 · Uneven landing of tone, stakes and Authority-program rewrites](#l-66--uneven-landing-of-tone-stakes-and-authority-program-rewrites) | 🔴 Open | Add missing light beats, trim `T-03` inline flowchart/aphorisms, carry L-50/L-47 beyond one beat and reconcile Authority test-audience logic. |
| [L-67 · First-release Wellspring and Archive cast readiness gaps under L-57](#l-67--first-release-wellspring-and-archive-cast-readiness-gaps-under-l-57) | 🔴 Open | Add Brink/Darn sheets (wire Darn into `O-04`), define the living exhibit, name an Archive Archon and draft Cleo's Events 3–5 in `Dialogue/`. |
| [L-10 · The sleeper's own identity and agency are less developed than the world's history](#l-10--the-sleepers-own-identity-and-agency-are-less-developed-than-the-worlds-history) | ✅ Done | Archived: [resolved finding L-10](../Reviews/ResolvedFindingsArchive.md) |
| [L-33 · Romance eligibility and player-character compatibility are undefined](#l-33--romance-eligibility-and-player-character-compatibility-are-undefined) | ✅ Done | Archived: [resolved finding L-33](../Reviews/ResolvedFindingsArchive.md) |
| [L-34 · The dating stage lacks a character-specific player experience](#l-34--the-dating-stage-lacks-a-character-specific-player-experience) | ✅ Done | Archived: [resolved finding L-34](../Reviews/ResolvedFindingsArchive.md) |
| [L-35 · Relationship status and event pacing are not legible to players](#l-35--relationship-status-and-event-pacing-are-not-legible-to-players) | ✅ Done | Archived: [resolved finding L-35](../Reviews/ResolvedFindingsArchive.md) |
| [L-36 · Romance scope has no player-facing acceptance criteria](#l-36--romance-scope-has-no-player-facing-acceptance-criteria) | ✅ Done | Archived: [resolved finding L-36](../Reviews/ResolvedFindingsArchive.md) |
| [L-37 · The war has no motive, and its surviving architects make "first strike unknown" untenable](#l-37--the-war-has-no-motive-and-its-surviving-architects-make-first-strike-unknown-untenable) | ✅ Done | Archived: [resolved finding L-37](../Reviews/ResolvedFindingsArchive.md) |
| [L-38 · The Authority's human program has no practical purpose and no explained way to reach its subjects](#l-38--the-authoritys-human-program-has-no-practical-purpose-and-no-explained-way-to-reach-its-subjects) | ✅ Done | Archived: [resolved finding L-38](../Reviews/ResolvedFindingsArchive.md) |
| [L-39 · The human population the story needs is larger than the world the lore describes](#l-39--the-human-population-the-story-needs-is-larger-than-the-world-the-lore-describes) | ✅ Done | Archived: [resolved finding L-39](../Reviews/ResolvedFindingsArchive.md) |
| [L-40 · The sibling would be seventy years older, and the lore lets them overlap two romance candidates](#l-40--the-sibling-would-be-seventy-years-older-and-the-lore-lets-them-overlap-two-romance-candidates) | ✅ Done | Archived: [resolved finding L-40](../Reviews/ResolvedFindingsArchive.md) |
| [L-41 · The parents' message leaves open the two questions the player will ask first](#l-41--the-parents-message-leaves-open-the-two-questions-the-player-will-ask-first) | ✅ Done | Archived: [resolved finding L-41](../Reviews/ResolvedFindingsArchive.md) |
| [L-42 · Hob spends the whole game under a second standing order the player never learns about](#l-42--hob-spends-the-whole-game-under-a-second-standing-order-the-player-never-learns-about) | ✅ Done | Archived: [resolved finding L-42](../Reviews/ResolvedFindingsArchive.md) |
| [L-43 · The evidence of the trials is placed in three different locations](#l-43--the-evidence-of-the-trials-is-placed-in-three-different-locations) | ✅ Done | Archived: [resolved finding L-43](../Reviews/ResolvedFindingsArchive.md) |
| [L-44 · The institute scene contradicts "separate programs" and "secret"](#l-44--the-institute-scene-contradicts-separate-programs-and-secret) | ✅ Done | Archived: [resolved finding L-44](../Reviews/ResolvedFindingsArchive.md) |
| [L-45 · The late response is lopsided: the Creed gets an accountability path, the Index gets none](#l-45--the-late-response-is-lopsided-the-creed-gets-an-accountability-path-the-index-gets-none) | ✅ Done | Archived: [resolved finding L-45](../Reviews/ResolvedFindingsArchive.md) |
| [L-46 · The premise's central conflict never appears in the drafted scenes, and the Quiet is unused](#l-46--the-premises-central-conflict-never-appears-in-the-drafted-scenes-and-the-quiet-is-unused) | ✅ Done | Archived: [resolved finding L-46](../Reviews/ResolvedFindingsArchive.md) |
| [L-48 · Choices converge, and the third option is always the right one](#l-48--choices-converge-and-the-third-option-is-always-the-right-one) | ✅ Done | Archived: [resolved finding L-48](../Reviews/ResolvedFindingsArchive.md) |
| [L-50 · The sleeper has no stake in the main story](#l-50--the-sleeper-has-no-stake-in-the-main-story) | ✅ Done | Archived: [resolved finding L-50](../Reviews/ResolvedFindingsArchive.md) |
| [L-52 · Consent is scripted as procedure, which is expensive to build and cheap to decline](#l-52--consent-is-scripted-as-procedure-which-is-expensive-to-build-and-cheap-to-decline) | ✅ Done | Archived: [resolved finding L-52](../Reviews/ResolvedFindingsArchive.md) |
| [L-53 · Cleo's refusal path still scans the pod, and stale text contradicts the L-12 and L-29 fixes](#l-53--cleos-refusal-path-still-scans-the-pod-and-stale-text-contradicts-the-l-12-and-l-29-fixes) | ✅ Done | Archived: [resolved finding L-53](../Reviews/ResolvedFindingsArchive.md) |
| [L-54 · Heart levels are back in the scripts and are defined nowhere](#l-54--heart-levels-are-back-in-the-scripts-and-are-defined-nowhere) | ✅ Done | Archived: [resolved finding L-54](../Reviews/ResolvedFindingsArchive.md) |
| [L-55 · Morrow's body has no consistent rules](#l-55--morrows-body-has-no-consistent-rules) | ✅ Done | Archived: [resolved finding L-55](../Reviews/ResolvedFindingsArchive.md) |
| [L-56 · The third romance and three of the planned humans are placeholders, and the second-sleeper scene contradicts her sheet](#l-56--the-third-romance-and-three-of-the-planned-humans-are-placeholders-and-the-second-sleeper-scene-contradicts-her-sheet) | ⚠️ Partial | `T-05`, Alice's pod timing, Reed's proposed place/job and `Early.svg` clue updated (2026-12-21). Per L-30 Option C (2026-12-27), choosing the 3rd full romance and drafting Stage 1–2 scenes wait until after the vertical slice / L-36 prototype. |
| [L-57 · The story is far larger than the first release](#l-57--the-story-is-far-larger-than-the-first-release) | ⚠️ Partial | Option C chosen (2026-12-27): provisional starting targets; `"2 humans"` = 2 NPCs besides the player; **the Archive** recorded as provisional first hub (swap to **the Bastion** if combat ships first). |
| [L-07 · Most character entries are hooks, not playable character arcs](#l-07--most-character-entries-are-hooks-not-playable-character-arcs) | ⚠️ Partial | Hob’s early arc from [Game Design G-11](../Reviews/GameDesignAudit.md#g-11--relationship-progression-is-feature-rich-but-emotionally-and-mechanically-underspecified) is playable. The remaining cast still needs playable arcs. |
| [L-11 · Names and concepts are still provisional where downstream use is implied](#l-11--names-and-concepts-are-still-provisional-where-downstream-use-is-implied) | ✅ Done | Archived: [resolved finding L-11](../Reviews/ResolvedFindingsArchive.md) |
| [L-12 · Cleo's first consent choice is not fully informed](#l-12--cleos-first-consent-choice-is-not-fully-informed) | ✅ Done | Archived: [resolved finding L-12](../Reviews/ResolvedFindingsArchive.md) |
| [L-17 · The darker story lacks a paced reveal timeline](#l-17--the-darker-story-lacks-a-paced-reveal-timeline) | ⚠️ Partial | The reveal phases are outlined. The optional evidence trail and exact conditions still need work. |
| [L-18 · Faction hub unlocking mechanics directly violate GameDesign.md core pillars](#l-18--faction-hub-unlocking-mechanics-directly-violate-gamedesignmd-core-pillars) | ✅ Done | Archived: [resolved finding L-18](../Reviews/ResolvedFindingsArchive.md) |
| [L-29 · Cleo's pod-telemetry deduction asserts a measurement the lore has not established](#l-29--cleos-pod-telemetry-deduction-asserts-a-measurement-the-lore-has-not-established) | ✅ Done | Archived: [resolved finding L-29](../Reviews/ResolvedFindingsArchive.md) |
| [L-30 · The human-romance candidate and first-release roster remain unresolved](#l-30--the-human-romance-candidate-and-first-release-roster-remain-unresolved) | ⚠️ Partial | Option C chosen (2026-12-27): 3rd romance slot stays open until after the vertical slice / L-36 robot-romance prototype; **Reed** noted as front-runner if **the Archive** stays first hub. |
| [L-31 · Romance, commitment and intimacy are not defined beyond the relationship outline](#l-31--romance-commitment-and-intimacy-are-not-defined-beyond-the-relationship-outline) | ✅ Done | Archived: [resolved finding L-31](../Reviews/ResolvedFindingsArchive.md) |
| [L-47 · Farming, the first pillar, earns the player nothing in the story](#l-47--farming-the-first-pillar-earns-the-player-nothing-in-the-story) | ✅ Done | Archived: [resolved finding L-47](../Reviews/ResolvedFindingsArchive.md) |
| [L-49 · Gage and Cleo are one arc told twice; the Keepers are faceless and always right; the Administrator has three personalities](#l-49--gage-and-cleo-are-one-arc-told-twice-the-keepers-are-faceless-and-always-right-the-administrator-has-three-personalities) | ✅ Done | Archived: [resolved finding L-49](../Reviews/ResolvedFindingsArchive.md) |
| [L-51 · Tone: almost no comedy, solemn procedure everywhere, and aphorisms in Hob's mouth](#l-51--tone-almost-no-comedy-solemn-procedure-everywhere-and-aphorisms-in-hobs-mouth) | ✅ Done | Archived: [resolved finding L-51](../Reviews/ResolvedFindingsArchive.md) |
| [L-58 · Residual continuity slips](#l-58--residual-continuity-slips) | ⚠️ Partial | Items 1–8 resolved (2026-12-21). Item 9 (clinic register payoff and clinic restoration) remains open. |
| [L-01 · Objective history and robot belief are not clearly separated](#l-01--objective-history-and-robot-belief-are-not-clearly-separated) | ✅ Done | Archived: [resolved finding L-01](../Reviews/ResolvedFindingsArchive.md) |
| [L-02 · The environmental science is evocative but causally underspecified](#l-02--the-environmental-science-is-evocative-but-causally-underspecified) | ✅ Done | Archived: [resolved finding L-02](../Reviews/ResolvedFindingsArchive.md) |
| [L-03 · The post-war world's survival infrastructure needs a clearer maintenance model](#l-03--the-post-war-worlds-survival-infrastructure-needs-a-clearer-maintenance-model) | ✅ Done | Archived: [resolved finding L-03](../Reviews/ResolvedFindingsArchive.md) |
| [L-04 · The caretaker's order and the town's crisis are not reconciled](#l-04--the-caretakers-order-and-the-towns-crisis-are-not-reconciled) | ✅ Done | Archived: [resolved finding L-04](../Reviews/ResolvedFindingsArchive.md) |
| [L-05 · The human population and human rarity need a consistent scale](#l-05--the-human-population-and-human-rarity-need-a-consistent-scale) | ✅ Done | Archived: [resolved finding L-05](../Reviews/ResolvedFindingsArchive.md) |
| [L-06 · Factions need more than ideological labels to explain society](#l-06--factions-need-more-than-ideological-labels-to-explain-society) | ✅ Done | Archived: [resolved finding L-06](../Reviews/ResolvedFindingsArchive.md) |
| [L-08 · The family mystery's main payoff is still an unspecified, potentially over-gated message](#l-08--the-family-mysterys-main-payoff-is-still-an-unspecified-potentially-over-gated-message) | ✅ Done | Archived: [resolved finding L-08](../Reviews/ResolvedFindingsArchive.md) |
| [L-09 · The tone has no guidance for handling its darkest material](#l-09--the-tone-has-no-guidance-for-handling-its-darkest-material) | ✅ Done | Archived: [resolved finding L-09](../Reviews/ResolvedFindingsArchive.md) |
| [L-13 · Gage's pressure-test summary contradicts its choice-specific outcomes](#l-13--gages-pressure-test-summary-contradicts-its-choice-specific-outcomes) | ✅ Done | Archived: [resolved finding L-13](../Reviews/ResolvedFindingsArchive.md) |
| [L-14 · Gage's formative accident is dated before the documented Iron Creed era](#l-14--gages-formative-accident-is-dated-before-the-documented-iron-creed-era) | ✅ Done | Archived: [resolved finding L-14](../Reviews/ResolvedFindingsArchive.md) |
| [L-15 · The frame-conversion hook does not preserve the trials' stated motive and victim-led response](#l-15--the-frame-conversion-hook-does-not-preserve-the-trials-stated-motive-and-victim-led-response) | ✅ Done | Archived: [resolved finding L-15](../Reviews/ResolvedFindingsArchive.md) |
| [L-16 · Crop contamination rules stop before food safety](#l-16--crop-contamination-rules-stop-before-food-safety) | ✅ Done | Archived: [resolved finding L-16](../Reviews/ResolvedFindingsArchive.md) |
| [L-19 · Dialogue draft E-05 invalidates choice branching and reintroduces L-13](#l-19--dialogue-draft-e-05-invalidates-choice-branching-and-reintroduces-l-13) | ✅ Done | Archived: [resolved finding L-19](../Reviews/ResolvedFindingsArchive.md) |
| [L-20 · Dialogue drafts flatten distinct character voices into procedural ethics disclaimers](#l-20--dialogue-drafts-flatten-distinct-character-voices-into-procedural-ethics-disclaimers) | ✅ Done | Archived: [resolved finding L-20](../Reviews/ResolvedFindingsArchive.md) |
| [L-21 · Contradictory event design and sequencing between character sheets and dialogue drafts](#l-21--contradictory-event-design-and-sequencing-between-character-sheets-and-dialogue-drafts) | ✅ Done | Archived: [resolved finding L-21](../Reviews/ResolvedFindingsArchive.md) |
| [L-22 · Unresolved parents' fate and empty message delivery undermines the game's emotional climax](#l-22--unresolved-parents-fate-and-empty-message-delivery-undermines-the-games-emotional-climax) | ✅ Done | Archived: [resolved finding L-22](../Reviews/ResolvedFindingsArchive.md) |
| [L-23 · Internal contradictions in Lore.md Section 14 (Open Questions)](#l-23--internal-contradictions-in-loremd-section-14-open-questions) | ✅ Done | Archived: [resolved finding L-23](../Reviews/ResolvedFindingsArchive.md) |
| [L-24 · Asset ID and naming scheme inconsistencies across character and lore files](#l-24--asset-id-and-naming-scheme-inconsistencies-across-character-and-lore-files) | ✅ Done | Archived: [resolved finding L-24](../Reviews/ResolvedFindingsArchive.md) |
| [L-25 · The farm-stop scene treats a provisional discussion as everyone's consent](#l-25--the-farm-stop-scene-treats-a-provisional-discussion-as-everyones-consent) | ✅ Done | Archived: [resolved finding L-25](../Reviews/ResolvedFindingsArchive.md) |
| [L-26 · The survivor's “stop” and “no record” choices continue into lines that assume a transcript](#l-26--the-survivors-stop-and-no-record-choices-continue-into-lines-that-assume-a-transcript) | ✅ Done | Archived: [resolved finding L-26](../Reviews/ResolvedFindingsArchive.md) |
| [L-27 · Story-flow diagrams and the dialogue index assign conflicting scene IDs](#l-27--story-flow-diagrams-and-the-dialogue-index-assign-conflicting-scene-ids) | ✅ Done | Archived: [resolved finding L-27](../Reviews/ResolvedFindingsArchive.md) |
| [L-28 · Character-partner rewards exceed the stated relationship progression boundary](#l-28--character-partner-rewards-exceed-the-stated-relationship-progression-boundary) | ✅ Done | Archived: [resolved finding L-28](../Reviews/ResolvedFindingsArchive.md) |
| [L-32 · Partner upgrade trees would reintroduce relationship-based farm bonuses](#l-32--partner-upgrade-trees-would-reintroduce-relationship-based-farm-bonuses) | ✅ Done | Archived: [resolved finding L-32](../Reviews/ResolvedFindingsArchive.md) |

## Executive assessment

**Overall: 5/10.** The lore has a coherent high-level identity: a machine-run society inherits a world damaged by human decisions, while a returning human restores land through practical care. The automation theme connects the war, robot culture, the sleeper's learning curve and the farm's ecological systems. The comic advertising details also give the setting a recognizable voice.

At present, however, this is closer to a promising setting outline than a narrative source of truth. Important causal claims are not distinguished from robot propaganda, environmental rules are more evocative than explained, and only Hob has even a partial character arc. A few open questions concern the emotional core of the game, not peripheral lore. The document is useful for ideation, but writers could produce conflicting accounts while believing they are following canon.

Scores use a 1–10 scale: 1 means confusing or unusable; 5 means evocative but materially underdefined; 10 means coherent, character-driven and actionable for writing content.

| Area | Score | Assessment |
|---|---:|---|
| Core premise and thematic identity | 7/10 | Strong automation-and-inheritance theme; the player's personal role in it needs more definition. |
| Timeline and causal coherence | 5/10 | The broad chronology works, but responsibility for the war and the post-war transition are ambiguous. |
| World rules and plausibility | 4/10 | Cinderium, radiation, haze and energy are evocative but need consistent cause-and-effect rules. |
| Factions and social structure | 5/10 | Three useful ideological lenses, but limited institutions, internal diversity and political mechanics. |
| Character depth and story arcs | 4/10 | Hob has a compelling hook; most other characters are archetypes, roles or unresolved concepts. |
| Tone and emotional handling | 5/10 | The contrast of bleak history and absurd routine can work; boundaries for sensitive material are absent. |
| Writer usability and canon clarity | 5/10 | Good source-of-truth intent and naming flags, but facts, beliefs, proposals and unknowns are not consistently separated. |
| Fit with the game scope | 5/10 | Several hooks support the design, but some mysteries and character promises exceed the defined slice. |

## Findings

### L-01 — Objective history and robot belief are not clearly separated

Archived as [resolved finding L-01](../Reviews/ResolvedFindingsArchive.md#l-01-objective-history-and-robot-belief-are-not-clearly-separated).
### L-02 — The environmental science is evocative but causally underspecified

Archived as [resolved finding L-02](../Reviews/ResolvedFindingsArchive.md#l-02-the-environmental-science-is-evocative-but-causally-underspecified).
### L-03 — The post-war world's survival infrastructure needs a clearer maintenance model

Archived as [resolved finding L-03](../Reviews/ResolvedFindingsArchive.md#l-03-the-post-war-worlds-survival-infrastructure-needs-a-clearer-maintenance-model).
### L-04 — The caretaker's order and the town's crisis are not reconciled

Archived as [resolved finding L-04](../Reviews/ResolvedFindingsArchive.md#l-04-the-caretakers-order-and-the-towns-crisis-are-not-reconciled).
### L-05 — The human population and human rarity need a consistent scale

Archived as [resolved finding L-05](../Reviews/ResolvedFindingsArchive.md#l-05-the-human-population-and-human-rarity-need-a-consistent-scale).
### L-06 — Factions need more than ideological labels to explain society

Archived as [resolved finding L-06](../Reviews/ResolvedFindingsArchive.md#l-06-factions-need-more-than-ideological-labels-to-explain-society).
### L-07 — Most character entries are hooks, not playable character arcs

**Severity: High**

**Status: Partially addressed (2026-10-30; updated 2026-11-15).** The engineer, archivist and nomad now have dedicated character sheets, and each faction has a sheet with its practices, internal disagreements and story direction. Hob also has a dedicated sheet. The named characters have clearer wants and arcs, but several town characters and the sibling remain hooks, and none of these arcs has been implemented or playtested in a playable story slice. 2026-11-15: the clinic robot is no longer a hook: [ClinicRobot.md](Characters/ClinicRobot.md) gives Sal a want, a contradiction, a voice, knowledge by source and boundaries, and [E-12](Dialogue/Phase-02-Early.md#e-12---the-waiting-room) is its first scene. The administrator, the mail carrier and the Keeper operator are still hooks. Sal has no relationship stages, no later scene and no payoff drafted.

Hob has a last order, history and story beat. The administrator, clinic robot and mail carrier are described mainly by role, a comic or unsettling premise, and one secret or attitude. The engineer now has a sequenced arc outline, and the archivist has an arc outline built around consent and context; the nomad has a fuller character outline. The rest of the cast remains underdefined, and these arcs still need implementation and validation in a playable slice. The rare humans are mostly types of survival stories. The character template asks for wants and unlocks, but most entries do not yet provide them.

**Why it matters:** The design promises memorable histories, friendship, romance, recruitment and personal events. Archetypes can inspire writing, but they are not enough to generate consistent dialogue or meaningful player choices. In particular, romance and the town's changing view of humanity need character-specific reasons and consequences.

**Recommended change:** As characters become planned content, define their present want, fear or contradiction, beliefs, what challenges those beliefs, the player's meaningful role and an outcome they choose themselves. When the game has a playable story slice, implement and test at least one complete arc, then review the other planned characters against the same standard. Keep uncommitted characters as hooks rather than expanding the whole cast in advance.

### L-08 — The family mystery's main payoff is still an unspecified, potentially over-gated message

Archived as [resolved finding L-08](../Reviews/ResolvedFindingsArchive.md#l-08-the-family-mysterys-main-payoff-is-still-an-unspecified-potentially-over-gated-message).
### L-09 — The tone has no guidance for handling its darkest material

Archived as [resolved finding L-09](../Reviews/ResolvedFindingsArchive.md#l-09-the-tone-has-no-guidance-for-handling-its-darkest-material).
### L-10 — The sleeper's own identity and agency are less developed than the world's history

Archived as [resolved finding L-10](../Reviews/ResolvedFindingsArchive.md#l-10-the-sleepers-own-identity-and-agency-are-less-developed-than-the-worlds-history).
### L-11 — Names and concepts are still provisional where downstream use is implied

Archived as [resolved finding L-11](../Reviews/ResolvedFindingsArchive.md#l-11-names-and-concepts-are-still-provisional-where-downstream-use-is-implied).
## Positive foundations to preserve

- The automation theme connects history, current robot attitudes and the player's farm work.
- The war is not reduced to a simple villain faction, and leaving the first strike unknown can support competing accounts.
- The Continuance calendar and ritualized pre-war advertising are specific, reusable world details.
- Hob's patched body, damaged memory and long-held order are a strong first-character foundation.
- The document keeps lore separate from spoiler-free design and clearly warns contributors about spoilers.
- The stated rule against borrowing recognizable names, iconography or signature ideas is a useful originality guardrail.

## Recommended correction order

1. [x] Separate established fact from faction belief and propaganda (L-01; resolved 2026-10-27).
2. [x] Define the fictional rules of Cinderium dust, radiation and land recovery (L-02; resolved 2026-10-27).
3. [x] Explain infrastructure failure and Hob's maintenance limits (L-03; resolved 2026-10-27). Reconcile Hob's order and the town's crisis (L-04; resolved 2026-10-27).
4. [ ] **L-07 partially addressed:** Character sheets outline the engineer's and archivist's arcs; implement and validate a complete arc once a playable story slice exists, and develop other characters as they become planned content. [x] Clarify the sleeper's agency (L-10; resolved 2026-12-21).
5. [x] Set the human cast target and define why encounters are rare while global numbers remain unknown (L-05; resolved 2026-10-27). Define faction institutions and membership (L-06; resolved 2026-10-27). [x] Add shared tone guidance before expanding the cast (L-09; resolved 2026-11-15: [Lore.md section 15](Lore.md#15-tone-and-the-darkest-material) holds the guidance and @DunderGG approved it; the comedy pass that applies it is tracked in L-51).
6. [x] Establish a working-name and stable-ID policy before terms become content or save data (L-11; resolved 2026-12-21).

## Review limits

This is a narrative-document audit, not a line edit, originality clearance or test of how players respond to the story. Cross-checks were made against [GameDesign.md](../GameDesign.md), especially its pillars, character systems and milestone scope. The findings identify questions that the current lore leaves open; some may be intentional mysteries, but those should be explicitly distinguished from unresolved authoring decisions.

## Follow-up audit (2026-10-30)

**Scope:** Reviewed the current [Lore.md](Lore.md), all character and faction sheets in this folder, the spoiler index and the relevant character, farming and progression rules in [GameDesign.md](../GameDesign.md). This follow-up adds findings not covered by the original review; it does not replace that review or assess implementation.

The new faction sheets materially improve writer usability: each faction now has a concrete social role, internal disagreement, relationships and guardrails. The character sheets also make the major arcs more actionable. The remaining new issues are concentrated in how those rules carry through to scenes and in a few unresolved links between lore and gameplay.

### L-12 — Cleo's first consent choice is not fully informed

Archived as [resolved finding L-12](../Reviews/ResolvedFindingsArchive.md#l-12-cleos-first-consent-choice-is-not-fully-informed).
### L-13 — Gage's pressure-test summary contradicts its choice-specific outcomes

Archived as [resolved finding L-13](../Reviews/ResolvedFindingsArchive.md#l-13-gages-pressure-test-summary-contradicts-its-choice-specific-outcomes).
### L-14 — Gage's formative accident is dated before the documented Iron Creed era

Archived as [resolved finding L-14](../Reviews/ResolvedFindingsArchive.md#l-14-gages-formative-accident-is-dated-before-the-documented-iron-creed-era).
### L-15 — The frame-conversion hook does not preserve the trials' stated motive and victim-led response

Archived as [resolved finding L-15](../Reviews/ResolvedFindingsArchive.md#l-15-the-frame-conversion-hook-does-not-preserve-the-trials-stated-motive-and-victim-led-response).
### L-16 — Crop contamination rules stop before food safety

Archived as [resolved finding L-16](../Reviews/ResolvedFindingsArchive.md#l-16-crop-contamination-rules-stop-before-food-safety).
### L-17 — The darker story lacks a paced reveal timeline

**Severity: High**

**Status: Partially addressed (2026-10-30; updated 2026-11-09 and 2026-11-13).** The new [StoryTimeline.md](StoryTimeline.md) establishes provisional early, middle and late phases, emotional pacing, knowledge guardrails, optionality and the parallel family thread. The Continuance Authority's human program now has its own later, optional evidence trail, separate from the middle-story Creed and Index reveal. Exact quest prerequisites, survivor identities and wishes remain open; the final family-message payoff is now resolved in L-22.

[Lore.md](Lore.md) says the Continuance Trials become hard to deny in the middle of the story, and the faction sheets describe optional investigation areas such as the Frame Conversion Wing and Cognitive Wing. The documents do not establish when the player first encounters these subjects, how early clues differ from later evidence, or how the reveals fit the opening's cozy farming and relationship experience. The [Gage sheet](Characters/Engineer.md) also introduces the frame-conversion investigation as a hub hook without a clear story-stage boundary.

**Why it matters:** The trials, human captivity and other darker material can substantially change the emotional contract of the game. If these elements surface too soon or without gradual context, they may undermine the light, cozy opening; if clues and reveals are not sequenced, writers may disclose the central truth prematurely or make earlier content feel misleading rather than retrospectively meaningful.

**Recommended change:** Treat discovery of the darker history as a long-term story goal. Keep the opening light and cozy, then let gameplay gradually complicate that impression through notes, recordings and other contextual clues before any full reveal. Set up a story-event timeline soon: identify the early, middle and late-game emotional tone; place the first hints, corroborating evidence and full disclosures; define the prerequisites and optionality of each reveal; and track what the player and characters know at each stage. The timeline should coordinate the frame conversions, cognitive integrations, living exhibit, family mystery and other major revelations without requiring every player to pursue every optional investigation.

### Previous findings

- **L-07 — Partially addressed:** Faction and character sheets now provide substantially more writing direction; implementation and playtesting of a complete arc, and development of the remaining planned cast, are still outstanding.
- **L-08 — Resolved (2026-11-09):** The parents' message, their fate, and the visible threshold for the farm being whole are now canonical in the family thread.
- **L-09 — Partially addressed:** The faction sheets' trial-specific safeguards do not yet establish shared tone rules for humor and other dark material.
- **L-10 — Open:** The sleeper's personal wants, initial assumptions and player-expressed growth remain less defined than the surrounding characters' views of them.
- **L-11 — Open:** Working names remain in use and there is still no concise policy distinguishing changeable display names from stable, save-facing IDs.
- **L-17 — Partially addressed:** [StoryTimeline.md](StoryTimeline.md) establishes provisional phases, reveals and knowledge guardrails. Exact quest prerequisites and final character-specific outcomes still need the playable story slice.

**Review limits:** This is a cross-document narrative and world-rule audit, not a technical or scientific validation of Cinderium, a gameplay playtest, or a judgment on final dialogue. The branch and agency findings identify authoring risks; testing whether their eventual treatment lands will require a playable story slice.

## Follow-up audit (2026-11-09)

**Scope:** A comprehensive critical audit of the expanded lore suite following the addition of the six-phase story flow diagrams ([StoryFlow/README.md](StoryFlow/README.md)), all six phase dialogue drafts ([Dialogue/README.md](Dialogue/README.md), [Dialogue/Phase-01-Opening.md](Dialogue/Phase-01-Opening.md) through [Dialogue/Phase-06-Family.md](Dialogue/Phase-06-Family.md)), character sheets ([Characters/Hob.md](Characters/Hob.md), [Characters/Engineer.md](Characters/Engineer.md), [Characters/Archivist.md](Characters/Archivist.md), [Characters/Nomad.md](Characters/Nomad.md)), faction sheets ([Factions/IronCreed.md](Factions/IronCreed.md), [Factions/Index.md](Factions/Index.md), [Factions/Keepers.md](Factions/Keepers.md)), and [StoryTimeline.md](StoryTimeline.md), cross-checked against [Lore.md](Lore.md) and [GameDesign.md](../GameDesign.md).

### Executive assessment

**Overall: 6/10.** The narrative architecture has expanded substantially since October 30. Having a structured six-phase progression, visual story flow diagrams, character sheets with schedules and item affinities, and complete draft dialogue for all phases represents genuine progress. The thematic spine—mutual care, post-war interdependence, and accountability—remains strong.

However, the assumption that "all findings have been fixed" is not supported by the documents. Core narrative findings L-10 and L-11 remain open, and L-07, L-09, and L-17 are only partially addressed. More critically, the recent additions introduce serious new defects:
1. **Core pillar violation:** Faction hub unlocks and relationship progression in character sheets have adopted a transactional 10-tier "Heart" and gift-optimization system that directly violates [GameDesign.md](../GameDesign.md)'s explicit pillars.
2. **Branch regression:** A key branching outcome (Gage's pressure test) that was previously resolved has been flattened into a single canonical branch in the dialogue drafts, resurrecting L-13.
3. **Dialogue voice flattening:** Spoken dialogue across all characters has been homogenized into didactic, procedural disclaimers about consent, agency, and boundaries, stripping characters of their distinct post-war voices, flaws, and grit.
4. **Narrative vacuum at the climax:** Resolved after this audit as L-22. The parents' fate, the readable sealed message, and an observable delivery threshold are now canonical.

### Status of previous findings

| Finding | Severity | Status on 2026-11-09 | Notes |
|---|---|---|---|
| **L-01** (Objective history vs robot belief) | High | **Resolved** | Canon/belief distinction maintained. |
| **L-02** (Environmental science) | High | **Resolved** | Particle and soil remediation rules remain consistent. |
| **L-03** (Infrastructure maintenance model) | High | **Resolved** | Maintenance divide between Keepers and advanced hubs maintained. |
| **L-04** (Caretaker order vs town crisis) | Medium | **Resolved** | Hob's order boundary remains clear. |
| **L-05** (Human population scale) | Medium | **Resolved** | 4–6 survivor target and global census uncertainty maintained. |
| **L-06** (Faction social structure) | Medium | **Resolved** | Faction institutions and internal disputes well established. |
| **L-07** (Playable character arcs) | High | **Partially addressed / Stalled** | Detailed sheets exist for Hob, Gage, Cleo, and Nomad, but the sibling, living exhibit, and town residents remain one-line hooks. No arc is implemented or tested in a playable build. |
| **L-08** (Family mystery & sealed message) | Medium | **Resolved (2026-11-09)** | The parents' fate, readable message and visible delivery condition are defined in [Lore.md](Lore.md), [Hob.md](Characters/Hob.md), [StoryTimeline.md](StoryTimeline.md), and `F-02`. See L-22. |
| **L-09** (Tone guidance for dark material) | Medium | **Partially addressed** | Faction safeguards protect trial subjects, but [Lore.md](Lore.md) still lacks shared tone rules balancing dark themes with absurd pre-war corporate satire and comic relief. |
| **L-10** (Sleeper identity and agency) | Medium | **Open** | The sleeper remains a blank slate who mostly prompts NPCs with procedural questions. No distinct pre-war attachments, personal wants, or emotional choices are defined. |
| **L-11** (Working names and stable IDs) | Low | **Open** | Names marked *(working name)* persist throughout. Content IDs now follow one convention, `Base.<Name>` of the content's type (L-24, resolved). |
| **L-12** (Cleo consent disclosure) | Medium | **Resolved** | Resolved in [Archivist.md](Characters/Archivist.md), though divergence exists in dialogue drafts (see L-21). |
| **L-13** (Gage pressure test branching) | Medium | **Regressed in Dialogue** | Resolved in [Engineer.md](Characters/Engineer.md), but hard-coded to a single outcome in [Phase-02-Early.md](Dialogue/Phase-02-Early.md) (see L-19). |
| **L-14** (Gage accident chronology) | Low | **Resolved** | Chronology consistent at ~5.5 decades post-war. |
| **L-15** (Frame-conversion rationale) | Medium | **Resolved** | Maintained across Lore and Iron Creed sheets. |
| **L-16** (Crop toxicity & food safety) | Medium | **Resolved** | Food safety and non-food cleanup boundaries maintained. |
| **L-17** (Paced reveal timeline) | High | **Partially addressed** | Pacing phases and drafts exist, but mechanical prerequisites, quest gates, and survivor identities remain undecided. |

---

### New findings

### L-18 — Faction hub unlocking mechanics directly violate GameDesign.md core pillars

Archived as [resolved finding L-18](../Reviews/ResolvedFindingsArchive.md#l-18-faction-hub-unlocking-mechanics-directly-violate-gamedesignmd-core-pillars).
### L-19 — Dialogue draft E-05 invalidates choice branching and reintroduces L-13

Archived as [resolved finding L-19](../Reviews/ResolvedFindingsArchive.md#l-19-dialogue-draft-e-05-invalidates-choice-branching-and-reintroduces-l-13).
### L-20 — Dialogue drafts flatten distinct character voices into procedural ethics disclaimers

Archived as [resolved finding L-20](../Reviews/ResolvedFindingsArchive.md#l-20-dialogue-drafts-flatten-distinct-character-voices-into-procedural-ethics-disclaimers).
### L-21 — Contradictory event design and sequencing between character sheets and dialogue drafts

Archived as [resolved finding L-21](../Reviews/ResolvedFindingsArchive.md#l-21-contradictory-event-design-and-sequencing-between-character-sheets-and-dialogue-drafts).
### L-22 — Unresolved parents' fate and empty message delivery undermines the game's emotional climax

Archived as [resolved finding L-22](../Reviews/ResolvedFindingsArchive.md#l-22-unresolved-parents-fate-and-empty-message-delivery-undermines-the-games-emotional-climax).
### L-23 — Internal contradictions in Lore.md Section 14 (Open Questions)

Archived as [resolved finding L-23](../Reviews/ResolvedFindingsArchive.md#l-23-internal-contradictions-in-loremd-section-14-open-questions).
### L-24 — Asset ID and naming scheme inconsistencies across character and lore files

Archived as [resolved finding L-24](../Reviews/ResolvedFindingsArchive.md#l-24-asset-id-and-naming-scheme-inconsistencies-across-character-and-lore-files).
### Recommended correction order

1. **Align Hub Unlocks with Design Pillars (L-18):** Decouple Bastion and Archive unlocks from the 8-heart gift grind in [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md). Anchor them to the completed pump pressure test and monograph/privacy dispute milestones.
2. **Fix Dialogue Branch Regression (L-19):** Restore branch-specific dialogue in scene `E-05` of [Dialogue/Phase-02-Early.md](Dialogue/Phase-02-Early.md) to preserve the player's pressure-test choices from L-13.
3. **Re-voice and De-sanitize Dialogue Drafts (L-20):** Revise spoken lines across Phases 2–6 to restore character-specific voices, humor, grit, and mechanical flavor, stripping out repetitive institutional compliance jargon.
4. **Reconcile Scene Divergence and Duplication (L-21):** Align Cleo's Event 1 in `E-07` with [Archivist.md](Characters/Archivist.md), and remove the redundant farm agreement from `E-08` so `T-03` remains the true milestone.
5. [x] **Author the Parents' Message and Fate (L-08, L-22):** Defined the parents' fate and a full readable message in `F-02`, with a visible delivery condition and Hob's confirmation of their resting place (resolved 2026-11-09).
6. [x] **Standardize Character Content IDs (L-24):** Adopted `Base.<Name>` of type `VestigeCharacter` for every character; the rule is in [Architecture.md, section 5](../Architecture.md#5-data-and-content), with a link from [Lore.md](Lore.md) (resolved 2026-11-10). L-23 is resolved.

### Review limits

This audit evaluates the internal consistency, character voice, thematic alignment, and pillar compliance across all written lore, dialogue drafts, and design documentation. It does not replace gameplay testing of dialogue flow, UI readability, or player emotional response once scenes are implemented in the engine.

## Follow-up audit (2026-11-10)

**Scope:** Reviewed the current [Lore.md](Lore.md), [StoryTimeline.md](StoryTimeline.md), all character and faction sheets, the dialogue drafts and their index, the story-flow diagrams and their guide, plus the relevant relationship and progression rules in [GameDesign.md](../GameDesign.md). This follow-up records new findings; it does not repeat earlier findings that have already been resolved.

The story bible and character work now make the central themes, knowledge limits and character voices much clearer. The remaining problems are not missing atmosphere: they are specific places where a scene lets someone consent on another person's behalf, a refusal does not actually stop the scene, or two writer-facing references assign different meanings to the same scene label. There are also proposed character rewards that exceed the game's stated progression rules, and one important piece of evidence is more precise than its established source can support.

### L-25 — The farm-stop scene treats a provisional discussion as everyone's consent

Archived as [resolved finding L-25](../Reviews/ResolvedFindingsArchive.md#l-25-the-farm-stop-scene-treats-a-provisional-discussion-as-everyones-consent).
### L-26 — The survivor's “stop” and “no record” choices continue into lines that assume a transcript

Archived as [resolved finding L-26](../Reviews/ResolvedFindingsArchive.md#l-26-the-survivors-stop-and-no-record-choices-continue-into-lines-that-assume-a-transcript).
### L-27 — Story-flow diagrams and the dialogue index assign conflicting scene IDs

Archived as [resolved finding L-27](../Reviews/ResolvedFindingsArchive.md#l-27-story-flow-diagrams-and-the-dialogue-index-assign-conflicting-scene-ids).
### L-28 — Character-partner rewards exceed the stated relationship progression boundary

Archived as [resolved finding L-28](../Reviews/ResolvedFindingsArchive.md#l-28-character-partner-rewards-exceed-the-stated-relationship-progression-boundary).
### L-29 — Cleo's pod-telemetry deduction asserts a measurement the lore has not established

Archived as [resolved finding L-29](../Reviews/ResolvedFindingsArchive.md#l-29-cleos-pod-telemetry-deduction-asserts-a-measurement-the-lore-has-not-established).
## Findings from 2026-11-13: Romance and partnership

### L-30 — The human-romance candidate and first-release roster remain unresolved

**Severity: Medium**

**Status: Partially addressed (2026-11-13; updated 2026-12-27).** [Alice](Characters/Alice.md) and [Reed](Characters/Reed.md) are established in the planned roster, and @DunderGG chose **Option C**: keep the **third full romance slot** open until after the vertical slice and first robot-romance prototype (L-36), noting **Reed** as the current front-runner if **the Archive** stays the first hub.

[GameDesign.md](../GameDesign.md) promises romance with robots and humans and sets a first-release target of three full romance arcs, about ten robots and two humans. [Lore.md](Lore.md) instead describes a possible cast of four to six human survivors, including the sleeper and sibling, while leaving most survivor roles as story hooks. The [nomad](Characters/Nomad.md) is explicitly not a romance option and chooses to keep travelling. The sibling is part of the player's family story, not an appropriate candidate to presume. The second sleeper remains a possible human romance candidate; [Reed](Characters/Reed.md) is now decided as a man and romance option in the planned release roster. The shelter survivor still has no defined arc or eligibility; the living exhibit's wishes and story remain centered on recovery from coercion, not romance.

**Why it matters:** Reed is a confirmed human romance option and Alice is a planned human with potential romance; the first-release limits still need reconciling with the larger lore cast and the number of full arcs. Treating every rare human as a potential partner would undermine the characters' individual boundaries; treating a survivor's vulnerability, concealment or abuse as a route to romance could turn their agency into a reward for the player.

**Recommended change:** Preserve Alice's meaningful friendship path and independent project while developing her potential romance. Do not make other human encounters romanceable by default, use the sibling, or presume the nomad should abandon their chosen life; handle any survivor of coercive research around their own wishes, not as a romance or rescue reward. Reconcile the first-release target of two humans and three romance arcs with the sleeper, Alice and Reed.

### L-31 — Romance, commitment and intimacy are not defined beyond the relationship outline

Archived as [resolved finding L-31](../Reviews/ResolvedFindingsArchive.md#l-31-romance-commitment-and-intimacy-are-not-defined-beyond-the-relationship-outline).
### L-32 — Partner upgrade trees would reintroduce relationship-based farm bonuses

Archived as [resolved finding L-32](../Reviews/ResolvedFindingsArchive.md#l-32-partner-upgrade-trees-would-reintroduce-relationship-based-farm-bonuses).
### L-33 — Romance eligibility and player-character compatibility are undefined

Archived as [resolved finding L-33](../Reviews/ResolvedFindingsArchive.md#l-33-romance-eligibility-and-player-character-compatibility-are-undefined).
### L-34 — The dating stage lacks a character-specific player experience

Archived as [resolved finding L-34](../Reviews/ResolvedFindingsArchive.md#l-34-the-dating-stage-lacks-a-character-specific-player-experience).
### L-35 — Relationship status and event pacing are not legible to players

Archived as [resolved finding L-35](../Reviews/ResolvedFindingsArchive.md#l-35-relationship-status-and-event-pacing-are-not-legible-to-players).
### L-36 — Romance scope has no player-facing acceptance criteria

Archived as [resolved finding L-36](../Reviews/ResolvedFindingsArchive.md#l-36-romance-scope-has-no-player-facing-acceptance-criteria).
## Follow-up correction order

1. [x] **L-25 — Farm stop:** Separated the proposal from each party's decision and made activation contingent on every party's agreement (resolved 2026-11-10).
2. [x] **L-27 — Scene IDs:** Reconciled the phase diagrams with the dialogue index and documented the ID rule (resolved 2026-11-10).
3. [x] **L-28 — Relationship rewards:** Removed system-wide partner buffs and clarified the progression boundary in [GameDesign.md](../GameDesign.md) (resolved 2026-11-10).
4. [x] **L-29 — Pod telemetry:** Limited Cleo's claim to potential pod logs that require comparison with independent evidence (resolved 2026-11-10).
5. **L-24 remains open:** Standardize character content IDs after investigating the category-segment question noted in the previous follow-up.
6. **L-30 remains open:** Define Alice's full arc scope and reconcile the human-cast and romance counts.
7. **L-31 remains open:** Set relationship commitment, exclusivity, intimacy and relocation rules before implementing romance.
8. **L-32 remains open:** Keep performance progression out of partner relationships unless the maintainer explicitly reverses the existing rule.
9. **L-33 remains open:** Define romance eligibility for the sleeper and each character, including Hob's relationship boundary.
10. **L-34 remains open:** Define what dating adds in each character's arc while preserving the friendship path.
11. **L-35 remains open:** Make relationship state, choice consequences and event pacing legible before implementation.
12. **L-36 remains open:** Define “full romance arc” and validate one romance before expanding the cast.

## Review limits

This is a writer-facing consistency and design-alignment review, not a line edit, technical validation of fictional science, or test of implemented dialogue. The flow diagrams and drafts are provisional; the findings identify where that provisional status is not clear enough for contributors to distinguish an outline from an approved scene.

## Follow-up audit (2026-11-15)

**Scope:** A full critical review of everything in this folder: [Lore.md](Lore.md); [StoryTimeline.md](StoryTimeline.md); the seven character sheets ([Hob](Characters/Hob.md), [Gage](Characters/Engineer.md), [Cleo](Characters/Archivist.md), [the nomad](Characters/Nomad.md), [Alice](Characters/Alice.md), [Reed](Characters/Reed.md), [Morrow](Characters/AuthorityIntermediary.md)); the four faction sheets; the dialogue index and all 37 drafted scenes; and the [story-flow](StoryFlow/README.md) guide and diagram labels. Everything was cross-checked against [GameDesign.md](../GameDesign.md), above all its pillars, section 8 and the first-release limits. The review asks four questions: does the world's logic hold, does the drafted story deliver its premise, can the cast and scenes actually be built, and is anything earlier audits marked resolved still true. Findings L-01 to L-36 are not re-opened except where a resolved item has regressed. Diagram geometry, concept art and the line quality of unwritten scenes were not assessed.

### Executive assessment

**Overall: 5/10.** The folder is well organized, careful about consent, knowledge by source and who may speak for whom, and it contains real strengths: the Cinderium rules, the Authority's "steer, don't command" method, the parents' message and the opening scenes. The remaining problems are not the kind earlier audits found. They are structural:

1. **The history has holes at its center.** The war has no motive, its architects are alive and findable yet the first strike is "permanently unknown", and the Authority's human program has no purpose (L-37, L-38).
2. **The story needs more humans than the world allows.** The lore says humans are rare and counts four to six; the documents now hold eight, one of whom was born after the war and trades openly in Wellspring (L-39, L-40, L-55, L-56).
3. **The drafted scenes argue with the premise.** Robot prejudice, the Quiet and farming as a way to earn respect are almost absent from the 37 scenes, the player's choices converge on one correct compromise, and the sleeper has no stake in the central story (L-46, L-47, L-48, L-50).
4. **The consent ethic is applied as procedure.** Scenes are expensive to build, cheap to decline and tonally flat; comedy has nearly disappeared (L-51, L-52).
5. **The story is far larger than the first release:** about four times its humans, hubs the design lists as cut candidates, and a middle act at a site it has no room for (L-57).

The score is one point below the 2026-11-09 audit because this review examined causal logic and scope that earlier reviews did not, not because the writing regressed.

| Area | Score | Assessment |
|---|---:|---|
| Core premise and thematic identity | 7/10 | The consent-and-inheritance theme is distinctive and coherent, but the premise's central social conflict is barely dramatized (L-46). |
| Timeline and causal coherence | 5/10 | The war lacks a motive and the architects' survival strains "first strike unknown" (L-37); the evidence of the trials sits in three places (L-43). |
| World rules and plausibility | 6/10 | Cinderium and land recovery are solid; human population, the Authority's program and Morrow's body are not (L-38, L-39, L-55). |
| Factions and social structure | 6/10 | Clear and non-simplistic, but built on one template and with a faceless home faction (L-49). |
| Character depth and story arcs | 5/10 | Hob, Gage, Cleo and the nomad are well sheeted; two arcs are one story; the rest are placeholders (L-49, L-56). |
| Dialogue voice and tone | 5/10 | Distinct voices in the best scenes; procedural solemnity, aphorism and almost no comedy elsewhere (L-51). |
| Story structure and player agency | 4/10 | Choices converge, the sleeper is a witness, the farm is decoupled (L-47, L-48, L-50). |
| Writer usability and canon clarity | 5/10 | The Placement and Knowledge notes are excellent practice; remnants and regressions of resolved findings undermine trust in the "resolved" labels (L-53, L-54, L-58). |
| Fit with the game scope | 3/10 | The story needs about four times the first release's humans, hubs the design treats as cut candidates, and sites it has no room for (L-57). |

### Status of previous findings

| Finding | Status on 2026-11-15 | Notes |
|---|---|---|
| **L-07** (Playable character arcs) | **Partially addressed / Stalled** | Alice, Reed and Morrow are new sheets with no scenes. The Administrator and Keeper operator, the most frequent speakers, still have no sheet or name (L-49, L-56). |
| **L-09** (Tone guidance) | **Resolved (2026-11-15)** | [Lore.md section 15](Lore.md#15-tone-and-the-darkest-material) holds the shared tone guidance (registers, where humor lands and stops, exhibit and clinic stances, content baseline), approved by @DunderGG on 2026-11-15: option A for the tone's mix, and the content baseline as the default "for now". The comedy pass (L-51) has not started. The 2026-11-15 audit's "no tone section" note is answered; the Authority and "glass cage" imagery fall under its harm register. |
| **L-10** (Sleeper agency) | **Open** | See L-48 and L-50. |
| **L-11** (Working names and IDs) | **Open** | Unchanged. |
| **L-12 / L-29** (Cleo's consent and telemetry) | **Regressed in remnants** | L-53. |
| **L-17** (Reveal timeline) | **Partially addressed** | The Authority thread has no drafted scene or diagram lane; scope has not been cut (L-56, L-57). |
| **L-18** (Hub unlocks vs. gift grind) | **Regressed in headings** | Heart levels remain in the event scripts (L-54). |
| **L-19 / L-21 / L-25** (Dialogue reconciliation) | **Holds, with new slips** | L-52, L-58. |
| **L-22** (Parents' message) | **Holds in the scene; open questions remain** | L-40, L-41, L-42, L-58. |
| **L-30 to L-36** (Romance) | **Open / partial** | Unchanged; L-56 and L-57 compound L-30 and L-36. |

### New findings

### L-37 — The war has no motive, and its surviving architects make "first strike unknown" untenable

Archived as [resolved finding L-37](../Reviews/ResolvedFindingsArchive.md#l-37-the-war-has-no-motive-and-its-surviving-architects-make-first-strike-unknown-untenable).
### L-38 — The Authority's human program has no practical purpose and no explained way to reach its subjects

Archived as [resolved finding L-38](../Reviews/ResolvedFindingsArchive.md#l-38-the-authoritys-human-program-has-no-practical-purpose-and-no-explained-way-to-reach-its-subjects).
### L-39 — The human population the story needs is larger than the world the lore describes

Archived as [resolved finding L-39](../Reviews/ResolvedFindingsArchive.md#l-39-the-human-population-the-story-needs-is-larger-than-the-world-the-lore-describes).
### L-40 — The sibling would be seventy years older, and the lore lets them overlap two romance candidates

Archived as [resolved finding L-40](../Reviews/ResolvedFindingsArchive.md#l-40-the-sibling-would-be-seventy-years-older-and-the-lore-lets-them-overlap-two-romance-candidates).
### L-41 — The parents' message leaves open the two questions the player will ask first

Archived as [resolved finding L-41](../Reviews/ResolvedFindingsArchive.md#l-41-the-parents-message-leaves-open-the-two-questions-the-player-will-ask-first).
### L-42 — Hob spends the whole game under a second standing order the player never learns about

Archived as [resolved finding L-42](../Reviews/ResolvedFindingsArchive.md#l-42-hob-spends-the-whole-game-under-a-second-standing-order-the-player-never-learns-about).
### L-43 — The evidence of the trials is placed in three different locations

Archived as [resolved finding L-43](../Reviews/ResolvedFindingsArchive.md#l-43-the-evidence-of-the-trials-is-placed-in-three-different-locations).
### L-44 — The institute scene contradicts "separate programs" and "secret"

Archived as [resolved finding L-44](../Reviews/ResolvedFindingsArchive.md#l-44-the-institute-scene-contradicts-separate-programs-and-secret).
### L-45 — The late response is lopsided: the Creed gets an accountability path, the Index gets none

Archived as [resolved finding L-45](../Reviews/ResolvedFindingsArchive.md#l-45-the-late-response-is-lopsided-the-creed-gets-an-accountability-path-the-index-gets-none).
### L-46 — The premise's central conflict never appears in the drafted scenes, and the Quiet is unused

Archived as [resolved finding L-46](../Reviews/ResolvedFindingsArchive.md#l-46-the-premises-central-conflict-never-appears-in-the-drafted-scenes-and-the-quiet-is-unused).
### L-47 — Farming, the first pillar, earns the player nothing in the story

Archived as [resolved finding L-47](../Reviews/ResolvedFindingsArchive.md#l-47-farming-the-first-pillar-earns-the-player-nothing-in-the-story).
### L-48 — Choices converge, and the third option is always the right one

Archived as [resolved finding L-48](../Reviews/ResolvedFindingsArchive.md#l-48-choices-converge-and-the-third-option-is-always-the-right-one).
### L-49 — Gage and Cleo are one arc told twice; the Keepers are faceless and always right; the Administrator has three personalities

Archived as [resolved finding L-49](../Reviews/ResolvedFindingsArchive.md#l-49-gage-and-cleo-are-one-arc-told-twice-the-keepers-are-faceless-and-always-right-the-administrator-has-three-personalities).
### L-50 — The sleeper has no stake in the main story

Archived as [resolved finding L-50](../Reviews/ResolvedFindingsArchive.md#l-50-the-sleeper-has-no-stake-in-the-main-story).
### L-51 — Tone: almost no comedy, solemn procedure everywhere, and aphorisms in Hob's mouth

Archived as [resolved finding L-51](../Reviews/ResolvedFindingsArchive.md#l-51-tone-almost-no-comedy-solemn-procedure-everywhere-and-aphorisms-in-hobs-mouth).
### L-52 — Consent is scripted as procedure, which is expensive to build and cheap to decline

Archived as [resolved finding L-52](../Reviews/ResolvedFindingsArchive.md#l-52-consent-is-scripted-as-procedure-which-is-expensive-to-build-and-cheap-to-decline).
### L-53 — Cleo's refusal path still scans the pod, and stale text contradicts the L-12 and L-29 fixes

Archived as [resolved finding L-53](../Reviews/ResolvedFindingsArchive.md#l-53-cleos-refusal-path-still-scans-the-pod-and-stale-text-contradicts-the-l-12-and-l-29-fixes).
### L-54 — Heart levels are back in the scripts and are defined nowhere

Archived as [resolved finding L-54](../Reviews/ResolvedFindingsArchive.md#l-54-heart-levels-are-back-in-the-scripts-and-are-defined-nowhere).
### L-55 — Morrow's body has no consistent rules

Archived as [resolved finding L-55](../Reviews/ResolvedFindingsArchive.md#l-55-morrows-body-has-no-consistent-rules).
### L-56 — The third romance and three of the planned humans are placeholders, and the second-sleeper scene contradicts her sheet

**Severity: Medium**

**Status: Partially addressed (2026-12-21; first noted 2026-11-15).** Rewrote `T-05` ([Phase-03-Transition.md](Dialogue/Phase-03-Transition.md)) to match [Alice.md](Characters/Alice.md) (already awake with an established routine, not a rescue); added Alice's earlier pod-failure timing; gave [Reed.md](Characters/Reed.md) a proposed occupation and location (dial-and-instrument repairer in **the Archive**'s outer quarter, avoiding a new city map); and added the optional "ordinary discrepancy" outline beat to [Early.svg](StoryFlow/Early.svg). Choosing the third full romance and drafting full Stage 1–2 scenes remain open pending the first-release cut (L-57).

[Alice](Characters/Alice.md), [Reed](Characters/Reed.md) and [Morrow](Characters/AuthorityIntermediary.md) have boundaries and principles but little that makes a person: no place, occupation (Reed), project medium (Alice), history, voice lines or scenes. Alice's contradiction is "a writing direction to confirm". The only draft touching them, [T-05](Dialogue/Phase-03-Transition.md) "A second sleeper", shows a newly woken person who "thought I was the only one" and needs water and time, the rescue Alice's sheet says she is not ("already awake… established a routine"). Alice's pod would fail about when the sleeper's did (seventy years), leaving little time for an established project, so her timeline needs a reason. Reed lives in a "robot city" that appears on no map or hub list. The first release's third romance therefore has no content, and the Authority thread, including Morrow, has no drafted scene or diagram lane.

**Why it matters:** The roster looks full on paper; what is writable is Hob, Gage, Cleo and the nomad.

**Recommended change:** Choose the third romance and write its Stage 1 and 2 scenes before adding more characters. Fix or retire T-05 and decide Alice's pod timeline. Give Reed a job and a place on an existing map. Add the Authority's first small clue (the "ordinary discrepancy") to the Early diagram.

### L-57 — The story is far larger than the first release

**Severity: High**

**Status: Partially addressed (2026-12-21; updated 2026-12-27).** @DunderGG chose Option C: keep [StoryTimeline.md](StoryTimeline.md#proposed-first-release-story-cut-l-57) as provisional starting targets (revisit after the vertical slice) while pausing new character/faction sheets. Clarified that `"2 humans"` in `GameDesign.md` means **2 NPC humans besides the player**. Recorded **the Archive** as the provisional first faction hub (heritage seeds, lore, Reed's outer quarter), noting the trade-off to swap to **the Bastion** if combat and night survival ship first.

[GameDesign.md section 13](../GameDesign.md#13-scope-and-milestones) sets the first release at the farm, the robot town and two wasteland zones; about ten robots and two humans; three romances; "faction hubs beyond one" are cut candidates; the vertical slice tests only Hob's arc and farming. The story needs about four times the first release's humans (eight against two), the Bastion, the Archive, the institute, Reed's robot city, the Iron Ridge passes and a route to each (the first release has the farm, the town and two wasteland zones), and the Authority thread. Gage's and Cleo's hubs are the rewards of their arcs, and the middle and late phases, the story's emotional core, happen at places that are not in the first release. Thirty-seven scenes are drafted for a build whose only tested relationship is Hob's.

**Why it matters:** Sunk-cost and churn risk: scene drafts that cannot ship, a first release that ends before the story's middle, or pressure to grow into the cut list.

**Recommended change:** Define a first-release story cut in [StoryTimeline.md](StoryTimeline.md): which phases ship, which hubs and zones, which characters. A coherent minimal cut is the Opening and Early phases at Wellspring (Hob, Gage, Cleo, the nomad and the family thread through F-02), one hub, the Transition's first clues, and the Middle and Late at a single site, with the Authority thread, Morrow, Reed and Alice as later content. Pause new character and faction sheets until the cut is set.

### L-58 — Residual continuity slips

**Severity: Low**

**Status: Partially addressed (2026-12-21; first noted 2026-11-15).** Fixed items 1–8: (1) replaced "kids sleeping in dry beds" in `R-06` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)); (2) removed human-only midnight curfew references from robot recharge lines in [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md); (3) clarified the farm's deep well is independent of Wellspring's pump flumes/ditches; (4) separated `E-05` and Event 4 courier reply timing across the ridge; (5) made `E-09` a trader-only next-visit slate distinct from `T-03`'s route-stop marker (and synced [Dialogue/README.md](Dialogue/README.md)); (6) placed the spare Civitas fitting in an unsealed crate for an unfinished mains tie-in Hob couldn't use; (7) updated [Overview.svg](StoryFlow/Overview.svg) with the resolved message label and the optional Continuance Authority lane; (8) had Gage explicitly catch his "perimeter" impulse against turning protection into control. Item 9 (clinic register payoff and clinic restoration) remains open.

1. [R-06](Dialogue/Phase-05-Response.md): the nomad says Wellspring has "kids sleeping in dry beds", in a robot town.
2. Gage's and Cleo's schedules recharge "before the midnight curfew", but the curfew applies only to humans ([Lore.md](Lore.md#hostile-robots)).
3. The farm is "a small, isolated Hearthwell system" (Hob.md), yet flumes and ditches connect the pump to "the sleeper's farm" ([Gage's schedule](Characters/Engineer.md), [Cleo's schedule](Characters/Archivist.md)), and GameDesign's farm water is a well. Whether the farm depends on Wellspring's pump decides what pump repair means for the farm and for F-02's "clean water runs".
4. [E-05](Dialogue/Phase-02-Early.md): Gage is still drafting the dispatch when the Bastion's reply with the transit pass has "just cleared". His sheet is no clearer: Stage 4 has the report and the permit in one visit, while the Event 4 script has the courier take the dispatch "an hour ago" yet "follows the delivery of the Bastion transit permit". The Bastion is reached through mountain passes, so a same-evening reply needs an explanation.
5. [E-09](Dialogue/Phase-02-Early.md) has the nomad carve the gatepost and hang a marker at the first meeting, but T-03 promises "no marker is raised" if the stop is not agreed, and the nomad sheet says the marker is mutually agreed. Two markers share a name.
6. [E-04](Dialogue/Phase-02-Early.md): the one part the repair needs is a Civitas-pitch adapter in an abandoned Hearthwell shed on the farm, which Hob, who scavenged parts for seventy years, apparently never used or mentioned.
7. [Overview.svg](StoryFlow/Overview.svg) still labels Hob's message "details remain open" (settled by L-22) and has no Authority lane.
8. Gage's romance line "I want to build a perimeter around you… it will have to break through me before it touches you" ([Event 4](Characters/Engineer.md)) presents as romantic exactly the paternalistic protection his own faction sheet names as the Protective current's failure mode, with no acknowledgment from the scene.
9. GameDesign names the pump, the power line and the clinic as the town's failing facilities, but only the pump has a story. The clinic robot, the natural keeper of the "missing names" clue (a clinic with no patient in decades, and a ledger of "transferred" ones), is never on stage; T-01 mentions only an offstage "clinic operator". *Update 2026-11-15:* the clinic robot now has a sheet ([ClinicRobot.md](Characters/ClinicRobot.md)) and a first scene ([E-12](Dialogue/Phase-02-Early.md#e-12---the-waiting-room)) in which the register shows ordinary "Transferred" lines, and T-01's "clinic operator" is Sal. Still open: the register's payoff (who asked for the transfers, whether Sal suspects anything, whether T-01's copy is one of its pages) and the clinic's own restoration, which is the game designer's (what a restored clinic offers, if anything).

**Recommended change:** Fix each in the document that owns the fact; items 3, 4 and 8 need a decision rather than a correction.

### Positive foundations to preserve

- The Placement and Knowledge notes on every scene, and the rule that characters know only what they have seen.
- The Authority's method (it steers and never commands), and its hidden contradiction: it uses human failure as its mandate while evading its own part in it.
- The Cinderium ruleset and the harvest-containment rules; the nomad's compartmentalized circuit.
- [O-01](Dialogue/Phase-01-Opening.md) and the parents' message in F-02, especially "Do not carry it as a debt".
- Keeping the player's refusal and silence valid at every point; the aim is right, and L-52 is about its cost, not its goal.

### Recommended correction order

1. **Maintainer decisions the rest depends on:** the war's motive and what the founders know of the first strike (L-37), the real human scale (L-39), and the sibling (L-40).
2. **Cut the story to the first release** and choose the third romance (L-57, L-56).
3. **Settle the trials' geography and separation** (L-43, L-44, L-45) and Morrow's body (L-55).
4. **Make the drafts deliver the premise:** show robot prejudice and the Quiet (L-46), fix converging choices (L-48), connect the farm (L-47), give the sleeper a stake (L-50).
5. **Complete the family thread:** the message's two questions, Hob's second order and the delivery condition (L-41, L-42).
6. **Give the Authority's program a purpose** and the shared messaging model (L-38).
7. **Housekeeping:** Cleo's refusal and the stale lines, heart labels, continuity slips (L-53, L-54, L-58).
8. **In the next rewrite pass:** differentiate the three arcs and name the Keepers (L-49), the tone pass (L-51), and slimmer consent scenes (L-52).

### Review limits

This is a critical reading of documents, not a playtest, a line edit or an originality clearance. It reads each scene as written and does not judge how it will perform or sound. Several findings (L-37, L-39, L-40, L-55) touch fixed canon or the cast and are put as options for the maintainer; none has been changed in the lore. The recommended changes are proposals, and the first-release cut in L-57 is a design decision that belongs to the maintainer and the game designer.

## Follow-up audit (2026-12-27)

**Scope:** Full review of the current `Docs/Spoilers/` suite after the December 21–27 resolution sprint: [Lore.md](Lore.md), [StoryTimeline.md](StoryTimeline.md), [RomanceRules.md](RomanceRules.md), [Region.md](Region.md), [Brands.md](Brands.md), [Devlog.md](Devlog.md), all four faction sheets, all nine character sheets, all 41 drafted phase scenes plus Ready vertical-slice dialogue ([Hob-Everyday.md](Dialogue/Hob-Everyday.md), [Hob-Trust.md](Dialogue/Hob-Trust.md)) and [Voice/Hob-Lines.json](Voice/Hob-Lines.json), all seven [StoryFlow](StoryFlow/README.md) SVGs, item texts ([Items/Farm.md](Items/Farm.md), [Items/Contamination.md](Items/Contamination.md)), HUD texts ([HUD/IdleCardPool.md](HUD/IdleCardPool.md), [HUD/TargetCard.md](HUD/TargetCard.md)) and opening art docs ([Art/OpeningReveal.md](Art/OpeningReveal.md), [Art/README.md](Art/README.md)), cross-checked against [GameDesign.md](../GameDesign.md), [Roadmap.md](../Roadmap.md) and `vestige-devlog/PUBLISHING.md`. Verified Markdown link integrity via `Tools/check_docs.py` (0 broken links).

### Executive assessment

**Overall: 7/10** *(up from 5/10 on 2026-11-15)*.

The late-December canon decisions resolved the core structural holes in the setting. The war's causal motive and unknowable first strike (L-37), regional human population scale (L-39), the sibling as elderly shelter survivor (L-40), Morrow's organic-brain body rules (L-55), shared tone guidance (L-09), the romance specification ([RomanceRules.md](RomanceRules.md), L-31–L-36), and the Ready vertical-slice writing ([Hob-Everyday.md](Dialogue/Hob-Everyday.md), [Hob-Trust.md](Dialogue/Hob-Trust.md), [Items/Farm.md](Items/Farm.md), [HUD/TargetCard.md](HUD/TargetCard.md), `E-12`, `E-13`, `F-02`) form a genuinely coherent, distinctive foundation.

What remains is no longer missing worldbuilding. It is three concrete classes of work:
1. **Live vertical-slice and public-devlog slips (L-59):** an outdated Bloom Cabbage description in live assets, stale/leaky HUD idle cards, a character name leaked in `vestige-devlog/PUBLISHING.md`, and an unclarified burial-tree vs. swing-tree collision in [Art/OpeningReveal.md](Art/OpeningReveal.md).
2. **Propagation and sync debt from the December 21–27 sprint (L-60, L-61, L-62):** major resolved decisions were recorded in their anchor documents while leaving contradictory text in [GameDesign.md](../GameDesign.md), character sheets, [Factions/Index.md](Factions/Index.md), [StoryTimeline.md](StoryTimeline.md), [Region.md](Region.md), [Roadmap.md](../Roadmap.md) and the `StoryFlow/*.svg` diagrams (including a full scene-ID collision in [Transition.svg](StoryFlow/Transition.svg)).
3. **Structural script and character-arc defects plus first-release cast gaps (L-63–L-67):** `O-02`/`O-05` colliding with Hob's Ready slice trust arc, Cleo's Event 1 IRB-style consent protocol undermining her own Stages 3–5, concrete privacy/sequence bugs in `R-02`/`T-02`/`M-01`/`R-03`/`E-05`, and missing first-release cast work for Wellspring and the provisional Archive hub (notably the living exhibit, Brink, Darn and Cleo's Events 3–5).

| Area | Score | Change vs. Nov 15 | Assessment |
|---|---:|:---:|---|
| Core premise and history | 8/10 | +3 | L-37, L-38, L-39, L-40 and L-55 closed the biggest causal holes; one plausibility snag remains on the Authority's rigged tests (L-66). |
| World rules and tone | 8/10 | +2 | Cinderium, comms, brands and "Warm with a shadow" are solid; ~17 non-harm draft scenes still lack a light beat (L-66). |
| Ready vertical-slice text | 8/10 | *(new)* | Hob's slice dialogue, item prose and target cards are the strongest writing in the repo; a few live-slice mismatches need fixing (L-59). |
| Character sheets and romance | 6/10 | +1 | [RomanceRules.md](RomanceRules.md) is crisp but not synced to sheets yet; Cleo's Event 1 breaks her arc and Gage/Cleo remain structural twins (L-60, L-64). |
| Drafted scenes and branching | 5/10 | +1 | Standout highs (`E-12`, `E-13`, `F-02`, `R-07`), but broken privacy/sequence logic (`R-02`, `T-02`, `M-01`, `R-03`) and slice drift (`O-02` vs. `H-06`) (L-63, L-65). |
| Cross-doc canon sync | 5/10 | 0 | Zero broken Markdown links, but widespread stale leftovers across SVGs, `StoryTimeline.md`, `Index.md`, `GameDesign.md` and sheets (L-60, L-61, L-62). |
| First-release readiness | 6/10 | +3 | L-57 Option C and the provisional Archive hub give clear direction, but first-release Wellspring/Archive cast gaps remain (L-67). |

### Status of previous open/partial findings

| Finding | Status on 2026-12-27 | Notes |
|---|---|---|
| **L-07** (Playable character arcs) | **Partial — active** | Hob's slice arc is Ready; Wellspring/first-release cast still needs sheets/scenes for Brink, Darn, Administrator, Cleo Events 3–5 and the living exhibit (L-67). |
| **L-17** (Paced reveal timeline) | **Partial — active** | Phases hold, but the `T-06` → `M-01` discovery bridge and quest prerequisites remain open; `StoryTimeline.md` needs L-40 cleanup (L-62). |
| **L-30** (Human romance & roster) | **Partial — parked** | Option C holds until after the vertical slice / L-36 robot-romance prototype; sync status to [Alice.md](Characters/Alice.md), [Reed.md](Characters/Reed.md) and [RomanceRules.md](RomanceRules.md) (L-60). |
| **L-56** (Placeholder humans) | **Partial — parked** | Full Stage 1–2 scenes wait on L-30 Option C; fix `Reed.md`'s internal self-contradiction and Archive-quarter seam (L-62). |
| **L-57** (First-release scope) | **Partial — parked** | Option C starting targets + provisional Archive hub recorded; sync `"2 NPC humans besides the player"` and Archive default to [GameDesign.md](../GameDesign.md) (L-60). |
| **L-58** (Residual continuity slips) | **Partial — active** | Item 9 (Sal's clinic register payoff & clinic restoration) remains open; item 4 (`E-05` / `Engineer.md` Event 4 dispatch timing) still has a residual tense bug tracked in L-65. |

### New findings

### L-59 — Live vertical-slice text mismatches, opening-tree ambiguity and a public-devlog spoiler leak

**Severity: High**

**Status: Partially addressed (2026-12-28; first noted 2026-12-27).** Updated `DA_Item_MutatedCabbage` in [Items/Contamination.md](Items/Contamination.md) to match the three-headed mesh, updated [HUD/IdleCardPool.md](HUD/IdleCardPool.md) (`G01`, `G10`, `G17`, `G19`, `L03`–`L06`, `L09`, `L12`, `L14`, `L15`, `L20`, plus backdrop hold note), removed Morrow's name from `vestige-devlog/PUBLISHING.md` line 24, flagged the untracked `OldTree-r2b-Codex.png` study and locked **one shared pear tree** with all three build guardrails in [Art/OpeningReveal.md](Art/OpeningReveal.md), [Lore.md](Lore.md#what-happened-to-the-family) and `F-02` ([Phase-06-Family.md](Dialogue/Phase-06-Family.md)) per @DunderGG (2026-12-28), and clarified the pre-war Hearthwell field workers in [Art/README.md](Art/README.md). Pending: run `EditorScripts/SetUpItemDescriptions.py` (when editor/other session is clear) and update live idle-card zone data.

Several issues affect player-facing vertical-slice assets, the public devlog repository or active opening art right now:
1. **Live Bloom Cabbage text contradicts the shipped mesh:** [Items/Contamination.md](Items/Contamination.md) (`DA_Item_MutatedCabbage`, Status: Ready, ingested by `EditorScripts/SetUpItemDescriptions.py`) still says *"Its leaves curl the other way"*, whereas [GameDesign.md](../GameDesign.md#14-decision-log) (2026-12-13) changed the mutated cabbage to a three-headed mesh. The file's own note explicitly says to change the line if the mesh shows something else.
2. **Stale and leaky HUD idle cards ([HUD/IdleCardPool.md](HUD/IdleCardPool.md)):** `G19` (*"When you stop moving, your targeted tile stays selected"*) and `G01` (*"outlined"* instead of the tile frame, omitting walk-direction aiming) contradict the 2026-12-26 aiming rule ([Roadmap.md 4.6](../Roadmap.md#46-interface-and-input)); `G10` hard-codes tunable `"eight"` waterings; `G05` and `G17` duplicate the same tip; `L06`, `L12` and `L15` pull unobservable or unbuilt light-spoiler details from [Region.md](Region.md#places) instead of its spoiler-free `#seen-from-the-farm` table; and all 20 `L01`–`L20` notes describe horizon landmarks not yet built in `L_Farm`.
3. **Public-repo spoiler leak:** [Devlog.md](Devlog.md) states that `vestige-devlog/PUBLISHING.md` is spoiler-free and names no character or faction, yet `vestige-devlog/PUBLISHING.md` line 25 explicitly names **Morrow** (*"Morrow's clips are made with her locked voice profile..."*) in the public repository.
4. **Opening pear-tree / burial-tree collision:** [Art/OpeningReveal.md](Art/OpeningReveal.md) places the family swing tree (drawn from pear-tree references, with *"Leave the roots undisturbed"*) directly in the front-yard lane between the porch and starter plot without stating whether it *is* the parents' burial pear tree ([Lore.md section 9](Lore.md#what-happened-to-the-family): *"at the edge of the garden"*) or a separate tree. It also cites an untracked scratch file (`Saved/AgentWork/old-tree-studies/OldTree-r2b-Codex.png`) and excluded third-party photo URLs, while [Art/README.md](Art/README.md) introduces two unexplained extra Hearthwell farm robots in the pre-war family snapshot.

**Why it matters:** These affect the playable vertical slice, the public devlog repo and Concept E landscaping right now rather than future phases.

**Recommended change:** Update `DA_Item_MutatedCabbage` in [Items/Contamination.md](Items/Contamination.md) and re-run `SetUpItemDescriptions.py`; revise [HUD/IdleCardPool.md](HUD/IdleCardPool.md) (`G01`, `G10`, `G17`, `G19`, `L06`/`L12`/`L15`, and decide whether unbuilt-backdrop `L01`–`L20` notes wait for the backdrop); remove Morrow's name from `vestige-devlog/PUBLISHING.md` (or update [Devlog.md](Devlog.md)'s guardrail accurately); and explicitly settle whether the opening swing tree and the parents' burial pear tree are the same tree before Concept E blockout locks placement.

### L-60 — RomanceRules.md is not propagated to GameDesign.md or character sheets, and Archivist.md retains farm-partner perks

**Severity: High**

**Status: Partially addressed (2026-12-28; first noted 2026-12-27).** Updated [RomanceRules.md](RomanceRules.md) (Morrow `Adult human`, L-57/L-30 tags on Reed & Alice), added Hob's `Friendship-only` boundary to [Hob.md](Characters/Hob.md), replaced stale `LoreAudit.md` refs in [Alice.md](Characters/Alice.md) and [Reed.md](Characters/Reed.md), added `Dating` / optional residence / breakup rules to [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md), and removed Cleo's section 6 partner perks (L-28/L-32). Pending: sync L-31 and L-57 into [GameDesign.md](../GameDesign.md) sections 8 and 13 once concurrent edits clear.

The 2026-12-27 rules in [RomanceRules.md](RomanceRules.md) have not been synced into the documents writers and designers use day to day:
1. [GameDesign.md section 8](../GameDesign.md#relationships) still describes *"dating and marriage"* without the finalized L-31 rules (`Friendship → Dating → Committed`, off-screen physical intimacy, multi-dating plus exclusive/non-monogamous commitment with per-character comfort, explicit breakups and capped per-character cooling-off), and [section 13](../GameDesign.md#first-release) does not yet note `"2 NPC humans besides the player"` or the provisional Archive hub default.
2. [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md) Stage 5 still force relocation to the farm (*"moves to the farm"* / *"moves into the player's farmhouse"*), jump straight from opt-in to commitment without the character-specific dating scenes or deepening conversation defined in [RomanceRules.md section 2](RomanceRules.md#2-character-specific-dating-structure-l-34), and record no per-character stance on non-monogamy or breakup cooling-off (nor what happens to an adjoining workshop/annex on move-out).
3. **L-28/L-32 regression:** [Archivist.md section 6](Characters/Archivist.md) (`Blueprint Decryption` and `Heirloom Conservation`) still grants farm-resident material/convenience perks (home slate decryption and free exclusive heirloom seeds) that Gage, Alice and Reed explicitly do not grant.
4. [Hob.md](Characters/Hob.md) never states Hob's `Friendship-only` boundary from [RomanceRules.md section 1](RomanceRules.md#1-eligibility-and-compatibility-l-33); [RomanceRules.md](RomanceRules.md) labels Morrow `Adult (human-origin)` rather than `Adult human` (weakening L-55) and lists Reed/Alice as `*(planned roster)*` without reconciling L-57's deferral; [Alice.md](Characters/Alice.md) and [Reed.md](Characters/Reed.md) still cite romance rules as unsettled in `LoreAudit.md`.

**Why it matters:** A writer or implementer reading `GameDesign.md` or `Engineer.md`/`Archivist.md` will build forced relocation, missing dating beats or partner farm perks in direct conflict with the maintainer's 2026-12-27 decisions.

**Recommended change:** Sync L-31 and L-57 into [GameDesign.md](../GameDesign.md), update Stage 4–5 and partnership sections in [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md) (removing Cleo's section 6 material perks), record Hob's `Friendship-only` boundary in [Hob.md](Characters/Hob.md), fix Morrow's table wording and L-57 labels in [RomanceRules.md](RomanceRules.md), and update stale romance/roster notes in [Alice.md](Characters/Alice.md) and [Reed.md](Characters/Reed.md).

### L-61 — StoryFlow diagrams have drifted out of sync with the dialogue drafts

**Severity: High**

**Status: Resolved (2026-12-28; first noted 2026-12-27).** Re-synced all seven SVGs against [Dialogue/README.md](Dialogue/README.md) and the Phase 1–6 scripts: resolved the `Transition.svg` ID collision (`T-01`–`T-06`, removed `T-07`), added `E-12`–`E-15` and fixed `E-04`/`E-09`/`E-10`/`E-11` in `Early.svg`, updated `LateResponse.svg` (`R-01`, `R-03`, `R-06`, `R-07`), `Family.svg` (`F-03`), `Middle.svg` (`M-01` / separate wings), `Opening.svg` (`O-05` / `O-06`) and `Overview.svg` (Continuance Authority seeded in `Early`).

The visual story maps in [StoryFlow/](StoryFlow/README.md) no longer match the drafted scenes (an L-27 regression):
1. **[Transition.svg](StoryFlow/Transition.svg) full scene-ID collision:** Header declares `T-01 to T-07`, whereas [Phase-03-Transition.md](Dialogue/Phase-03-Transition.md) and [Dialogue/README.md](Dialogue/README.md) define `T-01` to `T-06`. Every ID from `T-02` through `T-06` maps to a different scene between the SVG and the dialogue files, and `T-07` does not exist in `Dialogue/`.
2. **[Early.svg](StoryFlow/Early.svg) sync failures:** Omits four drafted scenes (`E-12`–`E-15`), still shows the pre-L-48 `"no new damage"` outcome on `E-04`, and assigns wrong plot beats to `E-09` (describes undrafted Nomad Event 2 instead of the next-visit slate), `E-10` (still attributes the clinic encounter/ledger that moved to `E-12`) and `E-11` (describes a mail-carrier sealed letter instead of the found kitchen note).
3. **[LateResponse.svg](StoryFlow/LateResponse.svg):** Omits `R-01`'s farm-produce option (L-47) and `R-03`'s Index Review Council accountability track (L-45), and retains pre-L-51 copy for `R-06` and `R-07`.
4. **Other SVGs:** [Family.svg](StoryFlow/Family.svg) (`F-03`) still says `"Survival route, identity and timing open"` after L-40 Option A; [Middle.svg](StoryFlow/Middle.svg) omits `M-01`'s L-50 personal-dread choice and L-44 separate wings; [Opening.svg](StoryFlow/Opening.svg) omits Hob's L-42 sealed-item disclosure in `O-05` and puts Hob's choice in `O-06` instead of `E-02`; [Overview.svg](StoryFlow/Overview.svg) branches the Continuance Authority only off `Late Response` instead of seeding it in `Early`.

**Why it matters:** Contributors use `StoryFlow/` as the navigation map for scene IDs and branching; conflicting IDs immediately cause misfiled dialogue and broken references.

**Recommended change:** Re-sync `Transition.svg`, `Early.svg`, `LateResponse.svg`, `Family.svg`, `Middle.svg`, `Opening.svg` and `Overview.svg` against [Dialogue/README.md](Dialogue/README.md) and the current Phase 1–6 scripts.

### L-62 — Stale canon leftovers from December 2026 decisions across lore, faction, region and roadmap docs

**Severity: Medium**

**Status: Partially addressed (2026-12-28; first noted 2026-12-27).** Cleaned all `Docs/Spoilers/` leftovers across [StoryTimeline.md](StoryTimeline.md), [Lore.md](Lore.md), [Factions/Index.md](Factions/Index.md), [Characters/Archivist.md](Characters/Archivist.md), [Characters/Engineer.md](Characters/Engineer.md), [Characters/Reed.md](Characters/Reed.md), [Region.md](Region.md), [Items/Farm.md](Items/Farm.md), [Brands.md](Brands.md), [Characters/ClinicRobot.md](Characters/ClinicRobot.md) and [Dialogue/README.md](Dialogue/README.md). Pending: clear stale refs and align Hob's pronoun (`they`/`his`) in `Docs/Roadmap.md` and `Docs/GameDesign.md`.

Recent canon updates landed in one file while leaving contradictory statements across sibling documents:
1. **Sibling & human scale (L-39, L-40):** [StoryTimeline.md](StoryTimeline.md) still calls the sibling's survival path `"undecided"` in Phases 1, 3 and 6 (contradicting its own Phase 6 confirmation 12 lines later) and still lists `"a shelter survivor"` separately from `"the sleeper's sibling"` in Phase 3; [Lore.md section 10](Lore.md#humans) still marks the living exhibit's L-57 cut `"pending approval"` and [section 12](Lore.md#12-lore-and-mods) still says `"a handful of humans survived"`; [Dialogue/README.md](Dialogue/README.md) and [Roadmap.md](../Roadmap.md#story) still list L-09, L-10, `"four to six"` humans, the sibling's path and the first strike as open.
2. **Governance vocabulary & Index lag (L-45, L-49):** [Factions/Index.md](Factions/Index.md) section 8 still says `"Wellspring council"` (violating [Administrator.md](Characters/Administrator.md)'s sole term **the assembly**), still presents Cleo's Event 5 as a clean single-hearing win instead of an initial rejection and strained standing, and section 9 omits `R-03`'s Review Council accountability track. [Archivist.md](Characters/Archivist.md) also retains `"town council"` in section 5 and unnamed `"The Engineer"` (never Gage) in section 2.
3. **Reed & the Archive seam (L-56):** [Lore.md section 10](Lore.md#humans) still places Reed in `"a robot city"`. [Reed.md](Characters/Reed.md) contradicts itself (`section 1` proposes a dial-and-instrument repairer in the Archive's outer commercial quarter with a drafted voice, while `sections 3, 9, 10` state occupation, location and voice are undecided), and [Archivist.md](Characters/Archivist.md) portrays the Archive as an encrypted-key institutional settlement with no commercial outer quarter.
4. **Geography & brand drift:** [Region.md](Region.md) still describes the pre-Concept-E flat valley floor (no descending northwest valley/river vista or northeast quarry from [HomeFarm/README.md](../Levels/HomeFarm/README.md)) and never mentions **Iron Ridge** (used in [IronCreed.md](Factions/IronCreed.md) and [Lore.md](Lore.md)) alongside **The Copperbacks**; [Items/Farm.md](Items/Farm.md) says *"nothing settles who made these things"* after [Devlog.md](Devlog.md) and [Brands.md](Brands.md) confirmed Hearthwell made the sprinkler; [Brands.md](Brands.md) lacks a public-lock note on `Hearthwell Mechanical` despite two public devlog prints and omits Civitas `Municeps` and solar panels.
5. **Misc stale refs & Hob pronouns:** [ClinicRobot.md](Characters/ClinicRobot.md) still treats L-39 and L-43 as open; `Engineer.md` and `Archivist.md` mix four incompatible boundary features (`flumes`, `drainage ditches`, `exposed pipes`, `dirt canal / irrigation levee`) and `Archivist.md` mentions an unestablished `"town tavern"`; Hob's pronouns still drift between `they`, `it` ([StoryTimeline.md](StoryTimeline.md)) and `his` ([GameDesign.md](../GameDesign.md), [Roadmap.md](../Roadmap.md)).

**Why it matters:** Contradictory leftovers erode confidence in which document is authoritative and reintroduce resolved defects during future writing passes.

**Recommended change:** Run one focused canon-sync sweep across the files above, settle Hob's pronoun once for all docs, and note in [Region.md](Region.md) how Concept E's vista and Iron Ridge relate to the Copperbacks.

### L-63 — Vertical-slice Hob dialogue collides with Phase 1 opening scenes

**Severity: High**

**Status: Resolved (2026-12-28; first noted 2026-12-27).** Removed premature `"I would like to"` lines from `O-02` and `O-06` in [Phase-01-Opening.md](Dialogue/Phase-01-Opening.md) (preserving `H-06`'s first beat), sequenced `O-05` explicitly after `H-07` (preserving the soil squeeze test as the first returning memory), reconciled the player-name rule across [Hob-Everyday.md](Dialogue/Hob-Everyday.md) and [Hob-Trust.md](Dialogue/Hob-Trust.md), and added the Phase 1–2 retirement plan in `Hob-Trust.md`.

The Ready vertical-slice scripts ([Hob-Everyday.md](Dialogue/Hob-Everyday.md), [Hob-Trust.md](Dialogue/Hob-Trust.md)) have diverged from [Phase-01-Opening.md](Dialogue/Phase-01-Opening.md):
1. **`"I'd like to"` arc short-circuited:** [Hob-Trust.md](Dialogue/Hob-Trust.md) builds Hob's slice arc around starting strictly dutiful (`"As instructed"`), offering opinions at Step 1 (`H-05`) and saying `"I'd like to"` for the first time at Step 2 (`H-06`: *"There's something I'd like to do. That's a new sentence for me."*). Yet **`O-02`** (Day 1 in the garden) already has Hob say *"I would like to clear the east bed with you"* and *"That sounds better than another list of orders"*, and `O-06` repeats `"I would like to"`.
2. **First-memory collision:** `H-07` asserts it *"stays the first returning memory"* (remembering the sleeper's mother taught Hob to test soil), yet `O-05` in Phase 1 already has Hob remember *"your mother laughing"* and disclose the parents' sealed item.
3. **Player-name contradiction & line duplication:** [Hob-Everyday.md](Dialogue/Hob-Everyday.md) states Hob will use the player's name once trust grows, whereas [Hob-Trust.md](Dialogue/Hob-Trust.md) states the game has no player name (`E-14` still uses `PLAYER`). Seven lines adapted from `O-01`..`E-02` into `Hob-Trust.md` have no retirement plan (unlike `H-01`) for when Phase 1–2 scenes ship.

**Why it matters:** Hob is the only implemented character arc in the vertical slice; when the full opening is wired in, `O-02` and `O-05` will undercut the exact beats players already earned in `H-06` and `H-07`.

**Recommended change:** Keep `O-02` dutiful (matching `H-01`/`H-04` until Step 2), sequence `O-05` cleanly relative to `H-07` (either keeping `O-05` without naming a personal memory of the mother or gating `O-05` after `H-07`), align the player-name rule across `Hob-Everyday.md`, `Hob-Trust.md` and Phase drafts, and document which slice lines retire when Phase 1–2 ship.

### L-64 — Cleo's Event 1 consent script contradicts her arc, and Gage and Cleo remain structural twins

**Severity: High**

**Status: Resolved (2026-12-28; first noted 2026-12-27).** Rewrote Cleo's Event 1 (`The Request`) in [Archivist.md](Characters/Archivist.md) and `E-07` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md)) so she stays candid and respects refusal without pre-empting her Stage 3–5 consent arc; wired Event 3 Choices A, B and C into Stage 5; updated [ClinicRobot.md](Characters/ClinicRobot.md)'s reference to `E-07`; and diverged Cleo's Event 1 location (Town Hall records annex), Event 4 timing (afternoon packing), hub pass (Archive reader's key) and romance opt-in beat (closed folio & capped stylus) from Gage's.

1. **Event 1 collapses Stages 3 and 5:** In [Archivist.md](Characters/Archivist.md) Event 1 (`The Request`), Cleo recites an IRB-style compliance speech (*"Before I ask, my field protocol requires me to state the scope..."*) promising subject-reviewed excerpts, narrow access, right of withdrawal and Archive deletion on request. That directly contradicts her own flaw (*"the blind assumption that collection and preservation are absolute moral goods that override privacy and local consent"*), Stage 3 (denouncing redaction as *"academic malpractice!"*) and Stage 5 (the Review Council rejecting her monograph for allowing local redaction). [ClinicRobot.md](Characters/ClinicRobot.md) compounds this by citing `E-07` as the positive consent model before Cleo has learned that lesson.
2. **Stage 5 branch collapse:** [Archivist.md](Characters/Archivist.md) Stage 3 section 5 still states the old single-redaction outcome (contradicting Event 3's Choice B stall note), and Stage 5 Event 5 hard-assumes Choice C (`Index Code 14-B`), leaving Choices A and B with no path into Stage 5.
3. **Persistent Gage/Cleo structural mirroring (incomplete L-49):** Beyond Event 5's different outcome, [Engineer.md](Characters/Engineer.md) and [Archivist.md](Characters/Archivist.md) still mirror each other beat-for-beat: Aquifer Station Stage 1–2 triggers, pre-war Civitas pump mismatch solved by the sleeper, 3-choice Keeper conflict, 19:00 HQ-report defiance granting a hub pass, identical amber-visor-pulse + metal-hand romance opt-in, symbolic metal gift (`Alloy Alignment Ring` / `Precision Brass Caliper`) + farm annex, and identical 4-slot hub-unlock layouts.

**Why it matters:** Cleo is the anchor character for the provisional first faction hub (**the Archive**, L-57); her opening scene cannot undercut the ethical arc her whole storyline exists to dramatize.

**Recommended change:** Rewrite Cleo's Event 1 so the player still gets an honest, informed choice without attributing full subject-withdrawal ethics to standard Archive field protocol (e.g., Cleo is candid about what she wants to scan—not sneaky—but initially treats public preservation as the obvious good until Wellspring pushes back in Event 3). Give Event 3 Choices A and B real entry states into Stage 5, and diverge Cleo's Stage 1–4 staging, romance opt-in beat and hub flow from Gage's.

### L-65 — Broken scene logic, privacy breaches and knowledge leaks in Phases 2 to 6 and Engineer.md

**Severity: High**

**Status: Resolved (2026-12-28; first noted 2026-12-27).** Fixed `R-02` privacy breach (immediate cut when speaking alone) and non-player choice tags, `T-02` pre-`T-03` signal line, `M-01` condensation lead & brochure-only dread line, `M-03` `M-02` guard, `R-03` east-wing separation & non-cancelling public-release reply, `R-07` `E-04` branch callback, `R-01` medic-handoff consistency, `E-05` past tense & unconditional `E-04` fallout, `E-06` Choice 3 open-state note, [Engineer.md](Characters/Engineer.md) Event 1 Choice C / Event 4 abort tense / `"farm hands"`, `O-01`/`T-06`/`F-03` exit notes, `O-03` neutral opener, `F-03` robot-led line and [Nomad.md](Characters/Nomad.md) outer-edge shelter wording.

Direct reading of the phase scripts and [Engineer.md](Characters/Engineer.md) turned up several mechanical and continuity breaks:
1. **`R-02` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)) privacy breach & UI mismatch:** When the survivor selects `[Speak with Cleo alone]` and the player agrees (*"I'll wait outside. I won't ask Cleo what you said."*), the script immediately plays out the entire private conversation verbatim in front of the player, using four `SURVIVOR - CHOICES` blocks with no player-UI model.
2. **`T-02` ([Phase-03-Transition.md](Dialogue/Phase-03-Transition.md)) sequence bug & convergence:** All three choices converge on *"Help change the public signal at the farm stop"*, even though `T-02` happens *before* `T-03` (`The farm as a limited stop`) and `T-03` can be declined by any of four parties.
3. **`M-01` & `M-03` ([Phase-04-Middle.md](Dialogue/Phase-04-Middle.md)) knowledge leaks:** `M-01` Choice 2 asks *"Can we reach the person being kept here safely?"* when nothing in `M-01` has revealed anyone is alive inside the building; `M-01` Choice 1 asks *"Is that why they keep asking what I remember?"* with no prior scene showing anyone doing that; `M-03` asks *"Could the survivor tell us what happened?"* even though [Middle.svg](StoryFlow/Middle.svg) makes `M-02` optional.
4. **`R-03` ([Phase-05-Response.md](Dialogue/Phase-05-Response.md)) wrong survivor & silent cancel:** Brings east-wing Iron Creed manifests to the west-wing Index exhibit (breaking L-44 separation), and Choice 2 on the Creed track silently cancels the Review Board filing (`"We keep the files under lock and key"`) when the player asks about public accountability.
5. **`E-05` ([Phase-02-Early.md](Dialogue/Phase-02-Early.md)) & [Engineer.md](Characters/Engineer.md) residual slips:** `E-05` still mixes future tense (*"What will you put in the dispatch?"*) with a returned courier reply (residual L-58 item 4) and locks all L-13/L-19 pressure-test branch fallout inside Choice 2; `Engineer.md` Event 4 `[Emergency Abort]` still says *"retest tomorrow"* days after the test; `Engineer.md` Event 1 Choice C has the sleeper call Gage `"metal-head"` and claim *"I built irrigation conduits on this farm before you were cast"* (violating L-10's customizable sleeper and section 15 tone); `Engineer.md` section 4 mentions nonexistent `"farm hands"` and clinic patients eating produce; `R-07` drops the promised pressure-test history.
6. **Overridden pauses & minor breaks:** `T-06` (`[Voice anger and pause]`), `O-01` (`[Ask for a moment]`) and `F-03` (`[Respect a request to leave]`) fall through into unconditional closing lines; `F-03` assumes a robot led the sleeper to the sibling's door (unestablished); `E-06` Choice 3 leaves romance/friendship state undefined; `R-01` Choices 2 and 4 clash with the medic handoff just agreed to; `O-03` makes the player volunteer `"Can I help?"` right before letting them decline town involvement; `Nomad.md` section 3 (`Wellspring's public space` in a radiation storm) conflicts with section 2 (`stays out of town interiors`).

**Why it matters:** These are concrete script defects that break player trust, branch integrity or scene logic if implemented as written.

**Recommended change:** Cut `R-02` to a brief wait-outside outcome when the survivor asks for privacy (and express player-facing choices as `PLAYER - CHOICES`); move `T-02`'s signal line to `E-09`'s fence slate or gate it on `T-03`; seed the living-person lead before `M-01` Choice 2 and guard `M-03` on whether `M-02` happened; decouple `R-03`'s Creed filing from the Index exhibit; fix `E-05`/`Engineer.md` tense, Choice 2 gating, `"metal-head"`/`farm hands` lines and pause-branch exits.

### L-66 — Uneven landing of tone, stakes and Authority-program rewrites

**Severity: Medium**

**Status: Open (2026-12-27).**

Several December 21–27 rewrites solved their target problems in showcase beats without carrying them through the full draft set:
1. **Tone & light beats (L-51):** [Lore.md section 15](Lore.md#the-balance) requires at least one light beat in every scene outside the harm register, yet ~17 non-harm scenes (`O-02`, `O-04`, `O-06`, `E-01`–`E-07`, `E-09`, `T-01`–`T-04`, `T-06`, `R-04`, `R-06`) still have none while `E-10` crowds four jokes into two paragraphs. Hob still drops two aphorisms in `T-03`, compliance-jargon phrasing survives in `R-04` and `R-01`, and `T-03` still embeds 45 lines of inline flowchart prose inside the dialogue script (L-52).
2. **Quarantined stakes & farming (L-46, L-47, L-50):** `L-50`'s recruitment brochure (`"returning pre-war biologicals"`) appears once in `T-06`, gets one optional line in `M-01` and never matters again. `L-47`'s farming respect is concentrated into one omnibus fence-line scene (`E-15`), which also assumes turnips even when potatoes, cabbages or Sinkwort triggered it.
3. **Authority & trials plausibility friction (L-38, L-44):** [ContinuanceAuthority.md](Factions/ContinuanceAuthority.md) section 7 pairs the strong new **authorized signer** motive with *"rigged self-governance tests"* aimed at an *"internal audience"*—yet legacy un-rewritten robots check legal authorization rather than sociological tests, and the Authority hides its existence from modern robots. Sections 5, 8 and 9 also retain pre-L-38 `"machine-serving roles"` wording. Separately, L-44 never explains why two uncoordinated secret cells independently picked opposite wings of the same campus and used the exact same two euphemisms (`"nonviable"`, `"transferred"`).

**Why it matters:** The showcase scenes prove the tone works; smoothing these seams keeps the rest of the game from feeling solemn or bolted-on by comparison.

**Recommended change:** Add small grounded light beats to non-harm scenes during the next rewrite pass; move `T-03`'s flowchart logic into [ImplementationNotes.md](Dialogue/ImplementationNotes.md); make `E-15` crop-agnostic and let the recruitment brochure echo at least once in Phases 4–5; ground the shared trial euphemisms in pre-war Civitas clinical templates; and clarify or trim the Authority's rigged-test audience when the deferred Authority thread is developed.

### L-67 — First-release Wellspring and Archive cast readiness gaps under L-57

**Severity: Medium**

**Status: Open (2026-12-27).**

Under the provisional first-release starting targets in [StoryTimeline.md](StoryTimeline.md#proposed-first-release-story-cut-l-57) (Wellspring + the old research campus + **the Archive** as first hub; **the nomad** and **the living exhibit** as the 2 NPC humans), key first-release cast pieces are still missing or unauthored:
1. **The living exhibit** (one of the two first-release NPC humans) still has no identity, history, condition or developed wishes.
2. **Cleo's arc** stops at `E-07` (Event 1) in `Dialogue/`; Events 3, 4 and 5 are absent from the phase dialogue files, and **no Archive Archon** is named for Event 5 or `R-03`.
3. **Wellspring Keepers:** **Brink** and **Darn** are in the first-release robot cast, yet neither has a character sheet, Darn is completely absent from `O-04` (which still says *"Both shifts completed their assigned checks"*), and `O-04`/`E-01`/`E-04`/`R-04` still use generic `KEEPER OPERATOR`. [Administrator.md](Characters/Administrator.md) has no schedule, relationships or events.
4. **Pending slice writer hooks:** Hob's end-of-season recap line ([GameDesign.md section 5](../GameDesign.md#5-time-days-and-seasons)) and Hob's post-day-one-test tutorial lines ([Roadmap.md 4.4](../Roadmap.md#44-the-caretaker-robot)) remain to be drafted alongside the open clinic register payoff (L-58 item 9).

**Why it matters:** These are the exact cast gaps blocking Milestone 3 (one town loop) and the provisional first-release story cut—unlike Alice, Reed, Morrow and the Authority, which are rightly deferred.

**Recommended change:** Write Hob's slice recap and tutorial lines first; before Milestone 3, add brief sheets for Brink and Darn (wiring Darn into `O-04`), settle Sal's register payoff (L-58 item 9), draft Cleo's Events 3–5 in `Dialogue/` with a named opposing Archon, and author the living exhibit. Keep Alice, Reed, Morrow, the Authority, Bastion Readiness and `F-03` intentionally deferred until after the vertical slice and L-36 robot-romance prototype.

### Positive foundations to preserve

- The Ready vertical-slice writing ([Hob-Everyday.md](Dialogue/Hob-Everyday.md), [Hob-Trust.md](Dialogue/Hob-Trust.md), [Voice/Hob-Lines.json](Voice/Hob-Lines.json), [Items/Farm.md](Items/Farm.md), [HUD/TargetCard.md](HUD/TargetCard.md)): crisp, dryly funny, localization-safe and tightly wired into gameplay.
- The L-37 war causation and Authority founding, plus L-38's courier/relay comms model and authorized-signer motive.
- Standout scenes that nail the approved "Warm with a shadow" tone: `E-12` (Sal), `E-13` (After the Quiet), `F-02` (Hob's sealed message), `R-07` (the aquifer overhaul) and `M-02`'s calm first contact.
- [RomanceRules.md](RomanceRules.md)'s clear state machine (`Friendship → Dating → Committed`, separate residence, explicit terms, capped cooling-off, L-36 prototype gate) and [AuthorityIntermediary.md](Characters/AuthorityIntermediary.md)'s three non-coerced outcomes.
- Visual storytelling in [Art/OpeningReveal.md](Art/OpeningReveal.md) (once the burial-tree question is settled) and clean link hygiene across all 150 Markdown files.

### Recommended correction order

1. **Immediate (live slice, devlog & Concept E art — L-59):** Fix `DA_Item_MutatedCabbage`, clean up [HUD/IdleCardPool.md](HUD/IdleCardPool.md), remove Morrow's name from `vestige-devlog/PUBLISHING.md`, settle the opening swing-tree vs. burial pear-tree question, and draft Hob's slice recap and post-day-one-test tutorial lines (L-67).
2. **Canon-sync cleanup pass (L-60, L-61, L-62):** Sync [RomanceRules.md](RomanceRules.md) and L-57 into [GameDesign.md](../GameDesign.md) and the character sheets (removing Cleo's section 6 partner perks), re-sync all `StoryFlow/*.svg` diagrams, clear stale L-39/L-40/L-45/L-49/L-56 leftovers across `StoryTimeline.md`, `Lore.md`, `Index.md`, `Reed.md`, `Region.md`, `Roadmap.md` and sheets, and settle Hob's pronoun.
3. **Before Milestone 3 & first-hub drafting (L-63, L-64, L-65, L-67):** Align `O-02`/`O-05` with `Hob-Trust.md`; rewrite Cleo's Event 1, connect Event 3 Choices A/B to Stage 5 and differentiate Gage/Cleo; fix `R-02`, `T-02`, `M-01`/`M-03`, `R-03`, `E-05`/`Engineer.md` and pause-branch exits; add Brink/Darn sheets (wire Darn into `O-04`), decide Sal's register payoff (L-58 #9), name an Archive Archon, draft Cleo's Events 3–5 and author the living exhibit.
4. **Next rewrite pass / deferred (L-66, L-30, L-56, L-57):** Add missing light beats, trim `T-03` flowchart prose, echo the L-50 brochure in Phases 4–5 and refine the Authority's rigged-test audience; keep Alice, Reed, Morrow, Authority scenes, Bastion Readiness and `F-03` deferred until after the vertical slice and L-36 prototype.

### Review limits

This is a cross-document narrative, continuity and scope review across all written lore, character, faction, dialogue, diagram, item, HUD and opening-art documents; it does not replace player testing of dialogue pacing, voice auditions or in-engine scene flow. No canon decisions were changed by this audit.
