# Documentation

This folder contains project documentation for setting up, designing, building, testing, and contributing to Project Vestige. Most documents are spoiler-free; story and character material is kept in [`Spoilers/`](Spoilers/README.md).

## Project guides

| Document | Purpose |
|---|---|
| [`Setup.md`](Setup.md) | Set up a Windows development PC, build the project, and troubleshoot common problems. |
| [`Architecture.md`](Architecture.md) | Explain the design principles, system ownership, dependencies and data flow. |
| [`DecisionLog.md`](DecisionLog.md) | Record every design decision with its reasons, newest first. |
| [`Systems.md`](Systems.md) | Index of the system guides, one file per system in [`Systems/`](Systems/): implementation guidance for the game's systems and the Unreal Engine features they use. |
| [`CodingGuidelines.md`](CodingGuidelines.md) | Define C++ conventions, asset naming, testing, and code review expectations. |
| [`TestStrategy.md`](TestStrategy.md) | Say which tests to write, at which level, and when to delete one. |
| [`AgentWorkflow.md`](AgentWorkflow.md) | Give coordinators of AI agents the shared procedure for multi-role work. |
| [`LicensingRecords.md`](LicensingRecords.md) | Record the license, origin and copyright holder of every part of the repository. |
| [`Controls.md`](Controls.md) | List the game's keyboard, mouse and gamepad controls. |
| [`GameDesign.md`](GameDesign.md) | Describe the game's premise, intended experience, and gameplay design. |
| [`HUDDesign.md`](HUDDesign.md) | Record the HUD's detailed composition, visuals and behavior. |
| [`TitleScreenDesign.md`](TitleScreenDesign.md) | Describe the title screen's design and how to build it. |
| [`MusicDesign.md`](MusicDesign.md) | Set the direction for the game's music, list its pieces and say how a new one is made. |
| [`CharacterModelDesign.md`](CharacterModelDesign.md) | Say how the characters' 3D models should look, how to keep them apart and how to make one. |
| [`CharacterCreationDesign.md`](CharacterCreationDesign.md) | Propose the character creation screen, which isn't approved yet. |
| [`Roadmap.md`](Roadmap.md) | Track the open work and planned milestones. |
| [`RoadmapArchive.md`](RoadmapArchive.md) | Keep the finished roadmap items, under the roadmap's headings. |
| [`RoadmapSuggestions.md`](RoadmapSuggestions.md) | Collect ideas for the roadmap that are not approved items. |
| [`PlayTest.md`](PlayTest.md) | List pending in-editor checks and the project's manual smoke test. |
| [`PlayTestArchive.md`](PlayTestArchive.md) | Keep the play-test checks that have all passed, as the record of what was checked by hand. |
| [`DayOneTest.md`](DayOneTest.md) | Run the day-one test with a first-time player, and record what they do on the observer's sheet. |
| [`PerformanceBaseline.md`](PerformanceBaseline.md) | Record the performance baseline: each run on the benchmark scene, how it is measured and what it found. |
| [`VoiceActing.md`](VoiceActing.md) | Explain how AI voices are auditioned for the dialogue: the tools, how to run them, their limits and what is still to design. |

## Reviews and audits

| Document | Purpose |
|---|---|
| [`Reviews/CodeReview.md`](Reviews/CodeReview.md) | Record findings from a senior review of the game's code and architecture, with fixes tracked in the roadmap. |
| [`Reviews/ArchitectureAudit.md`](Reviews/ArchitectureAudit.md) | Record findings from an architecture review. |
| [`Reviews/CodingGuidelinesAudit.md`](Reviews/CodingGuidelinesAudit.md) | Record findings from a coding-guidelines review. |
| [`Reviews/GameDesignAudit.md`](Reviews/GameDesignAudit.md) | Record findings from a game-design review. |
| [`Reviews/LicensingAudit.md`](Reviews/LicensingAudit.md) | Record findings from a licensing review. |
| [`Reviews/AgentWorkflowAudit.md`](Reviews/AgentWorkflowAudit.md) | Record findings from an audit of the AI agent workflow and its token costs. |
| [`Reviews/VoiceActingReview.md`](Reviews/VoiceActingReview.md) | Record findings from a review of the voice acting tools and plans. |
| [`Reviews/ResolvedFindingsArchive.md`](Reviews/ResolvedFindingsArchive.md) | Keep the details of resolved findings, grouped by review. |

[`Spoilers/`](Spoilers/README.md) contains the world's lore, characters, factions, story timeline, flow diagrams, and dialogue drafts. Its contents reveal planned story details.

For contribution workflow, art and audio pipelines, and data-driven content instructions, see the repository's [`CONTRIBUTING.md`](../CONTRIBUTING.md). Licensing terms are in [`LICENSING.md`](../LICENSING.md), and the record for each file in [`LicensingRecords.md`](LicensingRecords.md).
