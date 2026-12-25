<p align="center"><img src="Images/Promotional/Vestige-Social-Preview-CGPT.png" alt="A caretaker robot and the sleeper, tending the garden, while the sun rises over the robot cities" width="100%"></p>
<p align="center"><img src="Images/Promotional/Vestige-Tagline.svg" alt="One forgotten farm. One faithful robot. A whole world waiting to grow again." width="100%"></p>

<h1 align="center"><img src="Images/Promotional/Vestige-Title.svg" alt="Project Vestige" width="80%"></h1>

<h3 align="center">A cozy 3D farming and life-sim game set in a retro-futuristic, post-apocalyptic world. 

You wake from decades of cryosleep under an overgrown homestead. Humans have almost vanished, and robots carry on with the jobs people gave them. 

You bring the farm back to life, help the town next door, and slowly push out into the wasteland.</h3>

<p align="center">
  <a href="https://www.unrealengine.com/"><img src="https://img.shields.io/badge/Unreal_Engine-5.8-0E1128?logo=unrealengine&logoColor=white" alt="Unreal Engine 5.8"></a>
  <img src="https://img.shields.io/badge/status-in%20development-gold" alt="In development">
  <a href="LICENSING.md"><img src="https://img.shields.io/badge/code-GPL--3.0--or--later-2f6f9f" alt="Code license: GPL-3.0-or-later"></a>
  <a href="LICENSING.md"><img src="https://img.shields.io/badge/assets-CC%20BY--NC--SA%204.0-lightgrey" alt="Asset license: CC BY-NC-SA 4.0"></a>
  <a href="https://dunder.gg/vestige/"><img src="https://img.shields.io/badge/devlog-dunder.gg-8a5a2b" alt="Devlog"></a>
  <br>
  <a href="https://github.com/DunderGG/ProjectVestige/actions/workflows/repo-checks.yml"><img src="https://github.com/DunderGG/ProjectVestige/actions/workflows/repo-checks.yml/badge.svg?branch=main" alt="Repository checks"></a>
  <a href="https://github.com/DunderGG/ProjectVestige/actions/workflows/whitespace-checks.yml"><img src="https://github.com/DunderGG/ProjectVestige/actions/workflows/whitespace-checks.yml/badge.svg?branch=main" alt="Whitespace checks"></a>
</p>

## 🌾 What it's about

- **Bring the land back.** Poisoned soil, scarce water and harsh weather make every harvest feel earned.
- **Old hands, new machines.** Start with rusty hand tools and work up to an automated farm.
- **A world run by robots.** Your neighbours, friends and helpers are machines still doing the jobs they were given, each with a history of its own.
- **Serious world, light touch.** The stakes are real, but the details are warm and dry-funny.
- **Your pace.** No forced sleep and no failing out. Survival needs can be switched off.

## 📸 Screenshots

<p align="center">
  <img src="Images/Screenshots/Dawn-Sprinkler.jpg" alt="Rows of crops at different stages in tilled and watered soil, with a sprinkler in the middle" width="100%">
</p>
<p align="center">
  <img src="Images/Screenshots/Ripe-Crops-At-Night.jpg" alt="Ripe cabbages glowing softly at night, one of them a magenta mutation from contaminated soil" width="49%">
  <img src="Images/Screenshots/Moonlit-Farm.jpg" alt="The moon and a sky full of stars above the dark farm before dawn" width="49%">
</p>
<p align="center"><sub>In-editor captures from the prototype. Most of the world is still placeholder blockout art.</sub></p>

## 🌱 Where it stands

Project Vestige is an early prototype, not yet a game you can finish. The first milestone, a small field to till, plant, water and harvest through a day and night cycle, is done. The second, a **one-season vertical slice**, is in progress:

- **Playable now, in the editor:** crops that grow through a season, a well with clean and dirty water, contaminated ground that can turn a crop strange, withering, a shipping bin, a seed shop, a sprinkler, a hotbar and bag, a night sky, and a first blockout of the home farm.
- **Starting the game:** choose New game on the title screen or Continue to return to the last saved morning. A new farm saves its first morning before you sleep.
- **Still to come for the slice:** the caretaker robot's tutorial and a play-test with people who haven't seen the game.

