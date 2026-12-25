# Character creation design

**Status:** a design proposal, not approved and not slice work. It belongs to [Roadmap.md, section 5, "The farmer"](../Roadmap.md#the-farmer), after the slice play-test: the vertical slice ([GameDesign.md, section 13](../GameDesign.md#next-vertical-slice)) keeps the template mannequin and starts a new game from the title screen with no creator. When the item starts, it runs the full flow (Lane C: new classes, new data asset types and a new save record): the game designer settles section 1, the writer the texts, the architect turns section 2 into a system guide in `Docs/Systems/` with its decision log entries, and the reviewer approves that guide before any code. The art in section 3 goes through the artist and the art reviewer.

Revised 2026-12-07 from a first draft written outside the project's workflow. What changed and why is in [GameDesign.md, section 14](../GameDesign.md#14-decision-log).

## 1. Game design

### 1.1 What it is for

- The player character is a young adult whose name and look the player chooses. The game never fixes their gender, so no text needs one: the interface says "you", and characters use the player's name or "they".
- The creator sits between **New game** on the title screen and the first morning on the farm. It should take a minute or two: a player who doesn't care picks a preset and goes; a player who does care can make the character their own.
- The options fit the game's look ([GameDesign.md, section 12](../GameDesign.md#12-presentation)): stylized, practical, work clothes for a farm, nothing fantastical or fashionable.
- **Lore hook:** how the creator is framed in the fiction, and the texts it shows, are the writer's ([Spoilers/](../Spoilers/Lore.md)). This document doesn't fix them.

### 1.2 First version

Every option is content (section 2.1), so the counts are starting numbers, not limits in code.

| Choice | First version | Notes |
|---|---|---|
| Name | Text field, 1 to 16 characters | Starts filled with a suggested name; see 1.3 |
| Skin tone | 8 swatches | |
| Hairstyle | 4 meshes | Each with a scalp cap, so skin never shows through |
| Hair colour | 8 swatches | |
| Eye colour | 6 swatches | |
| Outfit | 2 work outfits | Each tinted with two cloth swatches (main and trim) from one shared set of 8 |
| Presets | 4 complete looks, and Randomize | Randomize picks only from options that exist and leaves the name alone |

Deliberately left out of the first version, because each multiplies the art and the testing:

- **Body builds.** The first draft had three bodies, but every outfit then has to be fitted, weighted and checked on each one. The first version has one body. Builds come later as morph targets shared by the body and every outfit, so a new outfit is fitted once.
- **Eye shapes**, facial hair, freckles, glasses and other accessories.
- **Hair that moves** (extra bones driven per frame): a per-frame cost for a small effect; later, once measured on a handheld.
- Separate clothing slots (tops, bottoms, shoes, hats), and changing the look after the first day (a mirror or wardrobe in the house). Both need clothing as items first.

### 1.3 The name

- The field starts filled with a suggested name. **Suggest** steps through a short list of suggested names, written by the writer and stored as data, so a player with only a gamepad never has to type.
- Up to 16 characters; leading and trailing spaces are trimmed and control characters removed as the player types. Start is unavailable while the name is blank, so the game never silently picks a name for the player.
- The name is the player's own text, stored as an `FString` and shown with `FText::AsCultureInvariant`. Dialogue puts it in with a named argument (`{PlayerName}`) in `FText::Format` ([Systems/18-Localization.md](../Systems/18-Localization.md)), and lines that use it are written so nothing has to agree with the player's gender in a translation.
- Every place that shows the name (dialogue, the creator, and the save list once save slots carry a summary, [Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)) fits 16 wide characters at 1280x800 without clipping. A name in a script the game's font lacks is a font fallback question for localization, not for the creator.

### 1.4 Screen and controls

- At 1280x800 and 16:10 (the handheld target in [GameDesign.md, section 14](../GameDesign.md#14-decision-log), 2026-11-26): the character on a small lit stage on the left, about 55% of the screen, and tabbed choices on the right (Presets, Face, Hair, Outfit), with swatches at least 44 pixels and text at least 12 pixels tall there.
- The right stick or a mouse drag turns the character; one button toggles full body and close-up.
- Gamepad: LB and RB change tabs, the D-pad or left stick moves between options, A chooses, Y randomizes, X suggests a name, Menu goes to Start. B goes back, and asks "Discard this character and go back?" only when something was changed.
- **Typing on a gamepad.** Unreal's `ShowVirtualKeyboard` does nothing on Windows, so a handheld PC has no on-screen keyboard unless the game asks the platform for one (on Steam, its floating keyboard through the Steamworks SDK). That is a new dependency and a store decision, so it waits for the store integration ([Roadmap.md, section 6](../Roadmap.md#6-before-a-public-release)); until then **Suggest** covers a player without a keyboard.

## 2. Technical outline

A starting point for the architect, checked against [Architecture.md](../Architecture.md) and the system guides; not an approved design. Class names are proposals.

### 2.1 Content

The options are content discovered by the Asset Manager, each with its own `ContentId`, so a mod adds a hairstyle or a colour by adding one asset ([Architecture.md, sections 5 and 12](../Architecture.md#5-data-and-content)). The first draft kept each colour set as one asset with an array of swatches; that left a swatch with no content ID of its own and let a mod add colours only by replacing the whole set, so it was dropped.

- **`UVestigeAppearancePartData`**, primary asset type `VestigeAppearancePart`: one mesh option (`Base.ShortCrop`, `Base.FarmOveralls`). Its slot is an `enum class` (hair, outfit), since the slots are the fixed mesh components on the body ([Architecture.md, section 12](../Architecture.md#rules-from-now-on), rule 2). Display name (`FText`), icon and skeletal mesh as soft references in an asset bundle of their own (`Appearance`), never in `Visuals`, which the content catalogue preloads for every definition for the whole game and would keep every hairstyle and outfit, mods' included, in memory; and whether it takes a trim colour.
- **`UVestigeAppearanceColorData`**, type `VestigeAppearanceColor`: one swatch (`Base.SkinTone03`, `Base.Chestnut`), with a display name, two colours (main and secondary: skin base and shadow, hair root and tip, iris outer and inner, cloth main and trim) and its category as a gameplay tag (`Vestige.Appearance.Color.Skin`, `.Hair`, `.Eye`, `.Cloth`), an open-ended grouping that mods can extend.
- **`UVestigeAppearancePresetData`**, type `VestigeAppearancePreset`: a complete look without a name. As data that names content, each field is an `FPrimaryAssetId` with `meta = (AllowedTypes = "...")`, checked in `IsDataValid` with `FindContentReferenceError` and against the field's slot or colour category ([Architecture.md, section 5](../Architecture.md#5-data-and-content)).
- The suggested names (1.3) are a small list of `FText` in data, probably in the global game data (`UVestigeGameData`); the architect decides.
- Each option has an `int32 SortOrder` for its place in the creator (so a palette runs light to dark, not alphabetically), with the content ID breaking ties so the order is repeatable.

### 2.2 The saved look

- **What is saved:** a plain struct, `FVestigeAppearanceSaveData`: the name (`FString`) and one content ID (`FName`) for each choice: hairstyle, outfit, skin, hair, eye, cloth main and cloth trim. Each field's type is fixed, so the bare `ContentId` is enough.
- **Who owns it:** the look belongs to one save, not to the player's machine, so it is per-player state that outlives the pawn: a component on the player state (`Player/`), registered with `UVestigeSaveRegistry` in `BeginPlay`, as a world owner, under a key such as `Base.Appearance` ([Systems/01-Saving.md](../Systems/01-Saving.md)). The first draft added a game-instance "profile" subsystem with its own serialization and slot handling; the save registry already carries every owner's record across `OpenLevel` and writes the two alternating slots, so a second path for one record would duplicate it. Settings that are the same for every save stay in the settings system.
- **An unknown ID** (a removed mod), or one of the wrong slot or colour category, falls back to that choice's first option in creator order, with a logged warning, and the player is told some content couldn't be found ([Architecture.md, section 12](../Architecture.md#rules-from-now-on), rule 6), so the character is never missing a mesh.
- **Starting a new game.** Start runs the save system's New game ([Systems/01-Saving.md](../Systems/01-Saving.md)), then writes the `Base.Appearance` record into the emptied registry snapshot (`FVestigeSaveRecord::Write`) before opening `L_Farm`, so the component restores it as it would a loaded save. The save system lives below `Player/` and can't name the appearance struct, so New game needs a way to accept records handed to it; the architect designs that. With no record, the component starts from the first preset. Nothing is written to disk while the player is in the creator, and going back discards the choice. The first save is the day-1 save written once `L_Farm` has begun play ([Roadmap.md, 4.7](../Roadmap.md#47-starting-and-testing-the-slice)); the first draft wrote it from the menu before the farm's world existed, which can't hold the fields, the clock or the inventory.

### 2.3 Showing the look

- One component that applies a look to meshes (`UVestigeAppearanceMeshComponent` in `Player/`, presentation, no rules), used both by the player character and by the creator's preview actor, so the two can't drift apart.
- It drives the hair and outfit meshes from the body with a leader pose, creates its four dynamic material instances (skin, hair, eyes, cloth) once, and on a change sets only their parameters; after a mesh swap it sets its instances on the new mesh's slots again. A leader pose shares bones, not morph targets, so the later body builds must set the build's morph target on every part.
- Meshes load **asynchronously**, only the chosen look's, with the component's own `RequestAsyncLoad` handle, cancelling a handle it replaces, as the item icon loader does ([Systems/02-Content.md](../Systems/02-Content.md)); the old mesh stays until the new one is in, and nothing loads synchronously during play. The creator loads a tab's option icons while that tab is open. No tick.
- **Material parameters:** `M_Sleeper_Skin` (`SkinBaseColor`, `SkinShadowTint`), `M_Sleeper_Hair` (`HairRootColor`, `HairTipColor`), `M_Sleeper_Eyes` (`IrisOuterColor`, `IrisInnerColor`) and `M_Sleeper_Cloth` (an RGB mask: R the main cloth, G the trim, B fixed leather and brass; `ClothPrimaryColor`, `ClothSecondaryColor`).

### 2.4 The screen

- A Common UI activatable widget on the menu's stack ([Systems/06-UserInterface.md](../Systems/06-UserInterface.md)), with the menu's input config.
- The stage is part of the title screen's own small map, which has its own game mode and loads nothing from the farm ([Systems/20-MapsAndMenus.md](../Systems/20-MapsAndMenus.md)). So the preview actor is a light actor with the mesh component, never the player's Blueprint. A camera on the stage is blended to with `SetViewTargetWithBlend`; the stage's lights are measured with the menu on the handheld target.

```text
Title screen ── Continue ──► load the newest save ──► L_Farm
     │
     └── New game ──► Character creator ── Back (confirm if changed) ──► Title screen
                              │
                              └── Start ──► new game with the chosen look ──► L_Farm ──► day-1 save
```

### 2.5 Tests

Planned with the design: the save struct round trip, an unknown ID falling back, a blank name refused and a long name cut to 16, Randomize choosing only existing options, a preset leaving the name alone, and the player character and the preview actor giving the same meshes and parameters for the same look. The creator's keys run in the off-screen game run like the other input areas ([Docs/CodingGuidelines.md](../CodingGuidelines.md), section 13).

## 3. Art

Made by the artist with the scripts in `Art/Blender/` and reviewed by the art reviewer, following the art pipeline in [CONTRIBUTING.md](../../CONTRIBUTING.md) (export *Forward: X*, *Up: Z*, *Apply Scalings: FBX Units Scale*). The character concept comes first, with the game designer ([Roadmap.md, "The farmer"](../Roadmap.md#the-farmer)).

- **Proportions:** stylized, about 5.5 to 6 heads tall, with slightly larger head and hands so tools and faces read at the third-person camera's distance on a 1280x800 screen.
- **Skeleton:** one skeleton of our own, `SK_Sleeper`, with the bone names of Unreal's mannequin (`root`, `pelvis`, `spine_01` to `spine_03`, `neck_01`, `head`, the arms and legs) and a tool socket on each hand. Its proportions differ from the mannequin's, so the template's animations are retargeted with the IK Retargeter until our own animations exist; they don't play on it unchanged.
- **Parts:** the body mesh holds only skin that can show, so it never pokes through an outfit in a tool swing; every outfit meets the same collar loop at the base of the neck; every hairstyle has a scalp cap just outside the skull; weights come from the body, at most four bones a vertex.
- **Triangle budgets:** body and head about 8,000, a hairstyle about 3,000, an outfit about 6,000; the art reviewer checks them against the handheld measurement.
- **Names:** `SK_Sleeper` for the skeleton, `SKM_Sleeper_Body`, `SKM_Sleeper_Hair_<Name>`, `SKM_Sleeper_Outfit_<Name>`, exported to `Art/Export/Characters/`.

`Art/Blender/make_sleeper.py` was committed on 2026-12-05 with the first draft, outside the art pipeline: its file names (`SK_Sleeper_Hair_...`) differ from the ones above and it hasn't had an art review. The artist reviews and adjusts it when the item starts.

## 4. Order of work

1. **Design and writing:** the character concept, the final option lists and presets (game designer); the suggested names and the creator's texts (writer).
2. **Base art:** the skeleton, the body, one hairstyle and one outfit, imported and retargeted, replacing the mannequin on the player character with locomotion and tool animations playing cleanly.
3. **Code:** the data asset types, the saved look and its owner, and the mesh component, with the tests in 2.5.
4. **The creator:** the screen, the stage and the new-game hand-off, played with a gamepad alone at 1280x800.
5. **Content:** the rest of the options and the presets, each hairstyle and outfit checked in idle, walk and tool poses.
