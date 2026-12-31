# Romance eligibility, pacing and acceptance rules

> **Spoilers.** Writer-facing rules consolidating the project's romance boundaries, character eligibility, dating structure, legibility rules, commitment/breakup rules and acceptance criteria. Sync the finalized section 4 rules into [GameDesign.md](../GameDesign.md#relationships) when its edits are clear.

## 1. Eligibility and compatibility (L-33)

Never infer attraction or eligibility from a character's gender, pronouns, robot chassis, human status or friendship level. The sleeper's chosen name, look and gender expression do not restrict eligibility for any romanceable character.

| Character | Adult status | Romance eligibility | Basis / boundary |
|---|---|---|---|
| **Gage** | Adult robot | **Romanceable** | Mutual respect earned through shared work; explicit opt-in after Bastion dispatch |
| **Cleo** | Adult robot | **Romanceable** | Mutual trust grounded in consent and stewardship; explicit opt-in after Archive route |
| **Reed** | Adult human | **Romanceable** *(planned roster; deferred under L-57/L-30 Option C)* | Disclosure of his humanity is **not** a condition of romance |
| **Alice** | Adult human | **Potential romance** *(planned roster; deferred under L-57/L-30 Option C)* | Independent project continues regardless; rescue/pod history is not a romance track |
| **Hob** | Adult robot | **Friendship-only** | Caretaker/tutorial history risks blurring duty and dependence with desire |
| **The nomad** | Adult human | **Friendship-only** | Chooses to keep traveling; platonic intimacy with clear boundaries |
| **Sal** | Adult robot | **Friendship-only** | Clinic attendant and town source |
| **The Administrator** | Adult robot | **Friendship-only** | Town chair; no romance planned |
| **The Greeter** *(working name)* | Adult robot | **Not romanceable** *(outside the first-release cut)* | No romance planned; her human-like look implies nothing about eligibility |
| **The sibling** | Family | **Never romanceable** | Family thread only |
| **The living exhibit** | Survivor | **Never romanceable** | Recovery and agency come first; never a rescue reward |
| **Morrow** | Adult human | **Not romanceable by default** | Living organic brain in a robotic body (L-55); coerced recruitment arc, eligibility undecided |

All romanceable options are adults. Any future change to Hob's friendship-only status would require a separately authored arc addressing the caretaker-history concern and explicit maintainer approval.

## 2. Character-specific dating structure (L-34)

Every full romance arc follows a distinct five-part shape without repeating one generic template:

1. **Why mutual interest becomes possible** (earned through story events and visible behavior, never gift-grinding).
2. **Explicit opt-in** (always offers a clear friendship choice with no penalty and no loss of faction hubs, town restoration or core story).
3. **At least one character-specific dating experience** distinct from their friendship scenes:
   - **Gage:** Quiet time away from machinery and duty—sharing a meal or listening to the valley settle without checking a pressure gauge or "fixing" anything, letting him enjoy being cared *for* rather than bracing for failure.
   - **Cleo:** Unrecorded time together—leaving her stylus and folio shut so she practices being known as a person rather than an archivist taking notes.
   - **Third full romance (Alice or Reed — open until after vertical slice, L-30 Option C):** Kept open while the first robot romance is prototyped (L-36). **Reed** is the current front-runner if **the Archive** stays the first hub. To be written specifically around that character's own core conflict once chosen.
4. **Deepening conversation** where both choose whether to move from `Dating` to `Committed` (*see section 4*).
5. **Optional commitment & separate residence choice** (partners add domestic scenes and personal space only—never farm performance bonuses, automation or economy perks; L-28/L-32).

## 3. Relationship legibility and pacing (L-35)

- **Visible state:** Show each character's active stage plainly (`Friendship`, `Dating`, `Committed`) and track residence separately (`Living apart` / `At the farm`) in dialogue or the relationship UI.
- **Explicit terms before choosing:** State clearly whether a proposed commitment is exclusive before the player accepts or declines. A declined proposal leaves the current stage unchanged.
- **No hidden traps:** No hidden jealousy meter, no relationship decay, no silent breakups, and no permanent day/season expiration on relationship events unless a specific story explains and telegraphs it in advance.
- **Exact numeric thresholds:** Deferred until the relationship loop is prototyped; story milestones—not undefined heart counts—drive narrative progression.

## 4. Commitment, intimacy and breakup rules (L-31)

*Decided by @DunderGG on 2026-12-27 (sync to [GameDesign.md](../GameDesign.md#relationships) pending):*

- **Relationship flow:** Independent per-character state `Friendship → Dating → Committed`, with residence tracked separately (`Living apart` / `At the farm`). Commitment never forces relocation, and partners add character/domestic content only—never farm-efficiency bonuses, forced labor or economy perks (L-28/L-32).
- **Intimacy (Option A):** Affectionate, emotionally mature adult romance (hand-holding, leaning in, quiet kisses, honest adult conversations). Physical intimacy stays **off-screen** (fade to black / morning after), matching [Lore.md section 15](Lore.md#content-baseline).
- **Exclusivity and non-monogamy (Option B):** Multiple concurrent `Dating` relationships are allowed. Moving to `Committed` supports **both exclusive and non-monogamous** commitment, with explicit terms stated up front before choosing. Each character decides their own comfort with non-monogamy when their full arc is written—never assume every character wants the same arrangement. If an exclusive commitment is chosen, explicit closure / return-to-friendship talks are required with any other dating partners. *(Scope note: because per-character terms and multi-partner residence states add writing and UI cost, prototype one romance first per section 5.)*
- **Breakups and cooling-off (Option B):** Ending a `Dating` or `Committed` relationship requires an explicit conversation, moves a farm-resident partner back to their own home, and never costs town progress, hub access or core story. The character enters `Friendship` with a **brief, visible cooling-off period** (no hidden jealousy or decay meter): duration is **per-character** and **scales with how long the relationship lasted** (data-driven and **capped** so it never drags on; exact day counts tuned during prototyping). Afterwards, normal warm friendship resumes. Re-romancing later is assumed allowed via a fresh explicit ask *(easy to change if the maintainer prefers otherwise)*.

## 5. Acceptance criteria & prototype gate (L-36)

**"Full romance arc"** means: distinct Stage 1–5 friendship content, explicit romance opt-in, at least one character-specific dating scene, a deepening/commitment conversation with visible terms, optional separate residence choice, and post-commitment domestic/visit scenes—with zero farm-efficiency bonuses.

**Prototype gate:** After the farming vertical slice, prototype **one robot romance** (Gage or Cleo) before committing to all three full arcs. A playtest passes when players can:
1. Distinguish `Friendship`, `Dating` and `Committed` without consulting external docs.
2. Read and understand exclusivity/residence terms *before* choosing.
3. Decline or defer romance without losing friendship, hub access or core story.
4. Choose commitment without forcing relocation.
5. *(Once multi-dating is finalized)* Understand how concurrent dating interacts with an exclusive commitment conversation.
