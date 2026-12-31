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
- If you distribute a program built from it, including a paid one, you must give its users the same GPL rights and the source code of your version. That is meant to keep anyone from shipping a closed-source game made from our code. How far it holds for the parts AI agents wrote is an [open question](#what-we-checked-and-what-we-dont-know).
- Sharing the source is one thing, sharing a build made with Unreal Engine 5.8 another: that engine version's license names the GPL as incompatible. Until the project has moved to 5.9, we don't pass builds on, and we advise you not to either ([what we checked](#what-we-checked-and-what-we-dont-know)).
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
| **Epic Games' template material:** `Content/Characters/`, the source files that start with Epic's copyright line, the template defaults in `Config/` and `Vestige.uproject`, `Content/Vestige/Blueprints/BP_PlayerCharacter.uasset`, `Content/Vestige/Characters/Farmer/ABP_Farmer.uasset` and `Art/Blender/data/mannequin_rest_pose.json` | Unreal Engine EULA (see [Not covered](#not-covered-epic-games-material)) |
| **Third-party material:** the files the records and [CREDITS.md](CREDITS.md#third-party) name, such as ground textures, sound recordings, and the body and head the farmer is made from | The license named there |
| **License texts:** `LICENSE`, `LICENSE-EXCEPTION.txt` and `LICENSE-ASSETS.txt` | Their own terms |

Build output (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`) isn't committed. It carries the licenses of the files it was made from.

## AI-generated images

Some images are made with an AI image tool from the maintainer's prompts: concept art, posters and social previews, since 2026-12-16 part of the game's interface (the title screen, and the HUD's frames, lamps and compass landmarks), and since 2026-12-31 the player character's face, whose skin is painted from her AI-generated character sheet. The [records](Docs/LicensingRecords.md) say which tool made each one. The file name usually says it too, just before the extension: `-CGPT` for ChatGPT, `-Codex` for OpenAI's image generation through Codex, `-GMN` for Google Gemini Apps, `-AGY` for Google Antigravity's built-in image generator (Nano Banana; concept and modelling references only — not pre-approved for shipped in-game art without checking its terms first) and `-claude` for Claude. Images made with another tool get a suffix naming that tool and their own row.

**Using them in the game.** An image made for the maintainer with OpenAI's tools or Google Gemini Apps may be used for any of the game's art without asking him again (@DunderGG, 2026-12-23, [GameDesign.md, section 14](Docs/GameDesign.md#14-decision-log)). Each one needs its source files kept, its row in the records and a store disclosure that covers it. A new tool, or changed terms, still needs his yes. Prompts never ask for imitations of someone else's protected work, such as a named artist's style or another game's characters or logos.

**Rights.** What the tools' terms say:

- OpenAI's [Europe Terms of Use](https://openai.com/policies/eu-terms-of-use/) say that, as far as the law allows, the user owns the output (checked 2026-12-14). They allow commercial use.
- Google's [Terms of Service](https://policies.google.com/terms?hl=en) say Google won't claim ownership of content generated by some of its services, and that users keep whatever rights they have. Its [Generative AI Prohibited Use Policy](https://policies.google.com/terms/generative-ai/use-policy?hl=en) applies (checked 2026-11-13). This is for Gemini Apps; the developer API has separate terms.

That doesn't make the images protected by copyright. In many countries purely AI-generated images may not be, so CC BY-NC-SA 4.0 applies to them only as far as anyone holds rights in them, and others may be able to reuse them regardless of it.

**Store disclosure.** Every store page for a build with these images declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some artwork (the title screen, the HUD's frames, lamps and compass landmarks, and the player character's face) was generated with an AI image tool (OpenAI's image generation). Some of it was then cut, cleaned, recoloured or fitted to a 3D model for the game." @DunderGG approved this wording on 2026-12-31. It replaces the one he approved on 2026-12-23, which didn't name the face. It stands beside the [voice disclosure](#ai-generated-voices), is checked against each store's current rules before release there, and is kept up to date as more AI-made art ships. If a Gemini image is used in the game, it must name Google Gemini too. The two texts don't yet cover everything Steam asks about ([What we checked](#what-we-checked-and-what-we-dont-know)); the wider text needs @DunderGG's yes before the first store page.

## AI-generated voices

Hob's voice lines in the game are generated, not recorded. Qwen3-TTS (Qwen team, Alibaba Cloud; code and models under Apache-2.0) clones Hob's voice reference, which the same tool designed from a written description, and a fixed filter gives it its robot sound ([Docs/VoiceActing.md](Docs/VoiceActing.md), sections 13 and 17). No person's voice was recorded, cloned or described, and every clip says a line already in the game's string table. @DunderGG approved Hob's first six lines on 2026-12-02; more lines or other characters need his yes again.

Morrow's voice is made the same way, with no filter, for occasional voice clips on the devlog rather than the game. Not every post has a clip, and a clip carries no AI note of its own (@DunderGG, 2026-12-02); the devlog's About page says that some of its voices are AI-made (@DunderGG, 2026-12-24). The clips are published under the devlog's CC BY-NC-SA 4.0.

Purely AI-made audio may not be protected by copyright, so the CC BY-NC-SA 4.0 license applies to these clips only as far as anyone holds rights in them (see [What we checked](#what-we-checked-and-what-we-dont-know)).

**Store disclosure.** Every store page for a build with these clips declares, in that store's AI-content disclosure (where the store has one) and in the game's credits: "Some character voices are generated with an AI text-to-speech model (Qwen3-TTS) from the game's own script, using voices designed from written descriptions. No real person's voice was recorded or cloned." The wording is checked against each store's current rules before release there, and kept up to date as more lines are voiced.

## Not covered: Epic Games material

The files and folders marked "Unreal Engine EULA" in the [records](Docs/LicensingRecords.md) come from Epic Games' Third Person template. They are used under the [Unreal Engine EULA](https://www.unrealengine.com/eula), not under our licenses. Source files from the template carry the line `Copyright Epic Games, Inc. All Rights Reserved.`

Changes we make to these files are ours, under the license the records name, but the original Epic material stays under Epic's terms. Whether that still works from Unreal Engine 5.9 is an [open question](#what-we-checked-and-what-we-dont-know). The plan is to replace template code and content with our own over time; see [Docs/Architecture.md](Docs/Architecture.md).

## Contributions

**Paused for now (since 2026-12-24):** pull requests with code, art, audio or other game content aren't merged until the project has moved to Unreal Engine 5.9 and the contributor terms have been checked against its license. Issues are welcome. Below is how contributing works once the pause is over.

Every contribution comes with two separate grants. The full, binding wording is in the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit):

1. **To everyone:** the contribution is licensed under the license for its part of the repository, GPL-3.0-or-later with the additional permission for code and CC BY-NC-SA 4.0 for everything else.
2. **To the maintainer only:** permission to use the contribution in official Project Vestige builds, including selling them on stores and consoles. The Project Vestige code in those builds stays under the GPL, and its source is published. The maintainer can't use this grant to make a closed-source version.

Contributions are accepted only as pull requests in which the contributor ticks the contributor terms box, so every contribution has a recorded agreement. Ideas and suggestions in issues are welcome, but they aren't contributions of code or assets; if one turns into code or art, it comes in as a pull request.

Third-party material (code or assets someone else made) is accepted only under the licenses listed in [CONTRIBUTING.md](CONTRIBUTING.md#third-party-material), with its source and license recorded. One exception was made for the farmer, the player character: her body is adapted from Microsoft's Rocketbox avatars (MIT) and her head from Google's GNM head model (Apache 2.0), two licenses that CONTRIBUTING.md accepts for code but not for assets. Asked on 2026-12-31 whether these two may go into the public repository, @DunderGG answered: "sounds good, go ahead." It covers these two sources only, and the accepted licenses stay as they are. Both license texts stand beside her source files and have to go out with every build she is in.

## What we checked and what we don't know

**No lawyer has reviewed this setup.** On 2026-12-24 an AI (Claude) read the public sources below for the maintainer. He decided to work from that reading and to keep what it couldn't settle as open questions. It isn't legal advice, and it can be wrong.

**What the sources say**

- **Unreal Engine 5.8 and the GPL conflict.** The [license of the 5.8 era](https://www.unrealengine.com/eula/unreal) (Update 22, section 6(c)) names the GPL as a license the engine may not be combined with. The [license that came with 5.9](https://www.unrealengine.com/eula/unrealengine) (section 2) leaves the rest of a product to its author to license, and each engine version keeps the license it shipped with (section 8(a)). So nobody gets a copy of the game before it has moved to 5.9 ([roadmap](Docs/Roadmap.md#47-starting-and-testing-the-slice)).
- **The additional permission is still needed.** Section 6 of the newer license forbids anything that would put the engine itself under other terms, and our permission is what keeps the GPL away from it. Section 7 of the GPL allows such permissions. Ours follows the Free Software Foundation's template ([SPDX's copy](https://spdx.org/licenses/GPL-3.0-linking-source-exception.html)). We changed three things: the engine's source is not part of what must be shared, the permission also covers the libraries and SDKs of stores and consoles, and it applies to later GPL versions too. It works only because every author of the code grants it.
- **Epic's template files will need new labels on 5.9.** The newer license (sections 1 to 3) lets changed engine code be shared only under Epic's own terms, so our changes in those files could no longer be under the GPL or CC BY-NC-SA.
- **Steam accepts GPL games** when the code's author permits it, and [leaves that judgement to the developer](https://partner.steamgames.com/doc/sdk/uploading/distributing_opensource).
- **Steam asks about more AI-made content than our two disclosure texts name.** Its [survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey) covers what players see or hear: artwork, sound, writing and localization. For this game that adds the dialogue and item texts, the music and sounds, and the models and textures built by AI-written scripts.
- **AI-made work may have little protection.** The [US Copyright Office](https://www.copyright.gov/newsnet/2025/1060.html) protects only what a person decided or arranged, and a [European Parliament resolution](https://merlin.obs.coe.int/article/10499) of March 2026, which isn't binding, points the same way. That doesn't stop us from releasing or selling the game. It may stop us from acting against someone who copies the parts no person shaped, which could include AI-written code and documents, and generated images, voices, models and sounds.
- **The maintainer may sell his own CC BY-NC-SA work,** as [Creative Commons confirms](https://creativecommons.org/faq/). Contributed assets need the extra grant in the [contributor terms](CONTRIBUTING.md#contributor-terms).
- **Copy protection isn't a problem today.** Creative Commons licenses don't let us add it to someone else's work, but everything third-party in the game is CC0, apart from Epic's files and the farmer's body (MIT) and head (Apache 2.0). Those two licenses ask for their notices to be kept and don't forbid copy protection. An asset under CC BY would bring the question back.
- **Not reached:** the exact license file shipped with 5.8.4. Update 22 is dated ten days after that hotfix, and Epic's change log lists no change to its GPL clause.

**Open questions**

| Question | Why it is open | Settle it before | How to learn more |
|---|---|---|---|
| Would a court read the additional permission the way we mean it? | The wording is ours, and no ruling on GPL code combined with Unreal Engine was found. Its scope note also leaves out Epic's template files, although they are compiled into the same program | Selling the game | Ask the [FSFE's license volunteers](https://fsfe.org/activities/legal.html) or [decoded.legal](https://decoded.legal/foss_projects/), which often helps such projects for free |
| Does Epic accept GPL game code with this permission on 5.9? | The text points to yes, but Epic hasn't confirmed our case | Selling the game | Ask Epic in writing |
| Which license do our changes to Epic's files have? | The records say GPL or CC BY-NC-SA. The license that comes with 5.9 points to Epic's license only | The move to 5.9 | Compare the records with the new license then; the change needs @DunderGG's yes |
| Do the console makers' terms fit the GPL? | Those agreements come with a developer account | Any console work | Read them before porting |
| What do stores other than Steam ask about AI-made content? | No official page was found for GOG or the Epic Games Store | A store page there | Check when applying |
| How much of the AI-made code and art is protected? | The law is unsettled, differs between countries, and has little official guidance | Acting against a copy | Look again once a year |
| Could a voice designed from a description resemble a real person's? | The voice model's training recordings aren't public | Each new voice | Listen for it, and replace the voice if anyone objects |
| Are the contributor terms and the tick box enough? | They follow common practice, but no lawyer has read them. They also don't say which license a change to one of Epic's files gets | Merging the first outside code or art | Ask the same volunteers |

A lawyer becomes worth paying for when the game earns real money, when a publisher or console maker gets involved, or when someone makes a legal claim.

## Questions

The binding terms are [LICENSE](LICENSE) together with [LICENSE-EXCEPTION.txt](LICENSE-EXCEPTION.txt) for the code, [LICENSE-ASSETS.txt](LICENSE-ASSETS.txt) for everything else, and the [contributor terms](CONTRIBUTING.md#11-licensing-and-credit) for contributions. The rest of this page is a plain-language summary, not legal advice. If something is unclear, open an issue.
