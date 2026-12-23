# Project Vestige roadmap

Everything we know we still have to build, in the order we plan to build it. Finished items are in [RoadmapArchive.md](RoadmapArchive.md), under the same headings.

- [GameDesign.md](GameDesign.md) says what the game is and why. This roadmap only tracks the work, and links to the design for details.
- [RoadmapSuggestions.md](RoadmapSuggestions.md) holds exploratory roadmap proposals that are not
  approved items yet.
- [Architecture.md](Architecture.md) says how the code fits together. Many items in the foundations section come from its known gaps and expected changes.
- [Lore.md](Spoilers/Lore.md) holds the story, characters and names.

**Keep this document up to date.** In the commit that finishes an item, tick it and move it, with its sub-items, under the same heading in [RoadmapArchive.md](RoadmapArchive.md), so this file holds only open work. An open item whose parts are partly done stays here, with a "Done" line under each finished part, until all of it is done. When new work turns up, add it under the right milestone. When the plan changes, move items rather than deleting them, and record the reason in the design or architecture decision log.

Legend: `[x]` done, `[ ]` to do. Items marked *(decide)* need a decision before work starts.

Contents

1. [Where we are](#1-where-we-are)
2. [Milestone 1: playable prototype (done)](#2-milestone-1-playable-prototype-done)
3. [Housekeeping](#3-housekeeping)
4. [Milestone 2: vertical slice](#4-milestone-2-vertical-slice)
5. [Milestone 3 and later](#5-milestone-3-and-later)
6. [Before a public release](#6-before-a-public-release)
   - [Title screen polish](#title-screen-polish)
7. [Open decisions](#7-open-decisions)

---

## 1. Where we are

- **Done:** milestone 1, the playable prototype, and most of the farming core of milestone 2: crops and the season, planting rules, clean and dirty water, withering, contamination with a mutated crop, selling, the seed shop and the sprinkler.
- **Now:** the rest of milestone 2, the one-season vertical slice. What is left is the caretaker robot, the home-farm blockout, the screens a first-time player needs, and the slice play-test that ends the milestone.
- **Next up**, in order (reviewed 2026-11-24, @DunderGG said yes; the hotbar moved before the sprinkler and the feel pass and the day-one test added on 2026-11-26, from [RoadmapSuggestions.md](RoadmapSuggestions.md) items 1, 2, 16 and 17):
  1. The open play-tests of contamination and the seed shop (the housekeeping quick fixes before them were done on 2026-11-25).
  2. The hotbar and the bag on screen ([4.6](#46-interface-and-input)): done on 2026-11-28, before the sprinkler, so the player buys and places it with an inventory they can see.
  3. [4.5](#45-automation-and-selling): the sprinkler's morning watering and seed-shop offer were implemented on 2026-12-04. The first-season balance check is in the milestone play-test.
  4. Dirty water gameplay and its placeable blockout source are ready ([4.2 archive](RoadmapArchive.md#42-farming-depth)).
  5. The home farm blockout was laid out on 2026-12-05 ([4.7 archive](RoadmapArchive.md#47-starting-and-testing-the-slice)), so the screenshot art pass's ground dressing can follow it.
  6. What a first-time player needs to see: a dry crop that looks thirsty, the mutated ripe meshes and item descriptions (all done 2026-12-13), and the feel pass on the four farming actions ([4.6](#46-interface-and-input), done 2026-12-11).
  7. The HUD's visual redesign and compass ([4.6](#46-interface-and-input), [HUDDesign.md](HUDDesign.md)): a current-level picture, general target information, state lights and a player-centred compass.
  8. The [first title screen and day-one save](RoadmapArchive.md#47-starting-and-testing-the-slice) work for the play-test. The [title screen polish pass](#title-screen-polish) is still open.
  9. A day-one test with one person who hasn't seen the game ([4.7](#47-starting-and-testing-the-slice)), so Hob's tutorial teaches what that person actually missed.
  10. Hob's tutorial and his reminders of crops at risk ([4.4](#44-the-caretaker-robot), [4.2](#42-farming-depth)), which need Hob and dialogue.
  11. The slice play-test with players who haven't seen the game ([4.7](#47-starting-and-testing-the-slice)).

  Polish that isn't on this path (the sun and the moon, the per-minute clock, held meshes, automated play-tests, the performance agent) waits until after it unless it is cheap to do alongside.

  The screenshot art pass ([4.6](#46-interface-and-input)) comes before the first devlog post, outside the numbered order: the dispenser mesh, the bed and the sky depend on nothing else and can come after item 1, and the ground dressing comes after the home farm's layout (2026-11-25).

## 2. Milestone 1: playable prototype (done)

A third-person farmer on a small field who can till, plant, water and harvest, with a day and night cycle, a HUD and saving.

All its items are done and listed in [RoadmapArchive.md](RoadmapArchive.md#2-milestone-1-playable-prototype-done).

## 3. Housekeeping

Work outside the milestones' features: the tools, the tests and the rules.

- [ ] Check every static mesh in `Content/Vestige/` automatically against its triangle budget and for missing collision, so a mistake in an asset nobody re-checks by hand is caught (asked by @DunderGG, 2026-11-12). To decide through the architect and the reviewer: an editor data validator (the Data Validation plugin's `UEditorValidatorBase`, which runs when an asset is saved and on Validate Assets) or a `Vestige` automation test, where the budgets per kind of asset live (crop, tool, building, from [CONTRIBUTING.md, Budgets](../CONTRIBUTING.md#budgets)) and how a mesh's kind is known, how Nanite meshes are counted, and which meshes need no collision (crops). Cheap to add to the same check: textures over 1024, small props that cast shadows, and any asset or map that references the store-asset folders `.gitignore` keeps out of the repository (`Content/Fab/`, `Content/Megascans/`...), which would break in a fresh clone (art direction review, 2026-11-13). A validator needs an editor-only module or dependency, since `Vestige` is a runtime module; an automation test doesn't
- [ ] Automate the play-tests, so the maintainer only judges feel and fun (asked by @DunderGG, 2026-11-13; the first step, the test author checking the game off-screen itself before writing a manual check, is in its instructions). To design through the architect and the reviewer: functional tests in a test map (Unreal's `AFunctionalTest`) that drive input, sleep and save and check the result; a script that runs the game off-screen (`-RenderOffScreen`) and takes screenshots at set moments for an agent to look at; Unreal's screenshot comparison against reference images approved once, which needs a run with a GPU (not `-nullrhi`) and stable lighting and time; an automatic performance run against the budget; and later Gauntlet for packaged builds. Then go through the open checks in `PlayTest.md` and move each one that can be automated. The smoke test's rules run as the `Vestige.Smoke` area in the off-screen game since 2026-12-11 (CQTest on `L_Farm` rather than `AFunctionalTest`, which needs editor-made test maps), and `PlayTest.md`'s smoke test keeps only its looks and feel. Next: the performance run behind a `Verify-Vestige.ps1` switch that fails over budget, from the capture in `PerformanceBaseline.md`. Screenshot comparison waits until the art settles and Gauntlet until packaged builds are tested
- [ ] Make the agent workflow cheaper over time (asked by @DunderGG, 2026-11-13; the first steps, a small-task path, Sonnet for the test author, filtered logs and diff-first reviews, are in `AGENTS.md`, `CLAUDE.md` and the agents' files):
   - Measure what a task costs: the main session notes each agent's token count (Claude Code reports it when the agent finishes) in its final reply, so the expensive steps show up before anything else is changed. Done 2026-11-19: `Tools/measure_agent_tokens.py` reads Claude Code's transcripts and shows each session's tokens and estimated cost, and with `--session` splits one session by role (main session, architect, design review, implementer, test author, code review...), so nobody has to note the counts by hand
   - Find what fills the main session's context before its first step: at the start of the next roadmap session, @DunderGG types `/context` once (an agent can't run it) and the biggest parts are noted here. The crops session started at about 130,000 tokens, which over its 348 turns was about half of the 92 million it read. Done 2026-11-26: a fresh local Claude Code session in the project folder starts at 46.9k tokens (system tools 26.4k, memory files 11.1k, skills 3.4k for 22 skills, custom agents 1.5k, system prompt 3.1k, MCP tools and instructions 1.4k), with nothing large to cut. The Remote Control main session of Hob's dialogue started at 95.7k, so about 49k comes from the Remote Control session itself and its first message, outside the repository; at that task's 87 main turns that is roughly 4 million cached tokens, about $2, not worth more work now
   - Close the implementer's 2026-11-19 Sonnet trial. Done 2026-12-18 using the HUD growth meter (`845e975`) in Claude Code session `81c0b7f7`, implementer `a7c8eed8504a0e693` (62 calls on `claude-sonnet-5-5`) and reviewer `a96f1d47980ef0e73` (Opus, `Saved/AgentWork/hud-concept/review-code-9.md`). The implementer got one High for the long growth bar rendering as a hairline and one Low for a header include. The missing HUD-path test was a separate Medium assigned to the test author. The implementer made one correction after the test captures and one after code review, then the reviewer approved. The Opus baseline was 0 or 1 Low and at most one fix round per task. The trial called for a rollback on any Medium or High finding or more than one fix round, so the implementer profile is back on `opus`. This was a quality check on one slice
   - The test author on Sonnet was checked on 2026-11-19 in the session transcripts: 0 to 2 Low findings per task, never a Medium or High one, at most one fix round, and a few compile errors in its own tests that it fixed itself. At the time, the implementer was the largest token user per task (10 to 21 million cached tokens read). The artist moved to Sonnet on 2026-11-29 (@DunderGG), after the token audit (`Saved/AgentWork/token-audit/report.md`, not kept) found it 27 to 29% of the night sky and ripe-crop glow sessions on Opus
   - Check the artist's move to Sonnet after its first task. Done 2026-11-29 on the mutated ripe-crop glow (`8972396`, in session `80b1adc6` with the token audit and the CropShowcase cheat): 2 runs, 22 turns (11 a run), $0.62, 4.5% of that session, against 60 turns a run and $17.66 on the night sky and 57 turns and $3.48 on the ripe-crop glow. Art review: one Medium and two Lows, one fix round, then approved, the same count of rounds as the ripe-crop glow (one Medium, one re-review); the night sky was approved first time. So it stays on `sonnet` under the rule above (no more rounds per review, far fewer turns). Caveats: one small task is a thin sample, and this Medium was the artist's own miss (it recompiled `M_Crop` and `M_FarmPlaceholder` without saving them) where the Opus ones were not; if a later art review again finds the artist's own work broken at Medium or higher, set it back to `opus`
   - As each of the next three artist tasks finishes, the main session fills in one entry below. Record the task and commit, session ID, model actually used, artist runs, total turns and turns per run, estimated artist cost, and art-review fix rounds with the review reference. Use the actual model from the transcript and the Artist row from `Tools/measure_agent_tokens.py --session <id>`. If a session contains more than one artist task, use the runs for this task. Count each round sent back to the artist after art review. Mark unavailable measurements as unknown.
     1. Pending
     2. Pending
     3. Pending
   - Once the three entries are recorded, compare the verified Sonnet results with the Opus figures above for turns per run, estimated artist cost and art-review fix rounds. Note any gaps in the three-task sample. Have the art reviewer compare the quality with the Opus night sky and ripe-crop glow. Set the artist back to `opus` if the quality or the rounds got worse (@DunderGG, 2026-11-29)
   - Move finished items out of `Roadmap.md` into a `RoadmapArchive.md`, as `PlayTest.md` does with `PlayTestArchive.md` (`Roadmap.md` is about 21,000 tokens, mostly ticked items). Done 2026-11-22: the 156 ticked items are in [RoadmapArchive.md](RoadmapArchive.md) under the same headings, and every heading stays here so links to a section still work. Sizes, as UTF-8 bytes / 4: `Roadmap.md` 26,500 to 10,700, and nobody needs to read the archive. The decision log stays whole until searching it gets slow or noisy, as the next line says
   - Move replaced and old entries of `DecisionLog.md` (about 30,000 tokens on 2026-11-22; about 50,000 tokens / 199.7 KB by 2026-12-05) to an archive file if searching it gets slow or noisy
   - Keep `AGENTS.md` and `CLAUDE.md` short (about 5,500 tokens together): they load into every agent and the main session, so text that only one role needs belongs in that role's file
   - Picked by the numbers (2026-11-26, @DunderGG chose to measure first; the tracker on the Hob dialogue session, $43.35). Done 2026-11-26, @DunderGG's "Both 1 and 2": (1) a fix round goes to a fresh agent of the same role once the old one is past about 150,000 tokens (`CLAUDE.md`), since the implementer, continued four times, ran its fix rounds at 470,000 to 574,000 tokens a call, about 31 of its 64.6 million cached tokens read, and the test author grew to 370,000; (2) the implementer and the test author read files with the Read tool, only the part they need, never whole through the shell (the implementer had printed 442,000 characters of source through `cat` and `sed` against 145,000 through Read, and read the guidelines twice). Dropped: moving the text only the main session, the architect and the reviewer use out of `AGENTS.md` and `CLAUDE.md`, measured at about 1 to 2% of a task. The `/context` check above is done too (2026-11-26). Closed 2026-12-01 by @DunderGG: no per-agent effort trial; preserve the host's existing default/session selection, and do not claim savings without comparative evidence. No effort or turn-limit setting was added. Rejected: cutting the implementer's full read of `CodingGuidelines.md` (a fix round costs more), reading `Architecture.md` by section (the reviewer needs most of it) and Sonnet for the reviewer or the architect
   - Watch the largest system guides (Inventory and the Gameplay Ability System are about 6,000 to 7,500 tokens) and split a guide that keeps growing
- [ ] Review moving rest code and its log category out of `Farming/` separately ([M3](Reviews/CodeReview.md#m3--the-strict-linear-layer-order-is-the-wrong-shape))
- [ ] Revisit extracting `VestigeCore` when a stable boundary has a concrete use such as a mod API, reuse or a measured build bottleneck
- [ ] Replace raw `TActorIterator` searches in `AVestigeSkyLighting` (`Source/Vestige/Time/VestigeSkyLighting.cpp`: `FindLights` for `ADirectionalLight` and `ASkyLight`, and `CheckSunSetsInAtmosphere` for `ASkyAtmosphere`) with `VestigeActorLookup::FindSingle` so level lookups live in one place and duplicate lights or atmospheres log an error ([Architecture.md, section 4](Architecture.md#4-how-systems-talk-to-each-other); found in codebase review, 2026-12-05)
- [ ] Decide what to do with `Content/Maps/L_TestMapEmpty.umap` (added for manual `SurveyLevel.py` testing, unreferenced in code, scripts or docs): keep it as an explicit test map excluded from packaged builds, or remove it once the open `SurveyLevel.py` validation item in [4.1](#41-foundations) is closed (found in codebase review, 2026-12-05)
- [ ] A cheat menu, so cheats run without the console and with a gamepad (asked by @DunderGG, 2026-12-11). Two kinds of cheat, one menu:
   - Developer cheats (every `UFUNCTION(Exec)` of the cheat manager) stay out of release builds: the engine compiles the cheat manager out of Shipping (`UE_WITH_CHEAT_MANAGER`, [Systems/19-DebuggingAndCheats.md](Systems/19-DebuggingAndCheats.md)), and several of them are test tools that would break a player's game (`NewGame` deletes both saves without asking, `BenchmarkField` and `CropShowcase` overwrite the field, `ReachMilestone` and `SetDay` skip story and calendar steps)
   - Player cheats are in release builds too, as @DunderGG asked on 2026-12-11, but only after the player turns them on with a settings option and a confirmation. They are a short, chosen set designed as game features (likely: add coins, refill stamina, skip to the next day, add seeds), each safe for a save players keep, not the developer commands. Which ones is for the game designer
   - A save that has used any cheat is marked for good, so achievements, if the game ever has them, can skip it (@DunderGG, 2026-12-11). The mark is set the first time a cheat runs, not when cheats are turned on, and turning cheats off never clears it. Developer and mod cheats set it too, since all of them run through the menu's one registry. It has to be in the save from the first release that has player cheats, because a save made before it can't tell whether it used one. It is a new save field with a save version change, so it goes through the save design ([Systems/01-Saving.md](Systems/01-Saving.md))
   - Lane C (a new screen, the class that lists the cheats, a setting and a save field), designed through the architect and the reviewer
   - The list builds itself, so nothing is kept by hand: outside Shipping the menu reads every `UFUNCTION(Exec)` of the cheat manager and of its `UCheatManagerExtension`s (the engine's way for a plugin to add cheats, so a mod's cheats appear too) through reflection, with the function's tooltip as its help text, and runs the chosen one through the same console command path as typing it, so a cheat does exactly what it does typed; mods add player cheats through the same registry as the game's own
   - Parameters are picked, not typed: content IDs from the content catalogue (crops, items, characters), milestone tags from the tag list, numbers with steppers
   - A Common UI screen as the others are ([Systems/06-UserInterface.md](Systems/06-UserInterface.md)), opened from a Cheats entry on the settings screen (shown once player cheats are turned on, or always where developer cheats exist), since the guide forbids debug keys in the game's input; tested off-screen with `Tools/Verify-Vestige.ps1 -Game` like the other screens' input
   - The cheat list in docs: today it is one long hand-kept paragraph in the guide's Status line. Turn it into a table (command, arguments, what it does) and have `Tools/check_docs.py` fail when a `UFUNCTION(Exec)` in `Source/` is missing from it, so the list can't drift; this part can be done first, on its own
   - The smoke tests set coins, the well's water and a dispenser's stock in code, not by command; add those as cheats with the menu only if a tester needs them
- [ ] Prune the tests under [TestStrategy.md](TestStrategy.md), one commit per group, each removal reviewed against its section 6 (the audit of 2026-12-11 found about 215 tests that become about 115; screen plumbing and the invalid-asset tables were done first):
   - Literal counts (about 25 tests): drop counts copied from code (Hob's passing lines, the ambience take counts, the shop's seeds, the starting purse), move values @DunderGG approved in a binary asset (the well and door distances) into one "shipped values" table per asset, and keep every relation and contract beside them
   - Ripe glow and looks repeated in the field mesh tests (16 tests in 2 files): keep the `FarmTileLooks` rule tests; the field meshes keep one test per channel plus the contract tests
   - Cue dispatch in the farming tests (9 tests that differ only in the action): merge into a success table and a refusal table only if each row can reset its world cleanly, otherwise leave them
   - Withering repeated at the field level (44 tests in 12 files touch it, about eight rules): remove the field and farming tests that repeat the tile rule, test by test, each with its deletion case and its `git log -S` history
   - Other rules repeated in the field and farming tests (water steps, a soaked tile refusing water, full bag, refusal order; about 60 tests): as for withering, file by file
   - Contract tests (about 10): merge those that check the same thing on one asset kind into one sweep over every asset of that kind; delete none

### Under the hood (devlog)

The [technical page](https://dunder.gg/vestige/technical/) lives in the sibling `vestige-devlog` repository. It covers architecture, game systems, abilities, persistence, testing, performance and development history. Refresh the snapshot with `node tools/architecture.mjs` there when dependencies change. Keep the examples spoiler-free and link each diagram to the relevant source.

- [ ] Add more short, spoiler-free clips to the voice acting showcase when the voice workstation is available. Generate them from the locked profiles, listen to each take, and add the chosen clips and transcripts to the tuning radio (2026-12-22).

### Voice acting review

Every finding of the [voice acting review](Reviews/VoiceActingReview.md) (2026-12-02), one item each, worked through one at a time. L7, the AI voice licensing records, was done the same day with @DunderGG's yes. The review recommends deciding the first item before any fix beyond H1 and M1.

- [ ] Always force the voice tools' offline mode on, instead of only when it isn't set ([L4](Reviews/VoiceActingReview.md#low))
- [ ] Stop false word-check flags from ordinals, decimals, years, money and "OK"/"okay", and narrow the document's claim to whole numbers ([L5](Reviews/VoiceActingReview.md#low))
- [ ] Tests for the audition's main run, its length cap maths and its report writing, with the slow parts faked ([L6](Reviews/VoiceActingReview.md#low))
- [ ] Move the first audition out of `Saved/AgentWork/`, which gets cleared, and point [VoiceActing.md](VoiceActing.md) there ([L8](Reviews/VoiceActingReview.md#low))
- [ ] Import the word check module the same way in both voice test files ([N4](Reviews/VoiceActingReview.md#nits))

## 4. Milestone 2: vertical slice

**Goal:** one full 28-day season that proves the farming core and a first relationship with the caretaker robot. The town, humans, exploration, combat and survival needs are tested in later milestones. See [GameDesign.md section 13](GameDesign.md#13-scope-and-milestones).

**Done when** a player can start a new game, meet the caretaker robot, grow three or four crops (one of them mutated) in soil with water and radiation to manage, run out of stamina, pay for staying up late, set up a sprinkler, sell the harvest, and play through to the end of the season, and playtests meet the experience criteria in [GameDesign.md section 13](GameDesign.md#next-vertical-slice).

### 4.0 Structure from the code review

The fixes from the [code review](Reviews/CodeReview.md) of 2026-11-04, in the order to do them. C1 and C2 come before [4.2](#42-farming-depth), because water and radiation on every tile build on the world structure and the tile representation. Each item names its finding; tick the item and add a status line under the finding in the same commit.

When working nearby:

- [ ] Blueprint tool abilities ([H1](Reviews/CodeReview.md#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them)). When the mod support design settles which field rules Blueprints may call, expose those rules and make `CanUseOn` and `UseOn` Blueprint-implementable. Verify that a tool can report refusal on press and that a tile that becomes invalid before impact stays unchanged. With Blueprint abilities, move `UVestigeToolData::Ability` to a soft class reference in the tool's bundle ([ability guide](Systems/09-AbilitySystem.md)).
- [ ] A cost effect per tool (`CostEffect` on the tool data asset, falling back to the game data's `GE_StaminaCost`), when a tool costs something other than stamina (found with the `GE_` assets, 2026-11-07)
- [ ] Load only the crops of the seeds the player carries, if crops ever number in the dozens: the content catalogue loads every crop with its meshes once per game today (since 2026-11-08). Measure first (found with H2, 2026-11-07)
- [ ] A held tool use resumes after a jump only when the farmer walks again: landing in water or in navigation walking doesn't resume it (releasing E still ends it). Revisit when the farmer can swim or robots use tools
- [ ] Write saves with `AsyncSaveGameToSlot` once they grow ([L4](Reviews/CodeReview.md#low)). First measure saving and loading on the 60 by 60 benchmark field: each tile is about five tagged properties with their names as text, so a large field is a large record. Saving only the tiles that differ from grass is the likely fix, since tiles carry their coordinates. `AsyncSaveGameToSlot` still builds the bytes on the game thread
- [ ] The content catalogue sees content added while a game runs (a mod's game feature plugin turned on mid-game) by listening for new primary assets, when mod support is designed; until then it sees it at the next game (found with M5, 2026-11-08)
- [ ] A devlog capture kit, so screenshots and clips need no photo mode (2026-11-26): a cheat command in `UVestigeCheatManager` that hides and shows the HUD, and a short note in `Docs/` on taking shots (Unreal's built-in `HighResShot` console command) and on a season's time-lapse of the field (`SkipDay` with a fixed camera, recorded with Movie Render Queue or a screen recorder). A real photo mode stays a later decision ([RoadmapSuggestions.md](RoadmapSuggestions.md) item 18)
- [ ] Revisit the provisional gamepad layout when jump moves off A. Check interact on A and ending a conversation on B together ([dialogue controls](GameDesign.md)).
- [ ] An automated test that the pawn's mapping contexts don't stack when it is possessed again, if a test map with a local player can run headless (`FMapTestSpawner` on an empty test map, never `L_Farm`, editor builds only); a play-test check until then (found with H6, 2026-11-07)
- [ ] Ability input actions in the input config (abilities activated by input tag), when the first key maps straight to an ability with no owner logic in between ([Systems.md, section 5](Systems.md#5-input); decided with H6, 2026-11-07)

### 4.1 Foundations

The code changes that the slice's content depends on. Doing them first means adding a crop, tool or item later is a new data asset, not new code. Details in [Architecture.md sections 12, 17 and 18](Architecture.md#17-known-gaps).

**Content as data**

- [ ] An ID redirect list, once an ID first has to change (deferred, see the decision log)

**Editor tooling**

- [ ] Implement and validate the first generic, read-only level survey: inspect only the currently open Editor map and write a human-readable report plus versioned JSON under ignored `Saved/LevelReports/`; test it on `L_Farm` and a structurally different or empty map. The technical design is in [Systems.md, section 23](Systems.md#23-editor-scripting); the broader proposals and deferred tools are in [Docs/Levels/Scripts/README.md](Levels/Scripts/README.md).

**Communication and extension points**

- [ ] Harvests by anything but the player's tools (robots, automation) reach `On Crop Harvested` too: when the first other harvester is built, move the event to the owner that sees every harvest (a change mod Blueprints would have to follow, so cheapest before mods exist). Likely due with Hob, who shows his trust by helping on his own initiative ([GameDesign.md, section 8](GameDesign.md#relationships))
- [ ] Blueprint-callable main actions and Blueprint-readable state (a tile's state, the clock, inventory counts), as extension points, once a mod or content Blueprint first needs them ([Architecture.md, section 12](Architecture.md#12-designing-for-mods), rule 4)
- [ ] A way to choose between an interactable's options (a menu, or a key per option), when the first object offers two actions at once; until then the interact key uses the first ([Systems.md, section 7](Systems.md#7-interaction))
- [ ] A marker or outline on the focused interactable in the world, as a presentation component, if the HUD prompt alone doesn't make clear what F will use

**Tests**

- [ ] A redirected ID test, with the redirect list

**Performance** ([Architecture.md section 10](Architecture.md#10-performance-by-design))

- First performance baseline: moved to [4.0](#40-structure-from-the-code-review) (code review, 2026-11-04)
- [ ] Add a performance analyst agent (`vestige-performance`) by the end of milestone 2, when real art and bigger fields arrive: it profiles the packaged build with Unreal Insights and CSV captures, compares the frame against the budget in [Architecture.md, section 10](Architecture.md#10-performance-by-design) and [PerformanceBaseline.md](PerformanceBaseline.md), and finds what costs the most ([CodeReview.md, H8](Reviews/CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target)). Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)

### 4.2 Farming depth

- [ ] Rename the soil's Blender material `M_Soil` in `Art/Blender/make_farm_assets.py` (`SM_Soil_Tilled`'s slot still carries the deleted material's name) at the next re-export, and reimport with no materials made (art review, 2026-11-20)
- Replacing the well splash: done with a recorded pour ([sound list](Systems/14-AudioSounds.md), 2026-12-01)
- [ ] The caretaker reminds the player of crops at risk in the season's last days: "at risk" when the nights a crop still needs equal the days left, "lost" when they are more ([GameDesign.md, section 6](GameDesign.md#6-farming); game designer, 2026-11-20)
- [ ] Rename `UFarmGameplayAbility_Harvest`, `HarvestToolId` and `UFarmingComponent::Harvest` now that the hand also clears withered crops, with `[CoreRedirects]` and a test, in a commit of its own (design review, 2026-11-20)
- [ ] A test for the "Welcome back" message's values (`Vestige.Feedback.Save.Loaded`, season and day of the season); the save subsystem builds that report privately, so the test needs a hook (code review, 2026-11-14)

### 4.3 Stamina and late nights

- [ ] Starting stamina from data instead of the constant in `UVestigeStaminaSet` (`VestigeStamina::StartingMaxStamina`), once a second kind of character (a robot) needs other numbers or tuning needs it without a build: for example a starting-values effect granted by the ability set, or Epic's attribute table (`UAttributeSet::InitFromMetaDataTable`). The global game data (`DA_GameData`) can name a starting-values effect
- [ ] When tools get animations, the montage is fitted to the use's time and played at half speed at zero stamina; `UseSeconds` stays the rule (designed 2026-12-08 in [Systems.md, section 15](Systems/15-EffectsAndFeedback.md), the farm action feedback)
- [ ] Hostile robots at night wait until combat exists ([milestone 3](#combat-and-the-wasteland)). When they come, the midnight warning says "it's dangerous out now" as [GameDesign.md, section 5](GameDesign.md#5-time-days-and-seasons) has it
- [ ] No sleeping before an earliest bedtime, 18:00 as @DunderGG suggests (2026-11-07), so the player can't skip days one after another *(decide: the hour, and whether the bed hides Sleep before then or offers it and says it's too early)*
   - The rule belongs in `UVestigeRestComponent` with the other late-night hours (an `EarliestSleepHour` setting beside `LateWarningHour` and `LateNightHour`), and `AVestigeBed` asks it in `GetInteractionOptions`, so the bed keeps no rules of its own
   - Times after midnight count as late, not early: the clock's time of day runs past 24 until the day ends at 06:00
   - The `SkipDay` cheat calls `Sleep` too and must skip the rule. The rest tests that sleep in the morning move the clock past the hour first, and a new test covers sleeping too early
   - Add the rule to [GameDesign.md, section 5](GameDesign.md#5-time-days-and-seasons) and its decision log, since it limits "your pace"

### 4.4 The caretaker robot

- [ ] Hob's Blender model, replacing the placeholder body (`BP_Hob`'s cubes, built 2026-11-26) and keeping the cyan eyes material `M_HobEyes` for the eye slot
- [ ] Hob's passing lines on rain and on withered crops, once there is weather and a season change inside play: the same passing-line data, a new trigger each (left out of the first passing lines on 2026-11-27, as neither can happen in the slice)
- [ ] Hob guides the player through the first days as a tutorial
   - A new game opens with a fade-in on the farm and a few lines from Hob, not the cryo-pod scene, which stays in [Story](#story): a level, a sequence and writing for one minute is too much before the slice play-test (2026-11-26)

### 4.5 Automation and selling

- The seed dispensers' real mesh: moved into the screenshot art pass in [4.6](#46-interface-and-input) (2026-11-25)

### 4.6 Interface and input

Needed for the slice play-test, so a first-time player sees what they carry:

Polish, after the slice's features unless cheap alongside them:

- [ ] The sprinkler's dispenser is named "Seed dispenser" on the target card: set `DisplayName` on `BP_ShopDispenser_Sprinkler`, with a content test that its name differs from the seed dispensers' (found 2026-12-19)
- [ ] Keep passing dialogue captions and simultaneous HUD feedback readable when multiple messages stack beneath a caption (HUD layout review, 2026-12-23)
- [ ] Holding F to harvest along a row of ripe crops, as holding E repeats a tool (found with harvesting with F, 2026-11-07)

- [ ] Tests for the HUD's other bindings (the prompt, the money and the stamina lines: binding on a new pawn, unbinding when the pawn changes and when the HUD ends), which have none; they can use the test hooks `AVestigeHUD::SetHudWidgetForTests` and `FollowPawnForTests` added for the tile line (code review, 2026-11-22)
- [ ] Test the dialogue box's typing over time: move the characters-shown count out of `UVestigeDialogueWidget::NativeTick` into a function a test can call with a time step (code review of Hob's dialogue, 2026-11-26)
- [ ] A marker on what F would use (an outline on the bed, a highlight on the ripe tile), if the prompt and the tile frame aren't enough in play
- [ ] A held mesh for items that aren't tools (a turnip in the hand), with the meshes for the new crops
- [ ] Meshes for the hoe and the seed packet, which the placeholder item icons model as simple shapes of their own in `Art/Blender/make_item_icons.py`; re-render the icons from the real meshes once they exist (art review of the icons, 2026-11-28). With the hoe's mesh and its socket, `AM_Farm_Till` puts the left hand on the handle and some of its 60-degree spine bend into the hips and knees, and a look from the game camera checks that the body doesn't hide the blade at the impact (art review of the till montage, 2026-12-08)
- [ ] Camera shake and gamepad rumble on the four farming actions, only if the slice play-test asks for them (feel pass, 2026-11-26)
- [ ] `EditorScripts/DumpMannequinRestPose.py` writes `None` as the parent of `weapon_l` and `weapon_r`, where `Art/Blender/data/mannequin_rest_pose.json` has `hand_l` and `hand_r`; the transforms match. Find why before the file is next regenerated, or the rebuilt armature gets two extra roots (rest-pose comparison, 2026-12-11)
- Input actions as assets: moved to [4.0](#40-structure-from-the-code-review) and decided as now (code review, 2026-11-04)
- [ ] Hovering motes for ripe crops, as the design lists under Later ([GameDesign.md, section 12](GameDesign.md#12-presentation), "Ripe crops glow"): the rim glow is small from the far game camera (a mixed field of ripe, growing and withered turnips at 1280x800, 2026-11-29, tuned to strength 3.0, exponent 2: clear from the near camera, small from the far one), so if the play-test finds it too faint, add one Niagara system per field fed the ripe tiles' positions when the field changes, before raising `RipeGlowDayStrength` (test author, 2026-11-29)
- [ ] The turnip's bulb reads as chrome even with the glow off: check the turnip material's roughness and metallic (`M_Crop`'s `Roughness` parameter and the `MI_Crop_*` overrides) and make the bulb read as a matte root (art reviewer, 2026-11-29)
- [ ] At the milestone 2 packaged build, capture `BenchmarkField 20 Base.Turnip` as [PerformanceBaseline.md](PerformanceBaseline.md) describes and compare with its latest rows to check the ripe crop glow's cost: if the base pass grows by more than 0.1 ms at 1920x1080 High, revisit the glow ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md); a before/after pair needs no revert if a capture of the parent commit's package exists, otherwise note the other changes since the last rows; reviewer, 2026-11-29)
   - The same capture checks the lighting set-up's GPU frame against the measuring PC's 3.7 ms at High: off-screen editor runs read 3.72 and 4.10 ms on 2026-12-11, within their noise of about 0.4 ms. If the packaged frame is over, cut in [Systems.md, section 29](Systems/29-Lighting.md)'s cut order; its cloud step changes the look and goes to @DunderGG first
- [ ] Meshes for the new crops, the sprinkler, the shipping bin, the water source and the bed
   - 2026-11-14: the new crops are done, and the bed, shipping bin, well and sprinkler are built as scripts (`Art/Blender/make_<asset>.py`, FBX in `Art/Export/`: `SM_Bed` 694 triangles, `SM_ShippingBin` 466, `SM_Well` 434, `SM_Sprinkler` 228) on new shared helpers in `Art/Blender/vestige_art/`, reviewed by the art reviewer, on the recommended options of the open questions in [GameDesign.md, section 15](GameDesign.md#15-open-questions) (colour cues, sizes, looks), which @DunderGG can overrule. Not imported yet: the steps are in [Art/README.md, Importing into Unreal](../Art/README.md#importing-into-unreal) (`M_Prop` as the parent of the `MI_Prop_*` instances, Nanite on as Epic recommends with virtual shadow maps and no LODs, the sprinkler's cast shadow off on the mesh, and `BP_Bed`'s `BedMesh` set to scale 1 and location 0, since the placeholder scale of 2, 1, 0.5 would make the mesh 4 m long), and the well's `Stone` colour still needs a look against `L_Farm`'s ground. Still to build: the rain collector, purifier and dirty water source, and the placement ghosts that use the same meshes
   - 2026-11-20: `SM_Well` is imported with `M_Prop` and `MI_Prop_*`, and `BP_Well` stands in `L_Farm` (clean water, 4.2), with a rust crust on the pump from the art review
   - 2026-11-27: `SM_Bed` is imported with `EditorScripts/ImportProp.py` and `BP_Bed`'s `BedMesh` holds it at scale 1 and location 0. `AVestigeBed` sets no mesh in C++.
   - 2026-12-03: `SM_Sprinkler` and its inventory icon are imported. The placement preview uses the same mesh.
- [ ] A short art pass so screenshots for a devlog look like the game, not a test map, without building the full level yet (@DunderGG said yes, 2026-11-25). It follows the art direction in [GameDesign.md, section 12](GameDesign.md#12-presentation): stylized low-poly meshes improved in place with the same IDs, sizes and pivots, made by the artist as Blender scripts; the Landscape ground and tilled field soil may use the photoreal surface treatment @DunderGG approved on 2026-12-11. Store-licensed assets (Fab Standard License, Megascans) stay excluded. Each mesh goes through the art review, and anything placed in `L_Farm` through the code review
   - The seed dispensers' real mesh: the artist's `SM_ShopDispenser` (0.9 by 0.9 by 1.5 m, pivot on the floor at its centre, front towards +X) with hull `UCX_SM_ShopDispenser_00` and a window material per seed so the three tell apart at a glance; then rerun `EditorScripts/SetUpSeedShop.py` (it sets the mesh at scale 1 and location 0 in place of the stand-in cube) and re-check the interaction box numbers ([Systems.md, section 26](Systems/26-Shops.md))
   - The other stand-ins the camera sees: check that `L_Farm` shows `SM_ShippingBin` (imported 2026-11-22) with no cube left in its place.
   - A simple sky: tune the sky atmosphere, height fog and clouds in `L_Farm` to the washed-out, hazy wasteland look, with no new code, from the starting values in [Systems.md, section 29](Systems/29-Lighting.md) (mostly Mie scattering). The sun and the moon below stay a separate item
   - 2026-11-28: the night sky has stars: a generated starfield (`Art/Blender/make_night_sky.py`, variant B picked by @DunderGG) drawn by `UVestigeSkyDomeComponent` and faded by `AVestigeSkyLighting` ([Systems.md, section 4](Systems/04-Time.md)). Seen drawing in Play in Editor; its look is in `Docs/PlayTest.md`
   - Ground dressing around the field (dead grass, rocks, a broken fence, a ruin or two towards the horizon), placed after the home farm's layout so nothing is placed twice, and instanced so it stays inside the frame budget ([Architecture.md, section 10](Architecture.md#10-performance-by-design)). It goes ahead once the layout's tests pass, without waiting for the milestone play-test (2026-12-04)
   - 2026-12-11: the ground is a Landscape ([Systems.md, section 30](Systems/30-Landscape.md)). It has a scripted heightmap and four paint layers, lies flat over the full farm, and uses Landscape Grass for the dead grass. The initial Player Start spot-check and its limitations are in the [ground budget review](PerformanceBaseline.md#2026-12-13-home-farm-ground-budget-review).
   - [ ] Validate Home Farm against the whole-frame GPU budget before using performance to drive cuts to ground art. The [stationary packaged frame](PerformanceBaseline.md#2026-12-13-packaged-home-farm-ground-benchmark) exceeds the desktop guardrail by 0.481–0.813 ms. Use the [ground measurement policy](Systems/30-Landscape.md#cost-and-measuring) and [rendering pass budget](Systems/29-Lighting.md#the-performance-budget-for-lighting).
      - [x] Measure pre-PBR and optimized materials on the same terrain and repeat the shadow and grass comparisons. The [ground review](PerformanceBaseline.md#2026-12-13-home-farm-ground-budget-review) records the comparison with the old and enlarged floors, the mip saving, and why terrain shadows and current textures stay.
      - [x] Adopt the provisional ground measurement policy approved by @DunderGG on 2026-12-13. Retire the +0.10 ms old-floor and +0.05 ms grass gates. Use the optimized art as the regression reference, with about 0.1 ms as a review trigger for repeatable whole-GPU regression or for separately measured steady-state west-edge grass.
      - [ ] Use the laptop milestone check as a second estimate. The [desktop packaged benchmark](PerformanceBaseline.md#2026-12-13-packaged-home-farm-ground-benchmark) at native 1080p High covers the three matched views, equal-coverage material and floor controls, alternating west-edge grass pairs, and a populated low-sun and night traversal. The [repeatable benchmark tool](#47-starting-and-testing-the-slice) is tracked below.
      - [ ] If the packaged frame is over, test cloud sampling and then directional shadows at the real clock speed. Measure any savings in the same workload before assigning a ground share, with room for later art and busier scenes. Confirm the permanent allocation on [target-class hardware](#6-before-a-public-release). Compare matched screenshots before cutting detail.
   - [ ] Cheapest depth first: tune the layers' normal strength and AO contrast so dust, ruts and gravel read from the game camera before any meshes are added. Compare with the [approved art reference](Systems/30-Landscape.md#cost-and-measuring) and judge the look in the milestone beauty pass.
   - [ ] Compare 2K imports and 16-bit PNG alternatives to the GroundPBR float EXRs. Check normal orientation, surface quality and repository size before replacing sources.
   - [ ] Once packaged profiling shows room for added ground work, try sparse, shadowless gravel clusters along paths using Landscape Grass. Judge depth from the player camera and remeasure before adoption.
   - The field's own ground with colours and cues that sit beside the Landscape (@DunderGG asked about ground materials, 2026-12-11): the untilled tiles keep their bright green, dry-stubble look, while the tilled soil may use photoreal PBR surface detail in our own scripted material. Preserve the water darkening, contamination cracks and ripe-crop cue on the soil, plus the field's contrast against dust and dead grass. Fab Standard maps remain excluded by project policy because the public repository would contain their standalone source files. Any third-party texture still needs a license that permits distribution in the public repository and sold builds, with source and license recorded under [CONTRIBUTING.md section 11](../CONTRIBUTING.md#third-party-material).
   - Remove the unused `MI_Blockout_Ground` (the Landscape replaced the blockout floor, the only thing that used it) and its instance in `SetUpBlockoutMaterial.py`, keeping `M_Blockout` and `MI_Blockout_Structure`.
   - The farmhouse as a small modular kit on a 50 cm grid (walls, doorway, window, corner, floor, roof), swapped in by rerunning the blockout script so nothing moves; the robot town reuses the kit. Its surfaces follow the tinted photo-scan direction in [GameDesign.md, section 12](GameDesign.md#12-presentation), from Poly Haven (CC0) textures at 2K (picked 2026-12-12): [weathered_plank_siding](https://polyhaven.com/a/weathered_plank_siding) for the outside walls (or [painted_plaster_wall](https://polyhaven.com/a/painted_plaster_wall)), [worn_corrugated_iron](https://polyhaven.com/a/worn_corrugated_iron) for the roof with the corrugation modelled in the mesh, [old_linoleum_flooring_01](https://polyhaven.com/a/old_linoleum_flooring_01) for the interior floor (or [worn_planks](https://polyhaven.com/a/worn_planks)) and [peeling_painted_wall](https://polyhaven.com/a/peeling_painted_wall) for the interior walls. UVs are at real-world scale. The import script skips textures already imported, so a rerun doesn't rewrite them as the ground script's did. Add the `CREDITS.md` and `LICENSING.md` rows with the import, and measure `stat gpu` before and after
   - The boundary's visible edge as a broken fence line and a low ridge, one piece repeated as instances. The fence uses Poly Haven's [weathered_planks](https://polyhaven.com/a/weathered_planks) (CC0) at 1K, in the same tinted direction, as one material shared with other timber dressing
   - The road towards the town as a road strip or a spline mesh laid on the Landscape, with Poly Haven's [road_damaged](https://polyhaven.com/a/road_damaged) (or [worn_asphalt](https://polyhaven.com/a/worn_asphalt); both CC0). Measure the added geometry against the [shared pass budget](Systems/30-Landscape.md#cost-and-measuring).
   - Low priority, only if the machines look too clean beside the textured house: optional shared wear detail in `M_Prop`, a 1K normal and roughness from Poly Haven's [painted_metal_shutter](https://polyhaven.com/a/painted_metal_shutter) (CC0) at low strength, with each prop's palette colour kept
   - The land beyond the farm, as [its plan](Levels/HomeFarm/Backdrop.md) decides (2026-12-05): four rings past the Landscape's edge, the near land (valley floor, pylons, two ruined farmsteads, a solar field), the middle distance (the town's silhouette east, the broadcast tower's hill west-north-west), and a mountain range in the north only, from the region sketch in `Docs/Spoilers/Region.md`. Low-poly Nanite meshes with one shared vertex-colour material, made by the artist as Blender scripts and placed by `EditorScripts/PlaceFarmBackdrop.py`; collision and distance-field lighting off, Cast Shadow off on the small pieces and the landforms' shadows decided by a look check and a measurement; the town's lamps read `MPC_World.NightFade`; at most 0.15 ms on the measuring PC, measured in Standalone. After the Landscape and the lighting item's measurement. Lane B with the art flow (no class, data asset, parameter, light or timer; any of those makes it Lane C). The ruined city's skyline waits for weather's clear days
   - Ambient effects that tell the player something or set the mood (@DunderGG asked for more effects, 2026-12-05): the farmhouse window glowing warm at night from its existing light (a glowing pane, no new light); wind-blown dust wisps across the yard and dust motes in the window's light (later thinning with the haze as land health rises); small birds crossing at dawn with the robins' calls and one owl at dusk; one blinking red light on a distant mast (emissive only, no light; the broadcast tower of [the land beyond the farm](Levels/HomeFarm/Backdrop.md), made with it); the dead grass swaying in the wind, with its World Position Offset disable distance ([Systems.md, section 29](Systems/29-Lighting.md)). Each is a GPU Niagara system or a material, placed as level content, under about 0.1 ms on the measuring PC, culled with distance and lower at lower `fx.Niagara.QualityLevel`. Not these: fireflies or spores (glow means ripe or mutated, [Systems.md, section 15](Systems/15-EffectsAndFeedback.md)), heat shimmer, lens dirt or screen raindrops (cost, blur the cues, differ per level), cel shading or outlines (an art-direction call); weather effects come with weather
- [ ] The stars turn through the night, about the celestial pole, as a rotation of the night sky material's lookup driven by the time of day; with the sun and moon item below, so the moon and stars move together (architect and art reviewer, 2026-11-28)
- [ ] A moon with its own orbit: today the moon is always full and exactly opposite the sun, so it rises at the horizon at 20:00 and sets at 06:00. Instead it follows a lunar cycle, rising about 50 minutes later each day with phases to match (new moon near the sun and dim, full moon opposite), so most nights it isn't on the horizon at sunset. The phase cycle's length (against the 28-day season) and how dark a new-moon night gets are game design calls for the game designer; with the star rotation item above, so the moon and stars move together (@DunderGG, 2026-11-30, after the sun and moon play-test)
- [ ] Sharp stars: draw each star in `M_NightSky` as a crisp dot at screen resolution instead of sampling the blurred 4096x1024 star map (about 11 texels per degree against about 20 screen pixels per degree at 1080p, so stars look soft; @DunderGG, 2026-11-28: "they look blurry"). The generator writes a small data texture (per cell: a star's offset, brightness and colour) and the material computes the dot's distance per pixel, so stars stay sharp at any resolution for less memory; same variant B sky, seed and fade. Rejected: an 8K map (10.7 MB, still soft)
- [ ] Find why an **Is Sky** material doesn't draw in Play in Editor, then decide whether the stars move into an Is Sky dome (stars in the sky itself, behind the clouds exactly, and in the sky light's view): `M_NightSky` as an Is Sky dome never drew on @DunderGG's UE 5.8 editor, silently, and the stars became an additive layer instead ([Systems.md, section 4](Systems/04-Time.md), the pitfall on Is Sky). Repro, from the investigation of 2026-11-28 (its probe script and runs are not kept, so this is the record): the real editor, L_Farm, Play in Editor, `SkipToTime 2300`; put a one-node Is Sky material (Unlit, Opaque, Two Sided, Emissive a constant) on the placed `AVestigeSkyLighting`'s dome from Python. Constants (5,0,0), (3,3,3), (0,5,0), (0,0,3.5) and (0,0.5,4) and a screen gradient drew; (3,0,0), (0,3,0), (0,2.5,0) and (2,2,0.5) never did, from a clean shader cache too (`-ddc=Cold`), with no compile error (`r.ShaderDevelopmentMode=1`), not fixed by `r.PSOPrecaching=0`, `r.PSOPrecache.ProxyCreationStrategy=0` or `r.ShaderCompiler.JobCacheDDC=0`. Engine: `FSkyPassMeshProcessor::AddMeshBatch` (SkyPassRendering.cpp) keeps an Is Sky material only when `GetBasePassShaders` finds its shaders, else falls back to the default material, which the sky pass doesn't draw. Next steps: a GPU capture of one frame (is there a SkyPass draw?), then a cooked Development build of L_Farm at 23:00 (cooks build full shader maps); if it fails cooked too, report it to Epic with the constants above (architect, 2026-11-28)
   - 2026-11-30: that repro ran with the Third Person template's sky sphere (`SM_SkySphere` with the Is Sky `M_SimpleSkyDome`) still in `L_Farm`; it was removed with the sun and moon item, so retry the repro first before the GPU capture (reviewer, 2026-11-30)
- [ ] Test the sky dome's `BeginPlay` write of the kept star fade directly: put the dome on a plain actor, set a fade before `DispatchBeginPlay` and read the dynamic instance's `StarFade` (reviewer, 2026-11-28; today's test covers it only indirectly). With it, call `modify()` before `set_material` in `EditorScripts/SetUpNightSky.py`
- [ ] Move the stars' fade into `MPC_World` once the ripe crop glow has made it: `AVestigeSkyLighting` writes `StarFade` there beside `NightFade`, and `M_NightSky` reads it, so the dome no longer keeps a dynamic material instance for one scalar ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md), the rule on world values; reviewer, 2026-11-29). Mark the 2026-11-28 star entry's rejection of a collection as partly replaced in the decision log
- [ ] Prop import as a committed editor script: the well's Interchange import (Nanite with a 100% fallback, UCX collision only, `MI_Prop_*` by slot name, the cast shadow check) ran from a script outside the repository, and the bin, sprinkler and bed need the same steps; make it `EditorScripts/ImportProp.py` with the asset as an argument, and with it move `SM_WateringCan` onto `MI_Prop_PaintTeal` and `MI_Prop_Brass` so each colour lives in one material. The well's rust crust reads as a neat painted collar from the game camera: a ragged top edge or a lopsided patch when the well gets another pass (art reviewer, 2026-11-20)
   - `EditorScripts/ImportProp.py <SM_Name>` imported `SM_ShippingBin` (2026-11-22), `SM_Bed` (2026-11-27) and `SM_Sprinkler` (2026-12-03). The watering can's material move and editor-script tests remain open.
- [ ] Move `make_farm_assets.py` onto the shared helpers in `Art/Blender/vestige_art/` (one script per asset, a `--check-only` run, `--export-dir`, the budget check), keeping every existing asset's geometry identical, and add what the crops and tools need (tubes, `SOCKET_` empties, their pivot and collision rules); the old script rewrites every tracked FBX on each run (art reviewer, 2026-11-14). With it, move `--save-blend`'s default file out of `Art/Blender/` (into `Saved/`), since a scripted mesh's `.blend` isn't committed, and drop `FarmAssets.blend` once nothing writes it (reviewer, 2026-11-15)
- [ ] The HUD clock shows every game minute instead of 10-minute steps (@DunderGG, 2026-11-07). At 40 real seconds per game hour the shown time changes about every 0.67 seconds
   - Cheap: the HUD reads the time each frame and rebuilds the clock text only when the shown time changes, so the change is `VestigeHudClock::StepMinutes` in `VestigeHUD.cpp` set to 1, a short text rebuilt about 1.5 times a second. Since [M7](Reviews/CodeReview.md#m7--game-time-events-run-on-real-time) (2026-11-11) the clock broadcasts `OnMinuteStarted`, so with this item the HUD sets the date and the clock from that event and the day events instead of from `AVestigeHUD::Tick`, and stops ticking
   - The 10-minute step was chosen so the clock doesn't flicker every game minute, so check in play that the moving minutes don't distract. Update the clock line in [PlayTest.md](PlayTest.md)
- [ ] Small text at 60% interface scale: the HUD's text is then about 10 px tall at 1280x800 and 12 px at 1920x1080. A known trade-off, not a bug: the 12 px floor in [HUDDesign.md](HUDDesign.md) holds at 100%, and @DunderGG asked for 60% when the old, larger cards covered too much of the farm (2026-12-15). The cards are smaller since 2026-12-18, so at the milestone 2 play-test check on the handheld whether 60% is still wanted, or whether a higher minimum reads better

### 4.7 Starting and testing the slice

What the slice's "done when" needs besides its features: a player who can start a game without the console, and the play-test that judges it (roadmap review, 2026-11-24).

- [ ] A cheap fill light for characters at Low: indoors at Low the farmer reads as a near-black silhouette, since Low has no Lumen GI and its sky light is now occluded by distance field AO ([Systems.md, section 29](Systems/29-Lighting.md), Known deviations). Find the cheapest fix that keeps the room dark (for example the farmhouse light's indirect or specular contribution, a character-only lighting channel light, or a small ambient term in the characters' materials), measured at Low with `Tools/BeautyShots/look_check_low.json`; not a sky light change, which would light the room through the roof again (found in the lighting setup, 2026-12-11)
- [ ] Look again at screen-space reflections at High once the art pass brings wet or glossy surfaces (the well's water, metal, glass): SSR is off at High because the blockout's matte surfaces showed no difference ([Systems.md, section 29](Systems/29-Lighting.md), reflections). Rerun `Tools/BeautyShots/look_check.json` with `r.SSR.Quality 2` in a shot's console line and turn it back on in `ReflectionQuality@2` if a reflection reads (2026-12-11)
- [ ] A repeatable benchmark run, so the measuring PC and the laptop measure the same thing ([Architecture.md, section 10](Architecture.md#checking-the-budget-without-the-target-hardware)): a script in `Tools/` that starts a staged packaged build with [PerformanceBaseline.md](PerformanceBaseline.md)'s command line and a named machine profile (measuring PC at 1920x1080 High; laptop at 1920x1080 High and at 1280x800 Low and Medium), reads the CSV and prints the frame, the game thread, the GPU frame and its costliest passes against that machine's scaled limits. The laptop runs a copy of the staged build, so it needs no engine. Today the run is a command line typed by hand. Part of the automatic performance run in the "Automate the play-tests" item ([section 3](#3-housekeeping)), done first because the milestone 2 play-test needs it (2026-12-05)
- [ ] A day-one test before the slice play-test: one person who hasn't seen the game plays a packaged build from the title screen to the first sleep, with nobody helping. The title screen, HUD layout and Hob's dialogue are ready. It shows what the tutorial must teach before it is written. The sheet records what they did, not what they say they did: found the seeds and the item in hand, noticed dry and contaminated soil, noticed Hob, went to bed (2026-11-26, [RoadmapSuggestions.md](RoadmapSuggestions.md) item 2)
- [ ] The milestone 2 beauty pass: run `Tools/Take-BeautyShots.ps1 -Inbox` before the slice play-test, after the farm's lighting and look set-up above and the screenshot art pass ([4.6](#46-interface-and-input)), since a trial run on 2026-12-11 showed the blockout's grid floor and the template mannequin in every shot. Adjust `Tools/BeautyShots/shots.json` to the dressed farm first
- [ ] The slice play-test, which ends the milestone: a packaged build, two or three people who haven't seen the game, a sheet with one line per goal in [GameDesign.md, section 13](GameDesign.md#next-vertical-slice) (what they did, where they got stuck, without help from the person watching), and a round of fixes from what it finds, each a roadmap item
   - The sheet also asks whether the four farming actions feel satisfying (feel pass, 2026-11-26)
   - The end-of-season recap ([section 5](#seasons-and-weather)) stays later, as @DunderGG chose on 2026-11-14; it is cheap once the title screen and Common UI exist, if the play-test shows the season's end falls flat

## 5. Milestone 3 and later

Roughly in the order from [GameDesign.md section 13](GameDesign.md#13-scope-and-milestones). Each group becomes its own milestone with a short plan when we get to it.

### The farmer

- [ ] A player character more appealing than the Unreal template's mannequin, in the game's style (@DunderGG, 2026-11-25): a concept with the game designer, then a rigged mesh by the artist and its animations (idle, walk, run, jump, tool uses). A large job, so it comes after the slice play-test. A cheap stopgap before then, if screenshots need it: a restyle of the mannequin (our materials and colours, a hat or overalls as attached meshes) that keeps its skeleton and animations
   - With the real rig, the farm action montages crouch with the hips and thighs instead of an upper-body bow, so the hand reaches the soil; and the watering pour, now about 0.56 m ahead at the tile's near edge, spawns at the can's rose socket once the can mesh has one, or the reach goes about 10 degrees further (art review of the montages, 2026-12-09)
- [ ] Character creation between New game and the first morning: the player's name and look (skin, hairstyle, hair and eye colour, outfit with tints, presets), as content mods can extend and saved with the game. Proposal in [CharacterCreation.md](CharacterCreation.md), revised 2026-12-07; it needs the character above, the title screen ([4.7](#47-starting-and-testing-the-slice)) and the full design flow before any code. `Art/Blender/make_sleeper.py`, committed with the first draft, gets its art review then

### Seasons and weather

- [ ] All four seasons (spring, summer, autumn, winter) of 28 days each
- [ ] Crops that don't fit the new season die when it changes
- [ ] More crops for each season
- [ ] Weather: clear, rain that waters crops, dust storms, and radiation storms that raise tile radiation
   - Clear days after rain lower the height fog enough to show the far range's ridges and the dam ([the land beyond the farm](Levels/HomeFarm/Backdrop.md#haze-and-the-time-of-day)), through the haze's one owner
- [ ] A forecast for the next day, read by the robot weather broadcaster
- [ ] One festival per season in town
- [ ] Crops that regrow, or span several seasons
- [ ] An end-of-season recap screen when a season ends (@DunderGG, 2026-11-14)
- [ ] A title card that shows the new season on its first morning, taking over from the morning message as the season's announcement (@DunderGG, 2026-11-14)

### Energy and the land

- [ ] Simulate a best-case and a worst-case season for land health and energy before building them ([GameDesign.md section 6](GameDesign.md#land-health-and-the-haze))
- [ ] Solar panels that charge power cells, with output depending on time of day, weather and haze
- [ ] Machines that draw charge and stop when it runs out
- [ ] Land health for each map, raised by healthy farming and lowered by pollution
- [ ] The haze: thinner with healthy land, giving more solar power and a brighter sky
   - How it shows (@DunderGG's idea, 2026-12-04, [Systems.md, section 29](Systems/29-Lighting.md), the sky atmosphere): the farm's haze follows its land health, not tile contamination alone (bare, cleaned soil still counts as unhealthy). Three values move together so the player sees it from the game camera: the sky atmosphere's Mie scattering (about 0.012 at the worst to about 0.005 healed), the height fog's density, and a little colour saturation. It steps once each morning, in steps big enough to notice, and Hob remarks on the air when it clears
   - One owner writes the haze: weather (dust storms) and land health both raise it, so one owner combines them and is the only writer of the Mie, fog and saturation values; the architect names it (the sky lighting or a weather owner). Lane C, after land health exists. The fog's density is one value for the whole map, so the owner decides how land health and weather share it: as planned, the dam and the far range clear mainly on clear-weather days, and whether the farm's healing alone may reveal them is a design call for then
   - Exposure's EV100 range is set from noon's brightness, so the off-screen stills check the dirtiest and the cleanest sky against the night's darkness
- [ ] An easy-to-read land health meter
- [ ] "Dirty" shortcuts (dirty water, polluting machines) that are faster now and costlier later

### The robot town

- [ ] Separate maps with loading between them: the farm, the town, later the wasteland zones. Opened with `OpenLevel` as [Architecture.md, section 2](Architecture.md#2-unreals-gameplay-framework-where-things-go) decides: an owner for travel in the game instance, zones and hubs as data assets naming their maps, and a loading screen
- [ ] The robot town map
- [ ] Add a level designer agent (`vestige-level-designer`) with the second map: it lays out maps from the design (paths, landmarks, where things are placed, sight lines from the game camera), within the performance budget and the content rules. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)
- [ ] Townsfolk with schedules, likes and dislikes, and their own backstories (starting with the administrator, the clinic robot, the mail carrier, the engineer and the weather broadcaster)
- [ ] Gifts, requests and personal events
- [ ] Romance, dating and marriage with robots and humans; a partner moves to the farm
- [ ] Recruiting befriended robots to work on the farm
- [ ] Town restoration, the main story: repair the water pump, power, clinic and market, each unlocking something new
- [ ] Shops
   - A proper store building to visit replaces the farm's seed dispensers from the vertical slice (@DunderGG, 2026-11-22, [GameDesign.md section 9](GameDesign.md#economy))

### Progression

- [ ] Skills that level up by doing: farming, engineering, scavenging, combat
- [ ] Tool tiers: rusty, pre-war and high-tech, unlocked through the tech tree
- [ ] The tech tree, as data assets, with branches for automation, tools, water and soil machines, energy and robot upgrades
- [ ] Automation from sprinklers to robot farmhands to a fully automated farm

### Building and crafting

- [ ] Buildings and machines on the farm grid: greenhouse, water purifier, rain collector, robot charging station, storage
- [ ] Grow the home farm past the slice's core, as [GameDesign.md, section 10](GameDesign.md#the-home-farms-land) and the [home farm plan](Levels/HomeFarm/README.md#how-the-farm-grows) lay out: the main field from 8 by 8 to at most 8 by 24 by rows to the south, a second field of up to 16 by 16 south-east of the yard, and the reserved land coming into use in stages: the whole farm walkable from the start and wild until cleared, the boundary moving from the slice's core to the full farm (decided 2026-12-05). Game design first, open in [GameDesign.md, section 15](GameDesign.md#15-open-questions): how the field grows (a longer grid, extra plots or tilling anywhere), what the new rows' soil starts as (recommended: the same column bands), what opens a stage (recommended: clearing rubble and stumps with tools), and whether the placement grid of [section 6](GameDesign.md#buildings-and-machines) covers the building plots. Lane C: the grid's size and the tiles' save data change (tripwire 2): `StartingContamination` applies only when a field is first made ([Systems.md, section 27](Systems/27-Contamination.md)), so rows added to a field in an existing save need their own soil rule (the bands for new rows, cleaned tiles kept), and loading a save must accept a field of a new size; the `Vestige.Level` tests' `FieldBox` reads `GetWidth()` for both axes, so they assume a square grid; new-day work grows with up to 448 tiles (tripwire 4), and the blockout script and the `Vestige.Level` tests learn the stages. It comes with more clean water (rain collectors, the purifier), since water, not space, caps the field ([section 9](GameDesign.md#economy)), and not before the slice play-test (@DunderGG, 2026-12-05: "the available space on the farm needs to be much bigger")
- [ ] Crafting stations and recipes, as data assets
- [ ] Decorating the house

### Survival needs

- [ ] Hunger, thirst and radiation sickness, kept in check by eating crops and drinking clean water
- [ ] Neglected needs lower stamina and work speed, but never kill the player
- [ ] The late-night drain rate as an attribute that gameplay effects can modify, built when the first such modifier is designed. Example: eating a healthy meal during the day applies a `GE_WellFed` effect, lasting until the next morning, that drains 30% less that night. Today the rest component sets a minute's share of its `LateNightDrainPerGameHour` setting on each game minute's drain, so nothing else can change the rate. The fix: the rate becomes an attribute (for example `LateNightDrainRate` on `UVestigeStaminaSet`, starting at 10 per game hour), and `GE_LateNightDrain`'s magnitude comes from a small magnitude calculation class (`UGameplayModMagnitudeCalculation`) that reads the current rate on every application and takes a minute's share of it, as the rest component does now. Meals, perks and robot upgrades then each become a `GE_` asset with a modifier on the rate, and stack with no new code. The quicker alternative, a `Vestige.State.WellFed` tag that the rest component scales its rate by, fits one or two cases but needs code for each new one (@DunderGG, 2026-11-07; [Systems.md, section 9](Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system))
- [ ] A setting to switch survival needs off, with nothing else depending on them

### Combat and the wasteland

- [ ] Simple real-time melee combat, starting with a wrench; ranged weapons later
- [ ] Hostile robots on the farm at night that attack the player, never crops or buildings
- [ ] Losing a fight: wake at home with a penalty
- [ ] The first wasteland zone
- [ ] Scavenging for materials
- [ ] More zones, each with a reason in the history: a ruined city, a research facility, a Cinderium mine, a dam
- [ ] A world map screen (@DunderGG, 2026-12-05): M on the keyboard and a gamepad button open a map of the region that shows where the player is, with the home farm, the town and the places found so far. It comes once there is more than one map to show, after the vertical slice; the region sketch in `Docs/Spoilers/Region.md` is its source, so its directions match what the farm's horizon shows. Its look is in-world (a survey map, hand-drawn or printed by a robot), not a satellite view; the map's art, the gamepad button and what it reveals are the game designer's and the writer's calls then. A new screen and its data, so Lane C with a guide in `Docs/Systems/` first ([RoadmapSuggestions.md, item 6](RoadmapSuggestions.md#6-add-a-world-map-landmarks-and-first-release-travel))

### Story

- [ ] First job for the writer: a story style guide in `Docs/Spoilers/` (the tone and where humour may land, a glossary of in-world terms, the sleeper's voice and the choices that show them growing), answering [LoreAudit.md](Spoilers/LoreAudit.md) L-09 and L-10
- [ ] The family mystery: letters, recordings and Hob's returning memories
- [ ] The humans, about four to six, each found as a story moment
- [ ] The parents' sealed message, delivered when the farm is whole again
- [ ] The opening: waking from the cryo pod under the farmhouse. Not in the slice, which opens with a fade-in and Hob's lines ([4.4](#44-the-caretaker-robot), 2026-11-26)

### Later still

- [ ] Nanite displacement only where relief is big and close (deep wheel ruts on the road, a mud hole), never for whole-ground detail, which the [December 12 trial](PerformanceBaseline.md#2026-12-12-landscape-displacement) showed is too subtle from the farming camera for its cost. It needs a measurement against the frame budget and `r.Nanite.Tessellation 0` on Low and handheld settings.
- [ ] When voiced lines grow past a few megabytes, load each speaker's clips on its earshot instead of every voice per map ([Systems/28-Voice.md](Systems/28-Voice.md))
- [ ] Animals: mutated livestock
- [ ] Other camera angles, such as a higher angled view
- [ ] Mod support: base content as a Game Feature plugin, loading mods from a folder, load order, a mod kit, and letting mods override base content
- [ ] Co-op multiplayer, which needs its own design and changes to the architecture
- [ ] Investigate AI-generated voice acting for the written dialogue. Lines are generated during development and shipped as ordinary audio files, never generated while the game runs (original item, 2026-11-15; investigation updated 2026-12-02).
   - **Cost direction:** prefer free local generation; paid voice services are outside the current scope (@DunderGG, 2026-12-02). ElevenLabs is not suitable for this requirement: its [free-plan recordings cannot be used commercially](https://elevenlabs.io/docs/help-center/legal/can-i-publish-the-content-i-generate-on-the-platform), and subscribing later does not retroactively license them. Paid plans allow commercial use subject to their terms, excluding Beta Services. Do not retain ElevenLabs or Azure AI Speech as the assumed final-cast solution.
   - **First local candidate: [Qwen3-TTS](https://github.com/QwenLM/Qwen3-TTS).** Its documented "Voice Design then Clone" workflow designs a synthetic voice from a description, saves a reference clip and reuses it across lines; it does not require an actor's recording. It supports batch generation and WAV output. The code and [VoiceDesign model](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign) are Apache-2.0 licensed. Local generation has no service fee, but needs compute and setup; check GPU memory, speed and Windows compatibility before choosing it. Preserve the selected voice reference and generation settings for later lines.
   - **Lightweight alternative: [Kokoro](https://huggingface.co/hexgrad/Kokoro-82M).** A small local model with supplied voices, Apache-licensed weights and [Windows installation instructions](https://github.com/hexgrad/kokoro#windows-installation); a candidate for draft read-throughs and placeholder voices. Piper remains a secondary placeholder candidate, with each voice's license checked separately. Neither is assumed to deliver the final cast's acting quality without an audition. Keep Coqui XTTS and the Windows built-in voices out of the shortlist.
   - **Audition before bulk generation:** try a few contrasting lines per character, covering ordinary conversation, excitement and sadness. @DunderGG judges voice identity, delivery, pronunciation and consistency; agents can check the files technically but cannot judge how they sound. The first investigation checked documentation only. @DunderGG then approved installing Qwen3-TTS locally for auditions (2026-12-02), and a first audition of six characters has run; [VoiceActing.md](VoiceActing.md) describes the tools, including the Whisper word check. No tool has been chosen for the game's voices yet.
   - **Production pipeline:** a batch script reads a line sheet (line ID, speaker, text, direction), names the files by line ID and normalizes their loudness. Keep the written dialogue as the source so recordings can be replaced without rewriting it.
   - **Licensing gate:** a code or model license is not by itself clearance for the output. Before any generated audio is committed, check that the selected tool, model and voice terms allow the clips to be published under CC BY-NC-SA 4.0 as well as sold in builds, record the tool and any performer's consent in [LICENSING.md](../LICENSING.md) and [CREDITS.md](../CREDITS.md), and disclose the AI voices in each store's AI survey. Choosing the tool still needs the maintainer's yes; the approval to install Qwen3-TTS for auditions (2026-12-02) is not approval to create an account or generate production assets.
- [ ] Gamepads that aren't Xbox-style (Switch-style pads such as HORI's, the Stadia controller and other plain HID pads) through Unreal's GameInput plugin, which maps a raw HID pad by its USB vendor and product ID. Until then only XInput pads work on Windows, as in most PC games, and Steam Input covers the rest for players. A nice to have, not needed yet (@DunderGG, 2026-11-08, after the gamepad key hints)

### Open problems
> Anything minor we have been putting off.

## 6. Before a public release

- [ ] When localization starts, run the text gather once and re-enter in the editor any display name it misses: the potato's and cabbage's crop and item names were set from editor Python, and it isn't known whether those texts got localization keys like the ones typed in the Details panel (code review, 2026-11-13)
- [ ] Raise the art to release quality in the game's one stylized style ([GameDesign.md, section 12](GameDesign.md#12-presentation)): improve the low-poly first pass in place, keeping content IDs, sizes and pivots. Paying artists for it needs @DunderGG's yes on the money and a contract, checked by a lawyer, that gives him the copyright (or an exclusive license) and accepts public release of the sources
- [ ] Decide with the final art whether Epic gets hardware ray tracing back (`r.RayTracing`, off since 2026-11-04 while the game is developed). It costs about 50 MB of shaders and longer cooks; measure Epic on the target and on a high-end PC first ([Architecture.md, decision log](Architecture.md#16-decision-log))
- [ ] Replace the remaining Epic mannequin and animations with our own. M6 retired the template character code and input assets.
- [ ] Measure the performance baseline once on target-class hardware before a public demo or release: rent a cloud PC with a low-end consumer GPU (an RTX 2060 or the nearest offered, with a 6-core CPU, [Architecture.md, section 10](Architecture.md#budget)) for one session, run the repeatable benchmark off screen there, and correct the measuring PC's scale factor from the result. It costs money, so @DunderGG says yes to the rental at the time. Until then the target's numbers are estimates from his PC, which has about three times its GPU, checked against scaled limits ([CodeReview.md, H8](Reviews/CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target); 2026-12-05)
- [ ] Scale the sun's step with the shadow quality: a console variable for the step, set per `ShadowQuality` level in `Config/DefaultScalability.ini` (0.05 at High and Epic, larger at Low and Medium, where small jumps are the price of cheaper shadows), with `SunStepDegrees` on the day cycle as the level's default. Part of the graphics settings, not an option of its own (@DunderGG's idea, 2026-11-05)
- [ ] Pause menu, settings and save slots. Keep the existing confirmation before replacing a save when slots arrive ([CodeReview.md, H5](Reviews/CodeReview.md#h5--f9-deletes-both-saves-with-one-key-in-a-shipped-build))
   - Key rebinding in the settings, with Enhanced Input's user settings ([Systems.md, section 17](Systems.md#17-settings)): `bEnableUserSettings` on, the screen calls `SaveSettings()` after each remap, and the key hints ask Enhanced Input for the player's current key instead of the assets' default mappings and are rebuilt on a remap event ([Systems.md, section 5](Systems.md#5-input); found with H6, 2026-11-07)
   - Done: a first settings screen in play (2026-12-03): four volumes, graphics quality, window mode, resolution and V-sync, opened with Escape or the gamepad Menu button ([Systems/17-Settings.md](Systems/17-Settings.md))
   - In play, Escape opens the pause menu with a link to Settings. Access before starting a farm belongs to the [title screen polish pass](#title-screen-polish)
   - Accessibility options (text size, subtitles and captions, instant dialogue text, hold-to-press alternatives)
   - Fine-grained graphics options (shadows, view distance, render scale), together with the sun step item above
   - Done: window mode and resolution wait for Apply, then a 15-second Keep or Revert confirm reverts by itself (2026-12-04, asked by @DunderGG after playing it)
   - Pick the first graphics quality on a handheld (the hardware benchmark or a device profile), measured on the device
- [ ] Add a UI designer agent (`vestige-ui-designer`) with the first menu: it designs screens and the HUD for the player (layout, readability at a distance, gamepad navigation, accessibility, the pre-war interface style in [GameDesign.md, section 12](GameDesign.md#12-presentation)) before the architect designs them in UMG and Common UI. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)
- Moving the test keys F9 and N into a cheat manager: moved to [4.0](#40-structure-from-the-code-review), because F9 deletes the saves (code review, 2026-11-04)
- [ ] Turn save compatibility on at the first public build: a version per saved owner, with upgrades from then on ([CodeReview.md, H4](Reviews/CodeReview.md#h4--save-upgrade-code-for-a-game-nobody-else-has-played))
- [ ] Music and sound effects. Sound polish waits until the game's basic functionality is in, so milestone 2 builds the season loop first and the HUD's text carries the feedback meanwhile (@DunderGG, 2026-11-22). The audio set-up and the agent stay, so a sound can still go in early where a feature needs one. The first exception: the four farming actions and the morning payout get their sounds in the feel pass ([4.6](#46-interface-and-input), 2026-11-26). Which sounds, with each one's trigger, mood and status, is the [sound list](Systems/14-AudioSounds.md); its batches are made as below, each sound with its listening check, and a new sound gets a row there instead of an item here (2026-11-29)
   - Water and equipment: drawing water and the sprinkler. The well splash uses a recorded pour ([sound list](Systems/14-AudioSounds.md), 2026-12-01)
   - Footsteps and movement
   - World ambience: the farm has daytime breezes and robin calls, and quieter breezes with distant owl calls at night ([sound list](Systems/14-AudioSounds.md), 2026-12-02)
   - Farming and interaction cues: refusals, interacting, contamination and Hob's dialogue. The shipping bin uses a recorded thud ([sound list](Systems/14-AudioSounds.md), 2026-12-01)
   - Music: the first Farm morning cue is in the slice for a listening check. The rest of the score and the sounds the list marks *later* come with the systems they belong to
   - Submixes of our own (architect, with music and ambience): a small chain under the main submix for effects, music and ambience, with the reverb and dynamics a game this size needs, designed from Lyra's submix set-up and Epic's submix documentation, as [14-Audio.md](Systems/14-Audio.md) lists them as not built (@DunderGG, 2026-11-29)
   - Loading behaviour once the sound set grows: today every effect is *Retain On Load*, right for a few short one-shots that must play without delay; when there are dozens of sounds or long ones, measure memory and move all but the latency-critical ones to the engine's default stream caching, recording the rule in [14-Audio.md](Systems/14-Audio.md) (@DunderGG, 2026-11-29)
- [ ] Settle how many feedback messages the HUD shows at once (Project Settings > Game > Vestige HUD; five while the game is being built, 2026-10-30)
- [ ] Final names for the game, the world, the town, the coin, the caretaker and the robot makers
- [ ] A lawyer's check of the licensing setup
- [ ] Packaged builds and store pages
   - An on-screen keyboard for typing on a handheld PC (the player's name in [character creation](CharacterCreation.md#14-screen-and-controls)): Unreal's own does nothing on Windows, so it is the store's, through its SDK, a new dependency for @DunderGG's yes
- [ ] Add a release engineer agent (`vestige-release`) before the first public build: it packages and checks builds (cook warnings, Shipping-only problems, save compatibility, the licensing files that must ship with the build) and keeps the release checklist. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)

### Title screen polish

The [first pass](RoadmapArchive.md#47-starting-and-testing-the-slice) works for the day-one test. Before release, give players a glimpse of the farm and a quiet moment to settle in before they start (@DunderGG, 2026-12-23).

Follow the [title screen design and step-by-step implementation guide](TitleScreenDesign.md) for the build order, animation study, asset preparation and acceptance checks. Use the [title screen mockup](TitleScreen-Concept-Codex.png) as the visual reference for the composition, lettering and controls. It shows a returning player with Continue selected. Build the screen in three separate layers, from back to front, so the scenery can move while the logo and controls stay sharp and readable at different screen sizes.

- [ ] **Animated background.** Fill the screen with the farm at sunset. Frame the farmer and small robot from behind on the left, looking across the crops towards the river valley. Keep the warm light along their silhouettes, the distant skyline free of spoilers and the right side darker and quieter behind the interface.
   - Let the wind move through the scene. Keep the camera still. Let a breeze ripple through the crops in patches, stir the farmer's hair and slowly turn the windmill. Occasionally a few birds cross the open sky, clear of the menu. Leave stretches of stillness between them. Offer reduced motion with the same view at rest.
- [ ] **Transparent logo.** Create the custom Project Vestige lettering as a separate high-resolution image with a transparent background. Keep the rising sun, wheat and cogwheel together with the cream and brass lettering. Position it above the choices on the right and scale it independently of the scenery.
- [ ] **Interactive menu.** Build Continue, New game, Settings and Quit as [Common UI](Systems/06-UserInterface.md) buttons with live text. Match the dark green enamel and brass trim. Show focus with a cream face and a lit amber indicator. Give pressed and disabled buttons distinct appearances. On a first launch, dim Continue and focus New game.

**Startup, music and navigation**

- [ ] **Keep startup light.** Build the view for the [title map](Systems/20-MapsAndMenus.md) without loading the playable farm. Make the choices usable as soon as the screen appears. Compare time to first input and idle frame cost with the first pass on the target hardware.
- [ ] **Give the title a calm theme.** Use a simple melody with plenty of space, comfortable to hear through several loops. Start gently at the player's saved volume, keep it playing through Settings and fade it out as the farm opens so it never competes with the morning music. Check the loop and the [menu sounds](Systems/14-AudioSounds.md#todo) together.
- [ ] **Open Settings before play.** Put Settings between New game and Quit. Reuse the [in-game settings screen](Systems/17-Settings.md) even when no farm exists. Let players adjust music, display and interface scale immediately. Back returns focus to Settings on the title screen.
- [ ] **Make it clear what Continue will open.** Show the saved season and day beside Continue. Explain when there is no save or a save cannot be read. Keep Cancel selected first when New game asks to replace a farm. Give immediate feedback when loading starts and prevent a second press from starting another load.
- [ ] **Check the finished screen in a packaged build.** Try a first launch and a return visit with mouse, keyboard and gamepad. At 1280×800 and 1920×1080, check that the artwork still frames the choices, the current selection stands out without relying on colour alone and the largest interface scale leaves every choice and confirmation readable. Listen through a full loop and the transition to the farm.

## 7. Open decisions

Collected from the other documents. Each one is settled in its own document and decision log.

- **Land health:** one value per map or varying across it, how fast it changes, and whether damage spreads. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Energy balance:** how much charge panels give and machines use. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Mutated crops:** which effects are good and which are risky, and how often normal crops mutate. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Knock-out penalty:** what exactly is lost. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Multiplayer:** shared farm or separate farms, shared clock and sleep. ([GameDesign.md](GameDesign.md#15-open-questions))
- **A pet:** whether there is one, and whether it is a robot or a mutated animal. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Fishing:** out, after the first release, or part of the first release's gathering loop. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Names:** the game, the world, the town, the coin, the caretaker, the robot makers. ([Lore.md](Spoilers/Lore.md#14-open-questions))
- **Story:** the sibling's survival path, role and whether the story ever says who struck first. ([Lore.md](Spoilers/Lore.md#14-open-questions))
