# Project Vestige — Character Creation & Sleeper Design

**Target Location:** `C:\Projects\ProjectVestige\Docs\CharacterCreation.md`  
**Status:** Design & Technical Investigation (Revised)  
**Target Milestone:** Post-Milestone 2 (Vertical Slice Follow-up)  

---

## 1. Scope & Game Design

### 1.1 Narrative & Aesthetic Alignment
* **The Sleeper:** In *Project Vestige*, the protagonist ("the sleeper") is a young adult with no fixed canonical gender, name, or background specifics beyond waking up to tend the farm.
* **Tone & Visual Identity:** Cozy, grounded, and stylized. Customization options should feel warm, practical, and fitting for a rural/agricultural setting rather than high-fantasy or overly modern streetwear.
* **V1 Philosophy ("Cozy & Immediate"):** Players should be able to jump into the game within 60–90 seconds using curated presets or quick tweaks, while still feeling personal ownership over their character.

### 1.2 V1 Feature Scope (Minimum Viable Creator)
All V1 options map 1:1 to `FVestigePlayerAppearance` and `UVestigeContentData` assets so there is zero discrepancy between design tables and C++ structs:

| Category | V1 Options | Data Representation & Notes |
| :--- | :--- | :--- |
| **Name** | Text input (1–16 chars) | Default fallback `"Rowan"`. Trims leading/trailing whitespace; rejects blank/whitespace-only strings. |
| **Body Silhouette** | 3 Base Silhouettes | `Body_Compact`, `Body_Balanced`, `Body_Broad`. Shares single skeleton `SK_Sleeper` so all animations work without retargeting. |
| **Skin Tone** | 10 Curated Swatches | `Skin_01`–`Skin_10` in `DA_Palette_Skin`. Drives `SkinBaseColor` (`PrimaryColor`) and `SkinShadowTint` (`SecondaryColor`). |
| **Hairstyle** | 6–8 Modular Meshes | `Hair_ShortCrop`, `Hair_MessyBob`, `Hair_TiedBun`, `Hair_ShortCurls`, `Hair_ShoulderLength`, `Hair_BraidedCrown`. Hat-safe scalp caps. |
| **Hair Color** | 10 Curated Swatches | `HairColor_*` in `DA_Palette_Hair`. Drives `HairRootColor` (`PrimaryColor`) and `HairTipColor` (`SecondaryColor`). |
| **Eye Style** | 3 Eye Shapes | `EyeStyle_Round`, `EyeStyle_Almond`, `EyeStyle_Soft` in `DA_Palette_EyeStyles` (drives UV atlas offset `(U, V)` on the head eye material). |
| **Eye Color** | 6 Iris Colors | `EyeColor_Hazel`, `EyeColor_Brown`, `EyeColor_Green`, `EyeColor_Blue`, `EyeColor_Amber`, `EyeColor_Grey` in `DA_Palette_Eyes`. |
| **Starting Outfit** | 3–4 Farmer Presets + Tints | `Outfit_FarmOveralls`, `Outfit_WorkTunic`, `Outfit_QuiltedVest` + `OutfitPrimaryColorId` & `OutfitSecondaryColorId` from `DA_Palette_Outfit`. |
| **Presets & Randomize** | 4–6 Full Presets + Randomize | Curated `UVestigeCharacterPresetData` assets + smart randomize (rolls valid IDs from registered palettes/parts). |

### 1.3 Name Validation, Localization & Display Rules
* **Character Rules:** 1 to 16 printable Unicode characters (`FString::TrimStartAndEnd()`). Control characters and newline characters are stripped on input.
* **Empty / Invalid Fallback:** If the player leaves the input empty or whitespace-only, confirming automatically substitutes `"Rowan"` (localized default `LOCTEXT("DefaultSleeperName", "Rowan")`).
* **UI & Dialogue Truncation Safety:** Save slot cards, HUD headers, and NPC dialogue speaker/token substitutions (`{PlayerName}`) must support 16-character wide glyphs (e.g., `"WWWWWWWWWWWWWWWW"`) at 1280×800 without clipping or wrapping awkwardly.

### 1.4 Deferred to V2+ (Out of Scope for V1)
* Separate Tops, Bottoms, Footwear, and Headwear slots (unlockable/craftable wardrobe items in-game).
* Facial hair, freckles, scars, and glasses/accessories.
* Voice pitch / emote grunts (if player vocalizations are added later).
* In-game mirror/wardrobe furniture piece (`BP_Wardrobe`) allowing appearance changes after Day 1.

