# Content

This folder contains the Unreal Engine assets used by Project Vestige: maps, Blueprints, meshes, materials, animations, input assets, and data assets. Unreal stores these as `.uasset` and `.umap` packages and tracks references between them, so create, move, rename, and delete assets through the Unreal Editor rather than managing the package files directly.

## Folders

| Folder | Purpose |
|---|---|
| `Vestige/` | Project-authored game assets, organized by type (see below). New Vestige assets belong here. |
| `Maps/` | Game maps. `L_Farm` is the main playable level and `L_Title` holds the title screen. |
| `Characters/` | Unreal mannequin meshes, materials, rigs, and animation assets used by the project. |

### `Vestige/`

| Folder | Purpose |
|---|---|
| `Abilities/` | The player's ability set, gameplay effects and the gameplay cue notifies for the farm actions. |
| `Animations/` | The farm action animations and their montages. |
| `Audio/` | Sounds, MetaSounds, sound classes, volume buses and Hob's voice lines. |
| `Blueprints/` | Blueprint classes, including the player character, player state, game modes, HUD, farm grid, bed, well, shipping bin and seed dispensers. |
| `Characters/` | Hob's Blueprint and character data asset. |
| `Crops/` | Crop definition data assets scanned by the Asset Manager. |
| `Dialogue/` | Conversation data assets scanned by the Asset Manager, and the dialogue string table. |
| `Effects/` | Niagara effects for the farm actions and their materials. |
| `Environment/` | The farm's ground: Landscape material, paint layers and dead grass. |
| `Input/` | Enhanced Input actions, mapping contexts and input configs. |
| `Items/` | Item definition data assets, including tools, seeds and harvested crops. |
| `Lighting/` | The level look Blueprint (exposure and vignette). |
| `Materials/` | Materials, material instances and the ground's PBR textures. |
| `Meshes/` | Static meshes, including crop stages, tilled soil and props. |
| `Shops/` | Shop data assets scanned by the Asset Manager. |
| `Textures/` | Textures that belong to no other folder: the contamination cracks, the dry soil cracks and the night sky. |
| `Tools/` | Tool definition data assets scanned by the Asset Manager. |
| `UI/` | Widget Blueprints, item icons, HUD textures and the feedback messages. |
| `Zones/` | Zone data assets for the HUD, such as the farm's compass directions and notes. |

`DA_GameData` in `Vestige/` itself holds the game-wide settings asset.

Asset naming conventions and instructions for adding crops, tools, and items are in [Content and Asset Naming](../Docs/CodingGuidelines.md#142-content-and-asset-naming) and [Adding Content the Data-Driven Way](../CONTRIBUTING.md#7-adding-content-the-data-driven-way).
