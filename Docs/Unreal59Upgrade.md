# Moving to Unreal Engine 5.9

The plan for the roadmap item "Move to Unreal Engine 5.9" ([Roadmap.md, 4.7](Roadmap.md#47-starting-and-testing-the-slice)). Written 2026-12-25, before anything was installed or built. When the move is done, delete this file: the decision log and the roadmap archive keep the record.

## 1. The short version

- **Move after the day-one test, and don't wait for 5.9.1 by default.** Try the move in a separate copy first. If that trial is clean, move on 5.9.0 and take 5.9.1 as a normal hotfix later. Wait only if the trial hits an engine bug we can't work around.
- **Nothing found so far blocks the move.** The likeliest trouble is in our editor-only tools, the input of the menus, and shadows at Low and Medium.
- **The game's data is at risk only when an asset is saved.** An asset saved in 5.9 doesn't open in 5.8. Until the first one is committed, going back means changing one line in `Vestige.uproject` back.
- **@DunderGG's part** is in [section 5](#5-what-dundergg-does): install the engine, allow the separate copy, add one Visual Studio component, push, say yes to the changed rule and license texts, and look at the result.

### Why not wait for 5.9.1

5.9 came out on 2026-12-10. No date for 5.9.1 was found on 2026-12-25. The first hotfix came about ten weeks after 5.6, three weeks after 5.7 and six weeks after 5.8. The same spread puts 5.9.1 anywhere from the end of December to the middle of February.

The only fix we found promised for 5.9.1 is for web games on iPhones, which we don't make. Epic's list of known issues couldn't be opened, so the trial reads it before this decision is final. A hotfix installs over 5.9.0 without converting the project again. So waiting costs weeks of art and tests made on the wrong version, and gains only an unknown list of fixes. The trial tells us whether we need them.

| When the day-one test is done | Do this |
|---|---|
| 5.9.1 is out | Update to it, rerun the trial's checks, move |
| 5.9.1 isn't out and the trial is clean | Move on 5.9.0 |
| The trial hits an engine bug with no reasonable workaround | Stay on 5.8. Report the bug to Epic, carry on with work that doesn't depend on the engine version, such as the tutorial's design and texts, and try again on 5.9.1 |

## 2. What was read, and what wasn't

Epic's [5.9 release notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes) couldn't be opened from the cloud session that wrote this. The findings come from search excerpts of that page and from other sites. **Step 1 of the trial reads the page in full.** Each finding below says where it comes from:

- **Epic:** an excerpt of Epic's own notes or documentation.
- **Other:** another site only, so check it.
- **Guess:** no source says so; it follows from how our code uses the engine.

Nothing was found on these, which doesn't mean nothing changed: Enhanced Input's saved key settings, Audio Modulation, CQTest, the Landscape's editing functions, the widget editing functions, exposure, and the newest build settings version.

## 3. What is likely to break

Most likely first.

| Change in 5.9 | What we have | What to do |
|---|---|---|
| Niagara, widget and Landscape editing functions may have changed (Guess; Epic says 5.9 widened what Python reaches in Niagara and UI) | `VestigeEditor` calls `UNiagaraExternalEditUtilities`, `FWidgetBlueprintOperationUtils` and the Landscape import. These are editor internals, so a changed signature stops the editor build | Fix the calls in `Source/VestigeEditor/`. The burst effects, widgets and Landscape are saved assets, so the game doesn't need the tools to run. Rerun `editor_burst_effects.py`, `editor_widget_authoring.py` and `editor_landscape_library.py` in `EditorScripts/Tests/` |
| New target settings (Guess; every recent version had them) | Both target files name `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` | Read the newest values in the installed engine's `TargetRules.cs`. If the build refuses the old ones, change them in the first commit; otherwise in a commit of their own |
| Common UI screens now switch Enhanced Input modes as they open and close (Epic, marked Beta) | The HUD, bag, dialogue, settings and title each name an input mode, and Common UI's Enhanced Input support is on | Run all three in-game input areas, then try mouse, keyboard and gamepad by hand: open and close the bag, talk to Hob, open Settings from the title |
| Low and Medium shadow quality use a new, cheaper soft shadow for the sun (Epic) | `DefaultScalability.ini` keeps shadows on at Low with settings of our own | Compare Low and Medium before and after. If it looks worse, `r.Shadow.Virtual.ProjectionMethodDirectional=0` at that level should bring the old method back (Other) |
| New defaults in the engine's quality levels (Guess) | `DefaultScalability.ini` copies some of 5.8's values, such as the cloud samples at Epic, and leaves the rest to the engine | Compare 5.8's and 5.9's `Engine/Config/BaseScalability.ini` and decide on each difference that touches a level we ship |
| Material and shader changes (Guess; it was the one thing that broke in the move to 5.8) | 61 assets in `Content/Vestige/Materials/`, with Substrate on. In 5.8 the tile highlight turned grey because a usage flag was missing | Search the log for "missing usage flag" and for materials that fail to compile. Compare the pictures |
| The save file's start or ending may have changed (Guess) | `ReadSave` checks both itself before it lets the engine load the file, so a new layout would make good saves look damaged | Load a copy of a real 5.8 save in 5.9 and check the day, the coins and the fields. Then sleep, quit and press Continue, which reads a save 5.9 wrote. If the ending changed, accept both, as the comment in `VestigeSaveSubsystem.cpp` says |
| Python goes from 3.11 to 3.13 (Epic for 3.13, Other for 3.11) | The set-up scripts in `EditorScripts/` and the tools that run on the engine's Python | Checked 2026-12-25: the 386 script tests give the same result on 3.11 and 3.13 (363 pass, 23 are skipped for want of Windows or extra packages), and every script compiles without warnings. The tests use a stand-in for the `unreal` module, so rerun two real scripts in the editor and expect no changes |
| The default Windows SDK is 10.0.26100; 10.0.22621 is still the minimum (Epic) | `.vsconfig` lists 22621 and MSVC 14.50. 14.50 is still the recommended compiler, and 14.51 isn't supported | Add the 26100 SDK to `.vsconfig` and [Setup.md](Setup.md). Leave 14.50 as it is |
| Nanite Landscape changes (Epic, small) | The farm's ground is a Nanite Landscape | Check that the ground, its painted layers and the dead grass look the same. Rebuild its Nanite data only if the editor asks |

**Traps in our own set-up**

- **`UE_ROOT` wins over the version in `Vestige.uproject`.** `Tools/VerifyVestige/Engine.ps1` tries that environment variable first. If it still points at 5.8, the check builds and passes with 5.8 and looks fine. Pass `-EngineRoot` to `Verify-Vestige.ps1` and `Take-BeautyShots.ps1` in every run of the trial, and check the engine folder in the build log.
- **The launcher may leave 5.9 out of its list,** as it did with 5.8. The fix is in [Setup.md](Setup.md#the-project-asks-which-engine-to-use), with `5.9` as the name.
- **The editor rewrites config files** when it opens a project in a new version. Read `git diff Config/` and keep only the lines we want.
- **Old packaged files can end up in a new package** (a known issue from the 5.9 previews). Delete `Saved/StagedBuilds` before packaging.

**Not a problem, as far as we could read**

- *"Global SDF tracing support" is removed (Epic):* that is listed under MegaLights, which we keep off. Lumen's own use of the global distance field, which our lighting depends on, is still in Epic's documentation. Read this one again in the full notes.
- *Lumen's separate hardware ray tracing switches are gone, and old ray-traced shadows are off (Epic):* we use neither.
- *The Gameplay Ability System notes* found so far (Epic) are fixes to looping cues and to stacking effects. Our code only plays one-shot cues.
- *Removed headers and types* (`IsArray.h`, the Oculus modules) and the changed Mover plugin (Epic) aren't used here.
- *The new AI assistant, its editor connection for agents, and web builds:* leave them off. Adopting one is a decision of its own.

## 4. The steps

An agent does these unless a step names @DunderGG. Unreal steps run one at a time, with the editor closed.

### Before: the record to compare with

Do this on the measuring PC, where the trial runs too: pictures and frame times from two different PCs can't be compared.

1. On 5.8, on a clean `main` with everything committed: run `Tools/Verify-Vestige.ps1 -GameTarget` and write down how many tests ran.
2. Run `Tools/Take-BeautyShots.ps1` four times: the normal shot list, `look_check.json`, `look_check_low.json` and a Medium copy of the last one (`scalability 1`), saved in `Saved/AgentWork/ue59/`. **Copy the pictures to a folder of their own after each run,** because the look checks share file names and the next run writes over them.
3. Package once and take three `BenchmarkField` captures as [PerformanceBaseline.md](PerformanceBaseline.md) describes. They aren't the milestone's benchmark, only one half of a before and after pair.
4. Copy `Saved/SaveGames/` and the packaged 5.8 build somewhere safe.

### The trial: a copy that can be thrown away

It can run before the day-one test, because it doesn't touch `main`. It uses a Git worktree: a second folder with its own branch that shares the project's history. [AgentWorkflow.md](AgentWorkflow.md) allows one only when @DunderGG picks it, so it needs his yes.

1. Read Epic's release notes in full, above all the upgrade notes and the known issues, and update [section 3](#3-what-is-likely-to-break).
2. Make a second working folder next to the project: `git worktree add ..\ProjectVestige-59 -b ue-5.9-trial`. It has its own `Saved/`, so the real farm isn't touched.
3. Change `"EngineAssociation"` in its `Vestige.uproject` to `"5.9"` by hand. **Don't press *Convert*.** Add the Windows SDK to `.vsconfig`. Generate the project files with 5.9.
4. Build with `Tools/Verify-Vestige.ps1 -GameTarget -EngineRoot <the 5.9 folder>`. Fix errors and new warnings in small commits on the trial branch. **Commit no assets there.** If a check needs one saved again, note its name for the move.
5. Run the whole `Vestige` suite. The number of tests must match the 5.8 run, since a test that no longer registers doesn't fail. Then run `-Game` once for each of `Vestige.BagInput`, `Vestige.DialogueInput`, `Vestige.PauseMenuInput`, `Vestige.SettingsInput`, `Vestige.TitleInput` and `Vestige.Smoke`, with `-EngineRoot` each time.
6. Open the project once. The first start compiles every shader and is slow. Read the log for errors, missing usage flags and materials that fail to compile, and run the `DataValidation` commandlet over `Content/Vestige`.
7. Load the copied 5.8 save, then sleep, quit and continue. Run the three editor tests and two set-up scripts.
8. Take the same pictures, with `-EngineRoot`, and compare them one by one. Build with `-GameTarget -GameConfiguration Shipping` as well. Package, start the package, and take three captures again.
9. Write what was found into this file and decide with the table in [section 1](#why-not-wait-for-591).

**The trial is clean when** both targets build with no new warnings, the same number of tests pass, the package starts, a 5.8 save and a 5.9 save both load, no picture has changed for the worse, and the frame isn't slower by more than the three captures on one side differ from each other.

### The move

1. Every other task has finished and committed. @DunderGG pushes `main`.
2. Tag the last 5.8 commit: `git tag ue-5.8-last`. If `main` changed since the trial, take the test count, the pictures and the captures again at that commit, on 5.8.
3. Do [the license step](#the-license-before-the-push) on the trial branch, so it lands with the move.
4. In the trial folder, run `git status` first: commit the config lines we want, note the names of any saved assets, and `git restore` the rest, since a rebase refuses to start with changed files. Bring the branch up to date with `git rebase main`. Then regroup it with `git reset --soft main` and commit it again as this series, where each commit builds and passes the tests:
   1. The engine version, what the build needs (`Vestige.uproject`, `.vsconfig`, both target files if forced, the fallback in `Engine.ps1` and its test) and the fixes to our code.
   2. The new target settings, if they weren't forced.
   3. The documents ([section 6](#6-files-that-name-58)), then the license texts.
5. The code review of that series, as usual. It is Lane B, unless a fix crosses a tripwire in [AgentWorkflow.md](AgentWorkflow.md#lanes-and-tripwires). Once it is approved, take the series over in the project folder with `git merge --ff-only ue-5.9-trial`. Delete `Binaries/` and `Intermediate/`, which Unreal makes again, and generate the project files.
6. If the launcher left 5.9 out of its list, register it as [Setup.md](Setup.md#the-project-asks-which-engine-to-use) says. Clear or change `UE_ROOT` if it names 5.8.
7. Save again only the assets 5.9 needs, in a commit of their own. **Don't save everything again:** that would put all of the nearly 450 files under `Content/`, about 250 MB, into Git LFS once more for no gain. Unreal reads older assets, and each is saved in 5.9 the next time someone edits it.
8. Run every check of the trial once more on `main`, now without `-EngineRoot`, and read in the log that it used 5.9.
9. A review of what was added since step 5, such as the assets. Then tick the roadmap item and add the decision log entry.
10. @DunderGG looks at the game ([section 5](#5-what-dundergg-does)) and pushes `main` and the tag.
11. The other PC installs 5.9 before it pulls, then deletes `Binaries/` and `Intermediate/` and generates the project files. **No PC works on the project in 5.8 after this.**
12. Remove the trial folder and branch. Keep 5.8 installed until the slice play-test is over.

### The license, before the push

[LICENSING.md](../LICENSING.md#what-we-checked-and-what-we-dont-know) says the license of our changes to Epic's files must be settled before the move, so this is part of it. The texts are legal ones, so each needs @DunderGG's yes. Prepare them during the trial, so they don't hold up the move.

1. Read the license that comes with the installed 5.9 and compare it with what `LICENSING.md` says about it.
2. Add a copy of it to the repository, since it must travel with Epic's template files.
3. Settle the license of our own changes to those files, and correct their rows in [LicensingRecords.md](LicensingRecords.md#epic-games-template-material).
4. Ending the pause on outside contributions, and the license that goes with a build, stay [roadmap items](Roadmap.md) of their own.

### Going back

- **During the trial:** remove the trial folder and its branch. `main` never changed.
- **After the move, before new work is saved in 5.9:** undo the move's commits with `git revert`, which adds commits that take the changes back.
- **Later:** `ue-5.8-last` still opens in 5.8, but assets saved since then are lost to it. That is why the checks come before any new art.

## 5. What @DunderGG does

**Before the trial, on the measuring PC**

1. Say yes or no to the trial in a separate folder (a Git worktree), whose result comes back to the local `main`, for this task only.
2. Update the Epic Games Launcher. Versions older than 0.132.0 installed only the core of 5.9.
3. In *Unreal Engine > Library*, press **+**, choose **5.9** and press **Install**. Tick **Engine Source**; leave out the starter content, the templates and other platforms. **Keep 5.8.** The launcher shows the size; leave plenty of room beyond it for the first start, which also fills a shader cache.
4. In the *Visual Studio Installer*, press **Modify**, find **Windows 11 SDK (10.0.26100)** under *Individual components*, tick it and install. Leave the rest as it is.
5. Until an agent says otherwise, don't open the project in 5.9, and press *Cancel* if Unreal offers to convert it.

**At the move**

6. Push `main`, and don't change the project until the move is reported done.
7. Say yes or no to two things: changing the version number from 5.8 to 5.9 in the rule files ([section 6](#6-files-that-name-58)), and the license texts.
8. Look at the before and after pictures, then play one day: walk, farm, open the bag, talk to Hob and sleep. Does anything look or feel different? If not, push `main` and the tag.
9. Install 5.9 on the other PC before pulling there.

## 6. Files that name 5.8

| Change in the move | Files |
|---|---|
| With the engine version | `Vestige.uproject`, `Source/Vestige.Target.cs`, `Source/VestigeEditor.Target.cs`, `.vsconfig`, `Tools/VerifyVestige/Engine.ps1`, `Tools/tests/test_verify_vestige.py` |
| With the documents | `README.md`, `Docs/Setup.md`, `Docs/AgentWorkflow.md`, `Tools/README.md`, the comment on the engine's Python in `Tools/Take-BeautyShots.ps1`, the example commands in `EditorScripts/`. `Plugins/VisualStudioTools/` isn't in Git, so the trial doesn't test it: Visual Studio offers it again |
| With @DunderGG's yes, the version number only | `AGENTS.md`, `Docs/AgentBuildAndTest.md`, `CONTRIBUTING.md`, `Docs/CodingGuidelines.md`, the seven files in `.claude/agents/` that name it |
| With the license step | `LICENSING.md` |
| Leave as they are | The decision log, archives, reviews and performance rows are history. The guides in `Docs/Systems/` and `Docs/Levels/` cite the 5.8 source they were checked against, and so do comments in `Config/DefaultEngine.ini` and `FarmingComponent.cpp`. Change one only when that behaviour was checked again in 5.9 |