### 1.5 UX & Handheld PC (1280×800) Design Rules
* **Layout:** Split-screen layout optimized for 16:10 (1280×800) Steam Deck / handheld targets:
  * **Left/Center (55%):** Live 3D turntable stage with the Sleeper standing on a small diorama patch of farm soil, soft directional lighting, and right-stick/mouse-drag rotation + zoom toggle (`Full Body` vs. `Portrait`).
  * **Right (45%):** Clean tabbed panel (`Presets`, `Body & Face`, `Hair`, `Outfit`, `Confirm`) with large, legible swatch grids (minimum 44×44 px touch/cursor targets).
* **Navigation & Input Edge Cases:**
  * Full gamepad parity: `LB`/`RB` switch category tabs, `D-Pad`/`Left Stick` navigate swatches, `Y`/`Triangle` triggers Randomize, `Start`/`Menu` jumps to the `Confirm` tab.
  * **Virtual Keyboard:** Focusing the name `EditableTextBox` via gamepad or Steam Deck automatically invokes `FSlateApplication::Get().ShowVirtualKeyboard(...)` when running on handheld/controller input.
  * **Cancel / Back Confirmation:** Pressing `Back`/`B` prompts *"Discard changes and return to Title Screen?"* if the draft differs from the initial preset, preventing accidental loss of edits.

---

## 2. Technical Architecture (Unreal Engine 5)

### 2.1 Data-Driven Customization Assets (`Content/Vestige/Character/`)
Following Project Vestige's data-driven architecture (`UVestigeContentData` scanned by `UVestigeAssetManager`), all selectable options are defined as Data Assets rather than hardcoded arrays or enums.

```cpp
// Source/Vestige/Character/VestigeCustomizationTypes.h

UENUM(BlueprintType)
enum class EVestigeAppearancePartSlot : uint8
{
    BodyType,
    Hairstyle,
    Outfit
};

UENUM(BlueprintType)
enum class EVestigePaletteType : uint8
{
    SkinTone,
    HairColor,
    EyeColor,
    OutfitCloth
};

USTRUCT(BlueprintType)
struct FVestigeColorSwatch
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FName SwatchId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FText DisplayName;

    // Skin: Base | Hair: Root | Eyes: Outer Iris | Cloth: Fabric Tint
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FLinearColor PrimaryColor = FLinearColor::White;

    // Skin: Subsurface/Shadow | Hair: Tip | Eyes: Inner Ring | Cloth: Seam/Accent
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FLinearColor SecondaryColor = FLinearColor::White;
};

USTRUCT(BlueprintType)
struct FVestigeEyeStyleOption
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FName EyeStyleId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FVector2D AtlasUVOffset = FVector2D::ZeroVector;
};
```

#### Data Asset Definitions
1. **`UVestigeAppearancePartData` (inherits `UVestigeContentData`):**
   * `FPrimaryAssetType`: `AppearancePart`
   * Properties: `PartId` (`FName`), `DisplayName` (`FText`), `Slot` (`EVestigeAppearancePartSlot`), `Icon` (`TSoftObjectPtr<UTexture2D>`), `SkeletalMesh` (`TSoftObjectPtr<USkeletalMesh>`), `bSupportsSecondaryColor` (`bool`).
2. **`UVestigeAppearancePaletteData` (inherits `UVestigeContentData`):**
   * `FPrimaryAssetType`: `AppearancePalette`
   * Properties: `PaletteType` (`EVestigePaletteType`), `Swatches` (`TArray<FVestigeColorSwatch>`).
   * Assets: `DA_Palette_Skin`, `DA_Palette_Hair`, `DA_Palette_Eyes`, `DA_Palette_Outfit`.
3. **`UVestigeEyeStyleSetData` (inherits `UVestigeContentData`):**
   * `FPrimaryAssetType`: `EyeStyleSet`
   * Properties: `EyeStyles` (`TArray<FVestigeEyeStyleOption>`) stored in `DA_EyeStyles_Default`.
4. **`UVestigeCharacterPresetData` (inherits `UVestigeContentData`):**
   * `FPrimaryAssetType`: `CharacterPreset`
   * Bundles a complete `FVestigePlayerAppearance` struct (`PlayerName` ignored when applying a preset over an already-typed name) for quick-select presets.

