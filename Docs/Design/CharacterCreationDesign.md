# Character creation design

**Status:** a design proposal, not approved and not slice work. It belongs to [Roadmap.md, section 5, "The farmer"](../Roadmap.md#the-farmer), after the slice play-test: the vertical slice ([GameDesign.md, section 13](../GameDesign.md#next-vertical-slice)) has one ready-made farmer instead of the template mannequin, and starts a new game from the title screen with no creator. When the item starts, it runs the full flow (Lane C: new classes, new data asset types and a new save record): the game designer settles section 1, the writer the texts, the architect turns section 2 into a system guide in `Docs/Systems/` with its decision log entries, and the reviewer approves that guide before any code. The art in section 3 goes through the artist and the art reviewer.

Revised 2026-12-07 from a first draft written outside the project's workflow. What changed and why is in [GameDesign.md, section 14](../GameDesign.md#14-decision-log).

## 1. Game design

### 1.1 What it is for

- The player character is a young adult whose name, base build (Feminine or Masculine), and look the player chooses. Dialogue never depends on gender, so no extra writing or gendered grammar is needed: the interface says "you", and characters use the player's name or "they".
- The creator sits between **New game** on the title screen and the first morning on the farm. It should take a minute or two: a player who doesn't care picks a preset and goes; a player who does care can make the character their own.
- The options fit the game's look ([GameDesign.md, section 12](../GameDesign.md#12-presentation)) and existing human concepts ([TitleScreen-Concept-Codex.png](../../Images/ConceptArt/TitleScreen-Concept-Codex.png), [Alice-GMN.jpg](../../Images/ConceptArt/Alice-GMN.jpg), [NomadF-CGPT.png](../../Images/ConceptArt/NomadF-CGPT.png), [NomadM-CGPT.png](../../Images/ConceptArt/NomadM-CGPT.png)): grounded, semi-realistic human proportions and faces (not cartoony or chibi), painterly PBR surfaces a step simpler than the concept art, and practical work clothes for a farm.
- **Lore hook:** how the creator is framed in the fiction, and the texts it shows, are the writer's ([Spoilers/](../Spoilers/Lore.md)). This document doesn't fix them.

### 1.2 First version

Every option is content (section 2.1), so the counts are starting numbers, not limits in code.

| Choice | First version | Notes |
|---|---|---|
| Name | Text field, 1 to 16 characters | Starts filled with a suggested name; see 1.3 |
| Base build | 2 adult builds (Feminine, Masculine) | Distinct sculpted base meshes sharing one skeleton; decoupled from dialogue, hairstyles, and name |
| Skin tone | 8 swatches | |
| Hairstyle | 4 meshes | Each with a scalp cap, so skin never shows through |
| Hair colour | 8 swatches | |
| Eye colour | 6 swatches | |
| Outfit | 2+ outfits (`CryoBase` starter + work outfits) | Each fitted to both base builds (`_F` / `_M`) and tinted with two cloth swatches (main and trim) from one shared set of 8 |
| Presets | 4 complete looks, and Randomize | Randomize picks only from options that exist and leaves the name alone |

Deliberately left out of the first version, because each multiplies the art and the testing:

- **Extra body-shape sliders and custom heights.** The first version ships **two** distinct hero base builds (Feminine and Masculine, each at a fixed base height sharing `SK_Mannequin`). Any wider body-type variations come later as morph targets shared by each build and its fitted outfits. A player height slider (if added later) uses a narrow uniform scale range with counter-scaled held tools and adjusted capsule/camera height, so outfits never need refitting; other characters in the world already vary in height independently of the player.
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

- **`UVestigeAppearancePartData`**, primary asset type `VestigeAppearancePart`: one mesh option (`Base.BodyF`, `Base.BodyM`, `Base.ShortCrop`, `Base.CryoBase`, `Base.FarmOveralls`). Its slot is an `enum class` (body, hair, outfit), since the slots are the fixed mesh components on the character ([Architecture.md, section 12](../Architecture.md#rules-from-now-on), rule 2). Display name (`FText`), icon, and skeletal mesh soft references (for outfits, one fitted mesh per base build, e.g. `_F` and `_M`) in an asset bundle of their own (`Appearance`), never in `Visuals`, which the content catalogue preloads for every definition for the whole game and would keep every body, hairstyle, and outfit, mods' included, in memory; whether it takes a trim colour; and, for outfits, a bitmask/set of which body sections (`Torso`, `Arms`, `Hands`, `LegsFeet`) the outfit fully covers so the body hides them cleanly (section 3).
- **`UVestigeAppearanceColorData`**, type `VestigeAppearanceColor`: one swatch (`Base.SkinTone03`, `Base.Chestnut`), with a display name, two colours (main and secondary: skin base and shadow, hair root and tip, iris outer and inner, cloth main and trim) and its category as a gameplay tag (`Vestige.Appearance.Color.Skin`, `.Hair`, `.Eye`, `.Cloth`), an open-ended grouping that mods can extend.
- **`UVestigeAppearancePresetData`**, type `VestigeAppearancePreset`: a complete look without a name. As data that names content, each field is an `FPrimaryAssetId` with `meta = (AllowedTypes = "...")`, checked in `IsDataValid` with `FindContentReferenceError` and against the field's slot or colour category ([Architecture.md, section 5](../Architecture.md#5-data-and-content)).
- The suggested names (1.3) are a small list of `FText` in data, probably in the global game data (`UVestigeGameData`); the architect decides.
- Each option has an `int32 SortOrder` for its place in the creator (so a palette runs light to dark, not alphabetically), with the content ID breaking ties so the order is repeatable.

### 2.2 The saved look

- **What is saved:** a plain struct, `FVestigeAppearanceSaveData`: the name (`FString`) and one content ID (`FName`) for each choice: body build, hairstyle, outfit, skin, hair, eye, cloth main and cloth trim. Each field's type is fixed, so the bare `ContentId` is enough.
- **Who owns it:** the look belongs to one save, not to the player's machine, so it is per-player state that outlives the pawn: a component on the player state (`Player/`), registered with `UVestigeSaveRegistry` in `BeginPlay`, as a world owner, under a key such as `Base.Appearance` ([Systems/01-Saving.md](../Systems/01-Saving.md)). The first draft added a game-instance "profile" subsystem with its own serialization and slot handling; the save registry already carries every owner's record across `OpenLevel` and writes the two alternating slots, so a second path for one record would duplicate it. Settings that are the same for every save stay in the settings system.
- **An unknown ID** (a removed mod), or one of the wrong slot or colour category, falls back to that choice's first option in creator order, with a logged warning, and the player is told some content couldn't be found ([Architecture.md, section 12](../Architecture.md#rules-from-now-on), rule 6), so the character is never missing a mesh.
- **Starting a new game.** Start runs the save system's New game ([Systems/01-Saving.md](../Systems/01-Saving.md)), then writes the `Base.Appearance` record into the emptied registry snapshot (`FVestigeSaveRecord::Write`) before opening `L_Farm`, so the component restores it as it would a loaded save. The save system lives below `Player/` and can't name the appearance struct, so New game needs a way to accept records handed to it; the architect designs that. With no record, the component starts from the first preset. Nothing is written to disk while the player is in the creator, and going back discards the choice. The first save is the day-1 save written once `L_Farm` has begun play ([Roadmap.md, 4.7](../Roadmap.md#47-starting-and-testing-the-slice)); the first draft wrote it from the menu before the farm's world existed, which can't hold the fields, the clock or the inventory.

### 2.3 Showing the look

- One component that applies a look to meshes (`UVestigeAppearanceMeshComponent` in `Player/`, presentation, no rules), used both by the player character and by the creator's preview actor, so the two can't drift apart.
- It drives the hair and outfit meshes from the body with a leader pose, hides the body's covered skin sections via `USkeletalMeshComponent::ShowMaterialSection` using the active outfit's covered-sections mask (so sleeveless/short outfits like cryo-sleepwear and full-coverage outfits like farm overalls share one body mesh with zero poke-through and zero GPU draw cost for hidden sections), creates its four dynamic material instances (skin, hair, eyes, cloth) once, and on a change sets only their parameters; after a mesh swap it sets its instances on the new mesh's slots again. A leader pose shares bones, not morph targets, so the later body builds must set the build's morph target on every part.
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

*How a person is made has changed since this was written: the MPFB head was tried and rejected on 2026-12-28, and so was the likeness of a MetaHuman after it. [HumanCharacterDesign.md](HumanCharacterDesign.md) has the current method and wins over the next paragraph. The current farmer also breaks four plans further down, which are open until it is chosen: about 85,000 triangles without hair instead of 25,000 to 40,000 in all, hair as strands instead of cards, up to eight bones per point instead of four, and skin removed under the clothes instead of one full body.*

Human characters are modelled in Blender as proper `.blend` sources — primary path: **MPFB (MakeHuman Plugin for Blender, CC0 core meshes + `makehuman_system_assets` CC0 pack)** or **Blender Studio's CC0 Realistic Human Base Mesh** in Blender 5.3.x, adapted, dressed and textured with warm painterly PBR materials and licensing recorded in `CREDITS.md` and `Docs/LicensingRecords.md` — rather than generated from Python primitives ([CharacterModelDesign.md, section 7](CharacterModelDesign.md#7-humans)), and reviewed by the art reviewer following the art pipeline in [CONTRIBUTING.md](../../CONTRIBUTING.md) (export *Forward: X*, *Up: Z*, *Apply Scalings: FBX Units Scale*). Dedicated protagonist concept sheets (`ART-011`, [Docs/Art/Farmer.md](../Art/Farmer.md)) come first for both base builds, with one human head (`Body_F`, UE5 Subsurface skin, layered cornea/iris eyes, and alpha hair cards) proved beside Hob before modelling the full body, outfits, and second build ([Roadmap.md, "The farmer"](../Roadmap.md#the-farmer)). Only if CC0 bases fail that 1-head visual gate should **Unreal MetaHuman** (stripped down to LOD 2–3, hair cards, 1K–2K textures, and simplified materials) be reconsidered as a fallback, since MetaHuman carries UE EULA (non-CC) licensing, large binaries, and runtime/handheld budget risks.

- **Look, builds, and proportions:** grounded, semi-realistic natural adult proportions — never cartoony or oversized-head — offered as **two distinct, eye-catching base builds** while keeping surfaces painterly and a step simpler than the concept art so both read naturally beside 1.5 m Hob at play-camera distance on 1280x800 and 1920x1080:
  - **Feminine Base Build (`SKM_Sleeper_Body_F`, built first):** young adult woman (~7.2–7.5 heads tall, ~1.72–1.75 m) with a bold, eye-catching athletic hourglass silhouette (sculpted shoulders, pronounced natural bust, defined narrow waist, full athletic hips and glutes within realistic human bounds for clean animation deformation, warm expressive face anchored to [Alice-GMN.jpg](../../Images/ConceptArt/Alice-GMN.jpg) and [TitleScreen-Concept-Codex.png](../../Images/ConceptArt/TitleScreen-Concept-Codex.png)).
  - **Masculine Base Build (`SKM_Sleeper_Body_M`, built second):** young adult man (~7.5 heads tall, ~1.80–1.84 m) with a strong, imposing athletic-heroic build (broad muscular shoulders and chest, defined upper arms, tapered torso, chiseled angular jawline and strong brow anchored to [NomadM-CGPT.png](../../Images/ConceptArt/NomadM-CGPT.png)).
- **Skeleton:** natural adult proportions match Unreal's `SK_Mannequin` directly (same pattern as UE5 Quinn & Manny, with a small uniform scale offset per build), so rig both builds directly to `SK_Mannequin` (keeping existing locomotion and the farm action swings in `Art/Blender/make_farm_action_animations.py` working immediately with zero retargeting). Before release, swap `SK_Mannequin.uasset` for our own clean `SK_Sleeper` skeleton with the exact same bone names and positions (dropping the UE EULA asset with zero mesh or outfit rework).
- **Parts and body-section hiding (critical modular contract):**
  - Model each base build as **one complete head-to-toe 5-section body** (`SKM_Sleeper_Body_F` and `SKM_Sleeper_Body_M`) divided into **five clean material sections** — `HeadNeck`, `Torso`, `Arms`, `Hands`, and `LegsFeet` — all assigned `M_Sleeper_Skin` (plus a separate `M_Sleeper_Eyes` slot for eyes). Do **not** cut the body down to a neck-only stub: a collar-only body breaks the moment an outfit exposes shoulders, arms, or legs (such as the cryo-sleepwear starter look).
  - Instead, each outfit provides fitted `_F` and `_M` meshes (refitted in Blender via `Surface Deform` / `Data Transfer` and individually weight-checked) and declares which body sections it fully covers, and Unreal hides those sections at runtime with `USkeletalMeshComponent::ShowMaterialSection` (e.g., cryo-sleepwear hides `Torso` while keeping `Arms` and `LegsFeet` visible; long-sleeved farm overalls hide `Torso`, `Arms`, and `LegsFeet`). This gives **zero skin poke-through**, **zero GPU draw cost for hidden sections**, **no Masked-shader overdraw**, and **one single body mesh per build** for all outfits and future morph targets.
  - Every hairstyle includes an inner scalp cap just outside the skull so skin never shows through; weights come from the body and are capped at **four bones per vertex** (keeps Unreal's compact 4-influence GPU skinning path).
- **First outfit (`SKM_Sleeper_Outfit_CryoBase_F` / `_M`):** pre-war **cryo-sleepwear** — fitted ribbed tank top, fitted mid-thigh athletic/cryo shorts, and simple slip-on cryo shoes. Shows shoulders, arms, and legs cleanly to validate body proportions first, fits the cryo-pod opening ([Cryo-CGPT.png](../../Images/ConceptArt/Cryo-CGPT.png)), doubles as the future character creator's base preview look, and serves as the reference body under later farm workwear (`SKM_Sleeper_Outfit_FarmOveralls_F` / `_M`, etc.).
- **Triangle budgets:** starting targets for a grounded semi-realistic modular hero character are roughly **25,000–40,000 triangles total** (about 10,000–14,000 for head/body, 6,000–12,000 for layered hair cards, and 8,000–14,000 for detailed workwear, with LODs for any NPCs later). The art reviewer checks actual meshes and texture memory against the handheld measurement.
- **Names:** `SK_Sleeper` for our skeleton (once swapped in), `SKM_Sleeper_Body_F` / `SKM_Sleeper_Body_M`, `SKM_Sleeper_Hair_<Name>`, `SKM_Sleeper_Outfit_<Name>_F` / `_M` (`SKM_Sleeper_Outfit_CryoBase_F`, `SKM_Sleeper_Outfit_FarmOveralls_F`, …), exported to `Art/Export/Characters/`.

An unreviewed procedural-capsule draft (`Art/Blender/make_sleeper.py`, committed 2026-12-05) was removed on 2026-12-28. The skeletal validation (`validate_skeletal_asset`) and FBX export (`export_skeletal_fbx`) helpers in `Art/Blender/vestige_art/` stay for checking and exporting `.blend` character parts (to be updated to `SKM_Sleeper_*` naming, updated triangle budgets, and without dynamic hair bones when the real character starts).

## 4. Order of work

1. **Design and writing:** the character concept, the final option lists and presets (game designer); the suggested names and the creator's texts (writer).
2. **Base art:** the skeleton, the body, one hairstyle and one outfit, imported and retargeted, replacing the mannequin on the player character with locomotion and tool animations playing cleanly.
3. **Code:** the data asset types, the saved look and its owner, and the mesh component, with the tests in 2.5.
4. **The creator:** the screen, the stage and the new-game hand-off, played with a gamepad alone at 1280x800.
5. **Content:** the rest of the options and the presets, each hairstyle and outfit checked in idle, walk and tool poses.
