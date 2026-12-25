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
   - [Look and interface polish](#look-and-interface-polish)
7. [Open decisions](#7-open-decisions)

---

## 1. Where we are

- **Done:** milestone 1, the playable prototype, and nearly all of milestone 2's features: the season with its crops, water, contamination and withering, selling, the seed shop, the sprinkler, stamina and late nights, Hob with dialogue and trust, the HUD, the bag, the title screen and the home farm's layout.
- **Now:** getting the slice in front of people. What is left of milestone 2 is teaching the first days, the art the camera sees most, and two play-tests.
- **Next up**, in order (reviewed 2026-12-24, [decision log](DecisionLog.md); the order before it is in the [2026-11-26 entry](DecisionLog.md)):
  1. What would spoil the day-one test: a dry crop that reads as dry, and the dialogue box and captions ([4.6](#46-interface-and-input)).
  2. The day-one test, on @DunderGG's own PC ([4.7](#47-starting-and-testing-the-slice)).
  3. The move to Unreal Engine 5.9 ([4.7](#47-starting-and-testing-the-slice)). It comes before anyone is given a copy, and before the performance captures and most of the new art, so those are made once.
  4. Hob's tutorial ([4.4](#44-the-caretaker-robot)), written around what the day-one test showed.
  5. The farmhouse, the fence and the sky ([4.6](#46-interface-and-input)), with the hoe's mesh.
  6. What a tester alone at home needs: the pause menu, the season's record and its recap, the simulated season and the licenses that go with the build ([4.7](#47-starting-and-testing-the-slice)).
  7. The benchmark, the beauty pass, @DunderGG's own round of [PlayTest.md](PlayTest.md)'s pending checks, and the slice play-test ([4.7](#47-starting-and-testing-the-slice)), which ends the milestone.

  The [housekeeping](#3-housekeeping) fits between these steps and holds none of them up. Polish that no step needs is in [section 6](#look-and-interface-polish). A new idea goes to [RoadmapSuggestions.md](RoadmapSuggestions.md) or a later milestone, unless a play-test shows the slice needs it.

## 2. Milestone 1: playable prototype (done)

A third-person farmer on a small field who can till, plant, water and harvest, with a day and night cycle, a HUD and saving.

All its items are done and listed in [RoadmapArchive.md](RoadmapArchive.md#2-milestone-1-playable-prototype-done).

## 3. Housekeeping

Work outside the milestones' features: the tools, the tests and the rules. None of it blocks the slice, so take an item when it saves work on the next step, or between two steps. The mesh check, the cheat menu and the split of `VestigeCore` wait until after the slice.

- [ ] Check every static mesh in `Content/Vestige/` automatically against its triangle budget and for missing collision, so a mistake in an asset nobody re-checks by hand is caught (asked by @DunderGG, 2026-11-12). To decide through the architect and the reviewer: an editor data validator (the Data Validation plugin's `UEditorValidatorBase`, which runs when an asset is saved and on Validate Assets) or a `Vestige` automation test, where the budgets per kind of asset live (crop, tool, building, from [CONTRIBUTING.md, Budgets](../CONTRIBUTING.md#budgets)) and how a mesh's kind is known, how Nanite meshes are counted, and which meshes need no collision (crops). Cheap to add to the same check: textures over 1024, small props that cast shadows, and any asset or map that references the store-asset folders `.gitignore` keeps out of the repository (`Content/Fab/`, `Content/Megascans/`...), which would break in a fresh clone (art direction review, 2026-11-13). A validator needs an editor-only module or dependency, since `Vestige` is a runtime module; an automation test doesn't
- [ ] Automate the play-tests, so the maintainer only judges feel and fun (asked by @DunderGG, 2026-11-13; the first step, the test author checking the game off-screen itself before writing a manual check, is in its instructions). To design through the architect and the reviewer: functional tests in a test map (Unreal's `AFunctionalTest`) that drive input, sleep and save and check the result; a script that runs the game off-screen (`-RenderOffScreen`) and takes screenshots at set moments for an agent to look at; Unreal's screenshot comparison against reference images approved once, which needs a run with a GPU (not `-nullrhi`) and stable lighting and time; an automatic performance run against the budget; and later Gauntlet for packaged builds. Then go through the open checks in `PlayTest.md` and move each one that can be automated. The smoke test's rules run as the `Vestige.Smoke` area in the off-screen game since 2026-12-11 (CQTest on `L_Farm` rather than `AFunctionalTest`, which needs editor-made test maps), and `PlayTest.md`'s smoke test keeps only its looks and feel. Next: the performance run behind a `Verify-Vestige.ps1` switch that fails over budget, from the capture in `PerformanceBaseline.md`. Screenshot comparison waits until the art settles and Gauntlet until packaged builds are tested
- [ ] Keep the agent workflow cheap (the measuring and the changes made so far are in [RoadmapArchive.md](RoadmapArchive.md#3-housekeeping)):
   - Decide whether the artist stays on `sonnet` (@DunderGG, 2026-11-29). Three artist tasks were to be measured and none was written down, though several have run since. So measure the last three in one go, on the PC that has their transcripts: turns per run, cost and art review fix rounds, from the Artist row of `Tools/measure_agent_tokens.py --session <id>`, against the Opus figures in the archive. Set the artist back to `opus` if the quality or the rounds got worse
   - Move replaced and old entries of `DecisionLog.md` (about 30,000 tokens on 2026-11-22; about 50,000 tokens / 199.7 KB by 2026-12-05) to an archive file if searching it gets slow or noisy
   - Keep `AGENTS.md` and `CLAUDE.md` short (about 5,500 tokens together): they load into every agent and the main session, so text that only one role needs belongs in that role's file
   - Watch the largest system guides (Inventory and the Gameplay Ability System are about 6,000 to 7,500 tokens) and split a guide that keeps growing
- [ ] Review moving rest code and its log category out of `Farming/` separately ([M3](Reviews/CodeReview.md#m3--the-strict-linear-layer-order-is-the-wrong-shape))
- [ ] Revisit extracting `VestigeCore` when a stable boundary has a concrete use such as a mod API, reuse or a measured build bottleneck
- [ ] Replace raw `TActorIterator` searches in `AVestigeSkyLighting` (`Source/Vestige/Time/VestigeSkyLighting.cpp`: `FindLights` for `ADirectionalLight` and `ASkyLight`, and `CheckSunSetsInAtmosphere` for `ASkyAtmosphere`) with `VestigeActorLookup::FindSingle` so level lookups live in one place and duplicate lights or atmospheres log an error ([Architecture.md, section 4](Architecture.md#4-how-systems-talk-to-each-other); found in codebase review, 2026-12-05)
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
- [ ] Make `EditorScripts/SetUpHudTargetCard.py` end with exit code 0 when it succeeds. It always ends with 1, because rebuilding the card logs missing widget bindings along the way, so a real failure would look the same. `SetUpTitle.py` avoids this with `load_outdated` and `start_widget`; check the other widget scripts too (code review of the seed dispenser, 2026-12-24)
- [ ] Make the compile checks of `SetUpBlockoutMaterial.py`, `SetUpCropThirst.py` and `SetUpRipeGlow.py` real. Their commands use `-nullrhi`, where Unreal compiles no material and reports no error, so a broken one passes. Use the check in `EditorScripts/Shared.py` that `ImportProp.py` uses, and `-AllowCommandletRendering` (code review, 2026-12-24)
- [ ] Move `SM_WateringCan` onto `MI_Prop_PaintTeal` and `MI_Prop_Brass`, so each colour lives in one material, and add tests for `EditorScripts/ImportProp.py` (left from the prop import item, 2026-12-24)
- [ ] Finish the repository clean-up of 2026-12-23. Search for each name again first, since newer work may use it
   - [x] Remove the unused functions `FindLine` and `GetConditions` (`VestigeDialogueData`), `IsSavingAllowed` (`VestigeSaveSubsystem.h`), `SetHelpForTests` (`VestigeWateringHelpComponent.h`) and `SetCharacterTagsForTests` (`VestigeCharacterData.h`)
   - [x] Remove the unused texture `T_HUD_FrameLamp`, its PNG, and its lines in `hud_part_ai.ps1`, `SetUpHudArt.py` and [LicensingRecords.md](LicensingRecords.md)
   - [x] Move `Docs/HUDDesign-Concept-2026-12-14.png` and `Docs/TitleScreen-Concept-Codex.png` to `Images/ConceptArt/`
   - [ ] Shrink the gravel texture, whose six files take 191 MB of the 629 MB in Git LFS. Compare 2K imports and 16-bit PNG alternatives to the GroundPBR float EXRs. Check normal orientation, surface quality and repository size before replacing sources.
- [ ] `EditorScripts/DumpMannequinRestPose.py` writes `None` as the parent of `weapon_l` and `weapon_r`, where `Art/Blender/data/mannequin_rest_pose.json` has `hand_l` and `hand_r`; the transforms match. Find why before the file is next regenerated, or the rebuilt armature gets two extra roots (rest-pose comparison, 2026-12-11)
- [ ] Move `make_farm_assets.py` onto the shared helpers in `Art/Blender/vestige_art/` (one script per asset, a `--check-only` run, `--export-dir`, the budget check), keeping every existing asset's geometry identical, and add what the crops and tools need (tubes, `SOCKET_` empties, their pivot and collision rules); the old script rewrites every tracked FBX on each run (art reviewer, 2026-11-14). With it, move `--save-blend`'s default file out of `Art/Blender/` (into `Saved/`), since a scripted mesh's `.blend` isn't committed, and drop `FarmAssets.blend` once nothing writes it (reviewer, 2026-11-15)

### Under the hood (devlog)

The [technical page](https://dunder.gg/vestige/technical/) lives in the sibling `vestige-devlog` repository. It covers architecture, game systems, abilities, persistence, testing, performance and development history. Refresh the snapshot with `node tools/architecture.mjs` there when dependencies change. Keep the examples spoiler-free and link each diagram to the relevant source.

- [ ] Add more short, spoiler-free clips to the voice acting showcase when the voice workstation is available. Generate them from the locked profiles, listen to each take, and add the chosen clips and transcripts to the tuning radio (2026-12-22).

### Voice acting review

Every finding of the [voice acting review](Reviews/VoiceActingReview.md) (2026-12-02), one item each, worked through one at a time. L7, the AI voice licensing records, was done the same day with @DunderGG's yes. The review recommends deciding the first item before any fix beyond H1 and M1.

- [ ] Move the first audition out of `Saved/AgentWork/`, which gets cleared, and point [VoiceActing.md](VoiceActing.md) there ([L8](Reviews/VoiceActingReview.md#low))
- [ ] Import the word check module the same way in both voice test files ([N4](Reviews/VoiceActingReview.md#nits))

## 4. Milestone 2: vertical slice

**Goal:** one full 28-day season that proves the farming core and a first relationship with the caretaker robot. The town, humans, exploration, combat and survival needs are tested in later milestones. See [GameDesign.md section 13](GameDesign.md#13-scope-and-milestones).

**Done when** a player can start a new game, meet the caretaker robot, grow three or four crops (one of them mutated) in soil with water and radiation to manage, run out of stamina, pay for staying up late, set up a sprinkler, sell the harvest, and play through to the end of the season, and playtests meet the experience criteria in [GameDesign.md section 13](GameDesign.md#next-vertical-slice).

### 4.0 Structure from the code review

What is left of the [code review](Reviews/CodeReview.md) of 2026-11-04. The fixes that blocked other work are done ([archive](RoadmapArchive.md#40-structure-from-the-code-review)). Each item below waits for the reason it names, and none of them blocks the slice play-test. Each names its finding; tick the item and add a status line under the finding in the same commit.

- [ ] Blueprint tool abilities ([H1](Reviews/CodeReview.md#h1--the-gameplay-ability-system-gates-tools-but-doesnt-run-them)). When the mod support design settles which field rules Blueprints may call, expose those rules and make `CanUseOn` and `UseOn` Blueprint-implementable. Verify that a tool can report refusal on press and that a tile that becomes invalid before impact stays unchanged. With Blueprint abilities, move `UVestigeToolData::Ability` to a soft class reference in the tool's bundle ([ability guide](Systems/09-AbilitySystem.md)).
- [ ] A cost effect per tool (`CostEffect` on the tool data asset, falling back to the game data's `GE_StaminaCost`), when a tool costs something other than stamina (found with the `GE_` assets, 2026-11-07)
- [ ] Load only the crops of the seeds the player carries, if crops ever number in the dozens: the content catalogue loads every crop with its meshes once per game today (since 2026-11-08). Measure first (found with H2, 2026-11-07)
- [ ] A held tool use resumes after a jump only when the farmer walks again: landing in water or in navigation walking doesn't resume it (releasing E still ends it). Revisit when the farmer can swim or robots use tools
- [ ] Write saves with `AsyncSaveGameToSlot` once they grow ([L4](Reviews/CodeReview.md#low)). First measure saving and loading on the 60 by 60 benchmark field: each tile is about five tagged properties with their names as text, so a large field is a large record. Saving only the tiles that differ from grass is the likely fix, since tiles carry their coordinates. `AsyncSaveGameToSlot` still builds the bytes on the game thread
- [ ] The content catalogue sees content added while a game runs (a mod's game feature plugin turned on mid-game) by listening for new primary assets, when mod support is designed; until then it sees it at the next game (found with M5, 2026-11-08)
- [ ] Revisit the provisional gamepad layout when jump moves off A. Check interact on A and ending a conversation on B together ([dialogue controls](GameDesign.md)).
- [ ] An automated test that the pawn's mapping contexts don't stack when it is possessed again, if a test map with a local player can run headless (`FMapTestSpawner` on an empty test map, never `L_Farm`, editor builds only); a play-test check until then (found with H6, 2026-11-07)
- [ ] Ability input actions in the input config (abilities activated by input tag), when the first key maps straight to an ability with no owner logic in between ([Systems.md, section 5](Systems.md#5-input); decided with H6, 2026-11-07)

### 4.1 Foundations

The code changes that content depends on, so that adding a crop, tool or item later is a new data asset, not new code. What the slice needs is done; each item left waits for the reason it names. Details in [Architecture.md sections 12, 17 and 18](Architecture.md#17-known-gaps).

**Content as data**

- [ ] An ID redirect list, once an ID first has to change (deferred, see the decision log)


**Communication and extension points**

- [ ] Harvests by anything but the player's tools (robots, automation) reach `On Crop Harvested` too: when the first other harvester is built, move the event to the owner that sees every harvest (a change mod Blueprints would have to follow, so cheapest before mods exist). Likely due with Hob, who shows his trust by helping on his own initiative ([GameDesign.md, section 8](GameDesign.md#relationships))
- [ ] Blueprint-callable main actions and Blueprint-readable state (a tile's state, the clock, inventory counts), as extension points, once a mod or content Blueprint first needs them ([Architecture.md, section 12](Architecture.md#12-designing-for-mods), rule 4)
- [ ] A way to choose between an interactable's options (a menu, or a key per option), when the first object offers two actions at once; until then the interact key uses the first ([Systems.md, section 7](Systems.md#7-interaction))

**Tests**

- [ ] A redirected ID test, with the redirect list


### 4.2 Farming depth

- [ ] Rename the soil's Blender material `M_Soil` in `Art/Blender/make_farm_assets.py` (`SM_Soil_Tilled`'s slot still carries the deleted material's name) at the next re-export, and reimport with no materials made (art review, 2026-11-20)
- [ ] Rename `UFarmGameplayAbility_Harvest`, `HarvestToolId` and `UFarmingComponent::Harvest` now that the hand also clears withered crops, with `[CoreRedirects]` and a test, in a commit of its own (design review, 2026-11-20)
- [ ] A test for the "Welcome back" message's values (`Vestige.Feedback.Save.Loaded`, season and day of the season); the save subsystem builds that report privately, so the test needs a hook (code review, 2026-11-14)

### 4.3 Stamina and late nights

- [ ] Starting stamina from data instead of the constant in `UVestigeStaminaSet` (`VestigeStamina::StartingMaxStamina`), once a second kind of character (a robot) needs other numbers or tuning needs it without a build: for example a starting-values effect granted by the ability set, or Epic's attribute table (`UAttributeSet::InitFromMetaDataTable`). The global game data (`DA_GameData`) can name a starting-values effect
- [ ] After the slice play-test: no sleeping before an earliest bedtime, 18:00 as @DunderGG suggests (2026-11-07), so the player can't skip days one after another *(decide: whether to have it, the hour, and whether the bed hides Sleep before then or offers it and says it's too early)*
   - The rule belongs in `UVestigeRestComponent` with the other late-night hours (an `EarliestSleepHour` setting beside `LateWarningHour` and `LateNightHour`), and `AVestigeBed` asks it in `GetInteractionOptions`, so the bed keeps no rules of its own
   - Times after midnight count as late, not early: the clock's time of day runs past 24 until the day ends at 06:00
   - The `SkipDay` cheat calls `Sleep` too and must skip the rule. The rest tests that sleep in the morning move the clock past the hour first, and a new test covers sleeping too early
   - Add the rule to [GameDesign.md, section 5](GameDesign.md#5-time-days-and-seasons) and its decision log, since it limits "your pace"
   - Moved after the slice on 2026-12-24 ([GameDesign.md, section 14](GameDesign.md#14-decision-log)): a day's chores are limited by stamina and water, not by the hour, so the rule would mostly make the player wait. The play-test's record shows when people go to bed and whether they skip days

### 4.4 The caretaker robot

- [ ] Hob's skeleton, with Hob's schedule, the first thing that needs walking. The script keeps every limb part rigid and lists the joints (`JOINTS`), so each goes to one bone and the look doesn't change; the cables, the apron and the cloths need weights or bones of their own
- [ ] Before the next textured model, make `unwrap()` in `vestige_art/surfaces.py` waste less: on Hob, faces nobody can see take 18% of the used texture, and 41% of the texture is empty. Fill the whole gap between the islands with the nearest colour, since the black there darkens the texture at a distance (the bake fills only 16 pixels round each island at 2048), and lighten "Metal", so black that joints vanish in shade. From the game camera a character needs 1024 textures and about 20,000 to 30,000 triangles, not Hob's 2048 and 65,000 (art reviews, 2026-12-24)
- [ ] Hob guides the player through the first days as a tutorial
   - A new game opens with a fade-in on the farm and a few lines from Hob, not the cryo-pod scene, which stays in [Story](#story): a level, a sequence and writing for one minute is too much before the slice play-test (2026-11-26)

### 4.5 Automation and selling

### 4.6 Interface and input

**Before the day-one test:**

- [ ] A dry crop that reads as dry at a glance. The paler, drooping look of 2026-12-13 failed its check: "It is very hard to read them as 'dry'. We might need some more explicit kind of signal that the plant is dry" (@DunderGG, [PlayTest.md](PlayTest.md), "Dry crops look paler"). Since then the target card says "Dry · no growth tonight", but only for the tile the player faces. The cue has to work across the field: a stronger droop and visibly cracked, light soil first, a small marker over the crop only if that isn't enough. The game designer picks it; the colour cues for contamination and ripeness stay unique. Noticing dry soil is one of the slice's goals. Update the "Dry soil and water" rows of [DayOneTest.md](DayOneTest.md) in the same commit
- [ ] The dialogue box overlaps the status card and the Field notes card, with its "F Next" hint over the note's text: check it in play at 1920x1080 and 1280x800, then hide the cards during a talk or keep the box clear of them (seen in off-screen shots, 2026-12-23)
- [ ] Keep passing dialogue captions and simultaneous HUD feedback readable when multiple messages stack beneath a caption (HUD layout review, 2026-12-23)
- [ ] Check what a click beside the bag's slots or on the dialogue box's empty space does to the keys. Read from the code, not tested: it probably moves the focus off the slots or the replies, so the arrows and Accept stop working until the screen is reopened. `VestigeUI::KeepScreenFocus` fixed this for the title and the settings. The bag needs a choice first, since a right click on a slot now moves the focus there and the same handler would stop that. The dialogue box already uses a left click to go on

**Before the slice play-test:**

- [ ] A hoe in the farmer's hand. Only the watering can has a held mesh, so the player tills with an empty hand. It is the first tool a new player uses
   - Re-render the icon from the real mesh, since `Art/Blender/make_item_icons.py` models a simple shape of its own (art review of the icons, 2026-11-28)
   - With the mesh and its socket, `AM_Farm_Till` puts the left hand on the handle and some of its 60-degree spine bend into the hips and knees, and a look from the game camera checks that the body doesn't hide the blade at the impact (art review of the till montage, 2026-12-08)
- [ ] At the next rebuild of the dispensers' mesh, make the steps of the rust patch in `build_rust` one outline or at least 4 mm deep: at 1 mm they show a dotted line of bright specks (art review, 2026-12-24)
- [ ] Holding F to harvest along a row of ripe crops, as holding E repeats a tool (found with harvesting with F, 2026-11-07)
- [ ] A test that the HUD's stamina line follows a new pawn and lets go of the old one, with the test hooks `AVestigeHUD::SetHudWidgetForTests` and `FollowPawnForTests`. It also lets go when the HUD ends, since the ability system lives on the player state and outlasts it. The money line and the prompt have their tests since (code review, 2026-11-22; narrowed 2026-12-24)
- [ ] Test the dialogue box's typing over time: move the characters-shown count out of `UVestigeDialogueWidget::NativeTick` into a function a test can call with a time step (code review of Hob's dialogue, 2026-11-26)
- [ ] If the day-one test shows the prompt and the tile frame aren't enough: a marker on what F would use (an outline on the bed, a highlight on the ripe tile), as a presentation component
- [ ] The turnip's bulb reads as chrome even with the glow off: check the turnip material's roughness and metallic (`M_Crop`'s `Roughness` parameter and the `MI_Crop_*` overrides) and make the bulb read as a matte root (art reviewer, 2026-11-29)
- [ ] A mesh for the dirty water source: `BP_DirtyWaterSource` is still built from the engine's cube and cylinder, beside a finished well
- [ ] A short art pass so screenshots for a devlog look like the game, not a test map, without building the full level yet (@DunderGG said yes, 2026-11-25). It follows the art direction in [GameDesign.md, section 12](GameDesign.md#12-presentation): the first-pass meshes improved in place with finer modelling and textured, worn surfaces, keeping their IDs, sizes and pivots, made by the artist as Blender scripts. Store-licensed assets (Fab Standard License, Megascans) stay excluded. Each mesh goes through the art review, and anything placed in `L_Farm` through the code review
   - A simple sky: tune the sky atmosphere, height fog and clouds in `L_Farm` to the washed-out, hazy wasteland look, with no new code, from the starting values in [Systems.md, section 29](Systems/29-Lighting.md) (mostly Mie scattering). The moon and the stars are separate items in [section 6](#look-and-interface-polish)
   - Ground dressing around the field (rocks, a ruin or two; the Landscape has the dead grass and the fence is below), placed after the home farm's layout so nothing is placed twice, and instanced so it stays inside the frame budget ([Architecture.md, section 10](Architecture.md#10-performance-by-design)). It goes ahead once the layout's tests pass, without waiting for the milestone play-test (2026-12-04)
   - [ ] Validate Home Farm against the whole-frame GPU budget before using performance to drive cuts to ground art. The [stationary packaged frame](PerformanceBaseline.md#2026-12-13-packaged-home-farm-ground-benchmark) exceeds the desktop guardrail by 0.481–0.813 ms. Use the [ground measurement policy](Systems/30-Landscape.md#cost-and-measuring) and [rendering pass budget](Systems/29-Lighting.md#the-performance-budget-for-lighting).
      - [x] Measure pre-PBR and optimized materials on the same terrain and repeat the shadow and grass comparisons. The [ground review](PerformanceBaseline.md#2026-12-13-home-farm-ground-budget-review) records the comparison with the old and enlarged floors, the mip saving, and why terrain shadows and current textures stay.
      - [x] Adopt the provisional ground measurement policy approved by @DunderGG on 2026-12-13. Retire the +0.10 ms old-floor and +0.05 ms grass gates. Use the optimized art as the regression reference, with about 0.1 ms as a review trigger for repeatable whole-GPU regression or for separately measured steady-state west-edge grass.
      - [ ] Use the laptop milestone check as a second estimate. The [desktop packaged benchmark](PerformanceBaseline.md#2026-12-13-packaged-home-farm-ground-benchmark) at native 1080p High covers the three matched views, equal-coverage material and floor controls, alternating west-edge grass pairs, and a populated low-sun and night traversal. The [repeatable benchmark tool](#47-starting-and-testing-the-slice) is tracked below.
      - [ ] If the packaged frame is over, test cloud sampling and then directional shadows at the real clock speed. Measure any savings in the same workload before assigning a ground share, with room for later art and busier scenes. Confirm the permanent allocation on [target-class hardware](#6-before-a-public-release). Compare matched screenshots before cutting detail.
   - [ ] Cheapest depth first: tune the layers' normal strength and AO contrast so dust, ruts and gravel read from the game camera before any meshes are added. Compare with the [approved art reference](Systems/30-Landscape.md#cost-and-measuring) and judge the look in the milestone beauty pass.
   - [x] Remove the unused `MI_Blockout_Ground` (the Landscape replaced the blockout floor, the only thing that used it) and its instance in `SetUpBlockoutMaterial.py`, keeping `M_Blockout` and `MI_Blockout_Structure`.
   - The farmhouse as a small modular kit on a 50 cm grid (walls, doorway, window, corner, floor, roof), swapped in by rerunning the blockout script so nothing moves; the robot town reuses the kit. With it, decide on a small warm lamp by the door, where Hob is a dark shape at night (art review, 2026-12-24). Its surfaces follow the tinted photo-scan direction in [GameDesign.md, section 12](GameDesign.md#12-presentation), from Poly Haven (CC0) textures at 2K (picked 2026-12-12): [weathered_plank_siding](https://polyhaven.com/a/weathered_plank_siding) for the outside walls (or [painted_plaster_wall](https://polyhaven.com/a/painted_plaster_wall)), [worn_corrugated_iron](https://polyhaven.com/a/worn_corrugated_iron) for the roof with the corrugation modelled in the mesh, [old_linoleum_flooring_01](https://polyhaven.com/a/old_linoleum_flooring_01) for the interior floor (or [worn_planks](https://polyhaven.com/a/worn_planks)) and [peeling_painted_wall](https://polyhaven.com/a/peeling_painted_wall) for the interior walls. UVs are at real-world scale. The import script skips textures already imported, so a rerun doesn't rewrite them as the ground script's did. Add the `CREDITS.md` and `LicensingRecords.md` rows with the import, and measure `stat gpu` before and after
   - The boundary's visible edge as a broken fence line and a low ridge, one piece repeated as instances. The fence uses Poly Haven's [weathered_planks](https://polyhaven.com/a/weathered_planks) (CC0) at 1K, in the same tinted direction, as one material shared with other timber dressing
- [ ] Small text at 60% interface scale: the HUD's text is then about 10 px tall at 1280x800 and 12 px at 1920x1080. A known trade-off, not a bug: the 12 px floor in [HUDDesign.md](Design/HUDDesign.md) holds at 100%, and @DunderGG asked for 60% when the old, larger cards covered too much of the farm (2026-12-15). The cards are smaller since 2026-12-18, so at the milestone 2 play-test check on the handheld whether 60% is still wanted, or whether a higher minimum reads better

### 4.7 Starting and testing the slice

What the slice's "done when" needs besides its features: a player who can start a game without the console, and the play-test that judges it (roadmap reviews, 2026-11-24 and 2026-12-24). In the order to do them.

- [ ] A day-one test before the slice play-test: one person who hasn't seen the game plays a packaged build from the title screen to the first sleep, with nobody helping, on @DunderGG's own PC, since nobody gets a copy before Unreal Engine 5.9. The title screen, HUD layout and Hob's dialogue are ready. It shows what the tutorial must teach before it is written. The sheet records what they did, not what they say they did: found the seeds and the item in hand, noticed dry and contaminated soil, noticed Hob, went to bed (2026-11-26, [RoadmapSuggestions.md](RoadmapSuggestions.md) item 2). The sheet and how to run the session are in [DayOneTest.md](DayOneTest.md)
- [ ] Move to Unreal Engine 5.9 (released 2026-12-10), as a task of its own on a clean main. It is a requirement, not a nicety. The [license that came with 5.8](https://www.unrealengine.com/eula/unreal) (Update 22, section 6(c)) names the GPL as a license the engine may not be combined with. The [one that came with 5.9](https://www.unrealengine.com/eula/unrealengine) (section 2) leaves the rest of a product to its author to license, and each engine version keeps the license it shipped with (section 8(a)). So nobody gets a copy of the game before the move (an AI's reading of the public texts on 2026-12-24, not legal advice)
   - Wait for the 5.9.1 hotfix if it is close, but don't start the benchmark or the beauty pass on 5.8
   - Every PC moves at once: a project saved in 5.9 doesn't open in 5.8. Push main first, then keep a tag of the last 5.8 commit
   - Read the release notes against what the game uses (Common UI, Enhanced Input, the Gameplay Ability System, Niagara, the Landscape), build with no new warnings, run the whole suite and the off-screen input areas, package once, and compare a set of beauty shots before and after
   - Update what names 5.8: `Vestige.uproject`, `README.md`, `CONTRIBUTING.md`, [Setup.md](Setup.md), `Tools/VerifyVestige/Engine.ps1` with its test, and `AGENTS.md` and the agents' files with @DunderGG's yes. Guides that cite 5.8's source get a second look only where the release notes touch their system
   - Read the new license once more at that point and write what changed in [LICENSING.md](../LICENSING.md), with @DunderGG's yes
   - Add a copy of the new license to the repository: from 5.9 it must travel with Epic's template files (section 3)
   - Settle the license of our own changes to those files, which the new license seems to put under Epic's terms ([open question](../LICENSING.md#what-we-checked-and-what-we-dont-know))
- [ ] A small pause menu: Escape or the gamepad Menu button opens Resume, Settings, Quit to title and Quit to desktop. The farm has no way out today but Alt+F4. The game saves only on sleeping, so both ways of quitting say that today isn't saved yet. Rebinding, accessibility and save slots stay in [section 6](#6-before-a-public-release). Lane C: a new screen, and the first way back to the title, where the clock, the fields and the save registry still hold the unsaved day. Test that Quit to title followed by Continue gives the last saved morning, and by New game a fresh farm
- [ ] A record of the season: one owner keeps the counts nobody keeps today (crops harvested and coins earned each day, bedtimes, late nights, the day of each first). It listens to the events that exist, and reads Hob's trust and the farm's firsts from their owners (`UVestigeRelationshipComponent`, `UVestigeMilestoneSubsystem`) instead of saving a second copy; a first that isn't tracked yet, such as watering, is a new milestone tag. Two things read the record, so it is built once: the recap below, and a text file a play-test build writes on the tester's own PC, with the commit it was built from and the graphics quality used. The file stays there until the tester sends it; the game never sends anything itself. Lane C: a new owner and saved data
- [ ] A small recap after the last night of the season: the harvest, the coins, Hob's trust and a line from Hob, then the first morning of summer. Nothing can be planted in the slice's summer, so without it the season ends on an empty field, just when the tester is asked whether they want another. @DunderGG put it off on 2026-11-14 because there was no screen or menu to build it on; both exist now ([GameDesign.md, section 14](GameDesign.md#14-decision-log))
- [ ] Simulate the season before spending testers' hours on it: an automated run of 28 days through the real rules, once as an ordinary player and once as a careless one, checked against the budget in [GameDesign.md, section 9](GameDesign.md#economy). It shows that the rules give the budget; whether real players land near it is still the play-test's question ([section 9](GameDesign.md#economy), "Play-test check"), which the season's record answers
- [ ] What must go out with every build: the GPL text with the Unreal exception, the asset license, the credits with a link to the source, which is the tagged and pushed commit the build was made from ([LICENSING.md](../LICENSING.md)), Epic's required notices, and a short end-user license for the engine part. That license must not limit anyone's GPL rights to the game's code. The wording needs @DunderGG's yes
- [ ] A repeatable benchmark run, so the measuring PC and the laptop measure the same thing ([Architecture.md, section 10](Architecture.md#checking-the-budget-without-the-target-hardware)): a script in `Tools/` that starts a staged packaged build with [PerformanceBaseline.md](PerformanceBaseline.md)'s command line and a named machine profile (measuring PC at 1920x1080 High; laptop at 1920x1080 High and at 1280x800 Low and Medium), reads the CSV and prints the frame, the game thread, the GPU frame and its costliest passes against that machine's scaled limits. The laptop runs a copy of the staged build, so it needs no engine. Today the run is a command line typed by hand. Part of the automatic performance run in the "Automate the play-tests" item ([section 3](#3-housekeeping)), done first because the milestone 2 play-test needs it (2026-12-05)
- [ ] At the milestone 2 packaged build, capture `BenchmarkField 20 Base.Turnip` as [PerformanceBaseline.md](PerformanceBaseline.md) describes and compare with its latest rows to check the ripe crop glow's cost: if the base pass grows by more than 0.1 ms at 1920x1080 High, revisit the glow ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md); a before/after pair needs no revert if a capture of the parent commit's package exists, otherwise note the other changes since the last rows; reviewer, 2026-11-29)
   - The same capture checks the lighting set-up's GPU frame against the measuring PC's 3.7 ms at High: off-screen editor runs read 3.72 and 4.10 ms on 2026-12-11, within their noise of about 0.4 ms. If the packaged frame is over, cut in [Systems.md, section 29](Systems/29-Lighting.md)'s cut order; its cloud step changes the look and goes to @DunderGG first
- [ ] The milestone 2 beauty pass: run `Tools/Take-BeautyShots.ps1 -Inbox` before the slice play-test, after the farm's lighting and look set-up above and the screenshot art pass ([4.6](#46-interface-and-input)), since a trial run on 2026-12-11 showed the blockout's grid floor and the template mannequin in every shot. Adjust `Tools/BeautyShots/shots.json` to the dressed farm first
- [ ] The slice play-test, which ends the milestone: a packaged build, two or three people who haven't seen the game, a sheet with one line per goal in [GameDesign.md, section 13](GameDesign.md#next-vertical-slice) (what they did, where they got stuck, without help from the person watching), and a round of fixes from what it finds, each a roadmap item
   - The sheet also asks whether the four farming actions feel satisfying (feel pass, 2026-11-26)
   - Plan for the hours: a season is 28 days of up to 16 minutes, so 4 to 7 hours for each tester. Nobody can watch all of that. Watch the first day, then let them play their own copy at home over about a week and send back the season's record and the sheet. That needs Unreal Engine 5.9 and the licenses above first

## 5. Milestone 3 and later

Milestone 3 has its plan below. After it, the groups are roughly in the order from [GameDesign.md section 13](GameDesign.md#13-scope-and-milestones), and each becomes a milestone with a short plan when we get to it.

### Milestone 3 plan: one town loop

Planned when the slice play-test has been read, not before; until then this is the intended shape (2026-12-24, from [RoadmapSuggestions.md, item 4](RoadmapSuggestions.md#4-reorder-milestone-3-around-a-complete-town-loop)). It proves that a town is worth walking to, with one of everything instead of the whole cast. The items marked with a group are parts of that group's larger items, which stay open there.

- [ ] Before planning it: settle the story's size for the first release ([LoreAudit.md](Spoilers/LoreAudit.md) L-57; a cut is proposed and needs @DunderGG's yes) and confirm or change the recommended in, later or out for each feature in [RoadmapSuggestions.md, item 18](RoadmapSuggestions.md#18-decide-in-or-out-on-common-genre-features), so nothing is written or designed that won't be in it
- [ ] Two maps and the way between them: the farm and a first street of the town ([The robot town](#the-robot-town))
- [ ] One resident with a daily schedule, gifts, one request and one personal event ([The robot town](#the-robot-town)), on shared calendar data that festivals and later residents use too ([item 5](RoadmapSuggestions.md#5-add-a-resident-calendar-and-availability-system)). Their talk mentions at least two things the player has done ([item 27](RoadmapSuggestions.md#27-let-characters-remember-what-the-player-did))
- [ ] A small objective model with a list the player can open ([item 3](RoadmapSuggestions.md#3-add-a-town-objective-and-journal-system)), and one facility repaired through it that visibly changes the town. This first repair asks for crops and coins, since materials come with gathering
- [ ] The store building, which replaces the farm's dispensers ([The robot town](#the-robot-town))
- [ ] Crops for a second season and one complete festival ([Seasons and weather](#seasons-and-weather), [item 10](RoadmapSuggestions.md#10-implement-one-complete-festival-before-expanding-seasons))
- [ ] A play-test of the loop: is the walk pleasant, is the resident worth seeking out, does the repair feel like progress

Not in it: weather, energy, land health, combat, survival needs and romance. The player's own character model and [character creation](#the-farmer) are a separate job for the artist that can run beside it, and it doesn't wait for them. Right after it come one gathering loop ([item 7](RoadmapSuggestions.md#7-add-one-first-release-gathering-loop)) and storage with one processing step ([item 8](RoadmapSuggestions.md#8-add-shared-storage-and-a-small-processing-loop)), since larger repairs and crafting need materials.

### The farmer

- [ ] A player character more appealing than the Unreal template's mannequin, in the game's style (@DunderGG, 2026-11-25): a concept with the game designer, then a rigged mesh by the artist and its animations (idle, walk, run, jump, tool uses). A large job, so it comes after the slice play-test. A cheap stopgap before then, if screenshots need it: a restyle of the mannequin (our materials and colours, a hat or overalls as attached meshes) that keeps its skeleton and animations
   - With the real rig, the farm action montages crouch with the hips and thighs instead of an upper-body bow, so the hand reaches the soil; and the watering pour, now about 0.56 m ahead at the tile's near edge, spawns at the can's rose socket once the can mesh has one, or the reach goes about 10 degrees further (art review of the montages, 2026-12-09)
- [ ] Character creation between New game and the first morning: the player's name and look (skin, hairstyle, hair and eye colour, outfit with tints, presets), as content mods can extend and saved with the game. Proposal in [CharacterCreationDesign.md](Design/CharacterCreationDesign.md), revised 2026-12-07; it needs the character above, the title screen ([4.7](#47-starting-and-testing-the-slice)) and the full design flow before any code. `Art/Blender/make_sleeper.py`, committed with the first draft, gets its art review then

### Seasons and weather

- [ ] All four seasons (spring, summer, autumn, winter) of 28 days each
- [ ] More crops for each season
- [ ] Weather: clear, rain that waters crops, dust storms, and radiation storms that raise tile radiation
   - Clear days after rain lower the height fog enough to show the far range's ridges and the dam ([the land beyond the farm](Levels/HomeFarm/Backdrop.md#haze-and-the-time-of-day)), through the haze's one owner
- [ ] Hob's passing lines on rain, once there is weather, and on withered crops, once a second season has crops: the same passing-line data, a new trigger each (left out of the first passing lines on 2026-11-27)
- [ ] A forecast for the next day, read by the robot weather broadcaster
- [ ] One festival per season in town
- [ ] Crops that regrow, or span several seasons
- [ ] The full end-of-season recap, grown from the slice's small one ([4.7](#47-starting-and-testing-the-slice)) by what the play-test shows (@DunderGG, 2026-11-14)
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
   - Partly built: the title screen travels to the farm through `OpenLevel`, and a zone is a data asset that names its map (`UVestigeZoneData`, `DA_Zone_Farm`). Still to do: the owner for travel, the town's zone asset and the loading screen (2026-12-24)
- [ ] The robot town map
- [ ] Validate the read-only level survey (`EditorScripts/SurveyLevel.py`, written with its helper tests on 2026-11-21) in the editor, on `L_Farm` and on a structurally different or empty map. The technical design is in [Systems.md, section 23](Systems.md#23-editor-scripting); the deferred tools are in [Docs/Levels/Scripts/README.md](Levels/Scripts/README.md).
- [ ] Decide what to do with `Content/Maps/L_TestMapEmpty.umap` (added for manual `SurveyLevel.py` testing, unreferenced in code, scripts or docs): keep it as an explicit test map excluded from packaged builds, or remove it once the open `SurveyLevel.py` validation item above is closed (found in codebase review, 2026-12-05)
- [ ] Add a level designer agent (`vestige-level-designer`) with the second map: it lays out maps from the design (paths, landmarks, where things are placed, sight lines from the game camera), within the performance budget and the content rules. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)
- [ ] Add a UI designer agent (`vestige-ui-designer`) before the journal, the calendar and the shop screens: it designs screens and the HUD for the player (layout, readability at a distance, gamepad navigation, accessibility, the pre-war interface style in [GameDesign.md, section 12](GameDesign.md#12-presentation)) before the architect designs them in UMG and Common UI. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12, for the first menu; the title, the settings and the bag were built without it)
- [ ] Townsfolk with schedules, likes and dislikes, and their own backstories (starting with the administrator, the clinic robot, the mail carrier, the engineer and the weather broadcaster)
   - Before the first one is modelled: redraw its concept sheet as [CharacterModelDesign.md](Design/CharacterModelDesign.md#3-what-a-concept-sheet-has-to-show) asks, in its maker's outline and colours, and decide with the architect the skeleton that walking robots share
- [ ] Gifts, requests and personal events
- [ ] Romance, dating and marriage with robots and humans; a partner moves to the farm
- [ ] Recruiting befriended robots to work on the farm
- [ ] Town restoration, the main story: repair the water pump, power, clinic and market, each unlocking something new
- [ ] Shops
   - A proper store building to visit replaces the farm's seed dispensers from the vertical slice (@DunderGG, 2026-11-22, [GameDesign.md section 9](GameDesign.md#economy))

### Progression

- [ ] Skills that level up by doing: farming, engineering, scavenging, combat. Design them together with the tech tree, once it is settled how much a skill lets the player choose ([GameDesign.md, section 15](GameDesign.md#15-open-questions); a few real choices are recommended, [RoadmapSuggestions.md, item 26](RoadmapSuggestions.md#26-give-each-skill-a-few-real-choices)). First settle whether tech tree nodes need engineering levels, since [GameDesign.md, section 9](GameDesign.md#9-progression) says both that they do and that skills are never a gate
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
   - With them, the midnight warning says "it's dangerous out now", as [GameDesign.md, section 5](GameDesign.md#5-time-days-and-seasons) has it
- [ ] Losing a fight: wake at home with a penalty
- [ ] The first wasteland zone
- [ ] Scavenging for materials
- [ ] A companion in the field: Hob first, later other befriended robots, following the player and helping ([GameDesign.md, section 8](GameDesign.md#robots)). Designed there from the start and missing here until 2026-12-24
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
- [ ] Mod support: base content as a Game Feature plugin, loading mods from a folder, load order, a mod kit, letting mods override base content, and letting a mod add offers to an existing shop, such as a seed to `Base.FarmShop` ([Systems.md, section 26](Systems/26-Shops.md))
- [ ] Co-op multiplayer, which needs its own design and changes to the architecture
- [ ] Investigate AI-generated voice acting for the written dialogue. Lines are generated during development and shipped as ordinary audio files, never generated while the game runs (original item, 2026-11-15; investigation updated 2026-12-02).
   - **Cost direction:** prefer free local generation; paid voice services are outside the current scope (@DunderGG, 2026-12-02). ElevenLabs is not suitable for this requirement: its [free-plan recordings cannot be used commercially](https://elevenlabs.io/docs/help-center/legal/can-i-publish-the-content-i-generate-on-the-platform), and subscribing later does not retroactively license them. Paid plans allow commercial use subject to their terms, excluding Beta Services. Do not retain ElevenLabs or Azure AI Speech as the assumed final-cast solution.
   - **First local candidate: [Qwen3-TTS](https://github.com/QwenLM/Qwen3-TTS).** Its documented "Voice Design then Clone" workflow designs a synthetic voice from a description, saves a reference clip and reuses it across lines; it does not require an actor's recording. It supports batch generation and WAV output. The code and [VoiceDesign model](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign) are Apache-2.0 licensed. Local generation has no service fee, but needs compute and setup; check GPU memory, speed and Windows compatibility before choosing it. Preserve the selected voice reference and generation settings for later lines.
   - **Lightweight alternative: [Kokoro](https://huggingface.co/hexgrad/Kokoro-82M).** A small local model with supplied voices, Apache-licensed weights and [Windows installation instructions](https://github.com/hexgrad/kokoro#windows-installation); a candidate for draft read-throughs and placeholder voices. Piper remains a secondary placeholder candidate, with each voice's license checked separately. Neither is assumed to deliver the final cast's acting quality without an audition. Keep Coqui XTTS and the Windows built-in voices out of the shortlist.
   - **Audition before bulk generation:** try a few contrasting lines per character, covering ordinary conversation, excitement and sadness. @DunderGG judges voice identity, delivery, pronunciation and consistency; agents can check the files technically but cannot judge how they sound. The first investigation checked documentation only. @DunderGG then approved installing Qwen3-TTS locally for auditions (2026-12-02), and a first audition of six characters has run; [VoiceActing.md](VoiceActing.md) describes the tools, including the Whisper word check. No tool has been chosen for the game's voices yet.
   - **Production pipeline:** a batch script reads a line sheet (line ID, speaker, text, direction), names the files by line ID and normalizes their loudness. Keep the written dialogue as the source so recordings can be replaced without rewriting it.
   - **Licensing gate:** a code or model license is not by itself clearance for the output. Before any generated audio is committed, check that the selected tool, model and voice terms allow the clips to be published under CC BY-NC-SA 4.0 as well as sold in builds, record the tool and any performer's consent in [LicensingRecords.md](LicensingRecords.md) and [CREDITS.md](../CREDITS.md), and disclose the AI voices in each store's AI survey. Choosing the tool still needs the maintainer's yes; the approval to install Qwen3-TTS for auditions (2026-12-02) is not approval to create an account or generate production assets.
- [ ] Gamepads that aren't Xbox-style (Switch-style pads such as HORI's, the Stadia controller and other plain HID pads) through Unreal's GameInput plugin, which maps a raw HID pad by its USB vendor and product ID. Until then only XInput pads work on Windows, as in most PC games, and Steam Input covers the rest for players. A nice to have, not needed yet (@DunderGG, 2026-11-08, after the gamepad key hints)

### Open problems
> Anything minor we have been putting off.

## 6. Before a public release

- [ ] When localization starts, run the text gather once and re-enter in the editor any display name it misses: the potato's and cabbage's crop and item names were set from editor Python, and it isn't known whether those texts got localization keys like the ones typed in the Details panel (code review, 2026-11-13)
- [ ] Raise the art to release quality in the game's one stylized style ([GameDesign.md, section 12](GameDesign.md#12-presentation)): improve the low-poly first pass in place, keeping content IDs, sizes and pivots. Paying artists for it needs @DunderGG's yes on the money and a contract, checked by a lawyer, that gives him the copyright (or an exclusive license) and accepts public release of the sources
- [ ] Decide with the final art whether Epic gets hardware ray tracing back (`r.RayTracing`, off since 2026-11-04 while the game is developed). It costs about 50 MB of shaders and longer cooks; measure Epic on the target and on a high-end PC first ([Architecture.md, decision log](Architecture.md#16-decision-log))
- [ ] Replace the remaining Epic mannequin and animations with our own. M6 retired the template character code and input assets.
- [ ] Measure the performance baseline once on target-class hardware before a public demo or release: rent a cloud PC with a low-end consumer GPU (an RTX 2060 or the nearest offered, with a 6-core CPU, [Architecture.md, section 10](Architecture.md#budget)) for one session, run the repeatable benchmark off screen there, and correct the measuring PC's scale factor from the result. It costs money, so @DunderGG says yes to the rental at the time. Until then the target's numbers are estimates from his PC, which has about three times its GPU, checked against scaled limits ([CodeReview.md, H8](Reviews/CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target); 2026-12-05)
- [ ] Add a performance analyst agent (`vestige-performance`) if the benchmark run ([4.7](#47-starting-and-testing-the-slice)) and one agent reading it aren't enough once the town and bigger fields arrive: it profiles the packaged build with Unreal Insights and CSV captures, compares the frame against the budget in [Architecture.md, section 10](Architecture.md#10-performance-by-design) and [PerformanceBaseline.md](PerformanceBaseline.md), and finds what costs the most ([CodeReview.md, H8](Reviews/CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target)). Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)
- [ ] Scale the sun's step with the shadow quality: a console variable for the step, set per `ShadowQuality` level in `Config/DefaultScalability.ini` (0.05 at High and Epic, larger at Low and Medium, where small jumps are the price of cheaper shadows), with `SunStepDegrees` on the day cycle as the level's default. Part of the graphics settings, not an option of its own (@DunderGG's idea, 2026-11-05)
- [ ] The rest of the pause menu and settings, and save slots (the small pause menu comes with the slice, [4.7](#47-starting-and-testing-the-slice)). Keep the existing confirmation before replacing a save when slots arrive ([CodeReview.md, H5](Reviews/CodeReview.md#h5--f9-deletes-both-saves-with-one-key-in-a-shipped-build))
   - Key rebinding in the settings, with Enhanced Input's user settings ([Systems.md, section 17](Systems.md#17-settings)): `bEnableUserSettings` on, the screen calls `SaveSettings()` after each remap, and the key hints ask Enhanced Input for the player's current key instead of the assets' default mappings and are rebuilt on a remap event ([Systems.md, section 5](Systems.md#5-input); found with H6, 2026-11-07)
   - Done: a first settings screen in play (2026-12-03): four volumes, graphics quality, window mode, resolution and V-sync, opened with Escape or the gamepad Menu button ([Systems/17-Settings.md](Systems/17-Settings.md))
   - Accessibility options (text size, subtitles and captions, instant dialogue text, hold-to-press alternatives)
   - Fine-grained graphics options (shadows, view distance, render scale), together with the sun step item above
   - Done: window mode and resolution wait for Apply, then a 15-second Keep or Revert confirm reverts by itself (2026-12-04, asked by @DunderGG after playing it)
   - Pick the first graphics quality on a handheld (the hardware benchmark or a device profile), measured on the device
- [ ] Turn save compatibility on at the first public build: a version per saved owner, with upgrades from then on ([CodeReview.md, H4](Reviews/CodeReview.md#h4--save-upgrade-code-for-a-game-nobody-else-has-played))
- [ ] A length and checksum in the save file, checked before anything is parsed. Today a cut off file or another kind of file is refused, but bytes changed inside a whole file can go unnoticed or still crash the game (a name over 1023 characters, a wrong property size, a huge count). It changes the file format, so it needs a design, and is cheapest before players have saves
- [ ] Music and sound effects. Sound polish waits until the game's basic functionality is in, so milestone 2 builds the season loop first and the HUD's text carries the feedback meanwhile (@DunderGG, 2026-11-22). The audio set-up and the agent stay, so a sound can still go in early where a feature needs one. The first exception: the four farming actions and the morning payout get their sounds in the feel pass ([4.6](#46-interface-and-input), 2026-11-26). Which sounds, with each one's trigger, mood and status, is the [sound list](Systems/14-AudioSounds.md); its batches are made as below, each sound with its listening check, and a new sound gets a row there instead of an item here (2026-11-29)
   - Water and equipment: drawing water and the sprinkler. The well splash uses a recorded pour ([sound list](Systems/14-AudioSounds.md), 2026-12-01)
   - Footsteps and movement
   - World ambience: the farm has daytime breezes and robin calls, and quieter breezes with distant owl calls at night ([sound list](Systems/14-AudioSounds.md), 2026-12-02)
   - Farming and interaction cues: refusals, interacting, contamination and Hob's dialogue. The shipping bin uses a recorded thud ([sound list](Systems/14-AudioSounds.md), 2026-12-01)
   - Music: the first Farm morning cue is in the slice for a listening check. Next come two more morning cues, since a season has 28 mornings, with a way for `AVestigeFarmMusic` to choose between them ([MusicDesign.md](Design/MusicDesign.md#next-pieces), 2026-12-24). The rest of the score and the sounds the list marks *later* come with the systems they belong to
   - **A better way to make the music** (@DunderGG, 2026-12-23). Compared by ear on 2026-12-24: @DunderGG chose scores played on [recorded instruments](Systems/14-Audio.md#making-music) for the title theme and the morning cue, and later pieces are made the same way. Still open: whether to also try an AI music tool, which needs his yes first ([CONTRIBUTING.md](../CONTRIBUTING.md#11-licensing-and-credit)), and whether a composer writes the main theme before release
   - Submixes of our own (architect, with music and ambience): a small chain under the main submix for effects, music and ambience, with the reverb and dynamics a game this size needs, designed from Lyra's submix set-up and Epic's submix documentation, as [14-Audio.md](Systems/14-Audio.md) lists them as not built (@DunderGG, 2026-11-29)
   - Loading behaviour once the sound set grows: today every effect is *Retain On Load*, right for a few short one-shots that must play without delay; when there are dozens of sounds or long ones, measure memory and move all but the latency-critical ones to the engine's default stream caching, recording the rule in [14-Audio.md](Systems/14-Audio.md) (@DunderGG, 2026-11-29)
- [ ] Settle how many feedback messages the HUD shows at once (Project Settings > Game > Vestige HUD; five while the game is being built, 2026-10-30)
- [ ] Final names for the game, the world, the town, the coin, the caretaker and the robot makers
- [ ] Settle the [open licensing questions](../LICENSING.md#what-we-checked-and-what-we-dont-know), each before the point its row names. An AI's reading of the public sources replaced the lawyer's check on 2026-12-24
   - Ask the volunteers the table names about the additional permission and the contributor terms, and Epic whether it accepts GPL game code with that permission. Asking is free; each message needs @DunderGG's yes before it is sent
   - Write the wider AI disclosure for the first store page: Steam also asks about the dialogue and item texts, the music and sounds, and the models and textures built by AI-written scripts. Decide in it whether to name Google Gemini for the emblems on the farm's two dispensers: they are modelled after Gemini concept images, with no pixels copied (art review, 2026-12-23). New wording needs @DunderGG's yes
- [ ] End the pause on outside code and art, after the move to Unreal Engine 5.9 ([4.7](#47-starting-and-testing-the-slice))
   - Check the [contributor terms](../CONTRIBUTING.md#contributor-terms) against the new engine license, and say in them which license a change to one of Epic's files gets. New terms are a new version, with @DunderGG's yes
   - Take the notes out of `README.md`, `CONTRIBUTING.md`, `LICENSING.md` and the pull request template
- [ ] Packaged builds and store pages
   - An on-screen keyboard for typing on a handheld PC (the player's name in [character creation](Design/CharacterCreationDesign.md#14-screen-and-controls)): Unreal's own does nothing on Windows, so it is the store's, through its SDK, a new dependency for @DunderGG's yes
- [ ] Add a release engineer agent (`vestige-release`) before the first public build: it packages and checks builds (cook warnings, Shipping-only problems, save compatibility, the licensing files that must ship with the build) and keeps the release checklist. Made like the other agents, with @DunderGG's yes on its instructions (asked by @DunderGG, 2026-11-12)

### Title screen polish

The [first pass](RoadmapArchive.md#47-starting-and-testing-the-slice) works for the day-one test. Before release, give players a glimpse of the farm and a quiet moment to settle in before they start (@DunderGG, 2026-12-23).

Follow the [title screen design and step-by-step implementation guide](Design/TitleScreenDesign.md) for the build order, animation study, asset preparation and acceptance checks. Use the [title screen mockup](../Images/ConceptArt/TitleScreen-Concept-Codex.png) as the visual reference for the composition, lettering and controls. It shows a returning player with Continue selected. Build the screen in three separate layers, from back to front, so the scenery can move while the logo and controls stay sharp and readable at different screen sizes.

**Startup, music and navigation**

- [ ] **Keep startup light.** Build the view for the [title map](Systems/20-MapsAndMenus.md) without loading the playable farm. Make the choices usable as soon as the screen appears. Compare time to first input and idle frame cost with the first pass on the target hardware.
- [ ] **Test the wait before the farm opens.** Cover a travel failure and a farm file that appears during the 0.25 s the [title music](Systems/14-Audio.md#title-music) takes to fade. The input tests run without sound, so they never wait. This needs a test hook for the title HUD's timer (2026-12-24).
- [ ] **Check the finished screen in a packaged build.** Try a first launch and a return visit with mouse, keyboard and gamepad. At 1280×800 and 1920×1080, check that the artwork still frames the choices, the current selection stands out without relying on colour alone and the largest interface scale leaves every choice and confirmation readable. Listen through a full loop and the transition to the farm.

### Look and interface polish

Moved out of the slice on 2026-12-24 ([decision log](DecisionLog.md)): none of it helps a first-time player understand or finish the season. An item comes back into a milestone when a play-test asks for it, or when it is cheap beside work in the same place. The land beyond the farm goes first, together with the town's map, since both show the same town.

- [ ] The land beyond the farm, as [its plan](Levels/HomeFarm/Backdrop.md) decides (2026-12-05): four rings past the Landscape's edge, the near land (valley floor, pylons, two ruined farmsteads, a solar field), the middle distance (the town's silhouette east, the broadcast tower's hill west-north-west), and a mountain range in the north only, from the region sketch in `Docs/Spoilers/Region.md`. Low-poly Nanite meshes with one shared vertex-colour material, made by the artist as Blender scripts and placed by `EditorScripts/PlaceFarmBackdrop.py`; collision and distance-field lighting off, Cast Shadow off on the small pieces and the landforms' shadows decided by a look check and a measurement; the town's lamps read `MPC_World.NightFade`; at most 0.15 ms on the measuring PC, measured in Standalone. After the Landscape and the lighting item's measurement. Lane B with the art flow (no class, data asset, parameter, light or timer; any of those makes it Lane C). The ruined city's skyline waits for weather's clear days
- [ ] The road towards the town as a road strip or a spline mesh laid on the Landscape, with Poly Haven's [road_damaged](https://polyhaven.com/a/road_damaged) (or [worn_asphalt](https://polyhaven.com/a/worn_asphalt); both CC0). Measure the added geometry against the [shared pass budget](Systems/30-Landscape.md#cost-and-measuring).
- [ ] Ambient effects that tell the player something or set the mood (@DunderGG asked for more effects, 2026-12-05): the farmhouse window glowing warm at night from its existing light (a glowing pane, no new light); wind-blown dust wisps across the yard and dust motes in the window's light (later thinning with the haze as land health rises); small birds crossing at dawn with the robins' calls and one owl at dusk; one blinking red light on a distant mast (emissive only, no light; the broadcast tower of [the land beyond the farm](Levels/HomeFarm/Backdrop.md), made with it); the dead grass swaying in the wind, with its World Position Offset disable distance ([Systems.md, section 29](Systems/29-Lighting.md)). Each is a GPU Niagara system or a material, placed as level content, under about 0.1 ms on the measuring PC, culled with distance and lower at lower `fx.Niagara.QualityLevel`. Not these: fireflies or spores (glow means ripe or mutated, [Systems.md, section 15](Systems/15-EffectsAndFeedback.md)), heat shimmer, lens dirt or screen raindrops (cost, blur the cues, differ per level), cel shading or outlines (an art-direction call); weather effects come with weather
- [ ] Low priority, only if the machines look too clean beside the textured house: optional shared wear detail in `M_Prop`, a 1K normal and roughness from Poly Haven's [painted_metal_shutter](https://polyhaven.com/a/painted_metal_shutter) (CC0) at low strength, with each prop's palette colour kept
- [ ] Once packaged profiling shows room for added ground work, try sparse, shadowless gravel clusters along paths using Landscape Grass. Judge depth from the player camera and remeasure before adoption.
- [ ] A moon with its own orbit: today the moon is always full and exactly opposite the sun, so it rises at the horizon at 20:00 and sets at 06:00. Instead it follows a lunar cycle, rising about 50 minutes later each day with phases to match (new moon near the sun and dim, full moon opposite), so most nights it isn't on the horizon at sunset. The phase cycle's length (against the 28-day season) and how dark a new-moon night gets are game design calls for the game designer; with the star rotation item below, so the moon and stars move together (@DunderGG, 2026-11-30, after the sun and moon play-test)
- [ ] The stars turn through the night, about the celestial pole, as a rotation of the night sky material's lookup driven by the time of day; with the moon item above, so the moon and stars move together (architect and art reviewer, 2026-11-28)
- [ ] Sharp stars: draw each star in `M_NightSky` as a crisp dot at screen resolution instead of sampling the blurred 4096x1024 star map (about 11 texels per degree against about 20 screen pixels per degree at 1080p, so stars look soft; @DunderGG, 2026-11-28: "they look blurry"). The generator writes a small data texture (per cell: a star's offset, brightness and colour) and the material computes the dot's distance per pixel, so stars stay sharp at any resolution for less memory; same variant B sky, seed and fade. Rejected: an 8K map (10.7 MB, still soft)
- [ ] Find why an **Is Sky** material doesn't draw in Play in Editor, then decide whether the stars move into an Is Sky dome (stars in the sky itself, behind the clouds exactly, and in the sky light's view): `M_NightSky` as an Is Sky dome never drew on @DunderGG's UE 5.8 editor, silently, and the stars became an additive layer instead ([Systems.md, section 4](Systems/04-Time.md), the pitfall on Is Sky). Repro, from the investigation of 2026-11-28 (its probe script and runs are not kept, so this is the record): the real editor, L_Farm, Play in Editor, `SkipToTime 2300`; put a one-node Is Sky material (Unlit, Opaque, Two Sided, Emissive a constant) on the placed `AVestigeSkyLighting`'s dome from Python. Constants (5,0,0), (3,3,3), (0,5,0), (0,0,3.5) and (0,0.5,4) and a screen gradient drew; (3,0,0), (0,3,0), (0,2.5,0) and (2,2,0.5) never did, from a clean shader cache too (`-ddc=Cold`), with no compile error (`r.ShaderDevelopmentMode=1`), not fixed by `r.PSOPrecaching=0`, `r.PSOPrecache.ProxyCreationStrategy=0` or `r.ShaderCompiler.JobCacheDDC=0`. Engine: `FSkyPassMeshProcessor::AddMeshBatch` (SkyPassRendering.cpp) keeps an Is Sky material only when `GetBasePassShaders` finds its shaders, else falls back to the default material, which the sky pass doesn't draw. Next steps: a GPU capture of one frame (is there a SkyPass draw?), then a cooked Development build of L_Farm at 23:00 (cooks build full shader maps); if it fails cooked too, report it to Epic with the constants above (architect, 2026-11-28)
   - Try the repro on Unreal Engine 5.9 first ([4.7](#47-starting-and-testing-the-slice)): a new engine version may have fixed it (2026-12-24)
   - 2026-11-30: that repro ran with the Third Person template's sky sphere (`SM_SkySphere` with the Is Sky `M_SimpleSkyDome`) still in `L_Farm`; it was removed with the sun and moon item, so retry the repro first before the GPU capture (reviewer, 2026-11-30)
- [ ] Test the sky dome's `BeginPlay` write of the kept star fade directly: put the dome on a plain actor, set a fade before `DispatchBeginPlay` and read the dynamic instance's `StarFade` (reviewer, 2026-11-28; today's test covers it only indirectly). With it, call `modify()` before `set_material` in `EditorScripts/SetUpNightSky.py`
- [ ] Move the stars' fade into `MPC_World` once the ripe crop glow has made it: `AVestigeSkyLighting` writes `StarFade` there beside `NightFade`, and `M_NightSky` reads it, so the dome no longer keeps a dynamic material instance for one scalar ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md), the rule on world values; reviewer, 2026-11-29). Mark the 2026-11-28 star entry's rejection of a collection as partly replaced in the decision log
- [ ] The HUD clock shows every game minute instead of 10-minute steps (@DunderGG, 2026-11-07). At 40 real seconds per game hour the shown time changes about every 0.67 seconds
   - Cheap: the HUD reads the time each frame and rebuilds the clock text only when the shown time changes, so the change is `VestigeHudClock::StepMinutes` in `VestigeHUD.cpp` set to 1, a short text rebuilt about 1.5 times a second. Since [M7](Reviews/CodeReview.md#m7--game-time-events-run-on-real-time) (2026-11-11) the clock broadcasts `OnMinuteStarted`, so with this item the HUD sets the date and the clock from that event and the day events instead of from `AVestigeHUD::Tick`, and stops ticking
   - The 10-minute step was chosen so the clock doesn't flicker every game minute, so check in play that the moving minutes don't distract. Update the clock line in [PlayTest.md](PlayTest.md)
- [ ] A held mesh for items that aren't tools (a turnip in the hand), with the meshes for the new crops
- [ ] A mesh for the seed packet, which the placeholder item icon models as a simple shape in `Art/Blender/make_item_icons.py`; re-render the icon from the real mesh (art review of the icons, 2026-11-28)
- [ ] Camera shake and gamepad rumble on the four farming actions, only if the slice play-test asks for them (feel pass, 2026-11-26)
- [ ] Hovering motes for ripe crops, as the design lists under Later ([GameDesign.md, section 12](GameDesign.md#12-presentation), "Ripe crops glow"): the rim glow is small from the far game camera (a mixed field of ripe, growing and withered turnips at 1280x800, 2026-11-29, tuned to strength 3.0, exponent 2: clear from the near camera, small from the far one), so if the play-test finds it too faint, add one Niagara system per field fed the ripe tiles' positions when the field changes, before raising `RipeGlowDayStrength` (test author, 2026-11-29)
- [ ] The well's rust crust reads as a neat painted collar from the game camera: give it a ragged top edge or a lopsided patch when the well gets another pass (art reviewer, 2026-11-20)
- [ ] A cheap fill light for characters at Low: indoors at Low the farmer reads as a near-black silhouette, since Low has no Lumen GI and its sky light is now occluded by distance field AO ([Systems.md, section 29](Systems/29-Lighting.md), Known deviations). Find the cheapest fix that keeps the room dark (for example the farmhouse light's indirect or specular contribution, a character-only lighting channel light, or a small ambient term in the characters' materials), measured at Low with `Tools/BeautyShots/look_check_low.json`; not a sky light change, which would light the room through the roof again (found in the lighting setup, 2026-12-11)
- [ ] Look again at screen-space reflections at High once the art pass brings wet or glossy surfaces (the well's water, metal, glass): SSR is off at High because the blockout's matte surfaces showed no difference ([Systems.md, section 29](Systems/29-Lighting.md), reflections). Rerun `Tools/BeautyShots/look_check.json` with `r.SSR.Quality 2` in a shot's console line and turn it back on in `ReflectionQuality@2` if a reflection reads (2026-12-11)
- [ ] The rest of the devlog capture kit: a cheat command in `UVestigeCheatManager` that hides and shows the HUD for clips, and a short note in `Docs/` on a season's time-lapse of the field (`SkipDay` with a fixed camera). `Tools/Take-BeautyShots.ps1` takes the stills without the HUD since 2026-12-11. A real photo mode stays a later decision ([RoadmapSuggestions.md](RoadmapSuggestions.md) item 18)

## 7. Open decisions

Collected from the other documents. Each one is settled in its own document and decision log.

- **Land health:** one value per map or varying across it, how fast it changes, and whether damage spreads. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Energy balance:** how much charge panels give and machines use. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Mutated crops:** which effects are good and which are risky, and how often normal crops mutate. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Knock-out penalty:** what exactly is lost. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Multiplayer:** shared farm or separate farms, shared clock and sleep. ([GameDesign.md](GameDesign.md#15-open-questions))
- **A pet:** whether there is one, and whether it is a robot or a mutated animal. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Fishing:** out, after the first release, or part of the first release's gathering loop. ([GameDesign.md](GameDesign.md#15-open-questions))
- **The first release's size:** whether combat, survival needs and the wasteland zones are in it or follow in an update. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Common features of the genre:** fourteen of them, each with a recommended in, later or out. ([RoadmapSuggestions.md, item 18](RoadmapSuggestions.md#18-decide-in-or-out-on-common-genre-features))
- **Skills:** small bonuses only, a few real choices, or a full skill tree. ([GameDesign.md](GameDesign.md#15-open-questions))
- **Names:** the game, the world, the town, the coin, the caretaker, the robot makers. ([Lore.md](Spoilers/Lore.md#14-open-questions))
- **Story:** the sibling's survival path, role and whether the story ever says who struck first. ([Lore.md](Spoilers/Lore.md#14-open-questions))