---

### 2.2 Runtime Appearance Struct & Save Persistence (`Save/`)

#### Appearance Data Struct
```cpp
USTRUCT(BlueprintType)
struct FVestigePlayerAppearance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FString PlayerName = TEXT("Rowan");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName BodyTypeId = TEXT("Body_Balanced");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName HairstyleId = TEXT("Hair_ShortCrop");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName OutfitId = TEXT("Outfit_FarmOveralls");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName SkinToneId = TEXT("Skin_03");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName HairColorId = TEXT("HairColor_Chestnut");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName EyeStyleId = TEXT("EyeStyle_Round");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName EyeColorId = TEXT("EyeColor_Hazel");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName OutfitPrimaryColorId = TEXT("Cloth_Teal");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName OutfitSecondaryColorId = TEXT("Cloth_Cream");
};
```

#### Draft Staging, Save-Slot Ordering & `OpenLevel` Persistence
Because `OpenLevel` destroys the active `AGameMode` and `APawn`, player profile data lives in a `UGameInstanceSubsystem` implementing `IVestigeSaveable`:

* **Subsystem:** `UVestigePlayerProfileSubsystem : public UGameInstanceSubsystem, public IVestigeSaveable`
* **Save Owner Key:** `Base.PlayerProfile` (registered with `UVestigeSaveRegistry`).
* **Serialization:** Uses `FObjectAndNameAsStringProxyArchive` (matching the alternating save slot architecture `Farm` / `Farm2`).
* **Validation on Load:** If a loaded save references a removed/modded `PartId` or `SwatchId` that no longer exists in `UVestigeAssetManager`, `ValidateAndSanitizeAppearance()` falls back to the default ID for that field and logs a warning rather than leaving an invisible mesh.
* **Strict New-Game Lifecycle (No Partial Saves):**
  1. **Title Screen -> New Game:** Selects the target save slot (`Farm` or `Farm2`), initializes a transient `DraftAppearance` inside `UVestigePlayerProfileSubsystem` from the first preset, and pushes `W_CharacterCreator`. **No save file is written yet.**
  2. **Editing in Creator:** UI edits mutate only `DraftAppearance` and refresh `BP_CharacterPreviewActor`. Backing out discards `DraftAppearance` cleanly without touching disk saves.
  3. **Confirm ("Start Farm"):**
     1. Sanitizes `DraftAppearance.PlayerName` and validates all IDs.
     2. Commits `DraftAppearance` to `ActiveAppearance` in `UVestigePlayerProfileSubsystem`.
     3. Initializes Day-1 world state and writes the initial save synchronously to the target slot (`Farm` / `Farm2`).
     4. **Only after save write succeeds**, calls `UGameplayStatics::OpenLevel(this, FName("L_Farm"))`.
  4. **Level Load (`L_Farm`):** `AVestigePlayerCharacter::BeginPlay()` reads `ActiveAppearance` from `UVestigePlayerProfileSubsystem` and passes it to `UVestigeAppearanceComponent::ApplyAppearance()`.

---

### 2.3 Shared `UVestigeAppearanceComponent` & Modular Mesh Setup
To prevent visual drift between the Character Creator preview and the in-world character, both `AVestigePlayerCharacter` and `BP_CharacterPreviewActor` attach **`UVestigeAppearanceComponent`**:

* **Component Responsibilities (`UVestigeAppearanceComponent : public UActorComponent`):**
  * `InitializeMeshReferences(USkeletalMeshComponent* InBodyMesh, USkeletalMeshComponent* InHairMesh, USkeletalMeshComponent* InOutfitMesh)`: Stores component pointers and binds `InHairMesh->SetLeaderPoseComponent(InBodyMesh)` and `InOutfitMesh->SetLeaderPoseComponent(InBodyMesh)`.
  * `ApplyAppearance(const FVestigePlayerAppearance& Appearance)`:
    1. Resolves `UVestigeAppearancePartData` assets via `UVestigeAssetManager` and assigns `USkeletalMesh` assets to `BodyMesh`, `HairMesh`, and `OutfitMesh`.
    2. Creates/caches Dynamic Material Instances (`MID_Skin`, `MID_Hair`, `MID_Eyes`, `MID_Outfit`) and applies palette colors and eye atlas UV offsets.
    3. Broadcasts `OnAppearanceApplied` delegate so UI or gameplay systems can react if needed.
