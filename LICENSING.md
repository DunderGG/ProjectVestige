# Licensing

Project Vestige's code and its assets are under different licenses, and they allow different things:

- **The code is free software** under the GNU GPL, version 3 or later, with an extra permission for linking with Unreal Engine. Anyone can use, change, share and even sell it, as long as they pass on the same GPL rights and the source code.
- **The assets are public but not free for commercial use.** Art, audio, levels, Blueprints, game data and documentation are under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 (CC BY-NC-SA 4.0). Anyone can use and change them for non-commercial purposes. Commercial use of the assets is reserved to the maintainer, David Bennehag, on purpose.
- **The maintainer sells official builds** of the game on online stores, for players who don't want to build it themselves. Their Project Vestige code stays under the GPL, and its source is published for every build.

So the repository as a whole is not "open source" in the strict sense: the code is, the assets are open for non-commercial use only.

| What | License | File |
|---|---|---|
| **Code**: see [Which license applies where](#which-license-applies-where) | GNU General Public License v3.0 or later (`GPL-3.0-or-later`), with the [additional permission](#additional-permission-for-unreal-engine-gplv3-section-7) for Unreal Engine and platform SDKs | [LICENSE](LICENSE) and [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt) |
| **Assets and everything else**: art, models, textures, materials, Blueprints, levels, audio, music, game data and documentation | Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (`CC-BY-NC-SA-4.0`) | [LICENSE-ASSETS.txt](LICENSE-ASSETS.txt) |
| **Epic Games material**: see [Not covered](#not-covered-epic-games-material) | Unreal Engine EULA | https://www.unrealengine.com/eula |

## What this means in practice

**The code**

- You can read, change, share and build it, for any purpose.
- If you distribute a program built from it, including a paid one, you must give its users the same GPL rights and the source code of your version. Nobody can ship a closed-source game made from Project Vestige's code.
- The GPL does not stop anyone from selling copies of the code. It only makes sure the code stays free. What stops a fork from selling the *game* is the asset license below.
- The GPL doesn't stop anyone from writing their own, similar game without copying our code or assets.

**The assets**

- You can use them for mods, fan projects, videos and anything else non-commercial, as long as you credit Project Vestige and share your changes to the assets under the same license.
- You can't sell the assets, or a game or other product that contains them, and you can't use them in any other commercial way. That also applies to forks of Project Vestige: a fork can sell its GPL code, but not with our assets in it.
- Only the maintainer may use the assets commercially. He can do this because he made them, or because contributors gave him permission (see [Contributions](#contributions)).

**Official builds**

- The builds the maintainer sells are Project Vestige's code (under the GPL, with the additional permission) and Project Vestige's assets (which he may sell under the contributors' grant).
- Every official build is made from a tagged commit in this repository, and the store page and in-game credits say where to find it. That tagged source is the Corresponding Source the GPL requires for the build's code. Engine and platform SDK code is not included, as the additional permission allows.
- Buying a build gives you the GPL rights to its code. It doesn't give you commercial rights to the assets.
- Buying a build is not the only legal way to play: anyone can build the game from this repository for their own use.

**Credit**

- Contributors are credited in [CREDITS.md](CREDITS.md) and in the game's credits.

## Additional permission for Unreal Engine (GPLv3 section 7)

Project Vestige is built on Unreal Engine, which is not free software. Without an additional permission, the GPL would not allow anyone, including the maintainer, to distribute a build of the game, because a build links GPL code with the engine.

**This permission is part of the license terms for the code.** It is in [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt), next to the GPL text in [LICENSE](LICENSE), so it travels with every copy of the source. Keep both files when you share the code. The permission reads:

> **Additional permission under GNU GPL version 3 section 7**
>
> If you modify this Program, or any covered work, by linking or combining it with Unreal Engine (or a modified version of it), or with the libraries and SDKs of a game distribution platform or console that are needed to publish the game there (together, the "Non-GPL Components"), containing parts covered by the terms of their own licenses, the licensors of this Program grant you additional permission to convey the resulting work. Corresponding Source for a non-source form of such a combination shall not include the source code for the parts of the Non-GPL Components used, but shall include the source code for the parts of this Program that are used.
>
> This permission applies whichever version of the GNU GPL (version 3 or any later version) you choose to apply to this Program.

This permission covers only the engine and the platform components. Project Vestige's own code stays under the GPL, and its source must be shared. It doesn't settle what each store or console's own terms require; those are checked separately for each platform before release there.

The copyright holders who grant it are the maintainer and every contributor of code, through the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit).

## License notices in files

Each source file we wrote starts with a copyright line and an [SPDX](https://spdx.dev/) license identifier:

```cpp
// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception
```

`AdditionRef-Vestige-Unreal-Exception` names the additional permission in [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt). Scripts that never link with Unreal Engine (for example `Art/Blender/*.py`) use plain `GPL-3.0-or-later`. Epic template files keep Epic's copyright line instead. Binary assets can't carry a notice, so the table below says which license applies to them.

## Which license applies where

This table is the licensing record for every part of the repository. Update it in the same commit that adds a new folder, a new kind of file or any third-party material. Third-party files are also listed, with their source and license, in [CREDITS.md](CREDITS.md#third-party).

| Path | Copyright holder | License | Origin | In sold builds |
|---|---|---|---|---|
| `Farm*.h/.cpp` and `Vestige*.h/.cpp` in the folders under `Source/Vestige/`, except the template files below (our classes and tests, with the SPDX line) | David Bennehag and contributors | GPL-3.0-or-later with the additional permission | Written for Project Vestige | Yes, compiled |
| Everything in `Source/VestigeEditor/` (our editor-only module and its build file, with the SPDX line) | David Bennehag and contributors | GPL-3.0-or-later with the additional permission | Written for Project Vestige; it authors content in the editor. Approved by @DunderGG on 2026-12-09 | No, editor only |
| `Source/Vestige.Target.cs`, `Source/VestigeEditor.Target.cs`, `Source/Vestige/Vestige.Build.cs`, and `Source/Vestige/Core/Vestige.h/.cpp` | Epic Games, plus our changes | Unreal Engine EULA; our changes GPL-3.0-or-later with the additional permission | Third Person template, edited by us (mixed) | Yes, compiled |
| `Vestige.uproject`, `Config/*.ini` | Epic Games and David Bennehag | Our settings GPL-3.0-or-later with the additional permission; template defaults Unreal Engine EULA | Generated by the template, edited by us (mixed) | Yes |
| `Art/Blender/*.py`, `Art/Blender/vestige_art/*.py`, `.clang-format`, `.gitattributes`, `.gitignore` | David Bennehag and contributors | GPL-3.0-or-later | Written for Project Vestige; the scripts in `Art/Blender/` and `Art/Blender/vestige_art/` written by AI coding agents for the maintainer: `make_farm_assets.py`, `make_cleanup_crop.py`, `make_mutated_crops.py`, `make_contamination_cracks.py`, `make_item_icons.py` and `make_night_sky.py`, `make_farm_action_animations.py`, `make_ground_noise.py`, `make_dead_grass.py` and `make_shop_dispenser.py` by Claude Code (by Anthropic), the other scripts and `vestige_art/` by GitHub Copilot in VS Code; a new script's row says which tool wrote it, since commit messages carry no tool names | No |
| `Tools/*.ps1`, `Tools/VerifyVestige/*.ps1` | David Bennehag and contributors | GPL-3.0-or-later | Written for Project Vestige by AI coding agents for the maintainer: GitHub Copilot in VS Code, and Claude Code (by Anthropic) | No |
| `Tools/*.py` | David Bennehag and contributors | GPL-3.0-or-later | Written for Project Vestige by an AI coding agent (Claude Code, by Anthropic) for the maintainer | No |
| `Tools/tests/*.py` | David Bennehag and contributors | GPL-3.0-or-later | Standalone repository tool tests written for Project Vestige | No |
| `Art/Audio/*.py` | David Bennehag and contributors | GPL-3.0-or-later | Written for Project Vestige by AI coding agents for the maintainer (including shop cues, `make_farm_morning_music.py`, `prepare_farm_recordings.py` and `prepare_well_pour.py` by Codex (OpenAI), and `prepare_money_tick.py` and `prepare_voice_lines.py` by Claude Code). Python scripts that synthesize or prepare the game's sounds outside Unreal Engine | No |
| `Art/Icons/CompassLocations/prepare_icons.py`, `Art/Icons/CompassLocations/prompts.md` | David Bennehag and contributors | GPL-3.0-or-later | Written by Codex (OpenAI) for @DunderGG; the script prepares the generated compass icon sources and contact sheets using Blender's Python API, and the Markdown file records source mapping and prompts | No |
| `Art/Audio/Voices/Hob/reference.wav` | David Bennehag and contributors (see [Still to check](#still-to-check): AI-generated audio) | CC BY-NC-SA 4.0 | Generated on the maintainer's PC by Qwen3-TTS-12Hz-1.7B-VoiceDesign (Apache-2.0, revision 5ecdb67) from a written voice description and seed recorded in `profile.json`; no person's voice was recorded or cloned. Hob's locked, unprocessed voice reference, checked by `Tools/voice_profile.py`. Committing it was approved by @DunderGG on 2026-12-02 | No, source only |
| `Art/Audio/Voices/Morrow/reference.wav` | David Bennehag and contributors (see [Still to check](#still-to-check): AI-generated audio) | CC BY-NC-SA 4.0, as far as anyone holds rights in it (see [AI-generated voices](#ai-generated-voices)) | Generated on the maintainer's PC by Qwen3-TTS-12Hz-1.7B-VoiceDesign (Apache-2.0, revision 5ecdb67) from a written voice description and seed recorded in `profile.json`; no person's voice was recorded, cloned or described. Morrow's locked, unprocessed voice reference, for voice clips on the devlog; it reads a line of an already-published devlog piece. Committing it was approved by @DunderGG on 2026-12-02 | No, source only |
| `Art/Audio/Voices/*/profile.json`, `Art/Audio/Voices/*/check.json` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Voice profile data written by `Tools/voice_profile.py` | No |
| `Art/Export/Voices/Hob/*.wav` | David Bennehag and contributors (see [Still to check](#still-to-check): AI-generated audio) | CC BY-NC-SA 4.0, as far as anyone holds rights in them (see [AI-generated voices](#ai-generated-voices)) | Hob's six in-game voice lines, generated on the maintainer's PC by Qwen3-TTS-12Hz-1.7B-Base (Apache-2.0) cloning Hob's locked reference above, processed by `Tools/voice_profile.py`'s robot-v2 effect, then trimmed, resampled to 48 kHz and loudness-matched by `Art/Audio/prepare_voice_lines.py`; no person's voice was recorded or cloned. Their words are lines from `ST_Dialogue`; the line sheet is `Docs/Spoilers/Voice/Hob-Lines.json`. Committing and shipping them was approved by @DunderGG on 2026-12-02 | No, source only |
| `Content/Vestige/Audio/Voices/` | David Bennehag and contributors (see [Still to check](#still-to-check): AI-generated audio) | CC BY-NC-SA 4.0, as far as anyone holds rights in them (see [AI-generated voices](#ai-generated-voices)) | The sound waves imported from `Art/Export/Voices/` and the voice sets (`DA_Voice_Hob`), made by `EditorScripts/SetUpVoices.py` | Yes |
| `EditorScripts/*.py`, `EditorScripts/Tests/*.py` | David Bennehag and contributors | GPL-3.0-or-later with the additional permission | Written for Project Vestige by AI coding agents for the maintainer, including `SetUpFarmMusic.py` and `SetUpGroundPBR.py` by Codex (OpenAI) and other scripts by Claude Code (Anthropic). These scripts and their tests run inside Unreal Editor | No |
| `Content/Vestige/Materials/GroundPBR/T_*.uasset` | Rob Tuytel (Brown Mud), Amal Kumar (Farm Soil), Jenelle van Heerden and Matterfield (Gravel Floor) | CC0 1.0 for embedded source-map pixels; CC BY-NC-SA 4.0 for project import settings and metadata | Unreal texture imports of the source maps in `Art/Export/GroundPBR/`, created by `EditorScripts/SetUpGroundPBR.py` at a maximum texture size of 2048; see [CREDITS.md](CREDITS.md#third-party) for the Poly Haven sources | Yes |
| `Content/Vestige/` (except `BP_PlayerCharacter`, below) | David Bennehag and contributors | CC BY-NC-SA 4.0 | Made for Project Vestige; the meshes in `Content/Vestige/Meshes` and their materials are imported from `Art/Export` (see that row) | Yes |
| `Content/Vestige/Blueprints/BP_PlayerCharacter.uasset` | Epic Games, plus our changes | Unreal Engine EULA; our changes CC BY-NC-SA 4.0 | The Third Person template's `BP_ThirdPersonCharacter`, renamed, reparented to `AVestigePlayerCharacter` and edited by us (mixed) | Yes |
| `Content/Maps/`, `Content/L_Farm.umap` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Made for Project Vestige; places template content listed below | Yes |
| `Content/Characters/` (except the two files below) | Epic Games | Unreal Engine EULA | Third Person template | Yes |
| `Content/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.uasset`, `Content/Characters/Mannequins/Meshes/SK_Mannequin.uasset` | Epic Games, plus our changes | Unreal Engine EULA; our changes CC BY-NC-SA 4.0 | The Third Person template's animation Blueprint and skeleton, edited by `EditorScripts/SetUpFarmerUpperBodySlot.py` to add the `UpperBody` slot (mixed). Approved by @DunderGG on 2026-12-09 | Yes |
| `Art/Audio/Sources/173930__johnsonbrandediting__water-pour.mp3` | JohnsonBrandEditing | CC0 1.0 | The audio stream of "Water Pour", supplied by @DunderGG from [Freesound](https://freesound.org/people/JohnsonBrandEditing/sounds/173930/) | No |
| `Art/Export/S_Water_FillCan.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | "Water Pour" excerpt from 1.48 to 3.68 s, filtered, level-adjusted and faded by `Art/Audio/prepare_well_pour.py` | No, source only |
| `Content/Vestige/Audio/Water/S_Water_FillCan.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | Imported from `Art/Export/S_Water_FillCan.wav` | Yes |
| `Art/Audio/Sources/449955__breviceps__wooden-thud-mono.wav` | Breviceps | CC0 1.0 | "Wooden Thud (Mono)", supplied by @DunderGG from [Freesound](https://freesound.org/people/Breviceps/sounds/449955/) | No |
| `Art/Export/S_Shipping_Deposit.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | "Wooden Thud (Mono)" trimmed, filtered, level-adjusted, resampled and faded by `Art/Audio/prepare_shipping_deposit.py` | No, source only |
| `Content/Vestige/Audio/Shipping/S_Shipping_Deposit.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | Imported from `Art/Export/S_Shipping_Deposit.wav` | Yes |
| `Art/Audio/Sources/751473__borgory__soft-wind-in-the-trees-leaves-rustle.wav` | Borgory | CC0 1.0 | "Soft Wind in the Trees - Leaves rustle", supplied by @DunderGG from [Freesound](https://freesound.org/people/Borgory/sounds/751473/) | No |
| `Art/Audio/Sources/418425__naturenotesuk__robin-singing.wav` | naturenotesuk | CC0 1.0 | "Robin singing", supplied by @DunderGG from [Freesound](https://freesound.org/people/naturenotesuk/sounds/418425/) | No |
| `Art/Export/S_Ambience_Wind_01.wav` through `S_Ambience_Wind_03.wav` and `Art/Export/S_Ambience_Robin_01.wav` through `S_Ambience_Robin_07.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 sources retained | Three wind swells and seven robin phrases prepared from the two Freesound recordings above by `Art/Audio/prepare_daytime_ambience.py` | No, source only |
| `Art/Audio/Sources/688869__elanor1995__tawny-owl.wav` | Elanor1995 | CC0 1.0 | "Tawny owl.wav", supplied by @DunderGG from [Freesound](https://freesound.org/people/Elanor1995/sounds/688869/) | No |
| `Art/Audio/Sources/558214__cinetony__tawny-owl-call.wav` | Cinetony | CC0 1.0 | "Tawny owl call", supplied by @DunderGG from [Freesound](https://freesound.org/people/Cinetony/sounds/558214/) | No |
| `Art/Export/S_Ambience_Owl_01.wav` through `S_Ambience_Owl_05.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 sources retained | Four Elanor1995 calls and one Cinetony call prepared by `Art/Audio/prepare_owl_ambience.py` | No, source only |
| `Content/Vestige/Audio/Ambience/` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 sources retained | Imported wind, robin and owl takes from `Art/Export` | Yes |
| `Art/Export/S_Shop_Purchase.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Procedurally synthesized by `Art/Audio/make_shop_purchase.py` (see the row for it above) | No, source only |
| `Content/Vestige/Audio/Shop/S_Shop_Purchase.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Imported from `Art/Export/S_Shop_Purchase.wav` (see the row for it above) | Yes |
| `Art/Export/S_Shop_InsufficientFunds.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Procedurally synthesized by `Art/Audio/make_shop_insufficient_funds.py` | No, source only |
| `Content/Vestige/Audio/Shop/S_Shop_InsufficientFunds.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Imported from `Art/Export/S_Shop_InsufficientFunds.wav` (see the row for it above) | Yes |
| `Art/Export/S_Feedback_ActionRefused.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Procedurally synthesized by `Art/Audio/make_action_refused.py`, written by Codex (OpenAI) for the maintainer | No, source only |
| `Content/Vestige/Audio/Feedback/S_Feedback_ActionRefused.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Imported from `Art/Export/S_Feedback_ActionRefused.wav` (see the row for it above) | Yes |
| `Art/Export/S_Music_FarmMorning.wav` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Composed and procedurally synthesized by `Art/Audio/make_farm_morning_music.py`, written by Codex (OpenAI) for the maintainer. @DunderGG approved this mix for in-game use on 2026-12-02 | No, source only |
| `Content/Vestige/Audio/Music/S_Music_FarmMorning.uasset`, `Content/Vestige/Audio/Mix/SCL_Music.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | The wave imported from the Farm morning WAV above and its sound class, made by `EditorScripts/SetUpFarmMusic.py` | Yes |
| `Content/Vestige/Audio/Money/MSS_Money_CountTick.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | A MetaSound graph that picks one of the four coin takes below and plays it at a random pitch, built by `EditorScripts/SetUpMoneyLine.py` (see the row for `EditorScripts/*.py` above) | Yes |
| `Art/Audio/Sources/Bell_Arpeggio_24.wav` | cynicmusic | CC0 1.0 | "Bell Arpeggio 24," downloaded from [OpenGameArt](https://opengameart.org/content/bell-arpeggio-24) | No |
| `Art/Audio/Sources/353907__dr19__shovel_dirt.wav` | dr19 | CC0 1.0 | "Shovel_dirt," downloaded from [Freesound](https://freesound.org/people/dr19/sounds/353907/) | No |
| `Art/Audio/Sources/387083__jofae__pull-plant.wav` | Jofae | CC0 1.0 | "Pull Plant," downloaded from [Freesound](https://freesound.org/people/Jofae/sounds/387083/) | No |
| `Art/Audio/Sources/coinsounds011015.wav` | syncopika | CC0 1.0 | "coin sounds," downloaded from [OpenGameArt](https://opengameart.org/content/coin-sounds) | No |
| `Art/Audio/Sources/371712__iamgiorgio__f1_watering.mp3`, `Art/Audio/Sources/371712__iamgiorgio__f1_watering_decoded.wav` | Iamgiorgio | CC0 1.0 | "F1_watering," downloaded from [Freesound](https://freesound.org/people/Iamgiorgio/sounds/371712/); decoded to PCM WAV for editing and import | No |
| `Art/Export/S_Farm_Till_01.wav` through `S_Farm_Till_04.wav`, `Art/Export/S_Farm_Harvest.wav`, `Art/Export/S_Farm_Water_01.wav` through `S_Farm_Water_05.wav`, `Content/Vestige/Audio/Farming/` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 sources retained | Adapted from the corresponding CC0 Freesound recordings listed above. `MSS_Farm_Plant` plays filtered excerpts of the four tilling takes | No, source WAVs only |
| `Art/Export/S_Money_CountTick_01.wav` through `S_Money_CountTick_04.wav`, `Content/Vestige/Audio/Money/S_Money_CountTick_01.uasset` through `_04.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | Four single clinks cut from syncopika's CC0 "coin sounds", high-passed, resampled and level-adjusted by `Art/Audio/prepare_money_tick.py` | No, source WAVs only |
| `Art/Export/S_Morning_Slept.wav`, `Art/Export/S_Morning_StayedUp.wav`, `Content/Vestige/Audio/Morning/` | David Bennehag and contributors | CC BY-NC-SA 4.0, with the CC0 source retained | Adapted from cynicmusic's CC0 "Bell Arpeggio 24": the slept cue is pitch-shifted and equalized; the stayed-up cue is resampled and downmixed | No, WAV source and the CC0 original are kept |
| `Art/Export/GroundPBR/*.jpg`, `Art/Export/GroundPBR/gravel_floor_*_4k.exr` | Rob Tuytel (Brown Mud), Amal Kumar (Farm Soil), Jenelle van Heerden and Matterfield (Gravel Floor) | CC0 1.0 | Original Brown Mud, Farm Soil and Gravel Floor PBR source maps from Poly Haven; links and creator attribution are in [CREDITS.md](CREDITS.md#third-party) | No, source only |
| `Art/Blender/*.blend`, `Art/Export/*.fbx`, `Art/Export/*.png`, `Art/Export/Icons/*.png` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Generated by the scripts in `Art/Blender/` (see the row for them above); the PNG files are textures computed by a script, such as `T_ContaminationCracks.png` and `T_GroundNoise.png` (`make_ground_noise.py`), or renders of the exported meshes and of simple shapes the script models, such as the item icons in `Art/Export/Icons/` (`make_item_icons.py`), not painted or made by an image generator | No, sources only |
| `Art/Blender/data/mannequin_rest_pose.json` | Epic Games | Unreal Engine EULA | The bone names, hierarchy and local transforms of the Third Person template's mannequin skeleton (`SK_Mannequin`, first frame of `MM_Idle`), read out of the engine by `EditorScripts/DumpMannequinRestPose.py` so `make_farm_action_animations.py` can rebuild the armature; it holds no mesh, only the skeleton's numbers, and is source only | No |
| `Art/Export/AS_Farm_Till.fbx`, `AS_Farm_Plant.fbx`, `AS_Farm_Water.fbx`, `AS_Farm_Harvest.fbx`, `Content/Vestige/Animations/FarmActions/` | David Bennehag and contributors (the skeleton is Epic's) | CC BY-NC-SA 4.0 for our animation; the skeleton it plays on is under the Unreal Engine EULA | The till, plant, water and harvest motions, keyed by `Art/Blender/make_farm_action_animations.py` (written by Claude Code) on the template mannequin's armature and exported as animation-only FBXs; imported as `AS_Farm_<Action>` with the montage `AM_Farm_<Action>` (slot `UpperBody`) by `EditorScripts/ImportFarmActionAnimations.py` (written by Claude Code). No third-party animation was used or copied; it is AI-made like the other script-built art (see "Still to check") | Yes (the imported assets); the FBX no, source only |
| `Art/HUD/*.ps1`, `Art/HUD/*.cs` | David Bennehag and contributors | GPL-3.0-or-later | Scripts that cut, clean, recolour and assemble the HUD layers and draw the simple ones, written for Project Vestige by Claude Code (Anthropic) | No |
| `Art/Export/HUD/` and `Content/Vestige/UI/HUD/`: `T_HUD_CardFrame`, `T_HUD_PillFrame`, `T_HUD_HotbarFrame`, `T_HUD_FrameLamp`, `T_HUD_FrameLampBezel`, `T_HUD_FrameLampGlow`, `T_HUD_CompassFadeLeft`, `T_HUD_CompassFadeRight`, `T_HUD_Horizon` | David Bennehag and contributors, only to the extent rights are held in human-authored inputs; no claim to exclusive rights in generated output | CC BY-NC-SA 4.0 only to the extent rights are held; no claim that purely AI-generated images are copyrightable or exclusive | Cut, cleaned, recoloured and assembled by the scripts in `Art/HUD/` from AI-generated images: the frames, lamps and compass end covers from `Art/HUD/Source/*-Codex.png`, the panorama from `Art/Icons/CompassLocations/Source/*.png` on ridges, a hill and hatching drawn by the script. In-game use of AI-made art in the HUD allowed by @DunderGG on 2026-12-16 ("AI art is fine, that is usually better than the SVG images you often make."). See [AI-generated images](#ai-generated-images). | Yes, the imported textures |
| The other `Art/Export/HUD/*.png` and `Content/Vestige/UI/HUD/T_HUD_*.uasset` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Drawn by the scripts in `Art/HUD/`, written by Claude Code (Anthropic), so AI-made like the other script-built art (see [Still to check](#still-to-check)). No pixels are copied from an image; the metal and enamel colours are sampled from `StatusFrame-Codex.png`, and `T_HUD_FarmVignette` is drawn after `Images/ConceptArt/Hob-CGPT.png` (AI-generated). |  Yes, the imported textures |
| `Images/` (except AI-generated files) | David Bennehag | CC BY-NC-SA 4.0 | Made for Project Vestige | No |
| `Images/*-CGPT.png` and other files ending in `-CGPT` | David Bennehag (prompts) | CC BY-NC-SA 4.0, as far as anyone holds rights in them (see [AI-generated images](#ai-generated-images)) | Generated with ChatGPT (OpenAI) from David's prompts | No |
| `Images/ConceptArt/project-vestige-art-reel-claude.webp` and other files ending in `-claude` | David Bennehag (prompts and selection) | CC BY-NC-SA 4.0, as far as anyone holds rights in them (see [AI-generated images](#ai-generated-images)) | The looping concept reel banner shown at the top of `Images/README.md`, made with Claude (Anthropic) from the AI-generated concept sheets in `Images/ConceptArt/`, so it is AI-generated too. The full reel is an MP4 hosted on GitHub (https://github.com/user-attachments/assets/df8a3435-b134-425f-a595-67997d8253e2) and linked from `Images/README.md` | No |
| `Images/*-GMN.jpg` and other files ending in `-GMN` | David Bennehag, only to the extent he holds rights in human-authored inputs or selection; no claim to exclusive rights in generated output | CC BY-NC-SA 4.0 only to the extent rights are held; no claim that purely generated images are copyrightable or exclusive | Generated with Google Gemini Apps from David's prompts. The shared entry applies when the source, terms and rights situation are materially the same; see [AI-generated images](#ai-generated-images). Add a separate row if any of them differs. | No |
| `Art/HUD/Source/*-Codex.png` | David Bennehag (prompt direction and selection), only to the extent he holds rights in human-authored inputs; no claim to exclusive rights in generated output | CC BY-NC-SA 4.0 only to the extent rights are held; no claim that purely AI-generated images are copyrightable or exclusive | Three compass, hotbar and status-card frames generated with OpenAI's image-generation tool through Codex on 2026-12-14; model ID not exposed. The saved HUD concept was used as a style reference; no external assets were incorporated. Sources of the HUD's frames and lamps since 2026-12-16; the images themselves aren't imported into Unreal. See [AI-generated images](#ai-generated-images). | No; the textures cut from them are, see their row |
| `Art/Icons/CompassLocations/Source/*.png`, `Art/Export/Icons/CompassLocations/T_Compass_*.png`, and `Art/Export/Icons/CompassLocations/CompassLocation_ContactSheet*.png` | David Bennehag and contributors, only to the extent rights are held in human-authored inputs; no claim to exclusive rights in generated output | CC BY-NC-SA 4.0 only to the extent rights are held; no claim that purely AI-generated images are copyrightable or exclusive | Eight separate transparent compass-landmark illustrations generated with OpenAI's image-generation tool through Codex on 2026-12-14; model ID not exposed. The sources are assembled into the compass panorama `T_HUD_Horizon` since 2026-12-16; the separate exports aren't imported into Unreal. Source mapping and prompts: `Art/Icons/CompassLocations/prompts.md`. Exports and previews prepared by `prepare_icons.py`; see [AI-generated images](#ai-generated-images). | No; the panorama made from them is, see its row |
| `Docs/HUDDesign-Concept-2026-12-14.png` | David Bennehag (prompt direction and selection), only to the extent he holds rights in human-authored inputs; no claim to exclusive rights in generated output | CC BY-NC-SA 4.0 only to the extent rights are held; no claim that purely AI-generated images are copyrightable or exclusive | Generated with OpenAI's image-generation tool available through Codex; model ID not exposed. Prompt used @DunderGG's HUD direction and referenced an existing gameplay screenshot, the Hob concept sheet and the Hearthwell brand visual. Concept reference only, not production or in-game art; see [AI-generated images](#ai-generated-images). | No |
| `Docs/TitleScreen-Concept-Codex.png` | David Bennehag (prompt direction and selection), only to the extent he holds rights in human-authored inputs. No claim to exclusive rights in generated output. | CC BY-NC-SA 4.0 only to the extent rights are held. No claim that purely AI-generated images are copyrightable or exclusive. | Generated with OpenAI's image-generation tool through Codex (model ID not exposed). The prompt used @DunderGG's direction and `Images/Promotional/Vestige-Social-Preview-CGPT.jpg` to show the farmer and robot overlooking the valley, the title lettering and the menu. Design reference only. See [AI-generated images](#ai-generated-images). | No |
| `Docs/`, the Markdown files in the root, `.github/`, `.claude/` (the AI agents' instructions and the diagram of their workflow) | David Bennehag and contributors | CC BY-NC-SA 4.0 | Written for Project Vestige | No |
| `Art/README.md` | David Bennehag and contributors | CC BY-NC-SA 4.0 | Art pipeline documentation written for Project Vestige | No |
| `LICENSE`, `LICENSE-ASSETS.txt` | Free Software Foundation; Creative Commons | Verbatim license texts, under their own terms | Copied unchanged | Yes, with the build |
| `LICENSE-EXCEPTION.txt` | David Bennehag | Part of the code's license terms | Written for Project Vestige | Yes, with the build |

Build output (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`) isn't committed. It carries the licenses of the files it was made from.

## AI-generated images

Some images, such as concept art, posters and social previews, are generated with ChatGPT (OpenAI) from the maintainer's prompts. Their file names end in `-CGPT` before the extension, so the table above covers them by that pattern. Images made with another tool get a suffix naming that tool and their own row in the table.

Some of these images are used in the game: since 2026-12-16 the HUD's frames, lamps and compass landmarks are cut from images generated with OpenAI's image-generation tool through Codex. @DunderGG allowed AI-made art in the HUD that day ("AI art is fine, that is usually better than the SVG images you often make."). Any other in-game use of an AI-generated image is decided separately. Prompts never ask for imitations of someone else's protected work, such as a named artist's style or another game's characters or logos.

**Store disclosure.** Every store page for a build with these images declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some interface artwork (the HUD's frames, lamps and compass landmarks) was generated with an AI image tool (OpenAI's image generation) and then cut, cleaned and recoloured for the game." @DunderGG approved this wording on 2026-12-17. It stands beside the [voice disclosure](#ai-generated-voices). The wording is checked against each store's current rules before release there, and kept up to date as more AI-made art ships.

The HUD concept reference in `Docs/HUDDesign-Concept-2026-12-14.png` was generated with OpenAI's image-generation tool available through Codex; its model ID was not exposed. The prompt used @DunderGG's HUD direction and referenced an existing gameplay screenshot, the Hob concept sheet and the Hearthwell brand visual. It is a design reference only, not production or in-game art. OpenAI's [Europe Terms of Use](https://openai.com/policies/eu-terms-of-use/) state that, between OpenAI and the user and to the extent permitted by law, the user owns Output; checked 2026-12-14. This does not establish that purely generated imagery is copyrightable or exclusive.

OpenAI's terms give the user the rights in the output, including for commercial use. In many countries, though, purely AI-generated images may not be protected by copyright at all. The CC BY-NC-SA 4.0 license applies to them only as far as anyone holds rights in them, and others may be able to reuse them regardless of it.

`Images/*-GMN.jpg` identifies images made with Google Gemini Apps. The current batch was generated with a model reported as “Hydrogen”; the account tier is unknown. Google's Terms of Service say Google won't claim ownership of content generated by some of its services and that users retain whatever intellectual-property rights they have. This does not establish that a purely AI-generated image is copyrightable or exclusive. The CC BY-NC-SA 4.0 license applies only to rights actually held in human-authored contributions. The [Google Terms of Service](https://policies.google.com/terms?hl=en) and [Generative AI Prohibited Use Policy](https://policies.google.com/terms/generative-ai/use-policy?hl=en) were checked on 2026-11-13; they apply to Gemini Apps. Developer/API use has separate terms. The shared table row is for images made with the same service and materially the same terms; record a separate row if the source, terms or rights situation differs.

The Gemini images are used for concept art and promotion. Whether any of them is used as in-game art is decided separately.

## AI-generated voices

Hob's voice lines in the game (`Art/Export/Voices/Hob/` and the sounds imported from them) are generated, not recorded: Qwen3-TTS (Qwen team, Alibaba Cloud; code and models under Apache-2.0) clones Hob's voice reference, which the same tool designed from a written description, and a fixed filter gives it its robot sound ([Docs/VoiceActing.md](Docs/VoiceActing.md), sections 13 and 17). No person's voice was recorded, cloned or described, and every clip says a line already in the game's string table. @DunderGG approved committing and shipping Hob's first six lines on 2026-12-02; more lines or other characters need his yes again.

Morrow's voice (`Art/Audio/Voices/Morrow/`) is made the same way, with no filter, for occasional voice clips on the devlog rather than the game (@DunderGG, 2026-12-02). Not every post has a clip, and a clip carries no AI note of its own (@DunderGG, 2026-12-02). Devlog clips are published under the devlog's CC BY-NC-SA 4.0 on the same terms as below.

Purely AI-made audio may not be protected by copyright, so the CC BY-NC-SA 4.0 license applies to these clips only as far as anyone holds rights in them (see [Still to check](#still-to-check)).

**Store disclosure.** Every store page for a build with these clips declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some character voices are generated with an AI text-to-speech model (Qwen3-TTS) from the game's own script, using voices designed from written descriptions. No real person's voice was recorded or cloned." The wording is checked against each store's current rules before release there, and kept up to date as more lines are voiced.

## Not covered: Epic Games material

The files and folders marked "Unreal Engine EULA" above come from Epic Games' Third Person template. They are used under the [Unreal Engine EULA](https://www.unrealengine.com/eula), not under our licenses. Source files from the template carry the line `Copyright Epic Games, Inc. All Rights Reserved.`

Changes we make to these files are ours, under the GPL with the additional permission, but the original Epic material stays under Epic's terms. The plan is to replace template code and content with our own over time; see [Docs/Architecture.md](Docs/Architecture.md).

## Contributions

Every contribution comes with two separate grants. The full, binding wording is in the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit):

1. **To everyone:** the contribution is licensed under the license for its part of the repository, GPL-3.0-or-later with the additional permission for code and CC BY-NC-SA 4.0 for everything else.
2. **To the maintainer only:** permission to use the contribution in official Project Vestige builds, including selling them on stores and consoles. The Project Vestige code in those builds stays under the GPL, and its source is published. The maintainer can't use this grant to make a closed-source version.

Contributions are accepted only as pull requests in which the contributor ticks the contributor terms box, so every contribution has a recorded agreement. Ideas and suggestions in issues are welcome, but they aren't contributions of code or assets; if one turns into code or art, it comes in as a pull request.

Third-party material (code or assets someone else made) is accepted only under the licenses listed in [CONTRIBUTING.md](CONTRIBUTING.md#third-party-material), with its source and license recorded.

## Still to check

This setup has not yet been reviewed by a lawyer. Before Project Vestige is sold, released on a console or opened to outside contributions, a lawyer experienced with the GPL and Unreal Engine should check:

- the wording and scope of the additional permission, and how it works with later GPL versions;
- whether it fits the Unreal Engine EULA and each target store and console's SDK terms;
- the contributor terms and the way agreement is recorded;
- the AI-generated images (the HUD's frames, lamps and compass landmarks ship from 2026-12-16; see [AI-generated images](#ai-generated-images)) and any AI-generated 3D models; and the meshes the scripts in `Art/Blender/` generate (`Art/Blender/*.blend`, `Art/Export/*.fbx` and the meshes imported from them) and the sounds the scripts in `Art/Audio/` generate (`Art/Export/*.wav` and the sounds imported from them), and the HUD layers the scripts in `Art/HUD/` draw, which no generative model made but scripts written by AI agents did: who owns them, whether they are protected by copyright, and what each store requires to be disclosed about AI-generated content;
- AI-generated voices and any other audio made by a generative model (Hob's six voice lines ship from 2026-12-02, and devlog posts may play clips of Morrow's voice from 2026-12-02; see [AI-generated voices](#ai-generated-voices) and [Docs/VoiceActing.md](Docs/VoiceActing.md)): who owns them and whether purely AI-made audio is protected by copyright at all, so whether the assets license can bind it; whether a voice designed from a description could still resemble a real person's voice (the models' training data isn't public) and what personality or publicity rights that touches; and what each store requires to be disclosed about AI voices players hear;
- code, scripts and docs written by AI agents for the maintainer (most of `Source/`, the scripts in `Art/Blender/` and `EditorScripts/`, much of `Docs/`, and content assets that agents' editor scripts (in `EditorScripts/` or outside the repository) made or changed, for example `M_Crop` with its `MI_Crop_*` instances and `MI_Crop_Withered`, `M_Prop` with its `MI_Prop_*` instances, and the crop and item data assets): ownership, copyright, and what stores require to be disclosed;
- whether CC BY 4.0's ban on adding technical restrictions (DRM) affects third-party CC BY assets in store and console builds;
- the maintainer's commercial use of contributed assets under CC BY-NC-SA.

## Questions

The binding terms are [LICENSE](LICENSE) together with [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt) for the code, [LICENSE-ASSETS.txt](LICENSE-ASSETS.txt) for everything else, and the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit) for contributions. The rest of this page is a plain-language summary, not legal advice. If something is unclear, open an issue.