The town, the wasteland, building, combat and the rest of the [game design](Docs/GameDesign.md) are plans for later milestones, not features yet. The [roadmap](Docs/Roadmap.md) has the details.

## 📰 Devlog

Project news, progress posts and behind-the-scenes notes are on the **[Project Vestige devlog](https://dunder.gg/vestige/)**.

## 📥 Download

There are no builds to download yet. Packaged Windows builds will come once the vertical slice has been play-tested; until then, the game runs from the Unreal editor (see below).

## 🚀 Getting started

You need Windows 10 or 11, Unreal Engine 5.8 (any 5.8 hotfix; development is on 5.8.4), Git with **Git LFS**, and Visual Studio 2026 (or 2022, version 17.14) with the components in `.vsconfig` (the editor compiles the project's C++ the first time, even if you won't write code).

```powershell
git lfs install
git clone https://github.com/DunderGG/ProjectVestige.git
```

Then double-click `Vestige.uproject`, let Unreal build the C++ modules, open `Content/Maps/L_Farm` in the editor and press **Play**. The **[setup guide](Docs/Setup.md)** walks through every step on a fresh PC, with troubleshooting; the controls are in **[Controls](Docs/Controls.md)**.

## 📚 Documentation

Start with the [game design](Docs/GameDesign.md), the [roadmap](Docs/Roadmap.md) and the [setup guide](Docs/Setup.md).

<details>
<summary>All documents</summary>

| Document | What's in it |
|---|---|
| [Documentation index](Docs/README.md) | Index of the project's guides, plans, reviews, and tests |
| [Game design](Docs/GameDesign.md) | The premise, intended experience, and planned gameplay |
| [Controls](Docs/Controls.md) | The game's keyboard, mouse and gamepad controls |
| [Roadmap](Docs/Roadmap.md) | What development plans next; finished items are in [the roadmap archive](Docs/RoadmapArchive.md) |
| [Setup guide](Docs/Setup.md) | Complete Windows setup, build, test, and troubleshooting instructions |
| [Contributing guide](CONTRIBUTING.md) | Ways to help, repository workflow, and requirements for contributions |
| [Architecture](Docs/Architecture.md) | How the code is organized and which classes own each responsibility |
| [Decision log](Docs/DecisionLog.md) | Why important technical and design decisions were made |
| [Systems guide](Docs/Systems.md) | Technical guidance for the game's systems |
| [Coding guidelines](Docs/CodingGuidelines.md) | C++ conventions, asset naming, testing, and review checklist |
| [Play-test guide](Docs/PlayTest.md) | Manual checks and the project's in-editor smoke test |
| [Licensing](LICENSING.md) | Which licenses apply to code, assets, and other project material |
| [Security policy](SECURITY.md) | How to report security problems privately |
| [Lore](Docs/Spoilers/Lore.md) | Story and world details; **contains spoilers** |

</details>

## 🧱 Built With

- [Unreal Engine 5.8](https://www.unrealengine.com/): cross-platform game engine
- [Blender](https://www.blender.org/): 3D modeling, animation and rendering
- [Robots](.claude/agent-flow.png): much of the project is built with AI agents and automation 

## 🤝 Contributing

**Pull requests with code, art, audio or other game content are paused for now**, until the project has moved to Unreal Engine 5.9 and its contributor terms have had a second look. Bug reports, ideas and questions are welcome in the meantime: [open an issue](https://github.com/DunderGG/ProjectVestige/issues). [CONTRIBUTING.md](CONTRIBUTING.md) has the details, and explains how contributing works once the pause is over.

## 👤 Author

**David Bennehag** - [@DunderGG](https://github.com/DunderGG) - [dunder.gg](https://dunder.gg)

## 📄 License

The repository does not use a single license for everything: project code is licensed under **GPL-3.0-or-later** with an additional permission for Unreal Engine and platform SDKs; most project assets and documentation use **CC BY-NC-SA 4.0**; Epic Games template material remains under the Unreal Engine EULA. See [LICENSING.md](LICENSING.md) for the full details and the files that each license covers.

Some images and voices are AI-generated and are licensed only as far as anyone holds rights in them. No lawyer has reviewed the setup; [LICENSING.md](LICENSING.md#what-we-checked-and-what-we-dont-know) says what has been checked and which questions are open. Contributors are listed in [CREDITS.md](CREDITS.md).