* **Material Parameter Contract:**
  * `M_Sleeper_Skin`: Vector parameters `SkinBaseColor` (`PrimaryColor`) and `SkinShadowTint` (`SecondaryColor`).
  * `M_Sleeper_Hair`: Vector parameters `HairRootColor` (`PrimaryColor`) and `HairTipColor` (`SecondaryColor`).
  * `M_Sleeper_Eyes`: Vector parameters `IrisOuterColor` (`PrimaryColor`), `IrisInnerColor` (`SecondaryColor`), and Scalar parameters `EyeAtlasOffsetU`, `EyeAtlasOffsetV`.
  * `M_Sleeper_Cloth`: RGB mask texture (`R` = Primary fabric, `G` = Secondary trim/straps, `B` = Fixed leather/brass details) driven by Vector parameters `ClothPrimaryColor` and `ClothSecondaryColor`.

---

### 2.4 Common UI Flow (`UI/`)

```text
[Title Screen Widget]
       │
       ├──► "Continue" ──► Load Latest Slot (Farm / Farm2) ──► OpenLevel(L_Farm)
       │
       └──► "New Game" ──► Init DraftAppearance ──► Push W_CharacterCreator (Menu Layer)
                                                           │
                                                           ├──► Live Updates via UVestigeAppearanceComponent
                                                           ├──► "Back" (Confirm Discard if Dirty) ──► Pop Widget
                                                           │
                                                           └──► "Start Farm" ──► Commit ActiveAppearance
                                                                                      │
                                                                                      ▼
                                                                             Write & Verify Day-1 Save
                                                                                      │
                                                                                      ▼
                                                                               OpenLevel(L_Farm)
```

* **Widget Class:** `UVestigeCharacterCreatorWidget : public UCommonActivatableWidget`
* **Input Config:** Uses `DA_InputConfig_Menu` / `IMC_Menu` when pushed onto `UVestigeLayoutWidget`'s Menu Layer.
* **Preview Stage:** A closed studio sub-level or isolated room (`Z = -5000` in `L_MainMenu`) containing `BP_CharacterPreviewActor`, three-point warm cozy lighting, and a dedicated camera actor blended via `APlayerController::SetViewTargetWithBlend` (zero render-target aliasing and full Lumen/shadow fidelity).

---

## 3. Art & Rigging Pipeline in Blender (`Art/Blender/vestige_art/`)

### 3.1 Master Rig & Proportions (`SK_Sleeper`)
To prevent animation divergence and keep the `Art/Blender/vestige_art/` pipeline deterministic:

* **Target Proportions:** Stylized ~5.5 to 6 heads tall (slightly larger head and hands than realistic proportions so farming tools and facial expressions read clearly at third-person camera distance and on 1280×800 screens).
* **Single Master Armature (`SK_Sleeper`):**
  * Uses UE5-compatible core bone names (`root`, `pelvis`, `spine_01`–`spine_03`, `neck_01`, `head`, `clavicle_l/r`, `upperarm_l/r`, `lowerarm_l/r`, `hand_l/r`, `thigh_l/r`, `calf_l/r`, `foot_l/r`, `ball_l/r`) plus tool grip sockets (`hand_r_tool`, `hand_l_tool`).
  * All body silhouettes (`Body_Compact`, `Body_Balanced`, `Body_Broad`) are skinned to the **exact same bone hierarchy and rest-pose joint positions**. Silhouette differences are sculpted in mesh volume only so `ABP_Sleeper` and farming tool montages work across every body type without retargeting offsets.
  * **Secondary Hair Bones:** Include `hair_back_01`, `hair_back_02`, and `hair_front_01` parented to `head`, driven in `ABP_Sleeper` by a lightweight `AnimDynamics` node for subtle movement bounce.

### 3.2 Modular Mesh Cutting & Seam Rules
To eliminate gaps, clipping, or Z-fighting between interchangeable parts:
* **Head & Neck Seam:** Fixed collar ring at the base of the neck (`Z = 132.0 cm` in UE scale, 16-vertex loop). Every outfit's collar sits cleanly over or meets this exact loop.
* **Body Under-Mesh:** Base body meshes only include visible skin regions (head, neck, forearms/hands, and calves/ankles if exposed) or use a shared hidden-face mask so torso/leg geometry never pokes through outfits during extreme tool-swing poses.
* **Scalp Cap:** Every hairstyle includes a fitted inner scalp cap offset `2.0 mm` outside the skull surface to prevent skin poking through hair parts.
* **Weight Transfer:** Transfer skin weights from the master `SK_Sleeper` reference body using *Data Transfer (Nearest Face Interpolated)*, followed by *Normalize All* and clamping to at most 4 bone influences per vertex.

