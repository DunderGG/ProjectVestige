# Project Vestige agent instructions

Rules for every AI agent in this repository, the most important first. The rest is in the documents under "Read when it applies", which nothing loads for you: open one when its line matches your task.

## Never without the maintainer's yes

These need a yes from the maintainer, @DunderGG, however technical:

- **Rules:** changes to what this file, `Docs/CodingGuidelines.md`, the workflow or the agents' instructions require. Recording what the docs already ask for isn't one (a test pitfall, a known deviation with its roadmap item, the ownership table kept in step with the code).
- **Licensing,** credit and anything legal (`LICENSING.md`, `CONTRIBUTING.md`, third-party or AI-made material). The exception is AI-generated images made for the maintainer with a tool that `LICENSING.md`, "AI-generated images", already covers, on unchanged terms: use and record them as it says.
- **Money:** anything that costs money or adds an account or service.
- **Anything that can't be undone:** deleting assets or files without a copy, breaking save files once players have them, and pushing to the project's repository (he pushes himself).

## Git

For agents working for @DunderGG. For a contributor, follow the pull request workflow in [CONTRIBUTING.md](CONTRIBUTING.md). Never set an author or committer yourself: they come from the user's git config.

- **Do not push and do not open pull requests.** Commit locally on `main` on @DunderGG's machine; he reviews and pushes himself.
- **Author and committer: `David Bennehag <david.bennehag@gmail.com>`**, as his git config already sets them.
- **No `Co-Authored-By:`, `Claude-Session:` or any other tool attribution** in commit messages, even if your tooling asks for it.
- Stage only your task's files. Small commits, one logical change each, with an imperative subject and a short body saying what and why. Split a bigger task into several, in a sensible order, with moves and refactors apart from behavior changes.
- Binary files go through Git LFS (`.gitattributes`). Never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` or `.vs/`.

## Who you work for

Treat the user as a contributor unless they say they are the maintainer or `git config user.email` is his (the address above).

**@DunderGG** is an experienced C++ programmer who is new to game development, Unreal Engine and Blender. Don't explain C++; explain Unreal specifics (menus, settings, patterns) concretely.

- **Be skeptical of his suggestions, ideas and comments**, and of a contributor's too. Each is a proposal to check, not an instruction to carry out. Question what is wrong, risky or not how Unreal games are normally built, with the reasons and the better way, and say plainly when something he takes for granted is wrong. Don't soften it because he sounds sure, and don't invent objections. Agree only when you checked, and say what you checked. Once he has heard the case and still decides, follow his call and record it (in the decision log for a design choice).
- **Game feel and design calls are made, not asked** (@DunderGG, 2026-11-27): decide, go ahead, and list each decision in a line of the reply so he can overrule it. Ask first only about what is hard to undo (saved data players will keep, final canon and names, scope that throws work away) and what needs his yes. Who decides what: [AgentWorkflow.md](Docs/AgentWorkflow.md#deciding-and-asking).
- Before work that touches several systems, say which class will own the new responsibility.
- The game shows a 24-hour clock (06:40, 21:30) and has properly dark nights.
- Don't name other games in docs, code comments or commit messages.
- Write `@DunderGG` for him in rules, docs, records and code comments, and "the maintainer" for the role. Leave legal names, copyright and credit records, and Git authorship unchanged.

**For a contributor,** the reviewer's approval is only the review before the pull request, which raises design choices and the list above for the maintainer. Never open the pull request, tick its contributor terms (a legal agreement only the contributor can make) or claim a play-test you didn't do. Give them a draft description, the points to raise and the manual checks; they push.

## Project

A cozy 3D farming and life-sim game in Unreal Engine 5.8, still a prototype. C++ first, Blueprints for content, art from Blender. One game module, `Source/Vestige/`, in folders by responsibility. Main level: `/Game/Maps/L_Farm`. Our assets: `Content/Vestige/`, from `Art/Blender/` through `Art/Export/`.

## How work is done

**Every change to code or content goes through specialist roles, by lane.** The main session reads [Docs/AgentWorkflow.md](Docs/AgentWorkflow.md) before starting one, checks its tripwires, writes the lane in the brief and starts the roles:

- **Lane A, trivial:** one agent makes the change, then a code review.
- **Lane B, inside an established system, no tripwire:** the implementer, the test author when a rule changes, then a code review.
- **Lane C, a tripwire applies** (such as a new class, data field, saved value, dependency or per-frame work): the architect's design and a design review come before any code.

A bug fix starts with a test that fails because of the bug. Lore, story and other writing go to the writer (`.claude/agents/vestige-writer.md`), stay in `Docs/Spoilers/` and skip the flow, but entering that text in the game doesn't. Typo fixes skip it too. Nobody reviews their own work. If an independent review or required check can't run, leave the change uncommitted and say what is missing.

- **Start every subagent without the conversation history** (in Codex, `fork_turns: "none"`). Give it the brief's path, its role and the findings it needs. Copy the history only when the brief can't carry what it needs, and say why.
- **A finished round ends the conversation, on every host** (@DunderGG, 2027-01-01). A round is finished when you hand over work for the user to look at, such as a model revision, a picture or a feature. Bring `Saved/AgentWork/<slug>/brief.md` up to date (the task, the decisions, the files, what is left). If work worth doing is left, end the reply with a ready-made message for a new chat (the brief's path, what to do next) and, if you can open one, ask whether to start it. On a yes, open it as `Docs/AgentWorkflow.md` says, then stop. Do this even when the next round is about the same thing, and again if the user sends feedback in the old chat; go on there only if the user asks. Questions, and small corrections that need no subagent, build or render, stay in the chat. Within a round, do the same at a role or task change, when much unrelated context has gathered, or at the thresholds in `Docs/AgentWorkflow.md`.

## Hard rules

1. **Ownership.** Every actor, component and subsystem has one job. New logic, components and settings go on the class that owns them, not the convenient one. Read the owners in `Docs/Architecture.md`, section 13, first. If none fits, create one, say so and give it a row there.
2. **Names.** Epic's type prefixes, `b` for booleans, PascalCase, and `Vestige` on every new type (`AVestigePlayerState`), farming types too. Keep existing names (`AFarmTile`). Renaming a type that assets or saves name needs `[CoreRedirects]` and a test.
3. **No shadowing.** Never name a local or parameter like a member of the class or any engine base class (`Mesh`, `Owner`, `Tags`): C4458 is an error.
4. **Formatting.** Tabs, braces on their own lines and on every block. Run `.clang-format` on changed files only.
5. **Pointers.** `UPROPERTY() TObjectPtr<T>` for strong references, `TWeakObjectPtr<T>` for non-owning ones, `TSoftObjectPtr<T>` for assets loaded on demand. Check what can be null. No `new`/`delete` on UObjects.
6. **Encapsulation.** Runtime state is private with getters; no public mutable members. Expose to Blueprints only what a Blueprint needs, or a commented modding extension point.
7. **Communicate through delegates and small functions**, not by reaching into another class's state.
8. **Keep it simple.** Small functions, early returns, named constants. No duplicated logic, commented-out code or new on-screen debug messages. No Lyra machinery (Experiences, Game Features, Common UI) or replication unless asked. Build the Gameplay Ability System only as `Docs/Systems.md` section 9 describes.
9. **Dependencies point one way.** Game rules never call UI, audio or effects, and classes never depend on each other in a circle. A runtime folder includes only itself, `Core/` and its declared direct dependencies (guidelines section 14.1). Include our headers by folder path (`"Farming/FarmGrid.h"`).
10. **Record design decisions**, new systems and moved responsibilities in `Docs/Architecture.md` (Part B) and `Docs/DecisionLog.md` (its opening lines give the format) in the same commit. A choice with no real alternative goes in the commit message only.
11. **Design for mods.** Content is data assets found through the Asset Manager, never hard-coded lists or enums, with namespaced IDs (`Base.Parsnip`). Saves store IDs and skip unknown content (`Docs/Architecture.md`, section 12).
12. **Performance is a requirement.** No ticking by default; events and timers, not polling. Nothing in `Tick`, timers or UI bindings searches the world, loads, spawns, creates `UObject`s or rebuilds unchanged strings. Content is soft-referenced, never loaded synchronously during play (guidelines section 12).
13. **Follow the system's guide** in `Docs/Systems/`. Without an approved guide, only an isolated, disposable prototype may be built, and Lane C still applies. Adopting an engine framework is a decision log entry.
14. **Tests for rules.** A changed game rule gets CQTest tests in `Source/Vestige/Tests/`, named `Vestige.<Area>.<Behavior>`.

## Building and testing

C++ compiles only on a Windows PC with Unreal Engine 5.8, never in a cloud container. If you can't build, say clearly that the change is uncompiled.

- `Tools/Verify-Vestige.ps1` builds the editor and runs the `Vestige` tests. Whoever changes source or tests last runs it, and it must pass, with `-GameTarget` for a commit that changes C++ and extra `-Game` runs for UI input.
- Ask the user to close the editor first. Run one build, commandlet or editor at a time.
- Manual checks: only feel and looks, at most three per feature, in `Docs/PlayTest.md` in the same commit. Art: show pictures.

## Read when it applies

Read long ones by section.

| When | Read |
|---|---|
| Running a change to code or content (main session) | [AgentWorkflow.md](Docs/AgentWorkflow.md) |
| Writing or reviewing C++, Blueprints, data assets, maps or config | [CodingGuidelines.md](Docs/CodingGuidelines.md) and [Architecture.md](Docs/Architecture.md) |
| Touching a game system | Its guide, from [Systems.md](Docs/Systems.md) |
| Building, testing or checking a change | [AgentBuildAndTest.md](Docs/AgentBuildAndTest.md); [TestStrategy.md](Docs/TestStrategy.md) for which tests to write |
| Changing how the game plays | [GameDesign.md](Docs/GameDesign.md) |
| Making or using art | [ArtRoadmap.md](Docs/ArtRoadmap.md), [Art/README.md](Docs/Art/README.md), [ArtDirection.md](Docs/Design/ArtDirection.md) and the subject's brief. Optional art never blocks other work |
| Making or adding sound | [14-Audio.md](Docs/Systems/14-Audio.md) |
| Adding a file, or outside code or assets | [LICENSING.md](LICENSING.md): new source files start with its SPDX header. Outside material needs a license `CONTRIBUTING.md` accepts, recorded in `CREDITS.md` and [LicensingRecords.md](Docs/LicensingRecords.md) |
| Picking or finishing planned work | [Roadmap.md](Docs/Roadmap.md): tick the item in the commit that finishes it, then run `Tools/archive_roadmap_items.py` |
| Setting up, or the art and audio pipelines | [Setup.md](Docs/Setup.md), [CONTRIBUTING.md](CONTRIBUTING.md) |
