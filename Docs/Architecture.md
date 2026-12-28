# Project Vestige architecture

How the game is put together and why. [CodingGuidelines.md](CodingGuidelines.md) covers how the code looks. This document covers how classes, systems and data fit together. [Systems.md](Systems.md) has a best-practice guide for each game system (saving, input, UI, the Gameplay Ability System, AI and so on).

It has three parts:

- **Part A: principles.** General architecture practice for C++ and Unreal Engine games. These hold for any project.
- **Part B: Project Vestige's design.** How this project applies them today: the systems, who owns what, and how data flows.
- **Part C: decisions.** A log of the design choices we made and why, plus known gaps and the changes we expect to make.

Keep Part B and Part C up to date. When a change adds a system, moves a responsibility or makes a design choice, update this document in the same commit.

Contents

- Part A: principles
  1. [Core principles](#1-core-principles)
  2. [Unreal's gameplay framework: where things go](#2-unreals-gameplay-framework-where-things-go)
  3. [Lifetimes and initialization order](#3-lifetimes-and-initialization-order)
  4. [How systems talk to each other](#4-how-systems-talk-to-each-other)
  5. [Data and content](#5-data-and-content)
  6. [Saving](#6-saving)
  7. [Presentation: UI, audio and effects](#7-presentation-ui-audio-and-effects)
  8. [C++ and Blueprints](#8-c-and-blueprints)
  9. [Modules and plugins](#9-modules-and-plugins)
  10. [Performance by design](#10-performance-by-design)
  11. [Patterns borrowed from Lyra](#11-patterns-borrowed-from-lyra)
  12. [Designing for mods](#12-designing-for-mods)
- Part B: Project Vestige's design
  13. [Systems and ownership](#13-systems-and-ownership)
  14. [Dependencies](#14-dependencies)
  15. [The day flow](#15-the-day-flow)
- Part C: decisions
  16. [Decision log](#16-decision-log)
  17. [Known gaps](#17-known-gaps)
  18. [Expected changes](#18-expected-changes)

---

# Part A: principles

## 1. Core principles

1. **One job per class.** Every actor, component and subsystem has one responsibility, and every piece of logic, component and setting lives on the class whose job it is. Never put something on a class because that class is convenient or already in the level. If nothing fits, create a new class.
2. **One source of truth.** Every piece of game state has exactly one owner. Everything else reads it or asks the owner to change it. Copies of state drift apart.
3. **Dependencies point one way.** Runtime folders declare their direct dependencies and may never form a cycle (see [section 14](#14-dependencies)). Game rules don't know about UI, sound or effects. Data doesn't know about the systems that use it.
4. **Rules apart from presentation.** The code that decides what happens (a crop grows) is kept apart from the code that shows it (a bigger mesh). Rules can then be tested without a level, and visuals can change without touching rules.
5. **Composition over inheritance.** Build actors from components. Keep inheritance shallow: an engine base class, then at most one or two of our own levels.
6. **Data-driven content.** Content (crops, tools, items) is described in data, not in code branches. Adding a crop should mean adding an asset, not editing a `switch`.
7. **Make wrong states impossible.** Model state with enums and private members that only change through functions that check transitions (`FFarmTileState::Plant` refuses anything but tilled soil). Don't use loose booleans that can contradict each other.
8. **Commands go down, events go up.** A class calls functions on the things it owns or uses. Those things report back by broadcasting events, never by calling up into their users.
9. **The simplest design that works.** Don't build for features we don't have. Add a pattern when a real need appears, and write down why in the [decision log](#16-decision-log).

## 2. Unreal's gameplay framework: where things go

Unreal already has a home for most kinds of logic. Use it before inventing one.

| Class | Lifetime | Put here | Don't put here |
|---|---|---|---|
| `UGameInstance` and its subsystems | The whole run of the game, across map changes | Settings, the player profile, which save slot is active, music that plays across maps | Anything tied to one world |
| `AGameModeBase` | One world | The authoritative rules of the game in this world: default classes (pawn, HUD, controller), spawning, win/lose conditions | State the UI needs to read (in multiplayer it exists only on the server) |
| `AGameStateBase` | One world | Shared state of the world everyone may read: season, weather, calendar | Per-player state |
| `APlayerController` | One world, per player | The player's will: input routing, UI ownership, camera | The body's abilities or game rules |
| `APlayerState` | One world, per player, survives the pawn being destroyed | Per-player data that outlives the body: money, inventory, relationships | Things that need the body in the world |
| `APawn` / `ACharacter` | Until destroyed | The body: movement, animation, what it holds, abilities that need a position | Data that should survive the pawn |
| `UActorComponent` | Same as its actor | Reusable behavior: farming, inventory, interaction, health | Behavior only one actor will ever have (put it on that actor) |
| `AHUD` | One world, per player | Hosting the UI | Game state |
| `UWorldSubsystem` | One world | World-wide services with no transform: saving the world's state, lookups, registries | Settings that need tweaking per level; state that must survive a map change |
| `UGameInstanceSubsystem` | Whole run | Services that survive map changes | World-specific state |
| `ULocalPlayerSubsystem` | Per local player | Per-player UI, input and camera services | Shared state |
| `UDeveloperSettings` | Config | Project-wide tunables shown in Project Settings | Per-instance values |
| `UPrimaryDataAsset` | Asset | Definitions of content: a crop, a tool, an item | Runtime state |
| `USaveGame` | Save file | The saved data layout | Logic |

**World, map and level.** A *world* (`UWorld`) is the running game: one persistent map plus any sublevels streamed into it. The lifetimes above are world lifetimes, not sublevel lifetimes:

- **Streaming a sublevel** in or out only adds or removes that sublevel's actors. The world, its subsystems and the framework actors stay.
- **Opening a map** (`OpenLevel`, or non-seamless travel) tears the whole world down and creates a new one, with new world subsystems and framework actors. Only the game instance and its subsystems survive.
- **Seamless travel** also creates a new world, but carries a chosen set of actors (by default the game mode, game state, player controllers and player states) across through a transition map.

Project Vestige today has one map, no level streaming, and no travel except `OpenLevel` on the same map to start a new game. The clock (`UVestigeClockSubsystem`) and the farm data (`UFarmFieldSubsystem`) already live in the game instance (2026-11-04). Revisit this section and [section 13](#13-systems-and-ownership) before adding any of them.

**The world structure** (decision log, 2026-11-04): the game is a set of separate maps (the farm, the robot town, each wasteland zone, each faction hub), and moving between them opens the other map with `OpenLevel`. There is no persistent level with areas streamed in, and no World Partition. What follows from it:

- **The simulation lives outside the level.** Anything that must go on while its map isn't loaded (the clock, each map's farm data) belongs to a `UGameInstanceSubsystem`. A level is a view of that data: its actors read it, draw it and ask its owner to change it. Built for the clock (`UVestigeClockSubsystem`) and the fields (`UFarmFieldSubsystem`, one `UFarmField` per grid, found by the grid's `FieldId`); `AFarmGrid` (with the meshes that draw its field) and `AVestigeSkyLighting` are views.
- **The player's data crosses a map change as a snapshot.** Opening a map destroys the player state as well as the pawn, so the inventory and the ability system on it don't survive travel on their own. When the map starts tearing down, before any actor is destroyed, each owner writes its part into the snapshot `UVestigeSaveRegistry` holds in the game instance; in the new map, each owner reads its part back when it begins play. This is the same mechanism as loading a save (built 2026-11-06, [section 6](#6-saving)). Seamless travel isn't used: it is built for networked games and needs a transition map.
- **Interiors are part of their map.** The farmhouse and the room under it are in the farm map, so going indoors needs no load. A new map is for a new place, not for a door.
- **A map is content.** `UVestigeZoneData` names a zone or hub's map by soft reference, so a mod can add one by shipping a map and its data asset. It also owns that level's HUD presentation data: its small level illustration, its compass panorama, the static destination IDs, world bearings and icons, and its spoiler-safe tip and lore pools. Images are soft references in the `UI` bundle. The map chooses the zone: `UVestigeZoneData::FindForMap` finds the definition that names the world's map in the content catalogue, so one HUD class serves every map, and a map no zone names (a menu) has none. The HUD reads this definition; it does not decide which destinations are discovered or reachable. A later travel/world-map owner filters the authored destination roster using runtime state. The current one-map slice has no such runtime discovery or route source yet.

A useful test for player data: **does it need to exist when the player's body doesn't?** Money and inventory do, so they belong on the player state (or a component on it). Tool use needs a position and facing, so it belongs on the pawn.

Placed actors versus subsystems: use an actor when something needs a place in the level or per-level settings a designer tweaks in the Details panel. Use a subsystem when it's a service that should always exist and needs no settings.

A service the game can't run without is a subsystem, which Unreal creates exactly once per game instance or world, before any actor's `BeginPlay`, with nothing to place. Until 2026-11-04 the day cycle, a placed actor, held the clock and found-or-spawned itself through a static `Get` when a level had none; the clock moved to `UVestigeClockSubsystem` and that `Get` went with it (decision log, 2026-11-04). An actor that is only presentation, such as the day cycle's lighting, is simply missing from a level that doesn't place it, and nothing spawns it.

## 3. Lifetimes and initialization order

Most hard-to-find Unreal bugs are about things running in a different order than assumed.

- **Constructors** run for the class default object at editor startup, with no world. Only create components and set defaults there. Never spawn, search the level or bind to other actors in a constructor.
- **`OnConstruction`** runs in the editor whenever a placed actor changes. Use it for editor previews (`AFarmGrid` sizes its bounds box), never for gameplay.
- **`PostInitializeComponents`** runs before `BeginPlay`, once the actor's own components exist. Use it to wire an actor's own components together.
- **`BeginPlay`** is where gameplay setup starts. **The order between different actors' `BeginPlay` calls is not guaranteed.** Never assume another actor has already run its `BeginPlay`.
- **`EndPlay`** runs when the actor is destroyed, when the sublevel it lives in is streamed out, or when the world is torn down. Unbind delegates and remove UI here.
- **World subsystems**: `Initialize` runs when the world is created, `OnWorldBeginPlay` before the actors' `BeginPlay`, and `Deinitialize` when it is torn down.
- **Opening a map** destroys the world and everything in it: actors, components and world subsystems. Only the game instance and its subsystems survive. Streaming a sublevel doesn't; see [section 2](#2-unreals-gameplay-framework-where-things-go) for the difference.

To deal with unknown order, in order of preference:

1. **Ask a subsystem.** What every world needs lives in a subsystem, which exists before any actor's `BeginPlay` (`UVestigeClockSubsystem::Get`, `UFarmFieldSubsystem::Get`).
2. **Register with a known owner.** Things announce themselves to a subsystem in their `BeginPlay`, and the subsystem broadcasts once everything it needs has arrived.
3. **Wait for a signal.** Bind to a "ready" event rather than guessing.
4. **Wait a tick** (`SetTimerForNextTick`). This works but hides the dependency. Use it only when the above don't fit, and comment why.

## 4. How systems talk to each other

Pick the loosest connection that does the job.

| Mechanism | Use when | Example |
|---|---|---|
| Direct function call | A class tells something it owns or clearly depends on to do something | `UFarmingComponent` calls `UFarmField::Till` |
| Multicast delegate | Something happened and any number of others may care. The sender must not know who listens | `UVestigeClockSubsystem::OnNewDay` |
| Interface (`UINTERFACE`) | Many unrelated classes respond to the same request | `IVestigeInteractable`: the bed, later the shipping bin, chests and robots |
| Subsystem lookup | Reaching a global service | `UVestigeSaveSubsystem::Get(GetWorld())` |
| Message bus (Lyra's Gameplay Message Router) | Many senders and many listeners that shouldn't know each other at all | Not needed yet |

Rules:

- **No circular dependencies.** If A calls B, B doesn't call A. B broadcasts an event that A listens to.
- **Ask, don't reach in.** Never change another class's state directly. Call a function that says what you want; the owner keeps itself consistent.
- **Find things in one place.** Each well-known object has one static `Find` / `Get` function (`AFarmGrid::Find`, built on `VestigeActorLookup::FindSingle`, which logs an error when a level has more than one; a subsystem's static `Get`, such as `UVestigeClockSubsystem::Get`). Don't scatter `TActorIterator` searches through the code, and call `Find` once and keep the result rather than every frame.
- **Bind with object-safe helpers** (`AddUObject`, `AddWeakLambda`) so a destroyed listener is never called, and unbind in `EndPlay` / `Deinitialize`.
- **C++-only events use non-dynamic delegates.** Use dynamic delegates only when Blueprints need to bind, which is what an extension point event is ([section 12](#12-designing-for-mods)). When C++ already listens to that event through a native delegate, the native one stays for C++ and the Blueprint one is its twin, named with `Blueprint` (`OnNewDay` and `OnNewDayBlueprint`) and broadcast right after it.

## 5. Data and content

| Kind of data | Use | Notes |
|---|---|---|
| A definition of one piece of content with assets attached (a crop with meshes and growth days) | `UPrimaryDataAsset` subclass | One asset per crop. The Asset Manager can find and load them all. |
| Many rows of the same numbers, edited like a spreadsheet (prices, balancing) | `UDataTable` with a `USTRUCT` row | Can be imported from CSV |
| Project-wide tunables | `UDeveloperSettings` | Shows up in Project Settings, stored in `Config/` |
| Per-class tunables | `EditDefaultsOnly` properties, set in a Blueprint subclass | How `BP_FarmGrid` sets the art its field is drawn with |
| Per-placed-instance tunables | `EditAnywhere` properties | `AFarmGrid` size |
| Open-ended categories designers extend | `FGameplayTag` | Item categories, seasons |
| Small closed sets that code switches on | `enum class` | `EFarmTileState`, `EVestigeLoadOutcome` |

- **Identify content by stable IDs**, not by pointers, array positions, asset paths or display names. This matters most for saves: an ID still means the same thing after content is added, reordered, renamed or moved.
- **One canonical content ID.** Every content data asset has a `ContentId` property, an `FName` of the form `<Namespace>.<Name>` (`Base.Turnip`). It is typed in by whoever makes the asset; it is not derived from the asset's file name or path, so renaming or moving the asset doesn't change it. The asset's `FPrimaryAssetId` is built from it (the data asset overrides `GetPrimaryAssetId` to return its type and `ContentId`), so the Asset Manager and saves use the same ID. This ID is what saves store.
  - **Format:** exactly one dot; namespace and name are PascalCase ASCII letters and digits. Base content uses the namespace `Base`, which is reserved for it (checked once mods load); a mod uses its own name. Data validation (`IsDataValid`) rejects an asset with a missing or badly formed ID. IDs that differ only in case are the same ID, because `FName` ignores case.
  - **Unique within its primary asset type, which is its category.** There is no category segment (`Base.Character.Gage` fails validation): a character is `Base.Gage` of type `VestigeCharacter`, so its primary asset ID is `VestigeCharacter:Base.Gage`. The same name in two types is allowed, and is the convention for one thing in two roles (the crop `Base.Turnip` and the item it yields, `Base.Turnip`; the tool and the item `Base.Hoe`). A pairing is still always an explicit typed reference (`HarvestItemId`, a seed's `CropId`, an item's `ToolId`): code never builds one type's ID from another type's `ContentId`. Grouping that might change (human or robot, item categories) is a gameplay tag, never part of the ID (decision log, 2026-11-10).
  - **Primary asset types are part of the ID**, so choose them by data shape, one per content class (`UVestigeCharacterData` is `VestigeCharacter`, for humans and robots alike), never by story category. Like a content ID, a type's name never changes once a build has shipped; a rename then needs a `PrimaryAssetTypeRedirects` entry in the Asset Manager settings.
  - **Carry the type wherever the context doesn't fix it.** A property that names content is an `FPrimaryAssetId` with `meta = (AllowedTypes = "...")`, and its asset checks it in `IsDataValid` with `FindContentReferenceError`, because `AllowedTypes` only filters the editor's picker and imports, scripts and mods can put any type there. A save field, log line or console command uses the bare `ContentId` only where its type is fixed (a tile's `CropId`, "The tool {ToolId}", `BenchmarkField 20 Base.Turnip`). One that can name more than one type uses the full primary asset ID (`VestigeItem:Base.Turnip`): an `FPrimaryAssetId` property in data and saves, never a string, and `ToString()` in text. A collection keyed by a bare `FName` across types (seen content, a collection log) would merge the crop and the item `Base.Turnip`, so it is keyed by `FPrimaryAssetId`. A Blueprint that must tell content of any type apart uses the engine's **Get Primary Asset Id From Object**. This rule has no test; reviews check it.
  - **Only content.** Other IDs (save keys such as `Base.Inventory`, dialogue line IDs, quest IDs) are not content IDs and get their own rules when their system is designed.
  - **IDs never change once a build has shipped.** Fix a display name instead; that's a separate localized `FText`. If an ID really must change, add an old-to-new entry to an ID redirect list that loading applies before looking content up. The redirect list is deferred until the first ID has to change (decision log, 2026-10-29). When it comes, it is the engine's `PrimaryAssetIdRedirects` (Asset Manager settings, applied by `UAssetManager::GetRedirectedPrimaryAssetId`), keyed by the full primary asset ID, not a list of our own. When it comes, the content catalogue's `Find` applies `GetRedirectedPrimaryAssetId` itself, so saves and references in data are redirected in one place (today `Find` is a plain map lookup).
  - **Duplicates are errors.** At startup the game checks every content type for repeated IDs and logs an error naming both assets. Base content wins over mods; between two mods, the first one loaded wins until mod load order exists ([section 12](#12-designing-for-mods)).
  - **Unknown IDs** in a save are skipped with a logged warning, and the player is told some content couldn't be found ([section 12](#12-designing-for-mods), rule 6).
  - **Tests** cover the format, a duplicate ID and an unknown ID in a save. A redirected ID gets its test with the redirect list.
- **Gameplay tags** identify open-ended categories (item categories, seasons), not individual pieces of content.
- **Reference assets softly** (`TSoftObjectPtr`) when they don't have to be in memory with the referencing class. Hard references load everything they point to.
- **Code never hard-codes paths to our own assets.** Expose a property and set it in a Blueprint subclass, a data asset or config. Engine default assets (`/Engine/BasicShapes/...`) are fine as placeholders.

## 6. Saving

- **Each owner saves its own state.** An owner provides a function that returns a plain save struct (`FFarmTileSaveData`) and one that restores from it. The save subsystem collects and stores these structs. It doesn't read or write other classes' internals.
- **Save data is plain structs** of IDs and values. No object pointers.
- **Version the save.** The save game has a version number, raised when a layout change would make older saves load wrong. From the first public build, each older version gets a migration step ([Roadmap.md, section 6](Roadmap.md#6-before-a-public-release)). Until then there are none: nobody else has a save to keep, so an older save is refused like a corrupt file and the developer starts a new game (decision log, 2026-11-04).
- **Never lose the player's save by accident.** Only an explicit choice by the player (starting a new game) deletes or replaces a save that couldn't be loaded. What loading does:

| What's in the slot | Outcome |
|---|---|
| Nothing | Start a new game. No message needed. |
| A save of the current version | Load it. |
| An older version that migrates (from the first public build) | Load the migrated data. Before the first save in the new format overwrites it, keep a copy of the original file next to it. |
| A corrupt file, a newer version than this build understands, or an older version without a migration | Don't load it and don't crash. Tell the player and log why. Leave the file untouched: saving stays off until the player starts a new game or goes back to the title, which checks the files again, so a fresh day can't overwrite it. The player can start a new game, which is the explicit decision to replace it. |
| Content IDs this build doesn't know | Load the rest, skip those entries with a warning ([section 12](#12-designing-for-mods), rule 6). |

- **Never write over the newest good slot.** Alternate `Farm` and `Farm2`; advance the current slot and `SaveSequence` only on success. Loading picks the readable save with the highest sequence. Report a failure and try at the next save point. After an explicit reset there is no previous slot to fall back to.
- **Save at clear points.** An explicit new game saves once after the replacement map's actors begin play; after that, saving runs when a new day starts. An empty first launch isn't an explicit new game. The accepted cost: quitting mid-day loses everything since that morning. Saving is synchronous (`SaveGameToSlot`), which is fine while saves are small; move to `AsyncSaveGameToSlot` if writing a save causes a visible hitch.
- **One game, one save, through a registry** (2026-11-06, [Systems.md, section 1](Systems.md#1-saving-and-loading)). Every owner of saved state implements `IVestigeSaveable` and registers with `UVestigeSaveRegistry`, a game-instance subsystem in `Core/` that holds the game's state in memory as one record per key (`Base.Clock`, `Base.Inventory`), each with its owner's own version. Records nobody registers for (a mod's) are kept. `UVestigeSaveSubsystem`, also in the game instance, checks the slots for the title screen and applies a save once on Continue or direct farm start, before actor play, and writes every record on the new day; it names no owner. When the title's map opens it clears the game in memory, so the title always starts from nothing. Opening any other map doesn't load the file again, so the clock and the fields go on as they were, and the player's data crosses the map change through the registry ([section 2](#2-unreals-gameplay-framework-where-things-go)). Never open another map while a save is being written; with synchronous saves this can't happen yet.
- **Restore without side effects.** Restoring sets state directly; it doesn't replay game actions or broadcast "new day" again (`UVestigeClockSubsystem::RestoreFromSaveData`).
- **Test the save rules.** Save tests cover a save and load round trip through each owner's own save and restore functions, migration from every older version once there are migrations, a corrupt, older-version or newer-version file being left untouched, and unknown content being skipped.

## 7. Presentation: UI, audio and effects

- **Presentation depends on the game; the game doesn't depend on presentation.** UI, sounds and effects read state and listen to events. Game rules never call the UI, an audio component or a particle system directly.
- **The UI owns no game state.** It may keep display-only state, such as a message that is fading.
- **Cosmetics react to events.** When a tile is watered, the tile broadcasts a change and cosmetic code plays the splash. Gameplay code doesn't spawn the splash itself. Tool abilities execute a gameplay cue after a use that worked, and the cue plays the sound ([Systems.md, section 9](Systems/09-AbilitySystem.md) and [section 14](Systems/14-Audio.md)). Voices follow the same rule: the conversation component says which line shows, and the voice component plays its clip ([Systems.md, section 28](Systems/28-Voice.md)).
- **UI is UMG Widget Blueprints with C++ base classes.** The C++ base holds the logic and the Blueprint the layout and style, so the UI is laid out in the editor and mods can restyle it ([Systems.md, section 6](Systems.md#6-user-interface)). Common UI hosts every screen since Hob's dialogue box (2026-11-25): a root layout with a game and a menu layer, `UCommonGameViewportClient` routing input to the active screen, and Common Input telling the key hints which device the player used last.

## 8. C++ and Blueprints

The usual Unreal split, and Epic's own recommendation, is **C++ for systems, Blueprints for content**.

- **C++:** game rules, systems, data definitions, anything we test, anything that runs every frame or over many objects, and the base classes Blueprints extend.
- **Blueprints:** assigning assets (meshes, materials, sounds), tuning values, level layout and one-off level scripting, visual-only behavior like animation and effects timing.
- C++ classes are the base; Blueprint subclasses (`BP_...`) fill in assets and values. Code references the C++ class and gets the Blueprint through a `TSubclassOf` property (as `AFarmGrid::TileClass` does), never by asset path.
- If Blueprint logic grows past a handful of nodes, or two Blueprints duplicate it, move it to C++.

## 9. Modules and plugins

- The game is a **single runtime module** (`Vestige`). That's right for a project this size. Inside it, the code is split into folders by architecture layer ([section 14](#14-dependencies)), with the dependency order checked by a test, which gives most of what separate modules would without their cost (decision log, 2026-10-30).
- **`VestigeEditor`** is the editor-only module: editor tools, validators and custom detail panels, which must not ship. It is type `Editor` in `Vestige.uproject` and listed only in `VestigeEditor.Target.cs`, so the game target (`Vestige.Target.cs`) never builds it, and it may depend on editor modules (`UnrealEd`, `NiagaraEditor`). Nothing in `Vestige` includes it (the game module has no dependency on it, and `Vestige.Architecture.TheEditorModuleIsEditorOnly` checks the descriptors). It may include any runtime folder, through a private dependency on `Vestige`; it includes only `Core/VestigeSettingsLocal.h`. A game function it calls is exported on its own with `VESTIGE_API`, not its whole class. Its folders follow the system they serve (`Effects/`, `Landscape/`) and its log is `LogVestigeEditor`. Around Play in Editor and Simulate it applies the player's UI scale and then restores the editor's, so the setting depends on no HUD and does not leak into the editor session ([Systems.md, section 17](Systems/17-Settings.md)). What needs the editor is tested by editor Python tests in `EditorScripts/Tests/`, and checks of the assets it makes are game-module CQTests ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md), *Tests*). Lyra's `LyraEditor` is laid out the same way.
- Add another module only for a concrete reason:
  - **`VestigeTests`**: if the tests outgrow `Source/Vestige/Tests/`.
  - **A plugin**: for a system that's finished, self-contained and reusable in another project.
- Module dependencies are one-way and listed in `.Build.cs`. Prefer private dependencies.

## 10. Performance by design

**Performance is a requirement.** Unreal Engine 5 games are often known for stutter and high hardware demands, and most of that comes from choices made early: what ticks, what loads, what references what, and which rendering features are on. We make those choices deliberately, against a budget, and check the budget at every milestone. The code rules are in [CodingGuidelines.md, section 12](CodingGuidelines.md#12-performance).

Two things stay true at the same time: designs and code follow the always-on rules from the start, and optimizations that make code harder to read wait for a measurement.

### Budget

**Target hardware (confirmed by @DunderGG, 2026-10-29):** a 2020-era mid-range PC (an RTX 2060 or RX 5600 XT class GPU, a 6-core CPU, 16 GB of memory, an SSD) at 1920x1080 and the High scalability level.

| Budget | Limit | Notes |
|---|---|---|
| Frame time | 16.6 ms (60 fps) | On the target hardware at High, in a busy part of the farm |
| Game thread | 10 ms | All game thread work, engine included (`stat unit`) |
| Our gameplay code | 2 ms per frame | Everything in `Source/Vestige` that runs during normal play (Unreal Insights) |
| Hitches during play | No frame over 33 ms | Two frames at 60 fps. Includes first-time shader and PSO compilation and streaming |
| New day | 100 ms in total | All `OnNewDay` work plus the save, hidden by the sleep transition |
| Loading into the farm | 10 seconds | From the main menu or start of play, on an SSD |
| Video memory | 4 GB | At 1920x1080 High, of the target GPU's 6 GB; the rest is for Windows and other programs. 2.6 GB on the benchmark field (2026-11-05). In the CSV capture as `GPUMem/LocalUsedMB` |
| Memory | 8 GB in use (working set) | Of the target's 16 GB. 1.5 GB on the benchmark field, with 4.0 GB committed (2026-11-05). In the CSV capture as `PhysicalUsedMB` |

**Budget gameplay by system.** Before each milestone profile, assign each active gameplay system a share of the 2 ms normal-play allowance using its workload and any previous comparable profile. Keep the sum within that allowance and scale shares with the CPU limit below. Record each share alongside its measured cost from Unreal Insights in [PerformanceBaseline.md](PerformanceBaseline.md). Count nested work once, show unattributed time separately and mark missing measurements as unknown. Check the total too. Rendering keeps its [GPU pass budgets](Systems/29-Lighting.md#the-performance-budget-for-lighting).

A change that breaks the budget is a bug and is fixed before more features go in. If the budget itself turns out wrong, change it here and log the decision.

### Checking the budget without the target hardware

@DunderGG has no target-class PC (2026-12-05), so the budget is checked on the PCs he has, as scaled limits:

- **The measuring PC** (@DunderGG's desktop: RTX 4070 Ti Super, Ryzen 7 9800X3D) enforces the GPU budget scaled by its speed to an RTX 2060 and then cut by a 20% margin for the error in that conversion. Published benchmarks (3DMark Time Spy graphics scores) put its GPU at about three times a 2060, so the target's 14 ms GPU frame ([Systems.md, section 29](Systems/29-Lighting.md)) is **3.7 ms** there (14 / 3 x 0.8), and each pass's share is scaled the same way in that guide's table. Its CPU is about twice a 2020 six-core per thread, so the CPU-bound limits are read at half: the game thread **5 ms**, our gameplay code **1 ms**, the new day **50 ms**, loading into the farm **5 seconds** and hitches **16 ms** (most are CPU stalls: shader and PSO compiles, streaming). Memory and video memory are compared directly. Over these limits on the measuring PC is over the budget.
- **The laptop** (Core Ultra 7 258V with Arc 140V graphics, the hardware of current Windows handhelds, roughly half a 2060's GPU by the same benchmarks) runs the same benchmark at each milestone play-test, not more often, plugged in and in the performance power mode. At 1920x1080 High its GPU frame gives a second, independent estimate of the 2060 (about half its time). Until the rented run below, the stricter of the two estimates is the one enforced; if they disagree by more than the margin, the scale factors are looked at again here. At 1280x800 it is the handheld check, with a provisional pass ([GameDesign.md, section 14](GameDesign.md#14-decision-log)): Low holds 30 fps (33.3 ms) with no frame over 66 ms, and Medium is measured for the handheld default ([Systems.md, section 17](Systems/17-Settings.md)). A plugged-in laptop at full power runs faster than a handheld with the same chip on battery, so passing here is necessary, not sufficient. Its video memory is shared with the system, so its memory readings aren't compared with the budget. The weakest handhelds (about half this laptop's GPU) stay unmeasured.
- **One check on real low-end hardware** before a public demo or release, on a rented cloud PC ([Roadmap.md, section 6](Roadmap.md#6-before-a-public-release)), replaces the estimates with a measurement.

### Scalability

- The game runs at all four scalability levels (Low, Medium, High, Epic). The target hardware holds the budget at High; weaker machines play at Low or Medium.
- Expensive rendering features are options, not requirements: high-quality Lumen reflections and similar features are only on at Epic. The game's look must hold up without them.
- Every lighting, sky and post-process setting, with its value and why, is in [Systems.md, section 29](Systems/29-Lighting.md), with the GPU budget split by pass.
- How the project sets this up:
  - **No hardware ray tracing** (`r.RayTracing=False` in `DefaultEngine.ini`, checked by the test `Vestige.Rendering.HardwareRayTracingIsOff`). Lumen uses software ray tracing at every level, Epic included, so there is one lighting path to check and no ray tracing shaders to compile and ship.
  - **Cheaper volumetric clouds below Epic** (`Config/DefaultScalability.ini`, effects group, checked by the tests `Vestige.Rendering.CloudSamplesAreCappedBelowEpic` and `CloudSamplesAreFullAtEpic`). The engine doesn't scale clouds at all, so they cost the same at every level. High caps them at 48 samples along the view ray and 5 toward the sun (the engine's 96 and 10), Medium at 32 and 4, Low at 24 and 4. Epic and Cinematic name the engine's own values, because a level only sets the variables it lists: without them, switching from Low to Epic kept Low's caps. On the benchmark field, off screen at 1280x720, that is 0.83 ms at Epic, 0.31 at High, 0.20 at Medium and 0.16 at Low (0.74 at High at 1920x1080); the cloud edges get slightly grainier, the shapes and colours stay.
  - **Lumen reflections at Epic only, and no screen-space reflections at High** (`ReflectionQuality@2`, test `Vestige.Rendering.LumenReflectionsAreEpicOnly`): little on the farm's rough materials shows a reflection, and stills with SSR on and off showed no difference ([Systems.md, section 29](Systems/29-Lighting.md)).
  - **Low keeps shadows and occludes the sky light** (`ShadowQuality@0` sets `r.ShadowQuality=1` with a coarser sun; `GlobalIlluminationQuality@0` turns distance field AO on; tests `LowKeepsShadows` and `LowOccludesTheSkyLight`): the engine's Low has neither, so the sun and the sky light reached inside the farmhouse. Low's GPU frame was 2.19 ms off screen with them.
  - **Every variable the project sets at one level is set at every level** (test `Vestige.Rendering.EveryScalabilityOverrideIsSetAtEveryLevel`), so switching away from a level never keeps its value.
  - **Project-wide switches** in `DefaultEngine.ini`: motion blur, lens flares and MegaLights off, and Lumen tracing the global distance field only (tests `MotionBlurIsOffByDefault`, `LensFlaresAreOffByDefault`, `MegaLightsAreOff`, `LumenTracesTheGlobalDistanceFieldOnly`; [decision log](DecisionLog.md), 2026-12-11).
  - **New players start at High**, from `Config/DefaultGameUserSettings.ini`, instead of the engine's Epic. The player picks another preset in the settings; there is no benchmark at startup, and a first pick for handhelds, measured on the device, is a roadmap item ([Systems.md, section 17](Systems/17-Settings.md)).
  - **Lumen GI, virtual shadow maps and Substrate stay on, High included** (Lumen reflections are decided Epic-only, [Systems.md, section 29](Systems/29-Lighting.md)). Substrate is the material system the project's materials are made in. Lumen is the only dynamic global illumination for a sun that moves (the project has no baked lighting), and in the first baseline Lumen as a whole cost about 0.6 ms of a 6.0 ms GPU frame, 0.5 ms of it reflections, while its GI share wasn't measured ([Systems.md, section 29](Systems/29-Lighting.md), the budget; [Measuring](#measuring)).
  - **The default performance level stays Maximum** (Project Settings > Target Hardware). It isn't a quality level: on desktop, Scalable turns off auto-exposure, motion blur and anti-aliasing, and the dark nights depend on auto-exposure. Cost is set by the scalability levels.

### Design rules

- **Ticking is opt-in.** Most things react to events or timers. Only things that genuinely change every frame tick (`UVestigeClockSubsystem` runs the clock, `AVestigeSkyLighting` fades the lights and the stars; the sun and the moon themselves turn only in steps). Owners broadcast state changes so nobody has to poll them.
- **Event-driven daily updates.** Farm logic mostly happens once a day, on `OnNewDay`, while the sleep transition hides the work. Nothing checks crops every frame.
- **Find once, keep the reference.** Well-known objects are found through one `Find` / `Get` or registration ([section 4](#4-how-systems-talk-to-each-other)), never searched for every frame.
- **Load ahead, load softly.** Content is soft-referenced and loaded with its bundle before it's needed ([section 5](#5-data-and-content)). Nothing loads synchronously while the player is playing.
- **Scale with distance and relevance.** When there are many robots, animals or effects, things far away or off screen update less often or not at all (tick intervals, Unreal's significance manager, animation update rate optimization). Design new crowds with this in mind from the first version.
- **Decide structure up front when its cost is known, and optimise details when a profile says so.** Some costs are known before anything is measured: an actor, components and materials for each of thousands of tiles, or a system that has to work across maps. A small test level never shows them, so those choices are made when the design is, as the tiles were ([CodeReview.md, C2](Reviews/CodeReview.md#c2--one-actor-per-tile-each-with-two-meshes-and-two-dynamic-materials)). Things that repeat by the hundred or thousand (tiles, crops, placed objects, robots) are data drawn with instances, not an actor each ([Systems.md, section 22](Systems.md#22-farm-fields-and-tiles)). Optimisations that make code harder to read still wait for a measurement.

### Content rules

What content does to performance is decided when it is made, so these apply to art and level work as well as code:

- **Meshes:** Nanite for every static mesh, low-poly props included: with virtual shadow maps a mesh without it costs much more to draw into the shadows. Skinned meshes (the farmer, robots) and anything Nanite doesn't suit get LODs.
- **Swaying crops and foliage** use World Position Offset sparingly: it makes virtual shadow maps redraw those shadows every frame. Set the mesh's WPO disable distance so distant plants stop moving.
- **Lights:** the sun and sky light are the main lights. Extra movable lights (robot lamps, windows) are small and few; outdoors they usually don't cast shadows, and a light inside a building does (a shadowless one shines through the walls, [Systems.md, section 29](Systems/29-Lighting.md)). The sun turns in steps (`SunStepDegrees` on the day cycle), not every frame: virtual shadow maps redraw all of a light's cached shadows whenever its direction changes.
- **Translucency:** the haze and similar effects use fog (exponential height fog; volumetric fog only once a design such as dust storms measures it, [Systems.md, section 29](Systems/29-Lighting.md)) and post-processing, not stacked translucent planes, which multiply GPU cost.
- **Triangle and texture budgets** are in [CONTRIBUTING.md, Budgets](../CONTRIBUTING.md#budgets): textures 1024 or smaller and props in the hundreds of triangles, unless there's a stated reason.
- **References:** check the Size Map of every new Blueprint and data asset ([CodingGuidelines.md, section 12.4](CodingGuidelines.md#124-assets-and-loading)).

### Measuring

- Use `stat unit`, `stat game`, `stat gpu` and Unreal Insights to find real costs, in a packaged Development build or a Standalone Game launch rather than Play in Editor ([CodingGuidelines.md, section 12.9](CodingGuidelines.md#129-measuring)).
- At the end of each roadmap milestone, profile the same packaged Development build on the measuring PC and the laptop against the scaled limits above, in a fixed scene (the farm at midday and at night, the sleep transition, loading in) and add a row to the baseline in [PerformanceBaseline.md](PerformanceBaseline.md). Compare with the previous row; a regression gets fixed or explained.
- Keep the farm Landscape free of material displacement. The [paired ground measurements](PerformanceBaseline.md#2026-12-12-landscape-displacement) found that tessellation alone exceeded the entire ground allowance.
- Keep both ground normals. `M_Landscape` uses coarser gravel mips only where the gravel weight is zero. Compare materials on the [same terrain](PerformanceBaseline.md#2026-12-12-matched-landscape-materials) because the blockout floor ends inside the farm.

**Latest results** (2026-11-05, after the instanced tiles; packaged Development build, off screen at 1920x1080 High, a 60 by 60 field of ripe turnips): the frame takes 5.1 ms on average (the GPU 4.6 ms) against the 16.6 ms budget, and the new day 12.6 to 13.5 ms of game thread against its 100 ms. These are from a PC with about three times the target's GPU, not from the target: the GPU's 4.6 ms is over its scaled limit of 3.7 ms. Every run, how it is measured and what it found: [PerformanceBaseline.md](PerformanceBaseline.md).

## 11. Patterns borrowed from Lyra

Lyra is Epic's reference for a well-structured UE5 game. It is built for a large team and multiplayer, so **we adopt a Lyra pattern when we have a concrete need for it, not before.** When we do, we follow how Lyra and Epic's documentation build it, as written down per system in [Systems.md](Systems.md).

| Lyra pattern | Status in Project Vestige |
|---|---|
| Thin actors, behavior in components (`ULyraHealthComponent`, `ULyraHeroComponent`) | **Adopted.** `AVestigePlayerCharacter` derives from `ACharacter` and uses `UFarmingComponent`. New behaviors (fishing, resting) become new components; stamina is an attribute on the ability system ([Systems.md, section 9](Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system)). |
| Subsystems instead of singletons and managers | **Adopted.** `UVestigeSaveSubsystem`, `UVestigeSaveRegistry`, `UVestigeClockSubsystem`, `UFarmFieldSubsystem`. |
| A project prefix on every class (`Lyra...`) | **Adopted.** `Vestige` for every new type, including farming types. Existing names stay ([CodingGuidelines.md, section 2.2](CodingGuidelines.md#22-the-vestige-project-prefix)). |
| Data assets describing content (`ULyraPawnData`) | **Adopted** for crops (`UFarmCropData`), tools (`UVestigeToolData`) and items (`UVestigeItemData`). |
| Item definitions built from fragments (`ULyraInventoryItemDefinition`, `ULyraInventoryItemFragment`) | **Adopted** for items, as data assets rather than Lyra's Blueprint classes ([Systems.md, section 8](Systems.md#8-inventory-and-items)). Lyra's inventory component comes with our inventory. |
| Gameplay tags for identifiers | **Later**, for open-ended categories. Closed sets stay enums. |
| Input actions mapped to tags through data assets | **Built** (2026-11-07, [CodeReview.md, H6](Reviews/CodeReview.md#h6--input-is-built-in-c-with-hard-coded-keys)). `IA_` / `IMC_` assets, and `UVestigeInputConfig` (`DA_InputConfig_Player`) mapping each action to a native input tag; the character binds by tag to the owning components. Lyra's ability input actions and custom input component are skipped until a key maps straight to an ability ([Systems.md, section 5](Systems.md#5-input)). |
| Gameplay Message Router | **Not yet.** Plain delegates are enough. |
| Game Feature plugins and modular gameplay actors (actors that accept components from plugins) | **Later**, as a likely building block for mod loading ([section 12](#12-designing-for-mods)). |
| Gameplay Ability System | **Adopted, starting with stamina** (not built yet). The ability system component on the player state, attribute sets, gameplay effects and ability sets as data, as in Lyra; see [Systems.md, section 9](Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system). |
| Common UI and a layered root layout (`UPrimaryGameLayout`) | **Adopted** with Hob's dialogue box (2026-11-25): `UCommonGameViewportClient`, a layout of two stacks made by `AVestigeHUD`, the HUD as the game layer's activatable widget, Enhanced Input support. CommonGame's UI manager and policy are skipped ([Systems.md, section 6](Systems/06-UserInterface.md)). |
| Experiences, replication | **Not adopted.** Each adds a lot of setup that a single-player prototype doesn't need. Revisit when a feature calls for one. |

## 12. Designing for mods

**Goal: other people can add content and behavior to the game without our source code.**

**Status: mod-oriented design, not mod support.** The game can't load mods today, and nothing in it is a promised mod API yet. We follow the rules below so mod loading can be added later without a rewrite.

### How Unreal games are modded

- A mod is usually a **plugin**: content (meshes, data assets, Blueprints) plus, rarely, C++. Unreal doesn't discover, mount or activate plugins added to a packaged game on its own; the game has to do that, and the plugin's content has to be cooked for the same engine version.
- **Content and Blueprint mods** are the kind we design for. C++ mods have to be compiled against exactly the same engine version and build as the game, which is fragile; we don't plan for them.
- Lyra's **Game Feature plugins** are a likely building block. A Game Feature can add data assets, add components to existing actors and register gameplay tags without the base game knowing it exists. They aren't a mod loader, though: the game has to register and activate each one through the Game Features subsystem, and deactivation, dependencies and their lifecycle are ours to design.
- The best way to keep the game moddable is to **build the base game the way a mod would be built**: base content goes through the same discovery, IDs and extension points a mod would use.

### Rules from now on

1. **Content is discovered, not listed.** Crops, tools, items, recipes and shop stock are data assets of a registered primary asset type (for example `FarmCrop`). The game asks the Asset Manager for every asset of that type. There are no hard-coded lists or `switch` statements over content, so a mod adds a crop by adding a data asset.
2. **Enums only for fixed mechanics.** An `enum class` is fine for states that mods shouldn't extend, like `EFarmTileState` (grass, tilled, planted). Anything a modder might want more of (tools, crops, item categories) is a data asset or a gameplay tag.
3. **Namespaced IDs.** Every piece of content has a stable `ContentId` of the form `<Namespace>.<Name>`, with the format, rename and duplicate rules in [section 5](#5-data-and-content). Base game content uses `Base` (`Base.Parsnip`, `Base.WateringCan`). Mods use their own name. An ID is unique only within its primary asset type (`VestigeCharacter:Base.Gage`) and has no category segment. Gameplay tags we define live under `Vestige.`; mods add their own.
4. **Deliberate extension points.** Key classes are `Blueprintable`. Meaningful moments get Blueprint-assignable events or `BlueprintNativeEvent` hooks (a crop is harvested, a new day starts, a tool is used). Main actions are `BlueprintCallable`. Mark these with `/** Extension point: ... */` in the header. Everything else stays private, because every exposed function is a promise to modders.
5. **Behavior in components, and actors that tolerate extra ones.** A mod adds behavior by adding a component to an existing actor. Actors must not assume they have a fixed set of components, and systems should look for components and interfaces rather than concrete classes.
6. **Saves survive missing content.** Saves store content IDs, never positions in a list. When a save mentions content that no longer exists (a mod was removed), loading skips it with a warning instead of failing.
7. **No hard asset paths in code**, as in [section 5](#5-data-and-content). Mods can only replace or extend what goes through properties, data assets and the Asset Manager.

### Extension points today

What a Blueprint can use so far (rule 4). Each is marked `/** Extension point: ... */` in its header, and the tests `Vestige.ExtensionPoints.*` list them, because mod Blueprints use them by name: renaming or hiding one breaks every mod that uses it, so a rename needs a `PropertyRedirects` or `FunctionRedirects` entry in `[CoreRedirects]`, and a change to the list is a change to the mod API.

| Extension point | On | What it says |
|---|---|---|
| `On New Day` (`OnNewDayBlueprint`), with the day's number | `UVestigeClockSubsystem`, found in any Blueprint with **Get Vestige Clock** (the node Unreal makes for a game-instance subsystem), so it works in every map | A new day started. After `OnNewDay`'s C++ listeners (the farm has grown) and before `OnNewDayFinished` (the save), so what a listener changes through the game's functions is saved. It has `OnNewDay`'s contract: every change to saved state finishes in the handler ([section 15](#15-the-day-flow)) |
| `On Crop Harvested`, with the crop and the tile's coordinates (`FIntPoint`) | `UFarmingComponent` on the player's pawn | The player harvested a crop: the harvest is in the bag and the tile is tilled soil again. The tile was an actor until 2026-11-05 ([Systems.md, section 22](Systems.md#22-farm-fields-and-tiles)) |
| `On Tool Used`, with the tool and the tile's coordinates (`FIntPoint`) | `UFarmingComponent` on the player's pawn | A tool use changed the farm. Uses that change nothing (and so cost nothing) aren't broadcast. For a harvest it follows `On Crop Harvested` |
| **Get Content Id** | `UVestigeContentData`, so every crop, tool and item | The content's ID (`Base.Turnip`), for telling which crop or tool an event names without a hard reference to its asset. Unique only within its primary asset type (a crop and an item can both be `Base.Turnip`); to tell content of any type apart, use the engine's **Get Primary Asset Id From Object** |
| **Get Interaction Options**, **Interact** and **Step** (`IVestigeInteractable`, with `FVestigeInteractionOption`) | Any actor that implements the interface, in C++ or a Blueprint, plus a shape with the `VestigeInteractable` collision profile | What the player can do with the actor now (the first option is the one the interact key uses), and doing it. An option can say where it is (`bHasLocation`, `Location`) when that isn't the actor (the farm grid's ripe tile); the player must face that location, or, without one, face the actor's shape. An option with a `StepText` can be stepped: **Step** shows the actor's next or previous offer. `ItemId` names the item whose icon the target card shows. While it is what the interact key would use, all of the actor's meshes are outlined and the prompt stands over them, with nothing to set up; an option with a location gets the prompt there and no outline. The interactable owns what happens ([Systems.md, section 7](Systems.md#7-interaction)) |
| **Is Met** (`UVestigeDialogueCondition`, `Blueprintable`, picked in a dialogue asset) | A Blueprint subclass of the condition, chosen in `Conditions` of a conversation or reply | Whether a conversation or reply applies now, from the `FVestigeDialogueContext` it is given (speaker, day, time of day, met, talks today, crops at risk and lost and the rest). Asked for every candidate on each talk, so it is cheap and changes nothing; it has no world of its own ([Systems.md, section 11](Systems/11-Dialogue.md)) |
| **Apply** (`UVestigeDialogueOutcome`, `Blueprintable`, picked in a dialogue asset) | A Blueprint subclass of the outcome, chosen in `Outcomes` of a line or reply | What showing the line or choosing the reply does, given the same context. Changes state only through its owners' functions. None is built yet; the trust track adds the first |

How they are built: an event is a `BlueprintAssignable` dynamic multicast delegate on the class that owns the moment, following [section 4](#4-how-systems-talk-to-each-other). Not yet exposed: callable main actions (tilling a tile, adding an item) and the state behind them (a tile's state, the clock, the inventory), which come when a mod or content Blueprint first needs them ([Roadmap.md, 4.1](Roadmap.md#41-foundations)).

### Before we say the game supports mods

All of these have to exist and be tested in a packaged build first:

- **Discovery and mounting:** finding mod plugins in a mods folder of a packaged build and mounting their cooked content.
- **Asset Manager scanning:** the primary asset types are configured to scan plugin content, so a mod's data assets are found like base content.
- **Activation:** turning a mod on and off, and what happens to its content in a running game.
- **Load order and conflicts:** which mod wins, and how duplicate content IDs are reported ([section 5](#5-data-and-content)).
- **Versions:** which game versions a mod works with, and what happens when it doesn't.
- **Saves without the mod:** a save made with a mod loads without it ([section 6](#6-saving)).
- **Trust and consent:** mods run with the player's trust (a Blueprint mod can do anything the game can), so the player turns each mod on knowingly, and the game never runs mods from untrusted sources automatically.
- **A documented mod API:** which classes, events and functions are extension points (rule 4).

### What we leave for later

- Everything in the list above.
- Moving base content into its own Game Feature plugin.
- A mod kit: the editor setup modders would build with.
- Letting mods override base content rather than only add to it.

---

# Part B: Project Vestige's design

## 13. Systems and ownership

One row per class, lowest layer first: its job in a sentence and what it doesn't own. How it does its job is in its header comment and in its system's guide in [Systems.md](Systems.md).

| Class | Kind and layer | Job | Does not own |
|---|---|---|---|
| `UVestigeSaveRegistry` | Game-instance subsystem, `Core/` | The game's saved state in memory, one record per key: hands each owner its part when it registers, asks every owner for its part when the game is saved and the open map's owners as it tears down, and keeps records nobody claims ([Systems.md, section 1](Systems/01-Saving.md)) | Files and slots; what any owner saves; game rules |
| `IVestigeSaveable` and `FVestigeSaveRecord` | Interface and struct, `Core/` | What every owner of saved state provides (a key, a layout version, writing and reading its part, a new game) and the record a part is stored as | Which owners exist |
| `UVestigeFeedbackSubsystem` | World subsystem, `Core/` | Carrying feedback reports (a `Vestige.Feedback` tag, values and clauses, each a tag and values another row words) from game code to presentation, and writing each to the log ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md)) | The player's text, showing messages, or knowing who listens |
| `UVestigeMilestoneSubsystem` | Game-instance subsystem, `Core/` | The game's one-time milestones (gameplay tags under `Vestige.Milestone`, the farm's firsts among them): reaching one once per game, whether one is reached, broadcasting a new one (`OnMilestoneReached`), and its save part `Base.Milestones` ([Systems.md, section 11](Systems/11-Dialogue.md), the farm's firsts) | When a milestone happens (each event's owner reaches it), what a milestone gives (trust is the character data's and the relationship component's) |
| `UVestigeSettingsLocal` | The engine's game user settings (`UGameUserSettings` subclass, `GameUserSettingsClassName`), `Core/` | The player's settings for this machine in `GameUserSettings.ini`: the four volumes and `OnVolumeChanged`, UI scale applied to the engine DPI multiplier, the quality preset (every scalability group, the render resolution kept), window mode, resolution and V-sync, reduced motion and `OnReducedMotionChanged`, applying graphics changes through the engine, applying a display change unconfirmed and keeping or reverting it, saving when asked ([Systems.md, section 17](Systems/17-Settings.md)) | When the UI scale is applied and restored around Play in Editor (the `VestigeEditor` module's); setting the volume buses (the volume subsystem's); the screen; pending display values, the confirm and its countdown, and when to save (the screen's); key bindings (Enhanced Input's user settings); anything in the farm save |
| `UVestigeStaminaSet` | Attribute set, `AbilitySystem/` | The stamina numbers and their limits (0 to the maximum), the out-of-stamina tag, and the stamina's save part ([Systems.md, section 9](Systems/09-AbilitySystem.md)) | What costs stamina, when it refills |
| `UVestigeAbilitySet` | Data asset, `AbilitySystem/` (`DA_AbilitySet_Player`) | A list of attribute sets and abilities granted together, and granting them to an ability system | When it is granted, runtime state |
| `VestigeGameplayTags` | Native gameplay tags, `AbilitySystem/` | The tags C++ uses: abilities, set-by-caller data, states, feedback reasons, input and gameplay cues | Tags only content uses, which stay in `DefaultGameplayTags.ini` |
| `IVestigeInteractable` + `FVestigeInteractionOption` | Interface and struct, `Interaction/` | What a usable thing offers an interactor now (its options, each with the item it is about and what stepping is called), its optional target-card name and details, doing one, and stepping to its next or previous offer; the `Interactable` collision channel and profile names ([Systems.md, section 7](Systems/07-Interaction.md)) | What any interactable does; finding them |
| `UVestigeInteractionComponent` | Component on the player's pawn, `Interaction/` | Finding the nearest faced interactable with a timer query on the `Interactable` channel, telling listeners when the focus changes (`OnFocusChanged`) and when only its option's place does (`OnFocusMoved`), using its first option and telling so just before (`OnInteracting`), and stepping it through its offers | What any interactable does; input; showing the prompt or the outline (`UVestigeFocusMarkerComponent`'s); what the owner aims at |
| `UVestigeGameplayAbility_Interact` | Gameplay ability, `Interaction/`, granted by `DA_AbilitySet_Player` | That interacting goes through the ability system, and that a tool use blocks it (`Vestige.State.UsingTool`) | Which interactable, what it does |
| `UVestigeContentData` | Abstract data asset base, `Content/` | What all content shares: the `ContentId` and the primary asset ID built from it, the display name, the `Visuals` bundle, and checking the ID in data validation ([Systems.md, section 2](Systems/02-Content.md)) | Anything specific to one kind of content |
| `UVestigeZoneData` + `FVestigeCompassLocation` | `UVestigeContentData` subclass, primary data asset `VestigeZone` and its marker descriptor, `Content/` | One zone or hub: its soft map reference, and which zone names a given map (`FindForMap`); the authored HUD image and 360-degree compass panorama; the world-north yaw and each destination's stable ID, fixed world bearing and icon; and its level-eligible `FText` tip and spoiler-free lore pools. These definitions are static; a later travel/world-map owner filters them using runtime discovery and route state ([Systems.md, sections 2](Systems/02-Content.md) and [6](Systems/06-UserInterface.md)). The current one-map slice has no such provider, so it has no eligible destination icons | Loading its UI image bundle, showing the compass or card, dynamic discovery and route state |
| `UVestigeAssetManager` | The project's Asset Manager, `Content/` | Startup checks of all content (content IDs used twice) and loading the global game data once | Loading content for gameplay systems |
| `UVestigeContentCatalog` | Game-instance subsystem, `Content/` | Every content definition with its visuals, loaded once per game before any world plays; finding one by ID, never loading | Loading icons or other bundles for a UI, content added while a game runs, the global game data |
| `UVestigeGameData` | Primary data asset, `Content/` (`DA_GameData`) | Global data code needs that isn't one piece of content: today the gameplay effects code applies and the calendar | Who applies the effects, the amounts, runtime state |
| `FVestigeCalendar`, `FVestigeSeason` and `FVestigeDate` | Structs, `Content/` (the calendar is `UVestigeGameData`'s) | The calendar's definition (the seasons in order with their tags and names, the days in a season), the pure rule that turns a day count into a date (year, season, day of the season, days left), the values a report about a date gives, and checking the definition ([Systems.md, section 4](Systems/04-Time.md)) | The day count, when a season starts, showing the date |
| `GE_StaminaCost`, `GE_StaminaRefill`, `GE_LateNightDrain`, `GE_Exhausted` | Gameplay effect Blueprints (`Content/Vestige/Abilities/`) | What each effect does to stamina or the exhausted state, changed in the editor by designers and mods | Who applies them, the amounts |
| `UVestigeToolData` | Primary data asset `VestigeTool`, `Content/` | One tool's definition: the ability that is its behaviour, its held mesh, stamina cost and use time, and its use's presentation: the montage, the impact time and the cue overrides a mod swaps ([section 15](Systems/15-EffectsAndFeedback.md), built 2026-12-09) | Which tools the player has, the grip offset in the hand |
| `UFarmCropData`, `FFarmSeasonFit` | Primary data asset `FarmCrop`, and a struct (with `EFarmSeasonFit`), `Content/` | One crop's definition: its seasons and the pure rule of whether planting it on a day fits them, its answer (`FFarmSeasonFit`) and that answer's report values (out of season, too late, the days before it would wither, [Systems.md, section 22](Systems/22-FarmFields.md)), the names of a planted crop's risks (`EFarmCropRisk`), growth and when it is ripe, its meshes and its look (mesh and scale) on each growth day, and the item a harvest gives and how many; its response to tile contamination (watered nights per growth day on each level, the lowest level it may be planted on, the levels a harvest cleans) and its mutated form (harvest item and ripe mesh) ([Systems.md, section 27](Systems/27-Contamination.md)) | The contamination levels and the mutation chance (the field settings'); runtime state such as growth or which tiles grow it; the date (the clock's); what the player is told; prices, which belong to items |
| `UVestigeItemData` | Primary data asset `VestigeItem`, `Content/` | One item's definition: stack size, sell price (what the shipping bin pays for one; 0 means it doesn't sell, `CanBeSold`), its icon (a soft texture in the `Icons` bundle), its description and its fragments ([Systems.md, section 8](Systems/08-Inventory.md)) | Runtime state such as how many the player has; what only some items have, which is a fragment; what a shop charges (the shop's); loading the icon (the widget that shows it) |
| `UVestigeShopData` + `FVestigeShopOffer` | Primary data asset `VestigeShop`, `Content/` (`DA_Shop_Farm`, the seeds, and `DA_Shop_FarmMachines`) | A shop's stock: its offers, each an item ID and the price of one, and finding the offer for an item ([Systems.md, section 26](Systems/26-Shops.md)) | Runtime state (the stock is unlimited and nothing about a shop is saved); buying; where the shop stands |
| `UVestigeItemFragment` and subclasses | Instanced objects inside an item asset, `Content/` | One aspect only some items have: `UFarmSeedFragment` the crop a seed plants (and `FindCropOf`, the one way from an item to its crop in the catalogue), `UVestigeToolFragment` the tool an item is, `UFarmWaterContainerFragment` that an item holds water and how much (`Capacity`; the item mustn't stack), and `UFarmPlaceableFragment` the placed mesh, coverage radius and whether it waters at dawn | Runtime state (the water in a can is its slot's stat), the item's other aspects |
| `UVestigeCharacterData` | Primary data asset `VestigeCharacter`, `Content/` (`DA_Character_Hob`, `Base.Hob`) | One character's definition, robot or human: its display name, its description for the target card, its tags (`Vestige.Character.Robot` or `.Human`) and the trust each milestone gives toward it (`TrustFromMilestones`); later its schedule and the body to spawn ([Systems.md, sections 10](Systems/10-Robots.md) and [11](Systems/11-Dialogue.md)) | Runtime state, how the player stands with it (the relationship component's), its conversations (each names its speaker), where it stands |
| `UVestigeDialogueData`, `FVestigeDialogueLine`, `FVestigeDialogueChoice` | Primary data asset `VestigeDialogue`, `Content/` (one per conversation, `DA_Dialogue_HobFirstMeeting`) | One conversation: its speaker, its delivery (a talk, or one line said in passing), priority and conditions, its lines with their string-table texts (several for a pool), next lines, replies and outcomes, and checking them in data validation | Choosing or running a talk, any state, showing it |
| `UVestigeDialogueCondition`, `UVestigeDialogueOutcome` and subclasses, `FVestigeDialogueContext` | Instanced objects inside a dialogue asset, and the struct they read, `Content/` | Whether a conversation or reply applies now (has met, talked today, time of day, trust, a flag and its days since, a milestone, the date, whether the farm has a crop at risk or lost; extension points for mods), and the outcome base class (what showing a line or choosing a reply does) | Gathering the context's values (the conversation component's); when a crop is at risk (`FFarmTileState`'s); the state an outcome changes (its owner's); outcomes that change relationship state (`Characters/`) |
| `UVestigeVoiceData` + `FVestigeVoiceLine` | Primary data asset `VestigeVoice`, `Content/` (`DA_Voice_Hob`, `Base.Hob`) | A set of voice clips, each for one string-table text (soft, in the `Voices` bundle), with the words each clip was made from, the set's priority over other sets for the same text, and checking them in data validation ([Systems.md, section 28](Systems/28-Voice.md)) | Choosing, loading or playing a clip; the text itself (the string table's); which line shows |
| `UVestigeClockSubsystem` | Game-instance subsystem, `Time/` | Game time across maps: the day and the clock, today's date from its copy of the calendar, their events (the new day, the start of a season, each minute and hour, the day's end), how the day ended, holding the clock while any reason holds it (a talk, the bag screen), running forward and jumping to a day for developer commands, and its save part, including the day in a save that isn't loaded ([Systems.md, section 4](Systems/04-Time.md)) | Lighting, tiles, saving, HUD, what any hour or season means, telling the player, starting the next day |
| `UVestigeClockSettings` | Developer settings, `Time/` | How the clock runs: its speed and its hours (the day's start and end, sunrise and sunset) | The clock's state |
| `AVestigeSkyLighting` | Placed actor, `Time/` | The lighting, read from the clock: the sun (the placed directional light, set below the horizon at night) and the moon (its own `MoonLight`, the atmosphere's second light, opposite the sun), both turned in steps, and which of them casts shadows; the sky light, the night exposure, how strongly the stars show (none by day, fading in after sunset and out before sunrise), and the night value materials read (`MPC_World`'s `NightFade`, [Systems.md, section 15](Systems/15-EffectsAndFeedback.md)) | The clock, days, events, the sky atmosphere and clouds (the dusk and the disks are the atmosphere's), drawing the stars (its dome's), the level's look (`BP_LevelLook`) |
| `BP_LevelLook` | Placed Blueprint actor with one unbound post-process component, `Content/Vestige/Lighting/`, one per outdoor level, set up by `EditorScripts/SetUpLevelLook.py` | Every post-process value of the level's look: the exposure's range and speeds, bloom, vignette, grading ([Systems.md, section 29](Systems/29-Lighting.md)) | The night's exposure bias (`AVestigeSkyLighting`'s `NightPostProcess`), interiors' exposure (their bound volumes), the lights, sky and fog |
| The farm's Landscape (engine `ALandscape`, tagged `HomeFarm.Landscape`) with `M_Landscape`, `MI_Landscape_Farm`, `LI_Dust`, `LI_DeadGrass`, `LI_PathDirt`, `LI_Rubble`, `LGT_DeadGrass`, `SM_DeadGrass_*` | Placed engine actor in `L_Farm` and its assets (`Content/Vestige/Environment/Ground/`), built by `EditorScripts/BuildFarmLandscape.py` | The ground everything outdoors stands on: its heights (currently flat over the old slice reservation, rolling beyond), its four paint layers and their look, and the dead grass the engine scatters on the `DeadGrass` layer ([Systems.md, section 30](Systems/30-Landscape.md)) | Where the farm's places are (the [approved layout](Levels/HomeFarm/Layout.json) for design and the blockout script for the existing slice), the core's visible edge (the fence and ridge kit), the land past its border (the backdrop), lighting |
| `UVestigeSkyDomeComponent` | Component on `AVestigeSkyLighting`, `Time/` | Drawing the stars in its level, at the star strength it is given, as an additive layer over the atmosphere's sky, behind the clouds and fog, out of every capture, and hidden while there are none ([Systems.md, section 4](Systems/04-Time.md)) | The clock and the hour, when the stars show, the sky's colour and the sun's and moon's disks (the sky atmosphere's), clouds and lights |
| `UVestigeInventoryComponent` | Component on the player state, `Inventory/` | The items the player carries: the slots (27, three rows of the hotbar's 9) and the starting items, adding and removing by item ID, moving a stack between slots (move, swap or top up, with its stats), each slot's stats (a tag and a value per stat, such as a can's water), the hotbar and the item in hand, their events, reporting an add that starts a stack outside the hotbar (`Vestige.Feedback.Inventory.AddedToBag`), and its save part ([Systems.md, section 8](Systems/08-Inventory.md)) | What items do (planting, eating, which tool an item is); what a stat means or its limits; money (the wallet's); showing the bag, picking a stack on screen, the message's text |
| `FVestigeInventory` | Struct, `Inventory/` | The slot rules: stacks up to each item's limit, topping up stacks before filling empty slots, all or nothing, and which slots an add started new stacks in; moving a stack onto an empty slot, another item (a swap) or the same item (a top-up, or a swap when that stack is full); stats only on items that don't stack, going with their item and cleared when their slot empties | Finding or loading items, events, saving, what a stat means, which slots are the hotbar |
| `UVestigeWalletComponent` | Component on the player state, `Inventory/` | The player's money: the amount (0 to `MaxMoney`), the starting purse (`StartingMoney`, 100), adding to it (with the source tag the payer gives, under `Vestige.Money`) and spending from it (`SpendMoney`, all or nothing), `OnMoneyChanged` with each change's old and new totals and source (`FVestigeMoneyChange`), and its save part `Base.Wallet` ([Systems.md, section 25](Systems/25-Selling.md)) | What pays or costs money (the shipping subsystem, the buying rule); the items; showing the money or counting it up (the money line's) |
| `VestigeShop::Buy` + `EVestigeBuyResult` | Free function and enum, `Inventory/` | The buying rule every shop uses: refuses with a reason (the bag before the purse) and changes nothing, or spends the price from the wallet and adds the items to the inventory ([Systems.md, section 26](Systems/26-Shops.md)) | The stock and its prices (the shop data's); where a purchase is made; telling the player |
| `UFarmFieldSubsystem` | Game-instance subsystem, `Farming/` | Every map's farm data: one `UFarmField` per field ID, made with the settings' water rules, the new day on every field whether its map is open or not and the sprinkler pass before `OnFieldsAdvanced`, withering out-of-season crops on every field when the clock starts a season and the one morning line that tells the player, counting the crops at risk and lost on every field when asked, the game's mutation seed (new each new game) passed to each field's night, applying a grid's starting contamination to a field only when it makes it, and their save part, including validating saved placements against the content catalogue ([Systems.md, sections 16](Systems/16-PlacingAndBuilding.md), [22](Systems/22-FarmFields.md), [24](Systems/24-Water.md) and [27](Systems/27-Contamination.md)) | Which map is open, drawing fields, the rules of one tile, where a field starts contaminated (the grid's) |
| `UFarmFieldSettings` | Developer settings, `Farming/` | The numbers new fields start with: water (`FFarmWaterRules`: the cap, the steps per watering, the nightly fall) and contamination (`FFarmContaminationRules`: the highest level, the mutation chance on each level), in Project Settings | The rules that use them, any tile's level, how a crop responds to a level (the crop's) |
| `FFarmContaminationRules`, `FFarmContaminationArea`, `FarmContamination::RollsMutation` | Structs and a pure function, `Farming/FarmContamination.h` | The shared contamination numbers and reading them, one rectangle of a starting layout, and the repeatable mutation roll from a seed, field, tile and day ([Systems.md, section 27](Systems/27-Contamination.md)) | The seed (the field subsystem's), when a roll happens (the field's night), any tile's level |
| `UFarmWaterSubsystem` | Game-instance subsystem, `Farming/` | The farm's clean water store across maps: what is left today (refilled by the day, with no new-day handler), drawing from it, and its save part `Base.FarmWater` ([Systems.md, section 24](Systems/24-Water.md)) | The well actor, the cans, the supply number (the settings'), the clock, telling the player |
| `UFarmWaterSettings` | Developer settings, `Farming/` | The farm water's numbers (the well's `WellWaterPerDay`, clamped to at least 0 when read), in Project Settings; apart from the field settings because the water subsystem owns them and more come with collectors, the purifier and the sprinkler | The store, the water left today, the can's capacity (its fragment's) |
| `FFarmWaterStore` | Struct in the water subsystem, `Farming/` | The store's rule: a daily supply less what was drawn on the day it was drawn, a full supply on any other day, never below 0 | The day (passed in), the supply number (passed in), saving |
| `FarmWateringCan`, `EFarmWaterQuality` | Functions and an enum, `Farming/` | The can's rules over an inventory slot: its water amount and quality, choosing the can a source fills, converting a partial clean fill to dirty, replacing dirty water with clean and pouring one watering | Where the water comes from, the slots, telling the player |
| `UFarmField` | Object owned by the field subsystem, `Farming/` | One field's tiles as data and the farming actions on them by coordinates (including committing moisture and contamination with a handheld pour, bulk watering and clearing a withered crop or one that can't grow at the tile's level), withering its tiles' crops that don't grow in a given season, counting its crops at risk and lost, its copies of the water and contamination rules, applying a starting contamination layout and setting a tile's level for developer tools, the night's mutation roll on crops that ripened, with change events and saving its tiles, and authoritative one-tile occupancy and placement transactions ([Systems.md, section 16](Systems/16-PlacingAndBuilding.md)) | Where the field is in a level, drawing it, the clock, the mutation seed |
| `FFarmTileState` | Struct, one per tile in a `UFarmField`, `Farming/` | One tile's state, the crop planted in it, its water level, its contamination level, its watered nights toward the next growth day, whether its ripe crop is mutated and a withered crop included, and the rules that change it (watering up to a cap, the night's growth slowed by the crop's response to the level then the water's fall, a cleaning harvest lowering the level, mutating a ripe crop, withering an unripe crop, clearing a withered crop or one that can't grow at the tile's level, which harvest item it gives), including the read-only answer to whether the next overnight transition advances one growth day under those same rules, and whether its crop is at risk or lost before the season change. A tile is its field and coordinates; there is no actor per tile | Visuals, the tile's place in the grid, the water and contamination numbers (passed in), the mutation roll |
| `AFarmGrid` | Placed actor (`BP_FarmGrid`), `Farming/` | A view of one field in its level: finding its field, its field's starting contamination layout (`StartingContamination`, set on the level's instance), converting between world and tile coordinates, a tile's transform, resizing the field for developer tools, and offering Harvest on the ripe tile the interactor aims at and Clear on one whose crop the tile says can be cleared (withered, or unable to grow there) | The field's data and rules, drawing, the new day, saving, the clock, lighting, when the layout applies (the field subsystem's) |
| `UFarmFieldMeshesComponent` | Scene component on the grid, `Farming/` | Drawing the field: one instanced static mesh component per mesh and material, the colour, the tile's wetness, the soil's contamination, the ripe and mutated crops' glows and the thirst in per-instance custom data, the mutated ripe look by material override, redrawn on the field's events; what a tile looks like is the pure function `FarmTileLooks::GetLook`. Presentation only | The tile's state, rules, input, saving |
| `UFarmingComponent` | Component on the pawn, `Farming/` | Using what is in hand: the tool of the hotbar item in hand and granting its ability, the use key, the harvest the grid asks for, the day's warnings the tool abilities have given (a reason tag and a content ID, forgotten on another day, not saved), the extension points `On Crop Harvested` and `On Tool Used`, telling that a use starts and on which tile (`OnToolUseStarted`), and reaching the first-harvest milestone with every harvest it reports | UI, input bindings, meshes, sleeping, what a tool does or when it warns, which item is selected, how many items the player has, the target tile, stamina and how long a use takes |
| `UFarmTargetingComponent` | Component on the pawn, `Farming/` | The aim and the target tile: the neighbour of the owner's tile in the aimed direction, snapped to eight steps, how far past a border the view must turn to change the step, the direction to a neighbouring tile, and its change event (no tick) | Using tools, input, whether movement or the view aims, drawing the frame |
| `UFarmPlacementComponent` | Component on the pawn, `Farming/` | Following the selected placeable and aimed tile, checking for physical blockers on confirmation, and coordinating item consumption with the field's placement transaction | Input bindings, occupancy, drawing the preview, what the item does once placed |
| `UFarmPlacedObjectsComponent` | Scene component on the grid, `Farming/` | Projecting the field's placement records into collision-enabled meshes in the loaded map and following their change events | Occupancy and its save record, accepting a placement request, sprinkler operation |
| `UFarmTargetHighlightComponent` | Instanced static mesh component on the pawn, `Farming/` | The frame around the target tile and the collisionless placement preview, including the footprint, coverage and blocked state. Presentation follows changes from targeting and placement | Which tile is targeted or available, modifying the field |
| `UVestigeRestComponent` | Component on the player state, `Farming/` | The player's side of the end of the day: going to sleep (asking the clock to end the day), the late-night warnings and drain, waking up on the new day (exhausted after a late night), and its save part ([Systems.md, section 9](Systems/09-AbilitySystem.md)) | The clock, starting the next day, what else happens on a new day, the stamina numbers and their limits |
| `AVestigeBed` | Actor (`BP_Bed`), `Farming/` | Being a bed: offering Sleep and asking the interactor's rest component to sleep | The rules of sleeping |
| `AFarmWell` | Actor (`BP_Well`, placed in `L_Farm`'s service yard), `Farming/` | Offering a clean fill or dirty-water replacement, debiting the clean store and reporting the result ([Systems.md, section 24](Systems/24-Water.md)) | The store and its refill, the can's rules, the mesh (`BP_Well`'s) |
| `AFarmDirtyWaterSource` | Actor (`BP_DirtyWaterSource`), `Farming/` | Offering an unlimited dirty fill and reporting the result ([Systems.md, section 24](Systems/24-Water.md)) | The clean store, the can's rules, contamination on a tile, the basin's shape and material (`BP_DirtyWaterSource`'s) |
| `UFarmShippingSubsystem` | Game-instance subsystem, `Farming/` | What is in the shipping bin until the night, across maps: shipping the whole stack in a slot (sellable items only), selling the shipment at each item's sell price on the night into the wallet it is given, as a payout (`Vestige.Money.Payout.Shipping`), and returning the total (reaching the first-sale milestone when it paid), what the sale would pay now (`GetShipmentValue`), telling listeners when the shipment changed (`OnShipmentChanged`), and its save part `Base.Shipping` ([Systems.md, section 25](Systems/25-Selling.md)) | The bin actor, when the night comes (the game mode calls it), the money, the prices (the items') |
| `AFarmShippingBin` | Actor (`BP_ShippingBin`, placed in `L_Farm`'s service yard beside the well), `Farming/` | Being the bin: offering "Ship" to an interactor with a bag, and shipping the stack in hand through the shipping subsystem, with the report that says how it went; its name and what the night will pay, for the target card | The shipment and the sale, the mesh (`BP_ShippingBin`'s) |
| `AFarmShopDispenser` | Actor (`BP_ShopDispenser_Seeds` and `BP_ShopDispenser_Machines`, one of each in `L_Farm`'s service yard beside the bin), `Farming/` | Being a dispenser of one shop: copying the shop's offers at `BeginPlay`, which one it shows and stepping through them (for as long as the map is loaded), the item's mesh in its window, offering "Buy Turnip Seeds (10)" to an interactor with a bag and a wallet, buying one per press through `VestigeShop::Buy`, with the report that says how it went, and the target card's name and growing line for the offer ([Systems.md, section 26](Systems/26-Shops.md)) | The prices, the stock and its order (the shop data's), the buying rule, the money, the step keys and the hint, the card, the cabinet's mesh and which shop (its Blueprints') |
| `UVestigeGameplayAbility_UseTool` | Abstract gameplay ability, `Farming/` | What every tool use shares: one use at a time, its stamina cost and time (twice as long out of stamina), repeating while the key is held, remembering one press made during a use on another tile, never in the air, reporting the press's refusal (a feedback report with values) after telling its subclass (`OnPressRefused`), and reporting a refusal of the tool itself (`CanUseToolNow`) once per activation, press or repeat; executing a subclass's gameplay cue at a tile's centre (`ExecuteCueAtTile`), through the tool's cue overrides; playing the tool's montage and changing the locked tile at its impact time after checking again ([section 15](Systems/15-EffectsAndFeedback.md), built 2026-12-09) | Which tile and tool, what a tool does to a tile (its subclass), the stamina limits |
| `UFarmGameplayAbility_Till`, `_Plant`, `_Water`, `_Harvest` | Tool abilities, `Farming/` | One tool's behaviour each: the farming action on the target tile through the field's rules, the seed taken from or the harvest put into the inventory, and why a use can't happen; executing its gameplay cue after a till, a planting, a watering, a ripe harvest or clearing a crop (through the base's `ExecuteCueAtTile`); for the watering can also watering each tile once per press, pouring one water from the can in hand and refusing an empty can; for the hand also clearing a crop the tile says can be cleared; for seeds also refusing them out of season and warning once a day before a planting too late, by the crop's rule and today's date, refusing seeds that need contaminated soil on clean soil and seeds that can't grow on the tile's level, and counting the tile's slower growth in the too-late check; for the hand also giving a mutated crop's item and reporting a harvest that cleaned its tile; reaching the farm's firsts they cause (planted, planted a cleaning crop, harvested a mutated crop, cleaned) | When a use can start, its cost and time; the season rule itself (the crop's); keeping the day's warnings (the farming component's); playing sounds or effects directly |
| `UVestigeRelationshipComponent` | Component on the player state, `Characters/` | How the player stands with each character, by `FPrimaryAssetId`: met, earned trust points and flags with the day each was set (saved under `Base.Relationships`), today's talks (not saved), and the trust toward a character (earned points plus its data's points for milestones reached, worked out when asked) ([Systems.md, section 11](Systems/11-Dialogue.md)) | Running talks, the characters' data, the milestones (the milestone subsystem's), what any relationship unlocks (the dialogue data's conditions, the watering help) |
| `UVestigeDialogueOutcome_AddTrust`, `UVestigeDialogueOutcome_SetFlag` | Dialogue outcomes (instanced in dialogue assets), `Characters/` | Asking the context player's relationship component to add trust toward, or set a flag for, the speaker | The relationship state itself |
| `UVestigeWateringHelpComponent` | Component on `BP_Hob`, `Characters/` | A character's dawn watering: after every field's night and sprinkler watering, once the player has the help flag for it, watering up to `MaxTiles` dry growing tiles nearest its owner with water drawn from the farm's store, and the flag that says it did ([Systems.md, section 10](Systems/10-Robots.md)) | The field's rules, the store, the relationship state, when the night runs, what the player is told (the morning line is dialogue data) |
| `UVestigeConversationComponent` | Component on the player state, `Characters/` | Running the player's one talk: choosing the speaker's conversation from the catalogue by conditions and priority, the current line, the replies, applying outcomes, recording the talk, holding the clock while it runs, and its events; refusing a talk during another or a tool use; the milestones reached today (memory, for the context); asking the farm for its crops at risk and lost as it makes a context; saying a passing line (choosing it among the speaker's passing assets, applying its outcomes, how long it shows, its events, refusing one during a talk, within the quiet after one, at the day's end or while the clock is held) | The text and its typing, the caption, input, the speaker's body, when a passing line is tried or earshot (the passing line component's), relationship state (the relationship component's), saving |
| `UVestigePassingLineComponent` | Sphere component on `BP_Hob`, `Characters/` | A character's earshot (the sphere, 18 m, overlapping only pawns) and when it tries a passing line: on a new milestone (trying on the next tick), the player entering earshot, each hour, and, when a try was refused for the quiet after a talk, once that quiet ends; turning its body to the player while its line shows ([Systems.md, section 11](Systems/11-Dialogue.md), passing lines) | Which line, its conditions and flags, how long it shows (the conversation component's), the caption, saving |
| `UVestigeDialogueSettings` | Developer settings, `Characters/` | The passing lines' numbers: the quiet after a talk and how long a line shows (base, characters per second, minimum) | The earshot (each character's component), the lines |
| `AVestigeNpcCharacter` | Character (`BP_Hob`, placed in `L_Farm` beside the farmhouse door, in view of the Player Start), `Characters/` | Being a named character in the world: which character it is (`CharacterId`), offering "Talk to Hob" and starting the talk, turning to the player through its engine AI controller and back to its placed facing (for a talk, and when asked by its passing line component), its body `SM_Hob` ([Systems.md, section 10](Systems/10-Robots.md)) | The conversation, the relationship, schedules and walking (later, with StateTree) |
| `UVestigeSaveSubsystem` | Game-instance subsystem, `Save/` | Checks Continue and replacement eligibility and tells the title which day Continue opens, restores on farm start, protects refused saves and writes on the new day. Leaves the farm for the title (`ReturnToTitle`) and, whenever the title's map opens, clears the unsaved game from memory. For an explicit restart it clears the slots and requests a registry reset only in the matched destination, before owners register, then writes once after they begin play ([saving guide](Systems/01-Saving.md)) | Any owner or what it saves; game rules |
| `UVestigeSaveGame` | Save game, `Save/` | The file's layout and format version: the sequence number and every owner's record by key. Names no owner | Logic |
| `AVestigePlayerState` | Player state (`BP_PlayerState`), `Player/` | The player's data that outlives the pawn: holds the inventory, the wallet, the ability system, the rest component and the relationship and conversation components, grants the ability sets, and registers the stamina's save part | Rules of its own; anything that needs the body |
| `AVestigePlayerCharacter` | Character (`BP_PlayerCharacter`), `Player/` | Capsule and movement defaults, the [spring arm and follow camera](Systems/12-Camera.md), camera-relative movement and look input. Input: its mapping contexts, binding actions by tag (including movement, camera and jump), caching the move action for walk easing, reporting action and hotbar keys, routing the use press to placement or farming (and answering whether the use key has a use for the item in hand); the bag key (refused during a talk, letting go of a held use, then `OnBagRequested`); turning movement and the start of a talk into the aim and the idle facing (`FaceDirection`, toward the speaker for a talk), the view into the aim without movement input (`AimWithView`), and a use, a placing or an interaction into the idle facing; showing the held tool; handing out the player state's ability system ([Systems.md, section 5](Systems/05-Input.md)) | Farming rules, which tools exist, the ability system itself, any widget (the HUD listens for the bag request) |
| `UVestigeCharacterMovementComponent` | Character movement component, `Player/` | How the farmer walks and turns: toward the idle facing the farmer sets without input, at half speed while the use key is held | Input, targeting, which tile is aimed, whether the use key is held |
| `UVestigeInputConfig` | Data asset (`DA_InputConfig_Player` for the pawn, `DA_InputConfig_Menu` for the player controller), `Player/` | Which input action each native input tag means, in order, checked in data validation | The keys (the mapping contexts'), what an action does, binding |
| `UVestigePauseStateSource` + `IVestigePauseStateSource` + `FOnVestigePauseStateChanged` | UInterface, native C++ interface and multicast delegate, `Player/` | The generic event contract that lets listeners subscribe to actual pause-state transitions without including `Game/`; `AVestigePlayerController` implements it | Changing the pause state (the controller's); pausing or unpausing game rules; UI behavior |
| `IA_` actions, `IMC_Farming`, `IMC_Dialogue`, `IMC_Bag`, `IMC_Menu`, `IMC_Settings`, `IMC_PauseMenu` | Input assets (`Content/Vestige/Input`) | Each action and its keys, keyboard and mouse first, then the gamepad: the farming actions and the bag key in the pawn's context, the menu key in the player controller's (`IMC_Menu`), the dialogue box's, the bag screen's, the settings screen's and the pause menu's in theirs. Designers, and later players, change keys here | Who handles an action |
| `UVestigeCheatManager` | Cheat manager, `Player/`, never in Shipping | The developer console commands, each asking the owner of the action to do it ([Systems.md, section 19](Systems/19-DebuggingAndCheats.md)) | The rules behind any command; keys |
| `SurveyLevel.py` | Editor-only Python tool, `EditorScripts/` (outside the runtime module) | Reads the currently open Editor world and writes a generic level survey to ignored `Saved/LevelReports/` ([Systems.md, section 23](Systems/23-EditorScripting.md)) | Editing or saving maps, gameplay, runtime state, level-specific assumptions |
| `AVestigeHUD` + `UVestigeHudWidget` | HUD (`BP_HUD`) and UMG widget bases, `UI/` | Presentation only: the HUD builds each text when an event says it changed (the date and clock, stamina, prompt) and pushes it to `WBP_Hud`, which places the target card (`TargetCard`) and the focus prompt (`FocusPrompt`), forwards the card's view and the prompt's words to them and says which part of the screen a prompt may cover, and never reads the game except through parts that find their own data, as the caption and the hotbar row do; each feedback message in a box that fades, and the sound its response gives a report, as a 2D game sound; finding the target (the focused usable interaction first, the aimed farm tile second, and the content catalogue the presenter finds a crop's picture in) and pushing the card the presenter builds from it, from the targeting component's, the field's and the shipment's events; telling the idle rotation when a target, a talk, a screen or pause holds it, and the focus marker when a talk, a screen or pause does; creating the focus marker and handing it the pawn; forwarding the active player's view yaw to the compass when the view changes; listening through `IVestigePauseStateSource` for pause transitions; creating the voice component and handing it the player's conversation component; making the root layout and, when the viewport is too narrow to put the cards beside the hotbar, stacking them above it (reading the cards' and the tray's authored sizes and margins from `WBP_Hud`'s size boxes); reading the compass slot's authored width and forwarding it with the view, pushing the HUD on its game layer, the dialogue box on its menu layer when a talk starts, the bag screen when the farmer asks for it, the pause menu when the player controller asks (`ShowPauseMenu`) and the settings screen when the pause menu asks (`ShowSettings`), carrying out the pause menu's confirmed quits (the save subsystem's `ReturnToTitle` after a 0.25 s wait whose timer it holds, or the engine's quit), hiding the hotbar row while any of the four is open and both cards during a talk, and giving its local player's Slate user the game's navigation config (no Tab navigation, `VestigeUI::MakeNavigationConfig`) while the layout is on screen ([Systems.md, sections 6](Systems/06-UserInterface.md) and [14](Systems/14-Audio.md)) | Any game state; which zone the map is (`UVestigeZoneData::FindForMap`'s); which idle note shows and its timer (`FVestigeIdleRotation`'s); the outline and the prompt's place (`UVestigeFocusMarkerComponent`'s); the inventory, the item in hand and the hotbar's keys (the hotbar row's); the money line (`UVestigeMoneyWidget`'s); the compass frame's size and place (`WBP_Hud`'s and `WBP_Compass`'s); the cards' and the tray's sizes and places and the status card's inner layout, including its vignette slot (`WBP_Hud`'s, authored by `SetUpHudCards.py`); sounds with a place in the world (gameplay cues), music and ambience; voices (the voice component's) |
| `UVestigeCompassWidget` | UMG widget base (`WBP_Compass`, inside `WBP_Hud`), `UI/` | Placing the zone's horizon panorama, the tick marks and the eight direction labels on one 360-degree world-bearing axis, the visible part centred on the window's centre (the view heading), from the active view's yaw and the zone's north, with the 0/360 seam wrapped; fading labels near the window's ends; placing the heading marker, the only part that follows the farmer, at the player's projected horizontal position; reading the window's insets from its horizontally stretched `CompassViewport` slot and hiding with a warning when the slot isn't stretched; loading the panorama and hiding until the view and panorama are ready. It draws location icons only from a later system's already filtered set; the one-map slice has none ([Systems.md, section 6](Systems/06-UserInterface.md)) | The frame's size, the window's insets and its vertical layout (`WBP_Compass`'s and `WBP_Hud`'s); the view heading and projected position (forwarded by the HUD); the zone's definitions; discovery or route rules |
| `UVestigeGrowthMeterWidget` | UMG widget base (`WBP_GrowthMeter`, inside `WBP_TargetCard`), `UI/` | Showing one growth day per segment with the completed days filled, or one `UProgressBar` when a crop needs more days than the authored segments (the count is the number of images in its `SegmentRow`, so C++ holds no number); collapsing when given no maturity; ignoring an unchanged call; the filled and empty brushes (`EditDefaultsOnly` Style) | Finding the crop or tile, the numbers it is given (the HUD's `FVestigeTargetCardView`), the growth rules, the target card's text |
| `UVestigeTargetCardWidget` | UMG widget base (`WBP_TargetCard`, placed in `WBP_Hud` as `TargetCard`), `UI/` | The target card's frame and everything on it: the picture (the icon of the view's item, loaded asynchronously by the card's own icon loader, hidden while it loads, collapsed without an icon), the name with its rule, the state, the growth meter, the note, the contamination line (named by its `ContaminationLevelNames` data and coloured by its Style colours); showing the view it is given, adding "No further details." for a named target with nothing to say that offers no action; no tick, no bindings, no input | Building the view, finding the target or any game state (`AVestigeHUD`'s and `FVestigeTargetCardPresenter`'s), the card's place and size (`WBP_Hud`'s), the idle rotation (`FVestigeIdleRotation`'s), the interact prompt (`UVestigeFocusPromptWidget`'s) |
| `UVestigeFocusMarkerComponent` + `VestigePromptPlacement` | Actor component (a default subobject of `AVestigeHUD`) and plain functions, `UI/` | The mark on what the interact key would use: whether it shows (a focus, no hold, no tool use), the outline round the focused actor (custom depth on its meshes, the outline material on the pawn's camera, the fade) and where the prompt stands, following the camera while it shows ([Systems.md, sections 7](Systems/07-Interaction.md) and [15](Systems/15-EffectsAndFeedback.md)) | What is focused (`UVestigeInteractionComponent`'s); the prompt's words and keys (the HUD's) and look (`UVestigeFocusPromptWidget`'s); when a talk, a screen or pause starts and ends (the HUD tells it); the tile frame (`UFarmTargetHighlightComponent`'s); the camera's look values |
| `UVestigeFocusPromptWidget` | UMG widget base (`WBP_FocusPrompt`, placed in `WBP_Hud` as `FocusPrompt`), `UI/` | The prompt's plate: the interact key and its verb and the step hint, each as a key cap and a text; showing, hiding and standing where it is told; no tick, no bindings, no input ([Systems.md, section 6](Systems/06-UserInterface.md)) | The words, when it shows, where it stands |
| `FVestigeTargetCardPresenter` | Plain struct `AVestigeHUD` owns, `UI/` (`VestigeTargetCardPresenter.h`) | Building the target card's `FVestigeTargetCardView` from the target it is given (the focused actor and option, the tile, whether the focus is the grid): the focused actor's own card text with the unavailable and no-details fallbacks and the picture of the item its option names, else the tile's (the crop's name, state, next-night growth result, growth days for the meter, water, contamination and the item whose icon is its picture, found in the content catalogue; a ripe, mutated crop's picture is the mutated item's), else a plain grid tile, without duplicating growth cadence or forecasting harvest dates; no state | Finding the target and following its events (the HUD's), the idle rotation (`FVestigeIdleRotation`'s), the card's widgets, the growth rules (`FFarmTileState`) |
| `FVestigeIdleRotation` + `FVestigeHudIdle` | Plain types, `UI/`; `AVestigeHUD` holds the rotation by value | The target card's idle note: which tip or lore text is current (`FVestigeHudIdle`), the neutral text when there are none, the one-shot world timer between notes, and what holds it (a target replaces the note; a talk, the bag, the settings, the pause menu and pause only suspend the timer); sends the text through a delegate | Knowing when a target, talk, screen or pause starts and ends (the HUD tells it), the notes' texts (`UVestigeZoneData`), the interval setting (`UVestigeHudSettings`), the card's widgets |
| `AVestigeTitleHUD` | HUD (`BP_TitleHUD`), `UI/` | Hosts the title layout and scene, opens Settings, stops drawing the title map's empty world while it is shown, requests farm travel through the save subsystem and handles Quit | Save policy, gameplay HUD |
| `UVestigeMenuWidget` | Abstract Common UI activatable widget base, `UI/` | What a menu made of choices shares: the menu input mode and key priority, keeping the focus on a click beside the choices, the back action, setting up a choice, ignoring presses while its HUD leaves the map, and the navigate, confirm and back sounds ([UI guide](Systems/06-UserInterface.md)) | Which choices there are and what they do (its subclasses'), when to leave and the wait before it (the HUDs'), the clock |
| `UVestigeTitleWidget` | `UVestigeMenuWidget` (`WBP_Title`), `UI/` | Title choices (Settings among them), replacement confirmation, the status line, focus and the refused sound ([UI guide](Systems/06-UserInterface.md)) | Travel or file access |
| `UVestigePauseMenuWidget` | `UVestigeMenuWidget` (`WBP_PauseMenu`), `UI/` | The farm's pause menu: Continue, Settings, Quit to title and Quit to desktop, the question before either quit, focus, its keys (`IMC_PauseMenu`), and holding the clock while it is active ([UI guide](Systems/06-UserInterface.md)) | When it opens, pushing Settings and quitting (the HUD's); saving; pausing the engine |
| `FVestigeScreenClockHold` | Plain struct a screen holds by value, `UI/` | Holding the clock for the screen's reason and releasing only the clock it held | When the screen opens or closes, other holds (the clock's) |
| `UVestigeTitleSceneWidget` | UMG widget base (`WBP_TitleScene`), `UI/` | The title's picture behind the menu, and stopping or starting its moving parts from the reduced motion setting ([Systems.md, section 20](Systems/20-MapsAndMenus.md)) | How a part moves (its material), the choices, input |
| `UVestigeTitleButton` | Common UI button base (`WBP_TitleButton`), `UI/` | The enamel look of a title or pause menu choice in its four states: face, lamp and label ([UI guide](Systems/06-UserInterface.md)) | What a choice does, moving focus (its base's) |
| `UVestigeLayoutWidget` | UMG widget base (`WBP_Layout`), `UI/` | The player's root layout: the game and menu layers (Common UI stacks) and pushing a screen onto one ([Systems.md, section 6](Systems/06-UserInterface.md)) | Which screens exist or when they show (the HUD's) |
| `UVestigeDialogueWidget` + `UVestigeDialogueChoiceButton` | Common UI activatable widget and button bases (`WBP_Dialogue`, `WBP_DialogueChoice`), `UI/` | The dialogue box: showing the conversation component's line, speaker and replies, typing the line out, its keys (`IMC_Dialogue`) and hints, the menu input mode while open, and asking the component to advance, choose or end | Which line comes next, conditions, outcomes, the clock |
| `UVestigeCaptionWidget` | UMG widget base (`WBP_Caption`, inside `WBP_Hud`), `UI/` | Showing the passing line the conversation component says: the speaker's name and the line, and its fade over the line's time ([Systems.md, section 6](Systems/06-UserInterface.md), the caption) | Which line, when or how long, input |
| `UVestigeMoneyWidget` + `FVestigeMoneyCount` | UMG widget base (`WBP_Money`, inside `WBP_Hud`) and the plain count model, `UI/` | The money line: showing the wallet's money, found on the owning player state, and counting a payout up (a change whose source is under `Vestige.Money.Payout`) from the old total to the new one after a delay, eased, with a tick sound (`CountTickSound`) at most every interval, on a world next-tick timer only while counting; every other change at once ([Systems.md, section 6](Systems/06-UserInterface.md), the money line) | The money, what is a payout (the payer's tag), when the morning is, the morning message |
| `UVestigeTuneNameWidget` | UMG widget base (`WBP_TuneName`, inside `WBP_Hud`), `UI/` | Showing the name of a tune that started, once per run of the game: the wait, the fades, and skipping it while a screen or talk is open or the music is off ([Systems.md, section 6](Systems/06-UserInterface.md#the-tunes-name)) | Which tune plays, the names, which were shown (the subsystem's) |
| `UVestigeItemSlotWidget` + `FVestigeItemSlotView` | UMG widget base (`WBP_ItemSlot`) and the struct it is set up with, `UI/` | One slot's look: the well, the icon (or the frame alone while it loads, or the item's name without one), the count from 2, a can's water bar, the slot's key, the selected slot's ring, and the picked and focused marks ([Systems.md, section 6](Systems/06-UserInterface.md), the hotbar row and the bag screen) | Which item, loading icons, input |
| `FVestigeItemIconLoader` | Plain class, `UI/` | Keeping the icons one widget shows in memory with one streamable handle it owns: none for nothing to load, the same handle for the same icons, a replaced handle cancelled after the new one is requested, a warning for an icon that didn't load | Which items are shown; the icon field (the item's) |
| `UVestigeHotbarWidget` | UMG widget base (`WBP_Hotbar`, inside `WBP_Hud`), `UI/` | The hotbar tray: its frame, following the player state's inventory, one slot per hotbar slot with the selected one's ring, the slots' keys for the device (the gamepad's step key caps above the frame), the tab with the item in hand's label and use key, the bag tab, and keeping its items' icons | Selecting or moving items, input, the bag screen |
| `UVestigeBagWidget` + `UVestigeBagSlotButton` + `FVestigeSlotPick` | Common UI activatable widget and button bases (`WBP_Bag`, `WBP_BagSlot`) and a struct, `UI/` | The bag screen: every slot (the hotbar's in its row's place), the focused item's detail, picking then placing a stack by button or drag (asking the inventory to `MoveStack`), its keys (`IMC_Bag`) and hints, the menu input mode, keeping its icons, and holding the clock while it is active | The move's rules (the inventory's); when it opens (the farmer's request, the HUD's push); saving |
| `UVestigeSettingsWidget` + `UVestigeSettingRow` + `UVestigeSettingButton` | Common UI activatable widget and button bases (`WBP_Settings`, `WBP_SettingRow`, `WBP_SettingButton`, `WBP_SettingArrow`, with the button styles `CBS_SettingRow` and `CBS_SettingArrow`), `UI/` | The settings screen: its nine stepped rows, UI scale slider and reset action, the pending window mode and resolution, the Apply button and the inline keep-or-revert confirm with its real-time countdown, its keys (`IMC_Settings`) and hints, the menu input mode, holding the clock while it is active and saving the settings when it closes ([Systems.md, section 17](Systems/17-Settings.md)) | The settings' values and how they apply (`UVestigeSettingsLocal`'s); the volume buses; when it opens (the pause menu's and the title's choice, each HUD's push) |
| `VestigeItemTexts` | Functions in a namespace, `UI/` | The item texts the player reads: the label ("Cabbage Seeds (10 days to ripen)", "Watering Can (5/8, dirty)"), the detail with its count, and a slot's label from the inventory | Showing them; the crop's days (the crop's); the water (the can's rules) |
| `UVestigeHudSettings` | Developer settings, `UI/` | How many feedback messages show at once and for how long | Game state, the messages themselves |
| `UVestigeFeedbackResponses` | Data asset (`DA_FeedbackResponses`), `UI/` | The text and the sound presentation gives each feedback tag, formatting a report's clauses into its text, and refusing a sound that loops | Deciding when anything is reported; playing the sound |
| `AVestigeFarmAmbience` | Map actor in `Audio/`, placed in `L_Farm` | Independent wind and bird schedules. Breezes continue through dusk and dawn, with night timing and gain from the next breeze. One bird voice plays robin calls in daylight or owl calls at night. Chooses each map-assigned take, owns both playback components and clears them with the map ([Systems.md, section 14](Systems/14-Audio.md)) | Game time, feedback sounds, music or ambience carried across maps |
| `AVestigeFarmMusic` | Map actor in `Audio/`, placed in `L_Farm` | Plays a piece at four moments of the day from its three map-assigned sets of tunes, and reports each start to `UVestigeTuneSubsystem`. Reads the clock and owns one timer and one 2D voice for the map's lifetime ([Systems.md, section 14](Systems/14-Audio.md#farm-music)) | Game time, which tune a day gets, morning feedback, showing names, ambience or music carried across maps |
| `VestigeMusicSchedule` | Functions in a namespace, `Audio/` | When each moment of a day starts, how long it stays due, and which tune and recording it gets, all from the day's number | Playing anything, the clock, the tunes |
| `UVestigeTuneData` | Data asset (`DA_Tune_*`), `Audio/` | One tune: its name and its recordings | When it plays; the wording (the table in [MusicDesign.md](Design/MusicDesign.md#names)) |
| `UVestigeTuneSubsystem` | Game-instance subsystem, `Audio/` | Announcing that a tune started, and remembering which names were shown since the game was started. Not saved | Choosing or playing music, showing a name or deciding to skip it |
| `UVestigeTitleMusicComponent` | Actor component (a default subobject of `AVestigeTitleHUD`), `Audio/` | The title theme: one looping 2D voice, its fade in, its fade out when asked, and stopping with the map ([Systems.md, section 14](Systems/14-Audio.md#title-music)) | When the farm opens (the title HUD's), volumes, menu sounds |
| `UVestigeVoiceComponent` + `FVestigeVoiceLibrary` | Actor component (a default subobject of `AVestigeHUD`) and plain struct, `Audio/` | The voice of the line the player's conversation component shows: which clip voices a text (every voice set, by string table and key, the highest priority winning), loading the winning clips once it follows, and one audio component that plays the talk line's clip flat and the passing line's at its speaker, replaced by the next line and faded out when the talk or the passing line ends ([Systems.md, section 28](Systems/28-Voice.md)) | Which line shows or for how long (the conversation component's); the text, the box and the caption; volume settings |
| `SCL_Overall`, `SCL_Effects`, `SCL_Ambience`, `SCL_UI`, `SCL_Voice`, `SCL_Music` | Sound class assets (`Content/Vestige/Audio/Mix/`) | The audio volume categories. The default `SCL_Overall` is the root with Effects, Ambience, UI, Voice and Music as separate children. Each lists the master volume bus and its category's (UI and Ambience list the effects bus) in its volume modulation ([Systems.md, sections 14](Systems/14-Audio.md) and [17](Systems/17-Settings.md)) | Which sound plays when, the volume settings |
| `GCN_Farm_Till`, `GCN_Farm_Plant`, `GCN_Farm_Water`, `GCN_Farm_Harvest`, `GCN_Farm_ClearWithered` | Gameplay cue notify Blueprints, parent the engine's `UGameplayCueNotify_Burst` (`Content/Vestige/Abilities/`) | Playing their farm action's sound and burst at the cue's location when the tool ability executes `GameplayCue.Farm.Till`, `.Plant`, `.Water`, `.Harvest` or `.ClearWithered`: one *Burst Sound* and one *Burst Particles* (its `NS_Farm_*`, pooled) each, the default spawn condition and placement, no graph ([Systems.md, sections 14](Systems/14-Audio.md) and [15](Systems/15-EffectsAndFeedback.md), farm actions) | When a cue is executed (the tool abilities'); the sound's mix (the sound's); the burst's look (the system's) |
| `NET_FarmAction`, `NS_Farm_Till`, `NS_Farm_Plant`, `NS_Farm_Water`, `NS_Farm_Harvest`, `NS_Farm_ClearWithered`, `M_Particle_FarmBit`, `M_Particle_FarmDust` | Niagara effect type, systems and particle materials (`Content/Vestige/Effects/FarmActions/`), generated by `EditorScripts/SetUpFarmActionFeedback.py` | The farm actions' bursts: their look, one-shot play, culling and scalability ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md), the farm action feedback) | When they play (the cue notifies'); their values (the script's table, never hand edits) |
| `UVestigeWidgetAuthoringLibrary` | Editor-only function library, `VestigeEditor/UI/` | Registers constructed widgets and light-opacity animations (creating one, or retiming the one that exists) in a Widget Blueprint so named bindings compile and persist; wraps a widget-tree root in a named panel through the engine's editor operation while preserving its child and Blueprint variable registration; reports invalid inputs ([UI guide](Systems/06-UserInterface.md)) | Runtime UI, HUD layout decisions, saving assets |
| `UVestigeBurstEffectsLibrary` + `FVestigeBurstEffectTypeSpec`, `FVestigeBurstSystemSpec`, `FVestigeBurstEmitterSpec` | Editor-only function library and structs, `VestigeEditor/Effects/` (outside the game's layers) | Making or updating, from values a script passes, a Niagara effect type and one-shot burst systems (emitters copied from the engine's burst template, their inputs set through the Niagara stack, the renderer's material, CPU simulation, fixed bounds and effect type), compiling them and refusing on any error; rebuilding a system only when its values or the build changed; describing a system as JSON ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md), *Authoring*) | Which effects exist and their values (the script's table); the materials and saving (the script's); playing effects in the game |
| `UVestigeLandscapeLibrary` + `FVestigeLandscapeSpec`, `FVestigeLandscapeLayerSpec` | Editor-only function library and structs, `VestigeEditor/Landscape/` (outside the game's layers) | Making a weight-blended paint layer's layer info asset, and creating a Landscape in the editor world from heights and layer weights a script passes (`ALandscapeProxy::Import`, which Python can't reach), refusing on any inconsistent input ([Systems.md, section 30](Systems/30-Landscape.md)) | The heights, weights and settings (the script's), destroying the old Landscape and saving (the script's), the material |
| `MSS_Farm_Till`, `MSS_Farm_Water` | MetaSound sources (`Content/Vestige/Audio/Farming/`) | Picking one of their action's takes without repeating the last (*Random Get* with shared state) and playing it once | When it plays; the takes' recordings |
| `SCON_FarmActions`, `ATT_FarmActions` | Sound concurrency and attenuation assets (`Content/Vestige/Audio/Mix/`) | The farm action sounds' shared mix: at most two at once (stop oldest), and full volume within 5 m, silent at 15 m | Which sounds use them (each sound names them) |
| `ATT_Voice` | Sound attenuation asset (`Content/Vestige/Audio/Mix/`) | How a passing line's voice fades with distance from the camera: full within 5 m, silent at 35 m ([Systems.md, section 28](Systems/28-Voice.md)) | Talks, which play flat; which sounds use it (each voice wave names it) |
| `UVestigeVolumeSubsystem` | World subsystem (game and Play in Editor worlds), `Audio/` | Setting each volume's control bus from `UVestigeSettingsLocal` as a global bus value, with no fade at the world's begin play and a short fade on `OnVolumeChanged`; the volume curve (`VestigeVolume::ToGain`); clearing the values when a Play in Editor world ends ([Systems.md, section 17](Systems/17-Settings.md)) | The volumes (the settings'); which classes the buses reach (the sound classes' modulation); holding the values across maps (the audio device's) |
| `UVestigeVolumeSettings` | Developer settings, `Audio/` | Which control bus each volume category drives | The values; the classes' routing |
| `CB_Volume_Master`, `CB_Volume_Music`, `CB_Volume_Effects`, `CB_Volume_Voice` | Control bus assets (Audio Modulation, `Content/Vestige/Audio/Mix/`) | One volume each; every sound class lists the master bus and its category's bus in its volume modulation ([Systems.md, section 14](Systems/14-Audio.md)) | The value (the volume subsystem sets it) |
| `AVestigeTitleGameMode` | Game mode (`BP_TitleGameMode`), `Game/` | Title HUD and clock hold for the [startup map](Systems/20-MapsAndMenus.md) | Farm player classes, save choices |
| `AVestigeGameMode` | Game mode (`BP_GameMode`), `Game/` | The classes a player is made of (`BP_GameMode` names the player's character, state and controller Blueprints and `BP_HUD`), and the end of the day: on the clock's `OnDayEnded` it has the shipping subsystem sell the night's shipment into the player's wallet, tells the player (the day message, ending with what the bin paid), and starts the next day, in that order, with or without a pawn, saying so in the season form of the day's message when the new day starts another season | The clock, the calendar, what the night or a season does to the farm or the player (the sale's rules are the shipping subsystem's), saving |
| `AVestigePlayerController` | Player controller (`BP_PlayerController`), `Game/` | The player's will: the cheat class outside Shipping; the menu key (`IMC_Menu` and `DA_InputConfig_Menu`), binding `Vestige.Input.Settings` and asking the HUD to show the pause menu; implementing `IVestigePauseStateSource` and broadcasting its generic event only when its `SetPause` override changes the engine's actual state ([Systems.md, sections 5](Systems/05-Input.md) and [6](Systems/06-UserInterface.md)) | The body's mapping contexts and keys (the character's since H6, 2026-11-07), the screens themselves (the HUD's and theirs), the camera, game rules |

Farm cue notifies reference their sound assets directly. A variant such as planting uses its own MetaSound to pick and play filtered excerpts of existing takes. See [the audio guide](Systems/14-Audio.md).

When a new responsibility appears, decide its owner using [section 2](#2-unreals-gameplay-framework-where-things-go), add a row here, and say so in the commit message.

**HUD state lamp (2026-12-16).** Only the status card's lamp carries state: `UVestigeHudWidget` presents zero stamina through `SetStamina`. The compass, hotbar and target tubes are frame art and always glow, so `UVestigeCompassWidget`, `UVestigeHotbarWidget` and the target card setters drive no lamp. The lamp updates on the existing setter path and never polls. The player-facing meaning is in [HUDDesign.md](Design/HUDDesign.md#state-lights), implementation details in the [UI guide](Systems/06-UserInterface.md), and the reason in the [decision log](DecisionLog.md).

**HUD image sizing (2026-12-16; the vignette's part replaced 2026-12-18).** The level vignette is a slot of the status card in `WBP_Hud` (about the left third of its content, in proportion, under the clock's pill: a `PictureColumn` with the pill and the vignette, 2026-12-18), authored by `SetUpHudCards.py`; `UVestigeHudWidget` only loads its picture. `UVestigeCompassWidget` owns horizontal bearing placement and reads its window's insets from `CompassViewport`'s slot; the compass Blueprint authors every vertical layout and its fixed size (2026-12-17 compass entry in the [decision log](DecisionLog.md)). This keeps the vignette readable within the card without new state, polling or assets. See the [UI guide](Systems/06-UserInterface.md) and [decision log](DecisionLog.md).

## 14. Dependencies

Arrows point from a class to what it knows about. Nothing points back up.

```mermaid
flowchart TD
    Input[AVestigePlayerCharacter<br/>input, action keys, held tool] --> Farming[UFarmingComponent<br/>tools, targeting]
    PlayerState --> Rest[UVestigeRestComponent<br/>sleep, late nights, exhaustion]
    Input --> Interaction[UVestigeInteractionComponent<br/>finding interactables]
    Input -.reads.-> InputConfig[UVestigeInputConfig<br/>input actions by tag]
    Interaction -. activates by tag .-> Interact[UVestigeGameplayAbility_Interact<br/>interacting]
    Interact --> Interaction
    Interaction --> Bed[AVestigeBed<br/>through IVestigeInteractable]
    Interaction --> Well[AFarmWell<br/>through IVestigeInteractable]
    Interaction --> DirtyWater[AFarmDirtyWaterSource<br/>through IVestigeInteractable]
    DirtyWater --> Can
    DirtyWater --> Feedback
    Well --> Water[UFarmWaterSubsystem<br/>the farm's clean water]
    Well --> Can[FarmWateringCan<br/>the can's rules]
    UseTool --> Can
    Hotbar -.reads.-> Can
    Can --> Inventory
    Water -.reads.-> Clock
    Water --> Registry
    Well --> Feedback
    Interaction --> Bin[AFarmShippingBin<br/>through IVestigeInteractable]
    Bin --> Shipping[UFarmShippingSubsystem<br/>the shipment, the night's sale]
    Bin --> Feedback
    Shipping --> Inventory
    Shipping --> Wallet[UVestigeWalletComponent<br/>money]
    Shipping --> Catalog
    Shipping --> Registry
    Wallet --> Registry
    PlayerState --> Wallet
    GameMode --> Shipping
    GameMode --> Wallet
    MoneyLine[UVestigeMoneyWidget<br/>the money line] -.reads.-> Wallet
    Wallet -. OnMoneyChanged .-> MoneyLine
    Interaction --> Dispenser[AFarmShopDispenser<br/>through IVestigeInteractable]
    Dispenser -.reads.-> ShopData[UVestigeShopData<br/>a shop's offers]
    Dispenser --> Catalog
    Dispenser -.reads.-> Clock
    Dispenser --> Buy[VestigeShop::Buy<br/>the buying rule]
    Dispenser --> Feedback
    Buy --> Inventory
    Buy --> Wallet
    Bed --> Rest
    HUD -.reads.-> Interaction
    FarmAmbience[AVestigeFarmAmbience<br/>wind and day or night birds] -.reads.-> Clock
    FarmMusic[AVestigeFarmMusic<br/>music through the day] -.reads.-> Clock
    FarmMusic --> Tunes[UVestigeTuneSubsystem<br/>the tune that started]
    Tunes -. OnTuneStarted .-> TuneName[UVestigeTuneNameWidget<br/>the tune's name]
    TuneName --> Tunes
    TuneName -.reads.-> Settings
    Voice[UVestigeVoiceComponent<br/>the shown line's voice] -.reads.-> Catalog
    Conversation -. OnLineChanged, OnConversationEnded, OnPassingLineStarted, OnPassingLineEnded .-> Voice
    HUD --> Voice
    Interaction -. OnFocusChanged .-> HUD
    HUD --> FocusMarker[UVestigeFocusMarkerComponent<br/>outline and prompt at the focus]
    Interaction -. OnFocusChanged, OnFocusMoved .-> FocusMarker
    FocusMarker --> FocusPrompt[UVestigeFocusPromptWidget<br/>the key prompt]
    Cheats[UVestigeCheatManager<br/>console commands] --> Save
    Cheats --> Rest
    HUD[AVestigeHUD / UVestigeHudWidget<br/>display] -.reads.-> Farming
    HUD -.reads.-> Clock
    HUD -.action keys.-> Input
    HUD -.reads.-> ZoneData
    HUD --> Compass
    ZoneData[UVestigeZoneData<br/>map and HUD content]
    Compass[UVestigeCompassWidget<br/>panorama and bearing icons]
    PauseSource[IVestigePauseStateSource<br/>generic pause event]
    Hotbar[UVestigeHotbarWidget<br/>the hotbar row] -.reads.-> Inventory
    Hotbar -.slot keys.-> Input
    Controller[AVestigePlayerController<br/>the menu key] --> HUD
    HUD --> PauseMenu[UVestigePauseMenuWidget<br/>the pause menu]
    PauseMenu -. OnSettingsRequested, OnQuitToTitleRequested, OnQuitToDesktopRequested .-> HUD
    HUD -- ReturnToTitle --> Save
    PauseMenu --> Clock
    Controller -. implements .-> PauseSource
    PauseSource -. OnPauseStateChanged .-> HUD
    SettingsScreen[UVestigeSettingsWidget<br/>the settings screen] --> Settings[UVestigeSettingsLocal<br/>the player's settings]
    SettingsScreen --> Clock
    Settings -. OnVolumeChanged .-> Volume[UVestigeVolumeSubsystem<br/>volume buses]
    Volume -.reads.-> Settings
    Highlight[UFarmTargetHighlightComponent<br/>target frame] -.reads.-> Farming
    Save[UVestigeSaveSubsystem<br/>save files] --> Registry[UVestigeSaveRegistry<br/>saved state by key]
    Farming --> Registry
    Inventory --> Registry
    Fields --> Registry
    Clock --> Registry
    Rest --> Registry
    PlayerState --> Registry
    PlayerState[AVestigePlayerState<br/>player data] --> Inventory[UVestigeInventoryComponent<br/>items]
    PlayerState --> AbilitySet[UVestigeAbilitySet<br/>granted abilities]
    Input --> PlayerState
    Farming -. grants, presses .-> UseTool[UVestigeGameplayAbility_UseTool and tool abilities<br/>a tool's behaviour, cost, use time]
    UseTool --> Farming
    UseTool --> Field
    UseTool --> Inventory
    UseTool --> Stamina[UVestigeStaminaSet<br/>stamina]
    Rest --> Stamina
    UseTool --> GameData[UVestigeGameData<br/>the GE_ effects, the calendar]
    Inventory --> Catalog[UVestigeContentCatalog<br/>every content definition]
    Farming --> Catalog
    UseTool --> Catalog
    UseTool -.reads.-> Clock
    Hotbar -.reads.-> Catalog
    Bag -.reads.-> Catalog
    Fields --> Catalog
    Cheats --> Catalog
    Rest --> GameData
    HUD -.reads.-> Stamina
    Stamina --> Feedback
    TitleHUD[AVestigeTitleHUD] --> Save
    TitleHUD --> Title[UVestigeTitleWidget]
    TitleHUD --> TitleScene[UVestigeTitleSceneWidget]
    TitleHUD --> TitleMusic[UVestigeTitleMusicComponent]
    TitleHUD --> SettingsScreen
    TitleScene -.reads.-> Settings
    TitleMode[AVestigeTitleGameMode] --> Clock
    Save --> Clock
    Farming --> Grid[AFarmGrid<br/>tile layout]
    Rest --> Clock[UVestigeClockSubsystem<br/>day, clock]
    Sky[AVestigeSkyLighting<br/>lighting] -.reads.-> Clock
    Grid --> Fields[UFarmFieldSubsystem<br/>every map's fields]
    Grid --> Meshes[UFarmFieldMeshesComponent<br/>draws the field]
    Input --> Placement[UFarmPlacementComponent<br/>placement requests]
    Placement --> Field
    Placement --> Inventory
    Grid --> PlacedObjects[UFarmPlacedObjectsComponent<br/>shows placed objects]
    Field -. placement changes .-> PlacedObjects
    Fields --> Field[UFarmField<br/>one field's tiles]
    Fields --> Water
    Field --> TileState[FFarmTileState<br/>tile rules]
    Field -. OnTileChanged, OnTilesChanged .-> Meshes
    Farming --> Feedback[UVestigeFeedbackSubsystem<br/>feedback reports]
    Rest --> Feedback
    Save --> Feedback
    Clock -. OnDayEnded .-> GameMode[AVestigeGameMode<br/>end of the day]
    Clock -.reads.-> GameData
    Cheats --> Clock
    GameMode --> Clock
    GameMode --> Feedback
    Clock -. OnNewDay .-> Rest
    Clock -. OnHourStarted, OnMinuteStarted .-> Rest
    Clock -. OnNewDay, OnSeasonStarted .-> Fields
    Fields --> Feedback
    Clock -. OnNewDayFinished .-> Save
    Grid -. OnFieldReady .-> Farming
    Highlight -.reads.-> Grid
    Farming -. OnTargetTileChanged .-> Highlight
    Farming -. OnToolChanged .-> HUD
    Inventory -. OnInventoryChanged, OnItemInHandChanged .-> Hotbar
    Inventory -. OnInventoryChanged .-> Bag
    Inventory --> Feedback
    Input -. OnBagRequested .-> HUD
    HUD --> Bag[UVestigeBagWidget<br/>the bag screen]
    Bag --> Inventory
    Bag --> Clock
    Feedback -. OnFeedback .-> HUD
    HUD --> Responses[DA_FeedbackResponses<br/>text and sound for each report]
    Interaction --> Npc[AVestigeNpcCharacter<br/>through IVestigeInteractable]
    Npc --> Conversation[UVestigeConversationComponent<br/>running a talk]
    Conversation -. OnConversationEnded .-> Npc
    Conversation --> Relationships[UVestigeRelationshipComponent<br/>met, talks today]
    Conversation --> Clock
    Conversation --> Catalog
    Conversation --> Feedback
    Relationships --> Registry
    PlayerState --> Conversation
    PlayerState --> Relationships
    Conversation -. OnConversationStarted .-> Input
    Conversation -. OnConversationStarted, OnConversationEnded .-> HUD
    Dialogue[UVestigeDialogueWidget<br/>the dialogue box] --> Conversation
    Conversation -. OnLineChanged .-> Dialogue
    HUD --> Layout[UVestigeLayoutWidget<br/>game and menu layers]
    Milestones[UVestigeMilestoneSubsystem<br/>one-time milestones] --> Registry
    Farming --> Milestones
    UseTool --> Milestones
    Shipping --> Milestones
    Relationships -.reads.-> Milestones
    Relationships -.reads.-> Catalog
    Conversation -. applies .-> TrustOutcomes[AddTrust and SetFlag outcomes]
    TrustOutcomes --> Relationships
    Fields -. OnFieldsAdvanced .-> WateringHelp[UVestigeWateringHelpComponent<br/>Hob's dawn watering]
    WateringHelp -.reads.-> Relationships
    WateringHelp --> Relationships
    WateringHelp --> Grid
    WateringHelp --> Field
    WateringHelp --> Water
```

Solid arrows are calls and dotted arrows labelled "reads" are reads. The other dotted arrows are events, drawn from the class that broadcasts to the one that listens; the listener is the one that knows about the broadcaster. The exceptions are "activates by tag": the farming component asks the ability system to activate whatever ability has the `Vestige.Ability.UseTool` tag, without knowing the ability class, and the ability calls back into the farming component's tool rules; the interaction component does the same with `Vestige.Ability.Interact`. The interaction component knows the bed, both water sources, the shipping bin and the shop dispensers only as an `IVestigeInteractable`, never their classes. Stamina changes go through the ability system's gameplay effects, which the set clamps; nothing writes the attributes directly.

`EditorScripts/SurveyLevel.py` is an Editor-side authoring utility, not a gameplay class, and is intentionally outside this runtime dependency graph. It depends only on UE's Editor Python APIs (`UnrealEditorSubsystem`, `EditorActorSubsystem` and the dirty-map query); it reads the currently open Editor world and writes reports beneath ignored `Saved/`. It does not depend on `Vestige`, alter project/runtime layers, or require an Editor C++ module. The Python Editor Script Plugin is a manual local prerequisite; the project does not enable it by default. Its owner and rules are in [Systems.md, section 23](Systems/23-EditorScripting.md).

The `VestigeEditor` module ([section 9](#9-modules-and-plugins)) is outside the runtime graph. Nothing in `Vestige` knows it. It depends on `Vestige` only to call `UVestigeSettingsLocal` (`Get`, `ApplyUIScale`) when Play in Editor begins. `EditorScripts/SetUpFarmActionFeedback.py` calls its `UVestigeBurstEffectsLibrary` (`Effects/`), which depends on the engine's `UnrealEd`, `Niagara`, `NiagaraCore`, `NiagaraEditor`, `Json` and `JsonUtilities` (the last because `NiagaraEditor`'s public header includes it privately). The game module's tests read the saved bursts with the runtime `Niagara` module, a private dependency of `Vestige` added only under `bBuildDeveloperTools`, beside CQTest. The game reaches what it makes only through assets: the cue notifies reference the systems. `EditorScripts/BuildFarmLandscape.py` calls its `UVestigeLandscapeLibrary` (`Landscape/`), which adds the engine's runtime `Landscape` module to the editor module's dependencies; the game's tests read the saved Landscape and its grass type through the same module, a second private dependency of `Vestige` under `bBuildDeveloperTools`. Game code names no Landscape type: the engine draws the ground and builds its grass.

Each runtime folder may include its own files and `Core/`. The last column lists every other direct runtime dependency. Row order grants no access. For example, `Time/` and `Inventory/` both use `Content/`, but neither can include the other. `Time/` cannot include `AbilitySystem/` through the permission given to `Content/`. See [CodingGuidelines.md, section 14.1](CodingGuidelines.md#141-source).

| Folder | Holds | Other direct dependencies |
|---|---|---|
| `Core/` | Shared services that know no game rules: `UVestigeFeedbackSubsystem` (player messages), `UVestigeMilestoneSubsystem` and `FVestigeMilestoneSaveData` (one-time milestones), the save registry (`UVestigeSaveRegistry`, `IVestigeSaveable`, `FVestigeSaveRecord` and `LogVestigeSave`), the player's settings (`UVestigeSettingsLocal`, `EVestigeVolumeCategory` and `LogVestigeSettings`), `VestigeActorLookup`, the module, `VESTIGE_LOG` and the shared log categories (`VestigeLog.h`). Each layer declares its own system's category in its own log header ([Systems.md, section 21](Systems.md#21-logging)) | None |
| `AbilitySystem/` | Our Gameplay Ability System parts that know no farm: `UVestigeStaminaSet` and `FVestigeStaminaSaveData`, `UVestigeAbilitySet` and the native tags (`VestigeGameplayTags`). Content can use these definitions to grant abilities | None |
| `Interaction/` | `IVestigeInteractable` and `FVestigeInteractionOption`, `UVestigeInteractionComponent` and `UVestigeGameplayAbility_Interact`: finding and using interactables, knowing none of them | `AbilitySystem/` |
| `Content/` | Content definitions: `UVestigeContentData`, `UVestigeZoneData` (map and per-level HUD presentation data), `UVestigeCharacterData`, `UVestigeDialogueData` with its conditions and outcomes, `UVestigeVoiceData` (voice clips by string-table text), `UFarmCropData`, `UVestigeToolData`, `UVestigeItemData` and its fragments (`UFarmWaterContainerFragment` and `UFarmPlaceableFragment` among them), `UVestigeShopData` (a shop's stock), `UVestigeGameData` (global data such as the gameplay effects and the calendar, `FVestigeCalendar`), and `UVestigeAssetManager` (content checks and loading the game data at startup), and `UVestigeContentCatalog` (every content definition, loaded once per game) | `AbilitySystem/` |
| `Time/` | `UVestigeClockSubsystem`, `UVestigeClockSettings` and `FVestigeClockSaveData`, and `AVestigeSkyLighting` (the lighting that follows the clock) with its `UVestigeSkyDomeComponent` (the stars) | `Content/` |
| `Inventory/` | `UVestigeInventoryComponent`, `FVestigeInventory` (with `FVestigeItemStat`) and `FVestigeInventorySaveData`; `UVestigeWalletComponent` and `FVestigeWalletSaveData` (money); `VestigeShop::Buy` (the buying rule) | `AbilitySystem/`, `Content/` |
| `Farming/` | `UFarmFieldSubsystem`, `UFarmFieldSettings` and `UFarmField`, `FFarmTileState` and `FFarmWaterRules`, `FarmContamination` (`FFarmContaminationRules`, `FFarmContaminationArea`, `RollsMutation`), `AFarmGrid`, `UFarmFieldMeshesComponent` and `FarmTileLooks`, `UFarmingComponent`, `UFarmTargetingComponent`, `UVestigeGameplayAbility_UseTool` and the tool abilities (`UFarmGameplayAbility_*`), `UVestigeRestComponent` and `AVestigeBed`, `UFarmWaterSubsystem`, `UFarmWaterSettings`, `FFarmWaterStore`, `FarmWateringCan`, `EFarmWaterQuality`, `AFarmWell` and `AFarmDirtyWaterSource`, `UFarmShippingSubsystem` and `AFarmShippingBin`, `AFarmShopDispenser`, `UFarmPlacementComponent`, `UFarmPlacedObjectsComponent`, `UFarmTargetHighlightComponent`, and their save structs | `AbilitySystem/`, `Content/`, `Interaction/`, `Inventory/`, `Time/` |
| `Characters/` | The characters the player meets and talks to: `AVestigeNpcCharacter` (a character's body), `UVestigeConversationComponent` (running a talk), `UVestigeRelationshipComponent` and `FVestigeRelationshipSaveData`, the `AddTrust` and `SetFlag` dialogue outcomes, `UVestigeWateringHelpComponent` (a character's dawn watering), `UVestigePassingLineComponent` (a character's earshot and passing lines) and `UVestigeDialogueSettings`, `LogVestigeDialogue`. The player state in `Player/` holds the conversation and relationship components | `AbilitySystem/`, `Content/`, `Farming/`, `Interaction/`, `Time/` |
| `Save/` | `UVestigeSaveGame` and `UVestigeSaveSubsystem`: the save files. The title's `OnPostWorldInitialization` clears the game in memory. The matched world's `OnActorsInitialized` precedes registration; its `OnWorldBeginPlay` triggers the checkpoint. The clock's daily writes keep their ordinary rules while travel is queued. Both writes use the registry in `Core/`, never the player or game mode | `AbilitySystem/`, `Content/`, `Time/` |
| `Player/` | `AVestigePlayerCharacter`, `UVestigeInputConfig`, `UVestigeCharacterMovementComponent`, `AVestigePlayerState`, `UVestigeCheatManager`, `UVestigePauseStateSource`, `IVestigePauseStateSource` and `FOnVestigePauseStateChanged` | `AbilitySystem/`, `Characters/`, `Content/`, `Farming/`, `Interaction/`, `Inventory/`, `Save/`, `Time/` |
| `Audio/` | Presentation of sound that has an owner of its own: map ambience (`AVestigeFarmAmbience`), farm music (`AVestigeFarmMusic`, `VestigeMusicSchedule`, `UVestigeTuneData`, `UVestigeTuneSubsystem`), the title theme (`UVestigeTitleMusicComponent`), voices (`UVestigeVoiceComponent`, `FVestigeVoiceLibrary`), the volumes (`UVestigeVolumeSubsystem`, `UVestigeVolumeSettings`) and the layer's log `LogVestigeAudio`. Reads the clock, the catalogue, the conversation component and the player's settings | `Characters/`, `Content/`, `Time/` |
| `UI/` | `AVestigeTitleHUD`, `UVestigeMenuWidget`, `UVestigeTitleWidget`, `UVestigePauseMenuWidget`, `UVestigeTitleSceneWidget`, `UVestigeTitleButton`, `FVestigeScreenClockHold`, `AVestigeHUD`, the widget bases `UVestigeLayoutWidget`, `UVestigeHudWidget`, `UVestigeTargetCardWidget`, `UVestigeFocusPromptWidget`, `UVestigeHudMessageWidget`, `UVestigeCompassWidget`, `UVestigeDialogueWidget`, `UVestigeDialogueChoiceButton`, `UVestigeCaptionWidget`, `UVestigeMoneyWidget` and `FVestigeMoneyCount`, `UVestigeTuneNameWidget`, `UVestigeItemSlotWidget`, `UVestigeHotbarWidget`, `UVestigeBagWidget` and `UVestigeBagSlotButton`, `UVestigeSettingsWidget`, `UVestigeSettingRow` and `UVestigeSettingButton`, `FVestigeItemIconLoader`, `FVestigeSlotPick`, `FVestigeTargetCardPresenter`, `UVestigeFocusMarkerComponent` and `VestigePromptPlacement`, `FVestigeIdleRotation` and `FVestigeHudIdle`, `VestigeItemTexts`, `VestigeUI::MakeNavigationConfig` (`VestigeNavigationConfig.h`), `VestigeUI::KeepScreenFocus` (`VestigeScreenFocus.h`), and `UVestigeHudSettings` | `AbilitySystem/`, `Audio/`, `Characters/`, `Content/`, `Farming/`, `Interaction/`, `Inventory/`, `Player/`, `Save/`, `Time/` |
| `Game/` | `AVestigeTitleGameMode`, `AVestigeGameMode` and `AVestigePlayerController`: the game's wiring, naming the HUD, the player state and the cheat manager, the menu key that asks the HUD for the pause menu, and the pause-state event from the controller's `SetPause`. No other runtime folder includes it | `AbilitySystem/`, `Content/`, `Farming/`, `Inventory/`, `Player/`, `Time/`, `UI/` |

`Tests/` may include any runtime folder. Runtime and template files cannot include tests. Epic's `Template/` remains outside the graph. Its files may include runtime headers, and only `Player/`, `Audio/`, `UI/` and `Game/` may include template headers. The farmer in `Player/` derives directly from the engine class `ACharacter` and has no template dependency. Its input assets live under `Content/Vestige/Input/`.

- **Review forward declarations and calls separately.** The include scan cannot see them. Game rules stay independent of presentation. Owners publish events for listeners and register their own save structs in `Core/` so `Save/` can handle files without depending on farm code.
- **`Vestige.Architecture.IncludeDirection` enforces these rules.** Keep its declarations and this table in sync. The test rejects unknown folders and cycles even in unused declarations. It checks direct quoted includes for undeclared dependencies and missing folder paths.
- There are no exceptions today; any that appear are listed in [Known gaps](#17-known-gaps).
- **Materials meet through assets, not code.** A value one layer's code writes for another layer's art goes through the world's material parameter collection `MPC_World` (each parameter written by one owner: `NightFade` by `AVestigeSkyLighting` in `Time/`, read by `M_Crop` through `MF_RipeGlow`), so the field's drawing never reads the clock or the lighting, and nothing writes per-frame values into its instances ([Systems.md, section 15](Systems/15-EffectsAndFeedback.md)).

## 15. The day flow

What happens when the player sleeps in the bed (F, or the `SkipDay` console command), which asks the clock to end the day, or stays up until the clock reaches 06:00. Either way the clock broadcasts `OnDayEnded` and the game mode starts the next day, with or without a pawn. A day that ends at midnight or later wakes the player exhausted, with 75% stamina; an earlier one refills it fully and clears exhaustion:

```mermaid
sequenceDiagram
    participant Rest as UVestigeRestComponent
    participant Stamina as UVestigeStaminaSet
    participant Clock as UVestigeClockSubsystem
    participant GameMode as AVestigeGameMode
    participant Shipping as UFarmShippingSubsystem
    participant Fields as UFarmFieldSubsystem
    participant Water as UFarmWaterSubsystem
    participant Hob as UVestigeWateringHelpComponent
    participant Grid as AFarmGrid
    participant Blueprints as Blueprint listeners
    participant Save as UVestigeSaveSubsystem
    participant Feedback as UVestigeFeedbackSubsystem
    participant HUD as AVestigeHUD
    Rest->>Clock: EndDay() (or the clock reaches 06:00)
    Clock->>Clock: stop, keep how the day ended
    Clock-->>GameMode: OnDayEnded
    GameMode->>Shipping: SellShipment(the player's wallet)
    Shipping->>Shipping: each stack at its item's sell price, wallet paid, bin emptied
    GameMode->>Feedback: Report(Vestige.Feedback.Day.Slept, Day=2, Season=Spring, DayOfSeason=2, Paid=[Shipping.Paid Amount=250] or Paid=[]), or Day.Slept.NewSeason when the day starts another season
    GameMode->>Clock: StartNextDay()
    Clock->>Clock: day + 1, clock to 06:00
    Clock-->>Fields: OnSeasonStarted(Date), only on a season's first day
    Fields->>Fields: on every field, crops that don't grow in the new season wither (before the night's growth)
    Fields->>Feedback: Report(Vestige.Feedback.Farm.Withered, Count=3, ...), only when crops withered, right after the day message
    Clock-->>Rest: OnNewDay(Day)
    Rest->>Stamina: exhausted effect added (late night) or removed (early night)
    Rest->>Stamina: refill effect, Stamina to 75% or 100% of MaxStamina
    Clock-->>Fields: OnNewDay(Day)
    Fields->>Fields: AdvanceDay() on every field, loaded or not: crops on wet tiles grow, then the water falls
    Fields-->>Grid: OnTilesChanged, if the field's map is open
    Grid->>Grid: redraw every tile
    loop Each field with eligible sprinkler coverage
        Fields->>Water: DrawCleanWater(eligible tiles), against the new day's supply
        Fields->>Fields: water the supplied tiles
        Fields-->>Grid: OnTilesChanged, if its map is open and tiles changed
    end
    Fields-->>Hob: OnFieldsAdvanced(Day), after sprinkler watering on every field
    Note over Fields,Hob: With the help flag, Hob waters up to 4 dry growing tiles nearest their spot from the remaining supply
    Clock-->>Blueprints: OnNewDayBlueprint(Day)
    Clock-->>Save: OnNewDayFinished(Day)
    Save->>Save: collect state, write save slot
    Save->>Feedback: Report(Vestige.Feedback.Save.Saved)
    Feedback-->>HUD: OnFeedback(report), shown as its response's text ("Game Saved!")
```

`OnNewDayFinished` exists so saving always runs after every system has reacted to the new day, whatever order they subscribed in. The clock broadcasts it as soon as the `OnNewDay` broadcast and its Blueprint twin `OnNewDayBlueprint` return, so it only marks the end of work done **synchronously**. That's a contract for every listener of either:

- **Finish all changes to saved state inside the handler.** No timers, latent actions, async tasks or deferred spawns that change state the save captures.
- **Presentation may run later.** A crop-growth animation or a sound can play over the next seconds, because nothing about it is saved.
- **If a system ever needs asynchronous day work,** `OnNewDayFinished` stops being enough. Replace it with an explicit barrier first: each system reports pending work to the clock, and the clock signals that the day has finished only when every report is done. Save tests check the snapshot against whichever contract is in force.

The shipping bin's sale is a step of the night that the game mode runs just before the day message, not a listener of the clock, so its total ends the day message ("... 23 days left. The bin paid 250.", a feedback clause) and the withering line still follows, and the coins are in the morning's save ([Systems.md, section 25](Systems/25-Selling.md)). Without a wallet to pay (no player state) the game mode skips it, the clause is empty, and the shipment waits for the next night.

The clock advances the date before field work. `UFarmWaterSubsystem` counts draws against that date, so the sprinkler pass and Hob draw from the current day's supply ([Systems.md, section 24](Systems/24-Water.md)).

At the start of a game, `UVestigeSaveSubsystem` loads on Continue or direct farm entry, before any actor's `BeginPlay`, and hands it to `UVestigeSaveRegistry`: the clock and the fields restore at once. Each of the player's components and the player state's stamina then read their part in their own `BeginPlay`, so the inventory never adds its starting items over a save. Once every actor has begun play (`OnWorldBeginPlay`) the save subsystem tells the player how loading went. The sky lighting follows the clock on the next frame.

---

# Part C: decisions

## 16. Decision log

The decision log is its own document, [DecisionLog.md](DecisionLog.md): every design choice with its reasons, newest first. "The decision log, YYYY-MM-DD" means its entry of that date.

## 17. Known gaps

Places where the current code doesn't follow Part A yet. Fix them when working nearby, each in its own commit, and remove the line when it's done. Code-style gaps are listed in [CodingGuidelines.md](CodingGuidelines.md#16-known-deviations-to-clean-up).

None at the moment. Deliberate deferrals, such as the content ID redirect list and the Blueprint extension points not built yet, are recorded in the [decision log](#16-decision-log) instead, with the reason and when to revisit them.

## 18. Expected changes

Likely next steps as the game grows, with the design we intend. These aren't commitments; record the real decision in the log when we get there.

- **More shops** (the town's, a shop screen with amounts) read `UVestigeShopData` and buy through `VestigeShop::Buy`; stock limits or restocking, which would be saved, bring a shop subsystem then ([Systems.md, section 26](Systems/26-Shops.md)).
- **The clock runs only where the game mode lets it.** The title game mode holds the clock. A future general policy can make other worlds without a gameplay mode opt in to ticking.
- **Multiple saves** would add a profile choice to the title screen and `UVestigeSaveSubsystem` ([Systems.md, section 1](Systems.md#1-saving-and-loading)).
- **Hob's schedule** brings StateTree (on the engine AI controller `AVestigeNpcCharacter` already has), Smart Objects for the places Hob uses (the spot by the door among them), navigation and the schedule in the character data ([Systems.md, section 10](Systems/10-Robots.md)); Hob's dawn watering (`UVestigeWateringHelpComponent`, on the body, so only while the farm's map is open) then moves into the farm's simulation so it happens wherever the player sleeps ([Systems.md, section 10](Systems/10-Robots.md)).
- **More interactables** (including chests) implement `IVestigeInteractable`, built 2026-11-01 with the bed; the water sources use it to fill cans ([Systems.md, section 24](Systems/24-Water.md)) and the shipping bin uses it to ship the stack in hand ([Systems.md, section 25](Systems/25-Selling.md)). A way to choose between several options (a menu or a key per option) comes with the first object that offers two at once ([Systems.md, section 7](Systems.md#7-interaction)).
- **Weather** belongs with the clock's day in the game instance, as the seasons do (a game state dies with each map): chosen once a day on the new day from per-season data, saved as a value, and broadcast like `OnSeasonStarted` ([Systems.md, section 4](Systems/04-Time.md)).
- **Audio** grows from the sound classes, gameplay cues, feedback rows and map ambience ([Systems.md, section 14](Systems/14-Audio.md)). When music or ambience needs to carry across maps, it gets a game-instance subsystem in `Audio/`. The volume sliders use Audio Modulation control buses on the sound classes when the settings menu and plugin approval are in place.
- **Menus and inventory UI** move to UMG Widget Blueprints with C++ base classes.