### 3.3 `vestige_art` Python Automation & UE5 Import Settings
Extend `Art/Blender/vestige_art/` with `Art/Blender/make_sleeper.py` and validation rules in `vestige_art/validate.py`:

1. **Blender FBX Export Settings (enforced by `vestige_art/export.py`):**
   * Scene Unit Scale: `0.01` with `Apply Scalings = FBX Units Scale` (exports clean `1.0` cm scale in UE5).
   * Forward Axis: `-Y` (or `+X` matching existing `FarmAssets.blend` convention), Up Axis: `+Z`.
   * Armature object named `Armature` with `Add Leaf Bones = False` and `Only Deform Bones = True`.
2. **Automated Export Naming Convention (`Art/Export/Characters/`):**
   * `SK_Sleeper.fbx` (Master Skeleton + Reference Mesh)
   * `SKM_Sleeper_Body_<Variant>.fbx` (e.g., `SKM_Sleeper_Body_Balanced.fbx`)
   * `SKM_Sleeper_Hair_<Variant>.fbx` (e.g., `SKM_Sleeper_Hair_ShortCrop.fbx`)
   * `SKM_Sleeper_Outfit_<Variant>.fbx` (e.g., `SKM_Sleeper_Outfit_FarmOveralls.fbx`)
3. **Validation Checks (`check_vestige_art.py`):**
   * Verify armature name is `Armature` and object transforms are applied (`scale == (1, 1, 1)`).
   * Verify every vertex has at most 4 bone weights and total weight sums to `1.0`.
   * Verify material slot names match UE material slots (`M_Sleeper_Skin`, `M_Sleeper_Hair`, `M_Sleeper_Eyes`, `M_Sleeper_Cloth`).
   * Verify triangle budgets:
     * Base Body + Head: at most 8,000 tris
     * Hairstyle: at most 3,000 tris
     * Outfit: at most 6,000 tris

---

## 4. Implementation Phases & Acceptance Criteria

1. **Phase 1 — Blender Master Rig & Base Mesh:**
   * **Deliverables:** `SK_Sleeper`, `SKM_Sleeper_Body_Balanced`, `SKM_Sleeper_Outfit_FarmOveralls`, and `SKM_Sleeper_Hair_ShortCrop` exported via `make_sleeper.py` and passing `check_vestige_art.py`.
   * **Done Criteria:** Imported into UE5 with zero skeleton warnings, replacing `SKM_Manny_Simple` on `BP_PlayerCharacter` while existing locomotion and farming tool montages play without wrist/neck detachment.
2. **Phase 2 — Core C++ Data & Component Layer:**
   * **Deliverables:** `FVestigePlayerAppearance`, `UVestigeAppearancePartData`, `UVestigeAppearancePaletteData`, `UVestigeEyeStyleSetData`, `UVestigePlayerProfileSubsystem` (`IVestigeSaveable`), and `UVestigeAppearanceComponent`.
   * **Done Criteria:** Automated test verifies `Base.PlayerProfile` round-trips through `FObjectAndNameAsStringProxyArchive` across `Farm` / `Farm2` save slots, falls back safely on missing IDs, and applies identical meshes/MIDs on both preview and player actors.
3. **Phase 3 — Character Creator UI & Level Flow:**
   * **Deliverables:** Preview studio stage, `UVestigeCharacterCreatorWidget` (`UCommonActivatableWidget`), and Main Menu **New Game** routing.
   * **Done Criteria:** Full gamepad-only flow at 1280×800 creates a named character, writes a verified Day-1 save only on confirmation, opens `L_Farm` with the chosen appearance intact, and discards uncommitted edits cleanly on cancel.
4. **Phase 4 — V1 Content Expansion:**
   * **Deliverables:** Remaining 2 body silhouettes (`Compact`, `Broad`), 5–7 additional hairstyles, 2–3 additional outfits, full palettes, and 4–6 presets.
   * **Done Criteria:** Every combination of body silhouette, hairstyle, and outfit passes a visual seam/clipping check in the creator turntable across idle, walk, and tool-use preview animations.