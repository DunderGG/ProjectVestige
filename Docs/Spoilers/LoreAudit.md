# Lore document audit

**Reviewed:** 2026-10-26  
**Scope:** A critical review of [Lore.md](Lore.md) as a narrative source of truth and a guide for writing characters, dialogue and world content. It assesses coherence, causal logic, character depth, tone, usability and fit with [GameDesign.md](../GameDesign.md). It does not assess the quality of prose that has not yet been written or replace player testing.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [L-10 · The sleeper's own identity and agency are less developed than the world's history](#l-10--the-sleepers-own-identity-and-agency-are-less-developed-than-the-worlds-history) | ✅ Done | Archived: [resolved finding L-10](../Reviews/ResolvedFindingsArchive.md) |
| [L-33 · Romance eligibility and player-character compatibility are undefined](#l-33--romance-eligibility-and-player-character-compatibility-are-undefined) | ✅ Done | Archived: [resolved finding L-33](../Reviews/ResolvedFindingsArchive.md) |
| [L-34 · The dating stage lacks a character-specific player experience](#l-34--the-dating-stage-lacks-a-character-specific-player-experience) | ✅ Done | Archived: [resolved finding L-34](../Reviews/ResolvedFindingsArchive.md) |
| [L-35 · Relationship status and event pacing are not legible to players](#l-35--relationship-status-and-event-pacing-are-not-legible-to-players) | ✅ Done | Archived: [resolved finding L-35](../Reviews/ResolvedFindingsArchive.md) |
| [L-36 · Romance scope has no player-facing acceptance criteria](#l-36--romance-scope-has-no-player-facing-acceptance-criteria) | ✅ Done | Archived: [resolved finding L-36](../Reviews/ResolvedFindingsArchive.md) |
| [L-37 · The war has no motive, and its surviving architects make "first strike unknown" untenable](#l-37--the-war-has-no-motive-and-its-surviving-architects-make-first-strike-unknown-untenable) | ✅ Done | — |
| [L-38 · The Authority's human program has no practical purpose and no explained way to reach its subjects](#l-38--the-authoritys-human-program-has-no-practical-purpose-and-no-explained-way-to-reach-its-subjects) | ✅ Done | Archived: [resolved finding L-38](../Reviews/ResolvedFindingsArchive.md) |
| [L-39 · The human population the story needs is larger than the world the lore describes](#l-39--the-human-population-the-story-needs-is-larger-than-the-world-the-lore-describes) | ✅ Done | Cast-table rows for sibling/shelter survivor and Morrow finalize under [L-40](#l-40--the-sibling-would-be-seventy-years-older-and-the-lore-lets-them-overlap-two-romance-candidates) and [L-55](#l-55--morrows-body-has-no-consistent-rules). |
| [L-40 · The sibling would be seventy years older, and the lore lets them overlap two romance candidates](#l-40--the-sibling-would-be-seventy-years-older-and-the-lore-lets-them-overlap-two-romance-candidates) | ✅ Done | Decided by @DunderGG (Option A, 2026-12-27): sibling is the elderly shelter survivor. |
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
| [L-55 · Morrow's body has no consistent rules](#l-55--morrows-body-has-no-consistent-rules) | ✅ Done | Decided by @DunderGG (Option A, 2026-12-27): living organic human brain inside a robotic interior; no mind transfer; exact control mechanism left open. |
| [L-56 · The third romance and three of the planned humans are placeholders, and the second-sleeper scene contradicts her sheet](#l-56--the-third-romance-and-three-of-the-planned-humans-are-placeholders-and-the-second-sleeper-scene-contradicts-her-sheet) | ⚠️ Partial | `T-05`, Alice's pod timing, Reed's proposed place/job and `Early.svg` clue updated (2026-12-21). Per L-30 Option C (2026-12-27), choosing the 3rd full romance and drafting Stage 1–2 scenes wait until after the vertical slice / L-36 prototype. |
| [L-57 · The story is far larger than the first release](#l-57--the-story-is-far-larger-than-the-first-release) | ⚠️ Partial | Option C chosen (2026-12-27): provisional starting targets; `"2 humans"` = 2 NPCs besides the player; **the Archive** recorded as provisional first hub (swap to **the Bastion** if combat ships first). |
| [L-07 · Most character entries are hooks, not playable character arcs](#l-07--most-character-entries-are-hooks-not-playable-character-arcs) | ⚠️ Partial | Hob’s early arc from [Game Design G-11](../Reviews/GameDesignAudit.md#g-11--relationship-progression-is-feature-rich-but-emotionally-and-mechanically-underspecified) is playable. The remaining cast still needs playable arcs. |
| [L-11 · Names and concepts are still provisional where downstream use is implied](#l-11--names-and-concepts-are-still-provisional-where-downstream-use-is-implied) | ✅ Done | Archived: [resolved finding L-11](../Reviews/ResolvedFindingsArchive.md) |
| [L-12 · Cleo's first consent choice is not fully informed](#l-12--cleos-first-consent-choice-is-not-fully-informed) | ✅ Done | Archived: [resolved finding L-12](../Reviews/ResolvedFindingsArchive.md) |
| [L-17 · The darker story lacks a paced reveal timeline](#l-17--the-darker-story-lacks-a-paced-reveal-timeline) | ⚠️ Partial | The reveal phases are outlined. The optional evidence trail and exact conditions still need work. |
| [L-18 · Faction hub unlocking mechanics directly violate GameDesign.md core pillars](#l-18--faction-hub-unlocking-mechanics-directly-violate-gamedesignmd-core-pillars) | ✅ Done | Archived: [resolved finding L-18](../Reviews/ResolvedFindingsArchive.md) |
| [L-29 · Cleo's pod-telemetry deduction asserts a measurement the lore has not established](#l-29--cleos-pod-telemetry-deduction-asserts-a-measurement-the-lore-has-not-established) | ✅ Done | Archived: [resolved finding L-29](../Reviews/ResolvedFindingsArchive.md) |
| [L-30 · The human-romance candidate and first-release roster remain unresolved](#l-30--the-human-romance-candidate-and-first-release-roster-remain-unresolved) | ⚠️ Partial | Option C chosen (2026-12-27): 3rd romance slot stays open until after the vertical slice / L-36 robot-romance prototype; **Reed** noted as front-runner if **the Archive** stays first hub. |
| [L-31 · Romance, commitment and intimacy are not defined beyond the relationship outline](#l-31--romance-commitment-and-intimacy-are-not-defined-beyond-the-relationship-outline) | ✅ Done | Decided by @DunderGG (2026-12-27) in [RomanceRules.md section 4](RomanceRules.md#4-commitment-intimacy-and-breakup-rules-l-31); sync to `GameDesign.md` pending. |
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

**Severity: Medium**

**Status: Resolved (2026-12-27).** Decided by @DunderGG in [RomanceRules.md section 4](RomanceRules.md#4-commitment-intimacy-and-breakup-rules-l-31): **Intimacy Option A** (affectionate, emotionally mature, physical intimacy off-screen), **Exclusivity Option B** (multi-dating plus both exclusive and non-monogamous commitment with per-character comfort), and **Breakups Option B** (explicit talk back to `Friendship`, move-out if resident, no story/hub lockout, and a visible, capped cooling-off period that differs per character and scales with relationship duration; exact days tuned in prototyping). Follow-up outside `Docs/Spoilers/`: sync these rules into `GameDesign.md` section 8 (`Relationships`) once active edits clear.

[GameDesign.md](../GameDesign.md) establishes explicit romantic opt-in, a possible character decline, and separate choice for a committed partner's residence. Gage's and Cleo's sheets add proposals, permanent partnership and domestic routines, but neither establishes what “marriage” means in human or robot society, how dating differs from friendship or commitment, or whether the scenes include physical affection or sexual intimacy. The documents also do not set expectations for exclusivity or ending a relationship.

**Discussion direction for the relationship flow:** Use an independent per-character state, provisionally `Friendship -> Dating -> Committed`, with residence tracked separately. The player may have multiple characters in `Dating` at once. Before moving from `Dating` to `Committed`, an explicit conversation states whether the proposed commitment is exclusive; the character can accept or decline. A declined proposal leaves the current relationship state unchanged. Do not use a hidden jealousy value, apply an automatic affection penalty, or silently end another romance. If the player chooses an exclusive commitment, require explicit, character-specific closure or return-to-friendship choices for other dating partners. Whether committed non-monogamy is supported remains undecided; do not implement that commitment outcome until the policy is settled. Moving to the farm is a separate choice, not an automatic consequence of commitment.

The maintainer's current content preference is affectionate, emotionally mature romance with physical intimacy left off-screen. The farm-work boundary is clearer: partners add home life and character content, not farm labour or performance bonuses. Gage's and Cleo's routines are character presentation, not automatic maintenance or production.

**Why it matters:** Writers could interpret “adult romance” as anything from domestic companionship to explicit sexual content, producing inconsistent tone and expectations. A romance that only moves a character to the farm risks feeling thin; one that makes a partner work for the player risks making intimacy an efficiency purchase and contradicting the progression rules.

**Recommended change:** Before implementation, define the commitment rule (including whether committed non-monogamy is in scope) and breakup or return-to-friendship behavior. Preserve the decided separate residence choice: the player may decline relocation while remaining committed. Give dating and commitment distinct content, such as character-specific dates, conversations, affection and domestic scenes. Keep emotionally mature themes—such as vulnerability, prejudice, grief and boundaries—distinct from sexual explicitness. Current discussion preference: affectionate romance with intimacy off-screen; record it in [GameDesign.md](../GameDesign.md) only after the maintainer confirms it as a final choice.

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

### L-38 — The Authority's human program has no practical purpose and no explained way to reach its subjects

Archived as [resolved finding L-38](../Reviews/ResolvedFindingsArchive.md#l-38-the-authoritys-human-program-has-no-practical-purpose-and-no-explained-way-to-reach-its-subjects).
### L-39 — The human population the story needs is larger than the world the lore describes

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

### L-40 — The sibling would be seventy years older, and the lore lets them overlap two romance candidates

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

**Severity: Medium**

**Status: Resolved (2026-12-27).** Decided by @DunderGG (Option A: Morrow keeps a **living, organic human brain** inside an otherwise robotic interior with a human-passing exterior—**no mind transfer or copying**—and counts as **human** in the [Lore.md section 10](Lore.md#humans) table). Updated [AuthorityIntermediary.md](Characters/AuthorityIntermediary.md), [Lore.md](Lore.md), [ContinuanceAuthority.md](Factions/ContinuanceAuthority.md), [StoryTimeline.md](StoryTimeline.md) and [Docs/Spoilers/README.md](README.md). Exact mechanism by which the Authority controls her living brain stays explicitly open.

[Morrow's sheet](Characters/AuthorityIntermediary.md) says "human in origin", "no organic interior", "entirely mechanical", and also "do not assume a copy or transfer". If no organic tissue remains and the mind was neither copied nor moved, nothing carries the person. The lore's two other programs both **keep the living brain** (frame conversions: brain in a life-support housing; integrations: a living brain linked to a substrate, "not a simple copy"). Morrow is a third, unexplained technology, mind upload in all but name. It also decides whether Morrow counts as a human in the cast (L-39), and the Lore lists Morrow as a human survivor.

**Why it matters:** The thread's emotional core, a person who may not be fully certain what they are, rests on a rule nobody has set. Writers can only avoid the question, not write the character.

**Recommended change:** Decide: Morrow keeps a living brain in a convincing mechanical body (change "entirely mechanical interior"), or a transfer technology exists and belongs only to the Authority, which makes identity and copying the thread's subject. Decide whether Morrow counts toward the human target.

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
