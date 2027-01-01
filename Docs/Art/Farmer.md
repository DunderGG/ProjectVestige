# Farmer

## ART-011 · The player character

The farmer is the game's player character. This page says what she is, how she got here and what is still open. The [roadmap](../Roadmap.md#the-farmer) owns the remaining work. How she was made is in [HumanCharacterDesign.md](../Design/HumanCharacterDesign.md) and, step by step, in [HumanCharacterSteps.md](../Design/HumanCharacterSteps.md). How she is put together in Unreal is in [Systems/13-Animation.md](../Systems/13-Animation.md). The plan for outfits, hairstyles and a second build is in [CharacterCreationDesign.md](../Design/CharacterCreationDesign.md).

### Current status

- **Approved for now** by @DunderGG on 2026-12-31, after he played her: "I think the character is alright for now. In the future we need to work on performance, visual refinement, physics and animation."
- **In the game:** `BP_PlayerCharacter` wears her body, her standing pose and her hair, from `Content/Vestige/Characters/Farmer/`.
- **Masculine build:** its sheet is approved. The model isn't started.

### What she is made of

| Part | Where it comes from | Files in `Art/Export/Farmer/` |
|---|---|---|
| Head | Google's GNM head model, fitted to her sheet. The head is kept as `Art/Blender/data/farmer_head.fbx`, and the numbers of her fit as `farmer_head_fit.npz` beside it | `SK_Farmer.fbx` |
| Body | Two Microsoft Rocketbox avatars, joined and reshaped to her sheet. Her skin below the neck comes from their textures, retoned | `SK_Farmer.fbx`, `T_Farmer_Body_*.png` |
| Face | Painted from [her sheet](../../Images/ConceptArt/Characters/SleeperF-Codex.png) | `T_Farmer_Head_BaseColor.png` |
| Clothes | Our own: ribbed tank top, shorts and shoes, cut from her body's shape | `SK_Farmer.fbx`, `T_Farmer_Top_*.png`, `T_Farmer_Body_*.png` (the shorts and shoes in it) |
| Hair | Our own strands, with 19 guide strands that make the ponytail swing | `Groom_Farmer_Hair.abc` |
| Standing pose | Our own, on the template mannequin's bones | `AS_Farmer_Idle.fbx` |

Licences and origins are in [LicensingRecords.md](../LicensingRecords.md). `Art/Blender/make_farmer.py` builds these files in about two minutes. `EditorScripts/ImportFarmer.py` imports these files, and `EditorScripts/SetUpFarmer.py` puts her on the player Blueprint.

### How she measures up (2026-12-31)

| What | Now | Aim |
|---|---|---|
| Height | 1.74 m | 1.72 to 1.75 m |
| Triangles without hair | 85,531 | 25,000 to 40,000 with hair |
| Hair | about 53,400 strands, 18,620 of them in the ponytail | A cheap version beside it for low settings |
| Bones for each point | up to 8 | at most 4 |
| Cost against the mannequin, on the laptop at 1920x1080 | About 3.5 ms a frame more on High, explained by the hair (2027-01-01); 3.3 ms on Low (2026-12-31) | Not set |

