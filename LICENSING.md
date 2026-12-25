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

`AdditionRef-Vestige-Unreal-Exception` names the additional permission in [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt). Scripts that never link with Unreal Engine (for example `Art/Blender/*.py`) use plain `GPL-3.0-or-later`. Epic template files keep Epic's copyright line instead. Binary assets can't carry a notice, so the [records](Docs/LicensingRecords.md) say which license applies to them.

## Which license applies where

This is the short version. [Docs/LicensingRecords.md](Docs/LicensingRecords.md) has a row for each group of files, with its copyright holder, its origin and whether it goes into a sold build. Where the two differ, the records decide.

| Part of the repository | License |
|---|---|
| **Our game code:** `Source/`, `EditorScripts/`, and our settings in `Config/` and `Vestige.uproject` | GPL-3.0-or-later with the additional permission |
| **Our scripts and tools that never link with Unreal Engine:** `Tools/`, the scripts in `Art/`, and `.clang-format`, `.gitattributes` and `.gitignore` | GPL-3.0-or-later |
| **Our assets:** the rest of `Art/`, `Content/Vestige/`, `Content/Maps/` and `Images/` | CC BY-NC-SA 4.0; for AI-generated work, as far as anyone holds rights in it (see [images](#ai-generated-images) and [voices](#ai-generated-voices)) |
| **Our documentation:** `Docs/`, the Markdown files, `.github/` and `.claude/` | CC BY-NC-SA 4.0 |
| **Epic Games' template material:** `Content/Characters/`, the source files that start with Epic's copyright line, the template defaults in `Config/` and `Vestige.uproject`, `Content/Vestige/Blueprints/BP_PlayerCharacter.uasset` and `Art/Blender/data/mannequin_rest_pose.json` | Unreal Engine EULA (see [Not covered](#not-covered-epic-games-material)) |
| **Third-party material:** the files the records and [CREDITS.md](CREDITS.md#third-party) name, such as ground textures and sound recordings | The license named there |
| **License texts:** `LICENSE`, `LICENSE-EXCEPTION.txt` and `LICENSE-ASSETS.txt` | Their own terms |

Build output (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`) isn't committed. It carries the licenses of the files it was made from.

## AI-generated images

Some images, such as concept art, posters and social previews, are generated with ChatGPT (OpenAI) from the maintainer's prompts. Their file names end in `-CGPT` before the extension, so the [records](Docs/LicensingRecords.md) cover them by that pattern. Images made with another tool get a suffix naming that tool and their own row there.

Some of these images are used in the game: since 2026-12-16 the HUD's frames, lamps and compass landmarks are cut from images generated with OpenAI's image-generation tool through Codex. @DunderGG allowed AI-made art in the HUD that day ("AI art is fine, that is usually better than the SVG images you often make."). On 2026-12-23 he extended this to all of the game's art ("i think we can remove the rule against AI art in the game"), so an AI-generated image made for the maintainer with a tool this section already covers may be used in the game without asking him again. Each one still needs its source files kept, its row in the records, its entry in `CREDITS.md` and the store disclosure below kept complete. A new tool, or changed terms, still needs his yes. Prompts never ask for imitations of someone else's protected work, such as a named artist's style or another game's characters or logos.

**Store disclosure.** Every store page for a build with these images declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some interface artwork (the HUD's frames, lamps and compass landmarks) was generated with an AI image tool (OpenAI's image generation) and then cut, cleaned and recoloured for the game." @DunderGG approved this wording on 2026-12-17. It stands beside the [voice disclosure](#ai-generated-voices). The wording is checked against each store's current rules before release there, and kept up to date as more AI-made art ships. The first build that ships the title screen's art uses this wording instead, approved by @DunderGG on 2026-12-23: "Some artwork (the title screen, and the HUD's frames, lamps and compass landmarks) was generated with an AI image tool (OpenAI's image generation). Some of it was then cut, cleaned or recoloured for the game."

The HUD concept reference in `Docs/HUDDesign-Concept-2026-12-14.png` was generated with OpenAI's image-generation tool available through Codex; its model ID was not exposed. The prompt used @DunderGG's HUD direction and referenced an existing gameplay screenshot, the Hob concept sheet and the Hearthwell brand visual. It is a design reference only, not production or in-game art. OpenAI's [Europe Terms of Use](https://openai.com/policies/eu-terms-of-use/) state that, between OpenAI and the user and to the extent permitted by law, the user owns Output; checked 2026-12-14. This does not establish that purely generated imagery is copyrightable or exclusive.

OpenAI's terms give the user the rights in the output, including for commercial use. In many countries, though, purely AI-generated images may not be protected by copyright at all. The CC BY-NC-SA 4.0 license applies to them only as far as anyone holds rights in them, and others may be able to reuse them regardless of it.

`Images/*-GMN.jpg` identifies images made with Google Gemini Apps. The current batch was generated with a model reported as “Hydrogen”; the account tier is unknown. Google's Terms of Service say Google won't claim ownership of content generated by some of its services and that users retain whatever intellectual-property rights they have. This does not establish that a purely AI-generated image is copyrightable or exclusive. The CC BY-NC-SA 4.0 license applies only to rights actually held in human-authored contributions. The [Google Terms of Service](https://policies.google.com/terms?hl=en) and [Generative AI Prohibited Use Policy](https://policies.google.com/terms/generative-ai/use-policy?hl=en) were checked on 2026-11-13; they apply to Gemini Apps. Developer/API use has separate terms. The shared row in the records is for images made with the same service and materially the same terms; record a separate row if the source, terms or rights situation differs.

The Gemini images are used for concept art and promotion. They may be used as in-game art on the same conditions as the images above, and the store disclosure must then name Google Gemini too.

## AI-generated voices

Hob's voice lines in the game (`Art/Export/Voices/Hob/` and the sounds imported from them) are generated, not recorded: Qwen3-TTS (Qwen team, Alibaba Cloud; code and models under Apache-2.0) clones Hob's voice reference, which the same tool designed from a written description, and a fixed filter gives it its robot sound ([Docs/VoiceActing.md](Docs/VoiceActing.md), sections 13 and 17). No person's voice was recorded, cloned or described, and every clip says a line already in the game's string table. @DunderGG approved committing and shipping Hob's first six lines on 2026-12-02; more lines or other characters need his yes again.

Morrow's voice (`Art/Audio/Voices/Morrow/`) is made the same way, with no filter, for occasional voice clips on the devlog rather than the game (@DunderGG, 2026-12-02). Not every post has a clip, and a clip carries no AI note of its own (@DunderGG, 2026-12-02). Devlog clips are published under the devlog's CC BY-NC-SA 4.0 on the same terms as below.

Purely AI-made audio may not be protected by copyright, so the CC BY-NC-SA 4.0 license applies to these clips only as far as anyone holds rights in them (see [Still to check](#still-to-check)).

**Store disclosure.** Every store page for a build with these clips declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some character voices are generated with an AI text-to-speech model (Qwen3-TTS) from the game's own script, using voices designed from written descriptions. No real person's voice was recorded or cloned." The wording is checked against each store's current rules before release there, and kept up to date as more lines are voiced.

## Not covered: Epic Games material

The files and folders marked "Unreal Engine EULA" in the [records](Docs/LicensingRecords.md) come from Epic Games' Third Person template. They are used under the [Unreal Engine EULA](https://www.unrealengine.com/eula), not under our licenses. Source files from the template carry the line `Copyright Epic Games, Inc. All Rights Reserved.`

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
- the AI-generated images (the HUD's frames, lamps and compass landmarks ship from 2026-12-16, the title screen's painting, logo, windmill wheel, birds, plants, button faces and lamps from 2026-12-23; see [AI-generated images](#ai-generated-images)) and any AI-generated 3D models; and the meshes the scripts in `Art/Blender/` generate (`Art/Blender/*.blend`, `Art/Export/*.fbx` and the meshes imported from them) and the sounds the scripts in `Art/Audio/` generate (`Art/Export/*.wav` and the sounds imported from them), and the HUD layers the scripts in `Art/HUD/` draw and the title's wind mask `Art/Title/make_title_wind_mask.py` draws, which no generative model made but scripts written by AI agents did: who owns them, whether they are protected by copyright, and what each store requires to be disclosed about AI-generated content;
- AI-generated voices and any other audio made by a generative model (Hob's six voice lines ship from 2026-12-02, and devlog posts may play clips of Morrow's voice from 2026-12-02; see [AI-generated voices](#ai-generated-voices) and [Docs/VoiceActing.md](Docs/VoiceActing.md)): who owns them and whether purely AI-made audio is protected by copyright at all, so whether the assets license can bind it; whether a voice designed from a description could still resemble a real person's voice (the models' training data isn't public) and what personality or publicity rights that touches; and what each store requires to be disclosed about AI voices players hear;
- code, scripts and docs written by AI agents for the maintainer (most of `Source/`, the scripts in `Art/Blender/` and `EditorScripts/`, much of `Docs/`, and content assets that agents' editor scripts (in `EditorScripts/` or outside the repository) made or changed, for example `M_Crop` with its `MI_Crop_*` instances and `MI_Crop_Withered`, `M_Prop` with its `MI_Prop_*` instances, and the crop and item data assets): ownership, copyright, and what stores require to be disclosed;
- whether CC BY 4.0's ban on adding technical restrictions (DRM) affects third-party CC BY assets in store and console builds;
- the maintainer's commercial use of contributed assets under CC BY-NC-SA.

## Questions

The binding terms are [LICENSE](LICENSE) together with [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt) for the code, [LICENSE-ASSETS.txt](LICENSE-ASSETS.txt) for everything else, and the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit) for contributions. The rest of this page is a plain-language summary, not legal advice. If something is unclear, open an issue.
