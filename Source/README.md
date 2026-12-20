# Source

This folder contains the Unreal Build Tool target definitions and the C++ source for Project Vestige. The game is one module, `Vestige`, under `Vestige/`. Its folders group code by responsibility. `VestigeEditor/` is a second, editor-only module for tools editor Python can't reach.

## Files and folders

| Path | Purpose |
|---|---|
| `Vestige.Target.cs` | Defines the game build target. |
| `VestigeEditor.Target.cs` | Defines the Unreal Editor build target used to work on the project. |
| `Vestige/` | The game's module: its module rules, gameplay code, and tests. |
| `VestigeEditor/` | The editor-only module (type `Editor`, never in a game build): `UVestigeBurstEffectsLibrary` in `Effects/` makes the farm action Niagara bursts for `EditorScripts/SetUpFarmActionFeedback.py`. Applies the player's UI scale in Play in Editor through `UVestigeSettingsLocal`, its only `Vestige` header. |

### `Vestige/`

| Folder or file | Purpose |
|---|---|
| `Vestige.Build.cs` | Declares the module's Unreal dependencies and include path. |
| `Core/` | Shared services and module-level code that do not own game rules. |
| `AbilitySystem/` | Gameplay Ability System setup for stamina, abilities, effects, and native tags. |
| `Interaction/` | Interactable interface, interaction component, and interaction ability. |
| `Content/` | Content data definitions and the Asset Manager. |
| `Time/` | The clock, its settings and save data, and the sky lighting that follows it. |
| `Inventory/` | Inventory slots, stack rules, component, and save data. |
| `Farming/` | Farm tiles and grid, farming and rest behavior, tools, toolbar, bed, and related save data. |
| `Characters/` | Characters, conversations and relationships. |
| `Save/` | Save-game data gathering and the save subsystem. |
| `Player/` | Player character, movement component, and player state. |
| `Audio/` | Ambience and voice playback. |
| `UI/` | HUD, its widget, and HUD settings and messages. |
| `Game/` | Game mode and player controller. |
| `Template/` | Epic's base character for the player. |
| `Tests/` | CQTest automation tests and test-only helpers. |

Each runtime folder can include its own headers, `Core/` and its declared direct dependencies. Keep the graph acyclic. Include project headers by their path from the module root, for example `#include "Farming/FarmGrid.h"`.

See [Architecture section 14](../Docs/Architecture.md#14-dependencies) for the dependency table and template exception.

C++ style, build, and test guidance is in [`CodingGuidelines.md`](../Docs/CodingGuidelines.md).
