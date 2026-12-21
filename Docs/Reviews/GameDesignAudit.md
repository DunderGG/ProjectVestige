# Game design document audit

**Reviewed:** 2026-10-26  
**Scope:** A critical review of [GameDesign.md](../GameDesign.md) as a player-experience and production guide for FarmSim. It assesses clarity, internal consistency, player incentives, risk, scope and testability. It does not evaluate the game's actual fun through playtesting.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [G-02 · The environmental feedback loop has no bounds or anti-runaway rules](#g-02--the-environmental-feedback-loop-has-no-bounds-or-anti-runaway-rules) | ⚠️ Partial | The limits are defined. The best- and worst-case season simulation is [pending](../Roadmap.md#energy-and-the-land). |
| [G-12 · Season transition rules can produce avoidable loss and unclear continuity](#g-12--season-transition-rules-can-produce-avoidable-loss-and-unclear-continuity) | ⚠️ Partial | Withering and planting warnings are in place. The morning message gives the countdown. Hob’s [reminder](../Roadmap.md#42-farming-depth) is pending. |
| [G-13 · Several terms and mechanics need a shared rules vocabulary](#g-13--several-terms-and-mechanics-need-a-shared-rules-vocabulary) | ⚠️ Partial | The glossary exists. Pollution storage and exposure from contaminated tiles remain [open questions](../GameDesign.md#15-open-questions). |
| [G-01 · The vertical slice does not demonstrate every pillar as claimed](#g-01--the-vertical-slice-does-not-demonstrate-every-pillar-as-claimed) | ✅ Done | Archived: [resolved finding G-01](ResolvedFindingsArchive.md) |
| [G-03 · “Your pace” conflicts with punitive late-night and seasonal consequences](#g-03--your-pace-conflicts-with-punitive-late-night-and-seasonal-consequences) | ✅ Done | Archived: [resolved finding G-03](ResolvedFindingsArchive.md) |
| [G-04 · Stamina at zero has no stated stopping condition](#g-04--stamina-at-zero-has-no-stated-stopping-condition) | ✅ Done | Archived: [resolved finding G-04](ResolvedFindingsArchive.md) |
| [G-05 · The optional survival setting is not defined across dependent systems](#g-05--the-optional-survival-setting-is-not-defined-across-dependent-systems) | ✅ Done | Archived: [resolved finding G-05](ResolvedFindingsArchive.md) |
| [G-06 · Progression tracks overlap without an explicit hierarchy](#g-06--progression-tracks-overlap-without-an-explicit-hierarchy) | ✅ Done | Archived: [resolved finding G-06](ResolvedFindingsArchive.md) |
| [G-07 · The economy has no early-game guarantee or meaningful trade-off specification](#g-07--the-economy-has-no-early-game-guarantee-or-meaningful-trade-off-specification) | ✅ Done | Archived: [resolved finding G-07](ResolvedFindingsArchive.md) |
| [G-08 · The scope is not credible without an explicit content and production limit](#g-08--the-scope-is-not-credible-without-an-explicit-content-and-production-limit) | ✅ Done | Archived: [resolved finding G-08](ResolvedFindingsArchive.md) |
| [G-09 · “Design every system so a mod can add its content” is an unbounded requirement](#g-09--design-every-system-so-a-mod-can-add-its-content-is-an-unbounded-requirement) | ✅ Done | Archived: [resolved finding G-09](ResolvedFindingsArchive.md) |
| [G-10 · “Multiplayer later” is an aspiration that can quietly drive costly design](#g-10--multiplayer-later-is-an-aspiration-that-can-quietly-drive-costly-design) | ✅ Done | Archived: [resolved finding G-10](ResolvedFindingsArchive.md) |
| [G-11 · Relationship progression is feature-rich but emotionally and mechanically underspecified](#g-11--relationship-progression-is-feature-rich-but-emotionally-and-mechanically-underspecified) | ✅ Done | Archived: [resolved finding G-11](ResolvedFindingsArchive.md) |

## Executive assessment

**Overall: 5/10.** The document has a distinctive premise and a good high-level identity: restorative farming in a robot-run post-apocalyptic world, with automation, relationships and a deliberately light touch. It usefully separates game design from lore, architecture and implementation planning.

The largest weakness is the distance between the breadth of the vision and the detail needed to make its systems cohere. The design names many compelling mechanics, but leaves important interactions, consequences and constraints open. Several systems reinforce each other in ways that could produce runaway difficulty or grind; others appear to conflict with the intended low-pressure play. The milestone section also overstates how much of the game's identity the proposed vertical slice demonstrates.

Scores use a 1–10 scale: 1 means unclear or risky; 5 means directionally useful but materially underspecified; 10 means coherent, testable and well matched to the project's intended experience.

| Area | Score | Assessment |
|---|---:|---|
| Premise and identity | 8/10 | Distinctive premise and strong thematic hooks; some pillar language is broader than the actual scope. |
| Core loop and player motivation | 5/10 | The farm-to-upgrade loop is understandable, but its short-term goals, rewards and decision pressure are not yet concrete. |
| System coherence | 4/10 | Water, radiation, land health, haze, solar power and weather create a promising web with insufficiently defined feedback controls. |
| Player experience and accessibility | 5/10 | “Your pace” and optional needs are good intentions, but late-night pressure, crop loss and exhaustion need guardrails. |
| Progression and economy | 4/10 | Many progression tracks are named, but prerequisites, pacing, overlap and the economy's role are unresolved. |
| Narrative and character design | 6/10 | Strong setting hooks and relationship premise; motivations, agency and story progression remain mostly placeholders. |
| Scope and production feasibility | 3/10 | Extremely broad for a solo project; the vertical slice is framed as proving more pillars than its content covers. |
| Modding and multiplayer goals | 4/10 | Good future aspirations, but “design every system for mods” and “multiplayer later” have substantial cost and are not bounded. |

## Findings

### G-01 — The vertical slice does not demonstrate every pillar as claimed

Archived as [resolved finding G-01](ResolvedFindingsArchive.md#g-01-the-vertical-slice-does-not-demonstrate-every-pillar-as-claimed).
### G-02 — The environmental feedback loop has no bounds or anti-runaway rules

**Severity: High**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 6 now bounds land health: 0 to 100 per map, a low-tech recovery path that needs no power, a 40% floor on solar output from haze, a cap on contamination per storm, and about one season from poor to fair with clean play. Storm frequency already no longer depends on land health (2026-10-27). [Roadmap.md](../Roadmap.md) adds a best-case and worst-case simulation before energy is built.

At the time of the original review, sections 5–6 connected radiation, crop growth and mutation, land health, haze, solar output and the frequency of radiation storms. Healthy land improves solar power and reduces future storms; dirty shortcuts damage land and can reduce future power. The document does not specify caps, recovery rates, minimum energy availability, or whether storm frequency can create further land damage.

**Why it matters:** A positive feedback loop can become a runaway reward loop that makes recovery trivial, while a negative loop can become a softlock: low land health causes less power, insufficient power prevents purification, and more storms worsen the land. The design explicitly wants dirty choices to remain possible without forbidding them, which makes recovery paths particularly important.

**Recommended change:** Define the intended direction and limits of each relationship. Guarantee a viable low-tech recovery path, establish floors/ceilings and recovery times, and decide whether the system is primarily strategic feedback or a visual representation. Prototype a best-case and worst-case land-health trajectory before building all dependent systems.

### G-03 — “Your pace” conflicts with punitive late-night and seasonal consequences

Archived as [resolved finding G-03](ResolvedFindingsArchive.md#g-03-your-pace-conflicts-with-punitive-late-night-and-seasonal-consequences).
### G-04 — Stamina at zero has no stated stopping condition

Archived as [resolved finding G-04](ResolvedFindingsArchive.md#g-04-stamina-at-zero-has-no-stated-stopping-condition).
### G-05 — The optional survival setting is not defined across dependent systems

Archived as [resolved finding G-05](ResolvedFindingsArchive.md#g-05-the-optional-survival-setting-is-not-defined-across-dependent-systems).
### G-06 — Progression tracks overlap without an explicit hierarchy

Archived as [resolved finding G-06](ResolvedFindingsArchive.md#g-06-progression-tracks-overlap-without-an-explicit-hierarchy).
### G-07 — The economy has no early-game guarantee or meaningful trade-off specification

Archived as [resolved finding G-07](ResolvedFindingsArchive.md#g-07-the-economy-has-no-early-game-guarantee-or-meaningful-trade-off-specification).
### G-08 — The scope is not credible without an explicit content and production limit

Archived as [resolved finding G-08](ResolvedFindingsArchive.md#g-08-the-scope-is-not-credible-without-an-explicit-content-and-production-limit).
### G-09 — “Design every system so a mod can add its content” is an unbounded requirement

Archived as [resolved finding G-09](ResolvedFindingsArchive.md#g-09-design-every-system-so-a-mod-can-add-its-content-is-an-unbounded-requirement).
### G-10 — “Multiplayer later” is an aspiration that can quietly drive costly design

Archived as [resolved finding G-10](ResolvedFindingsArchive.md#g-10-multiplayer-later-is-an-aspiration-that-can-quietly-drive-costly-design).
### G-11 — Relationship progression is feature-rich but emotionally and mechanically underspecified

Archived as [resolved finding G-11](ResolvedFindingsArchive.md#g-11-relationship-progression-is-feature-rich-but-emotionally-and-mechanically-underspecified).
### G-12 — Season transition rules can produce avoidable loss and unclear continuity

**Severity: Medium**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 4 now sets the timing (06:00 on the new season's first day) and makes the deadline visible: days to harvest on seeds, days left on the HUD, a warning when planting a crop that can't ripen in time, and a reminder from the caretaker robot. [Roadmap.md](../Roadmap.md) section 4.2 lists these for the vertical slice.

At the time of the original review, the document said crops unsuited to a new season die, while multi-season and regrowing crops are deferred. It does not specify whether planted crops die at the exact transition, whether harvested crops remain available, how the player is warned, or whether each season belongs to a continuous calendar year.

**Why it matters:** The rule can turn a calendar transition into an opaque crop wipe, particularly when a crop's growth time is longer than the remaining season. This compounds the “your pace” issue and makes crop planning difficult without complete crop data.

**Recommended change:** Define transition timing and player notification, show expected days-to-maturity and the season boundary, and ensure crops offered early in a season can reach a reasonable harvest. Consider a grace or recovery mechanic before making seasonal crop loss a core source of challenge.

### G-13 — Several terms and mechanics need a shared rules vocabulary

**Severity: Low**

**Status: Resolved (2026-10-28).** [GameDesign.md](../GameDesign.md) section 16 adds a mechanics glossary that names each gameplay value, where it lives, its lore alias, what changes it and what it affects, and states that tile contamination and player exposure are separate. Two relationships (how pollution is stored, and whether contaminated tiles expose the player) are marked open.

At the time of the original review, the document used “radiation,” “radiation sickness,” “night radiation,” “radiation storms,” “land health,” “pollution,” “Cinderium dust,” “haze,” “dirty machines,” “power cells” and “charge” without consistently separating fictional concepts from gameplay variables. For example, tile radiation affects growth and mutations, player radiation affects survival needs, and storms affect both the world and the player, but their relationships are not stated.

**Why it matters:** Different readers may interpret the same term as one shared meter or several systems. That ambiguity will spread into UI, tutorial messaging, content assets and balance.

**Recommended change:** Add a short mechanics glossary that distinguishes player exposure, tile contamination, map land health, pollution, weather effects and machine charge. State which are independent and which convert into one another; keep lore names as aliases for clear gameplay concepts.

## Positive foundations to preserve

- The premise and pillars provide a recognizable identity rather than a generic feature list.
- Separating lore hooks from the design rules keeps this document focused and lets the fiction evolve independently.
- The daily loop presents a useful high-level choice between tending the farm, socializing, engineering and exploring.
- The design explicitly avoids forced sleep, player death and enemies damaging crops/buildings, which are useful guardrails for a low-pressure game.
- The implementation order and roadmap connection help reduce the temptation to build every long-term system at once.
- The environmental-health concept ties theme, visuals and production together; it is worth prototyping, provided its feedback loops are bounded.

## Recommended correction order

1. [x] Narrow and define the vertical-slice promise (G-01; resolved 2026-10-28).
2. [x] Bound the land-health, radiation, storm and energy feedbacks before implementing them (G-02; resolved 2026-10-28).
3. [x] Decide how “your pace,” zero stamina, survival settings and season boundaries protect against softlocks and avoidable loss (G-03 through G-05, G-12; resolved 2026-10-28).
4. [x] Define the first-season progression and economy with a simple playable budget (G-06, G-07; resolved 2026-10-28).
5. [x] Establish a minimum complete game and defer unbounded scope (G-08). Bound the modding and multiplayer commitments (G-09, G-10). All resolved 2026-10-28.
6. [x] Prototype one character arc (G-11). Clarify the core mechanic vocabulary (G-13). All resolved 2026-10-28.

## Review limits

This is a design-document audit, not a playtest, market assessment or production estimate. Cross-checks were made against [Roadmap.md](../Roadmap.md) and [Architecture.md](../Architecture.md) to identify scope and intent mismatches. The findings identify risks to validate; they do not establish that any proposed mechanic will be unfun without player testing.
