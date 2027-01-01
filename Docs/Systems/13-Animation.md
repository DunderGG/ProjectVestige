# 13. Animation

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first.

**Status:** the farmer's own body, hair and standing pose on the template mannequin's skeleton and moves (2026-12-31, [below](#the-farmers-body-and-hair)), with the held tool attached to `hand_r`. The farm action montages are built (2026-12-09, [section 15](15-EffectsAndFeedback.md), the farm action feedback). The till swing holds the real hoe in both hands (2026-12-27).

**References:** Epic's "Animation Blueprints", "Linked Animation Layers", "Property Access" and "Animation Optimization" pages; Lyra's animation Blueprint, which uses linked animation layers per held item and thread-safe update functions, and whose per-body variants (`ABP_PistolAnimLayers_Feminine`) are child animation Blueprints that only replace animations. For hair: Epic's "Hair Rendering and Simulation" pages and the engine's `Plugins/Runtime/HairStrands` source. Lyra has no strand hair.

**Rules:**

- **No game logic in animation Blueprints.** They read state (speed, the tool in hand, exhausted or not) and play animation.
- **Thread-safe animation updates.** Read gameplay state through property access in `BlueprintThreadSafeUpdateAnimation` so the update can run off the game thread; avoid the event graph's per-frame logic.
- **Linked animation layers per tool type**, as Lyra does per weapon, so a new tool animation set doesn't touch the main graph.
- Gameplay timing that matters (when a hoe hits the ground) comes from the game, not from an animation notify, so rules still work without animation and in tests. Notifies trigger cosmetics only (sounds, dust).
- **Tool use montages play in the `UpperBody` slot** (*Layered blend per bone* from `spine_01`), so the legs keep walking while a key is held along a row. So a swing bends only from the spine up; hips and knees would need a second slot that plays only while he stands still. The tool's ability plays its tool's `UseMontage` with `UAbilityTask_PlayMontageAndWait`, as Lyra's abilities do, at a rate that fits it to the use's time; the use's time and its impact are the tool's data (`UseSeconds`, `ImpactSeconds`), never the montage's length or a notify, so a missing or replaced montage changes no rule.
- Robots far away use animation update rate optimization; crowds use the Animation Budget Allocator plugin if needed.

**Pitfalls:**

- Casting to the character every frame in the animation Blueprint; cache it in `NativeInitializeAnimation`.

## The farmer's body and hair

How she was made, and every hair setting with its reason, is in [HumanCharacterDesign.md](../Design/HumanCharacterDesign.md#5-the-hair). This part says how she sits in the game.

**Where things are**

| What | Where |
|---|---|
| Body, materials, textures, standing pose, animation Blueprint, hair and its binding | `Content/Vestige/Characters/Farmer/`: `SK_Farmer`, `M_Farmer_*`, `T_Farmer_*_D` (colour) and `_N` (normal map; both get [the usual suffixes](../CodingGuidelines.md#142-content-and-asset-naming) at the next run of the import), `AS_Farmer_Idle`, `ABP_Farmer`, `Groom_Farmer_Hair`, `Groom_Farmer_Hair_Binding` |
| The files they are imported from, with both licence texts | `Art/Export/Farmer/` |
| The import, then the player Blueprint | `EditorScripts/ImportFarmer.py`, then `EditorScripts/SetUpFarmer.py` |

She has one folder of her own, unlike the props, because her parts only fit each other and share one licence record. The roughness is in the alpha of each `_D` texture except the eyes'.

**Rules:**

- **The body is content.** `BP_PlayerCharacter` names the mesh, the animation Blueprint, the scale (0.96, which makes her 1.74 m tall) and the hair. No C++ names any of them. The capsule and the camera don't follow the scale; the held tool does, because it hangs on the hand.
- **One skeleton.** The body uses the template's `SK_Mannequin`, so the template's moves and our tool montages play on it unchanged. `SK_Farmer` has `PA_Mannequin` as its physics asset, so its bounds and hits stay those of the template's body.
- **`ABP_Farmer` is a child of `ABP_Unarmed`** and replaces one animation in it, `MM_Idle`, with `AS_Farmer_Idle`. It has no graph of its own. A change to the moves or the slots is made in `ABP_Unarmed` and reaches her; an animation of her own is one more replacement in `ABP_Farmer`.
- **The hair is a `Groom` component named `Hair`** under the character's mesh in `BP_PlayerCharacter`, with the groom, its binding and `PA_Mannequin` for collisions. Only the ponytail is simulated, relative to the bone `head`.
- **The hair component ticks every frame, and it has to**: it moves the strands with the skin. Hiding the character stops the simulation, and showing it starts it again from rest. It also starts again when she is moved more than 50 cm in one frame, and on a new map, which makes a new character.
- **She is never bald.** No quality level, device profile or config line may set `r.HairStrands.Enable`, `.Strands`, `.Binding` or `.Simulation` to 0 while the hair has no strips for low settings.
- **Hair takes the sky light evenly.** `r.HairStrands.SkyLighting.IntegrationType=1` stands under `[SystemSettings]` in `DefaultEngine.ini`. The quality levels set that variable too, and that section outranks them, so one line holds at every level.
- **The HairStrands plugin is listed in `Vestige.uproject`.** The importer for hair files (`AlembicHairImporter`) isn't: the import command switches it on with `-EnablePlugins`.
- **Nothing under `Content/Vestige/` or `Content/Maps/` refers to `/Game/MetaHumans`,** which Git ignores: a public clone would miss it.

**Pitfalls:**

- **The binding belongs to one body and one groom.** It rebuilds itself when either is imported again *in place*. It also stores the number of the head's material slot, which doesn't follow: after a new body, check it.
- **Nothing of hers is deleted to be made again** while Unreal runs. `BP_PlayerCharacter` holds the binding, so Unreal keeps the old one and quietly makes `..._Binding1`. `ImportFarmer.py` updates every asset in place.
- **Import a changed hair file with the script, not with *Reimport*.** The script's import resets the groom, which switches the simulation off, and sets it up again. *Reimport* keeps the simulation on while the guides are missing.
- **Both hair groups can read `GroupID` 0** after an import. Find the ponytail by the name `Group_1` or by its 18,620 strands.
- **Switching the simulation on before the guides are built stops the editor** with an assertion, and so does duplicating a groom without simulation data. Import again instead of copying.
- **A child of `BP_PlayerCharacter` inherits `Hair`.** Change that component in the child; a second groom gives two heads of hair.
- **In an editor viewport her hair is drawn about 10 cm too high.** Judge its place in the running game.
- **`BP_PlayerCharacter` is changed in place.** Deleted and made again, it loses its values and every reference to it.
- **The packaged game's log warns that `/HairStrands/Emitters/StableRodsSystem` is missing.** That is harmless: the hair component looks for both of the engine's solvers, and hers is the other one, `StableSpringsSystem`, which the cook adds by itself. Her ponytail swings in the package (checked 2026-12-31 against a run with `r.HairStrands.Simulation 0`).
- **The tests run without a renderer,** so they can't see the hair. Look at it in a running game, and in the packaged one: there, body and hair appear only once their shaders are ready.