**Known faults,** all on the [roadmap](../Roadmap.md#the-farmer): the ponytail is a little stiff, goes frizzy when she straightens up from sowing and lifts when she lands; its shadow is grainy; there are dark slits on her crown; her skin is redder and darker than on the sheet; no simpler versions for distance; no blink, no expressions, and her mouth doesn't open. In close-ups the wall behind her shows through a slit between her lips, there are dark smudges on her jaw and pale specks at her hairline while she moves, her right hand stays open around a tool, and at Low she is nearly black in shade.

**Seen in the game** on High, and in part on Low and Cinematic: noon, dusk, night, lamp light and indoors, walking, running, jumping, every tool, sowing, sleeping and talking to Hob. She also has her hair, and it swings, in a packaged build.

### Settled decisions (@DunderGG, 2026-12-28, where not dated otherwise)

- **Look:** grounded, semi-realistic natural adult proportions, never cartoony, chibi or oversized-head. Surfaces stay painterly and a step simpler than the concept art, so she fits beside Hob (1.5 m) and through the farmhouse doorway (2.20 m).
- **Two builds,** with dialogue strictly gender-neutral ("you", `{PlayerName}`, "they"):
  - *Feminine, first:* about 7.2 to 7.5 heads and 1.72 to 1.75 m tall, athletic hourglass build, warm and striking face.
  - *Masculine, second:* about 7.5 heads and 1.80 to 1.84 m tall, broad shoulders and chest, angular jaw and strong brow.
- **Skeleton:** both builds use `SK_Mannequin`, so the walk and the tool swings work without conversion. Before release it is replaced by our own `SK_Sleeper` with the same bone names and positions.
- **First clothes:** pre-war cryo-sleepwear, as on the sheets. Farm workwear comes next, over the same bodies.
- **Outfits hide what they cover:** the plan is a whole body under the clothes, in five sections (`HeadNeck`, `Torso`, `Arms`, `Hands`, `LegsFeet`), each hidden with `USkeletalMeshComponent::ShowMaterialSection` when an outfit covers it. Today's body doesn't have this yet: her skin is pulled in or cut away under the clothes.
- **Targets that still hold:** at most 4 bones for each point, and 25,000 to 40,000 triangles with hair. She is over both, and the roadmap has the items.
- **Looks before frame time** for the farmer (2026-12-30).
- **Pictures made in Google Antigravity** get the `-AGY` suffix and their own row in the records, and serve as references only until its terms are checked.

### Routes that were tried

| Route | Result |
|---|---|
| MPFB (MakeHuman) base in Blender, 2026-12-28 | Rejected by @DunderGG: too cheap and dated beside her sheet |
| Unreal MetaHuman, 2026-12-28 | Not used: she never looked like the sheet, and by our reading of Epic's licence a MetaHuman can't go into the public repository on Unreal 5.8. The files were only on the laptop and were deleted on 2027-01-01, as @DunderGG decided |
| GNM head on a Rocketbox body, 2026-12-30 and 31 | **Used.** Approved for now |

The checks written for skeletal meshes on the first route (`Art/Blender/vestige_art/validate.py`, tested by `check_vestige_art.py`) are kept for later bodies and outfits. She doesn't go through them.

### What the sheets show

Produce two dedicated high-resolution protagonist character sheets — **Feminine (`SleeperF`)** and **Masculine (`SleeperM`)** — in the same clear layout family as our NPC sheets ([Alice-GMN.jpg](../../Images/ConceptArt/Alice-GMN.jpg), [NomadM-CGPT.png](../../Images/ConceptArt/NomadM-CGPT.png)), so modelling works directly from dedicated protagonist references without mixing in NPC outfits:

- **High-resolution neutral-lit turnaround:** aligned front, side, and back views (plus a three-quarter hero view) wearing canonical default `CryoBase` sleepwear, filling ~80% of the vertical frame so face, hair, anatomy, and garment seams read cleanly without blur.
- **Close-up face & expressions:** large portrait inset and 3–4 natural expressions (neutral, warm, thoughtful, determined) so the Step 2 1-head shader gate has crisp facial targets.
- **Scale & readability check:** a matched close-range panel beside Hob (`1.500 m`) verifying height (`~1.72–1.75 m` F, `~1.80–1.84 m` M) and painterly cohesion, plus a separate doorway (`2.20 m × 1.50 m`) / 4 m play-camera check once designs are approved.
- **Modular callouts:** label covered body sections (`HeadNeck`, `Torso`, `Arms`, `Hands`, `LegsFeet`), `M_Sleeper_Cloth`'s R/G/B tint regions, rigid accessories, and hands around existing tool grips. The modeller verifies actual measurements against `SK_Mannequin` before building.

### Revision history & status

- **2026-12-28 · r1 & r2 (superseded):** Produced three stylized workwear studies (`overalls`, `coveralls`, `choresuit`) in `Saved/AgentWork/farmer-character/` before the art direction was corrected from stylized/chunky (~5.5–6.5 heads) to grounded semi-realistic (~7–7.5 heads) and before cryo-sleepwear was selected as the first outfit. Kept in scratch as reference for future farm workwear silhouettes and Hob-plane pixel calibration (`ref-door-hob-noon.png`).
- **2026-12-28 · r3a (superseded interim style check; `CHANGES NEEDED`):** Generated one grounded semi-realistic cryo-sleepwear study beside Hob in the wide farmhouse capture (`Saved/AgentWork/farmer-character/art011-r3a-classic-cryo-AGY.jpg`, 1344×756, scratch-only `-AGY`). Confirmed grounded ~7.3-head cohesion beside Hob, but wide-frame crop was too blurry (~167 px) for character design review and ~25–30 cm oversized (`CHANGES NEEDED` by `ef34f228-3276-4825-bc69-9dd91987ef9b`). Pivoted to dedicated high-resolution protagonist character sheets (`SleeperF` and `SleeperM`).
- **2026-12-28 · ART-011 SleeperF r6 · portrait cleanup.** At the request of @DunderGG, Codex used OpenAI image generation and masked compositing to remove etched skin marks from the six portraits. The r5 facial landmarks and modelling guidance still apply. Independent art review approved r6. A pixel comparison verified that everything outside the facial masks is unchanged.
- **2026-12-28 · ART-011 SleeperF r5 · facial reference.** As requested by @DunderGG, Codex incorporated the approved three-view head study into [the sheet](../../Images/ConceptArt/Characters/SleeperF-Codex.png) and revised the visible standing faces with OpenAI image generation. Use the neutral front, three-quarter and profile portraits for the jaw, chin and mouth. Check lip projection on the 3D head. The standing views retain the r4 body and outfit. Independent art review approved the 1808×1017 composite as a concept reference.
- **2026-12-28 · `SleeperF` r4 (`APPROVED` by `@DunderGG`, promoted to `Images/ConceptArt/Characters/SleeperF-Codex.png`):** Dedicated 1672×941 lossless PNG protagonist character sheet generated via OpenAI Codex (`-Codex` provenance), iteratively refined to clearly distinguish facial structure, muted slate-blue-grey irises, golden-blonde high ponytail (echoing `TitleScreen-Concept-Codex.png`), and bold athletic hourglass silhouette from `Alice-GMN.jpg`. Measured pixel-exact ground alignment across Front/Side/Back (`botY=769`), `1.147` height ratio beside Hob (`~1.72 m` vs `1.500 m` Hob), and safe non-azure eye tones (`#565B62`–`#6E859A`). Independent art review (`research` acting as `vestige-art-reviewer`, `3f2fd972-8263-489f-996a-5fcc78dcbd25`) verdict: **`APPROVED WITH NITS`**, accepted by `@DunderGG` on 2026-12-28 with these Step 2 Blender carry-forwards:
  - **Silhouette fidelity:** Keep `SleeperF-Codex.png`'s silhouette faithful in Blender without preemptive Side-view reduction; prevent arm-swing pinching via clean `spine_03`/`04`/`05` weighting (zero `clavicle`/`upperarm` bleed) and verify clearance directly against `AS_Farm_Till`, `AS_Farm_Water`, and future `FarmOveralls_F` bib poses before making any adjustment.
  - Standardize a clean upper-back tank neckline (for short-hair compatibility) and consistent oatmeal shorts side-piping across all views; verify tool grip directly on the 3D hand with `SM_Hoe`.
  - For v1 static hair (no dynamic hair bones), include a tight scalp cap and either trim the ponytail to upper-scapula length or softly weight-blend lower cards into `neck_01`/`spine_05` (≤4 influences/vertex). Keep v1 `M_Sleeper_Skin` unfreckled so all 8 skin swatches tint cleanly (freckles deferred per `CharacterCreationDesign.md` §1.2).
  - Keep the hidden `Torso` section strictly inside neckline/armhole/shorts-hem edges; map `M_Sleeper_Cloth` (`R` slate rib, `G` oatmeal trim, `B` espresso shoes + pale soles); simplify shading slightly toward painterly PBR beside Hob and verify mid-slate readability at midnight in UE5.
  - Recorded in [Docs/LicensingRecords.md](../LicensingRecords.md) (`-Codex`); her face is painted from it.
- **2026-12-28 · ART-011 SleeperM r4 · portrait cleanup.** As requested by @DunderGG, Codex used OpenAI image generation and masked compositing to remove etched skin marks from the four portraits. Independent art review approved r4. A pixel comparison verified that everything outside the facial masks matches r3.
- **2026-12-28 · `SleeperM` r3 (`APPROVED` by `@DunderGG`, promoted to `Images/ConceptArt/Characters/SleeperM-Codex.png`):** Dedicated 1672×941 lossless `24bppRgb` PNG counterpart sheet generated via OpenAI Codex (`-Codex` provenance) using `SleeperF-Codex.png` and `Hob-CGPT.png` as the only references (zero NPC face/beard bleed); r3 scaled the full-body heads +7% for balanced proportions (~7.8 heads incl. hair). Measured pixel-exact Front/Side/Back alignment (`y=45..754`, `709 px`), `1.199` Hob scale ratio (~1.80 m vs `1.500 m` Hob; model to exact numeric `1.82 m` in Blender), muted grey-hazel irises (non-azure), exposed U-back neckline, consistent shorts side-piping across all views, and unfreckled skin. Independent art review (`research` acting as `vestige-art-reviewer`, `a00e9041-56bd-43ce-9d4b-2496df95a829`) verdict: **`APPROVED WITH NITS`** (unused opaque alpha stripped to `24bppRgb` on promotion), accepted by `@DunderGG` on 2026-12-28 and recorded in [Docs/LicensingRecords.md](../LicensingRecords.md).
