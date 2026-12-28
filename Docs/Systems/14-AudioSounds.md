# 14a. Sound list

The sounds the game has and the ones planned for it, with what plays each one, how it should feel and whether it is in. How sounds are played, named, made and imported is in the audio guide, [14-Audio.md](14-Audio.md); this file is only the list.

**How to read it:** a planning list for the game's current and near-term systems, not a promise to give every state change a sound. Prefer a few clear, quiet cues with some variation, and keep repeated HUD refreshes and background bookkeeping silent. *Done* means the sound is imported and assigned in `Content/Vestige/Audio/`; a done sound can still have a listening check open in [PlayTest.md](../PlayTest.md) or a replacement planned (the notes say so). *Todo* means it isn't imported and assigned yet; source creation may already be complete, as noted in the row. The Trigger column gives full `GameplayCue.*` tags and short feedback tags with the `Vestige.Feedback.` prefix omitted. The farming actions share a related material character but stay easy to tell apart. The batch names the [Roadmap.md](../Roadmap.md) item that makes it; *later* means it waits for a feature that isn't in the current slice.

When a sound goes in, the commit that imports it sets its row to done and names the asset; a new planned sound gets a row here, not an item of its own in the roadmap.

## Done

| Sound | Trigger | Mood | Notes |
| --- | --- | --- | --- |
| `S_Water_FillCan` | The can fills at the well (`Water.CanFilled`, `Water.WellRanDry`) | A recorded pour with a gentle fade | A 2.2 s cut from JohnsonBrandEditing's CC0 "Water Pour". The preview was approved. In-game listening check passed |
| `S_Shipping_Deposit` | A stack goes into the bin (`Shipping.Shipped`) | One quiet thud as the produce lands | Breviceps's CC0 "Wooden Thud (Mono)". In-game listening check passed |
| `MSS_Farm_Till` | The hoe tills a tile (`GameplayCue.Farm.Till`) | Earthy, short | Four shovel-dirt takes. Listening check passed |
| `MSS_Farm_Plant` | A seed goes into a tilled tile (`GameplayCue.Farm.Plant`) | A brief sound of soil settling | Picks from four filtered till takes without immediate repeats. Listening check passed |
| `MSS_Farm_Water` | The can waters a tile (`GameplayCue.Farm.Water`) | A light pour, soft across repeated use | Five watering takes. Listening check passed |
| `S_Farm_Harvest` | A ripe crop goes into the bag (`GameplayCue.Farm.Harvest`) | A short, satisfying pull | CC0 Pull Plant recording. Listening check passed |
| `MSS_Farm_ClearWithered` | The bare hand clears a withered crop (`GameplayCue.Farm.ClearWithered`) | A dry, dull pull | A lower, filtered version of the harvest take. Listening check passed |
| `S_Morning_Slept` | Waking after sleeping (`Day.Slept` and its `LastDay` and `NewSeason` rows) | Light, gentle bell arpeggio | CC0 bell arpeggio, raised a semitone and brightened. Listening check passed |
| `S_Morning_StayedUp` | A morning after staying up all night (`Day.StayedUp` and its `LastDay` and `NewSeason` rows) | The same bells, plainer and heavier | The original CC0 bell arpeggio. Listening check passed |
| `S_Shop_Purchase` | A purchase succeeds (`Shop.Bought`, `Shop.BoughtIntoBag`) | Soft, rising, quietly pleased | Script-made. Listening check passed 2026-11-28 |
| `S_Shop_InsufficientFunds` | A purchase refused for money (`Shop.NotEnoughMoney`) | Quieter and lower, settling down; no alarm or buzz | Script-made. Listening check passed 2026-11-28 |
| `S_Feedback_ActionRefused` | Empty watering can (`Water.CanEmpty`), full bag (`Inventory.Full`), seeds needing empty tilled soil (`Farm.CantPlant`), out-of-season seed (`Farm.OutOfSeason`), or unsuitable contamination (`Farm.NeedsContamination`, `Farm.TooContaminated`) | Two low, closely spaced pulses with a short decay | Plays with the failure message. An empty can reports once per hold, and a tile refusal reports on the initial press. Listening check passed |
| `MSS_Money_CountTick` | One tick per change of the Coins line's number as it counts the bin's payout up (at most one every 60 ms, the last always), played by `WBP_Money` (`CountTickSound`), never by a feedback row | A short, light coin clink, a little different each time; not a jackpot; heard through the morning bell but under it | Four takes of a real coin clink with its ring (265 to 400 ms, ringing out into silence, up to eight overlapping at the fastest ticks), from syncopika's CC0 recording, picked without repeats at a random pitch. Listening check passed |
| `S_Ambience_Wind_01`–`03` | Day and night in `L_Farm` | Soft passing breezes with short pauses. The same breezes are quieter and a little farther apart after sunset | Three cuts of Borgory's CC0 wind, chosen without immediate repeats. Daytime and nighttime listening checks passed |
| `S_Ambience_Robin_01`–`07` | Daylight in `L_Farm` | Occasional robin calls, timed independently of the breeze | Seven phrases from naturenotesuk's CC0 robin, chosen without immediate repeats. In-game listening check passed |
| `S_Ambience_Owl_01`–`05` | Night in `L_Farm` | Soft, distant tawny owl calls with long quiet gaps | Four calls cut from Elanor1995's CC0 recording and one from Cinetony's CC0 recording. In-game listening check passed |
| `S_Music_FarmMorning` | Some mornings in `L_Farm`, four seconds after the day opens | Sparse, quietly hopeful instrumental with a natural ending | A 38-second piece for harp, piano and quiet strings on recorded instruments, chosen by @DunderGG on 2026-12-24. In-game listening check pending |
| `S_Music_FarmMorning2`, `3`, `S_Music_FarmDay1`, `2`, `S_Music_FarmEvening1`, `2`, each `_A` and `_B` | Four moments of the day in `L_Farm`: when it opens, about 10:30, about 15:00 and about 19:30 | As [MusicDesign.md](../Design/MusicDesign.md#when-music-plays) sets out | Six tunes in two recordings each, 41 to 53 seconds, all approved by @DunderGG on 2026-12-28. The day decides which one plays ([Farm music](14-Audio.md#farm-music)). In-game listening check pending |
| `S_Music_Title` | The title screen, its Settings and its confirmation, until a farm starts | Quiet, simple melody that loops without a gap | One minute on recorded CC0 instruments, chosen by @DunderGG on 2026-12-24. In-game listening check pending |
| `S_UI_Navigate`, `S_UI_Confirm`, `S_UI_Back`, `S_UI_Refused` | On the title's menu, the player moves the focus, accepts a choice, goes back, or a farm can't start | A dry switch, two soft rising tones, two falling tones, two muffled thuds; quieter than the feedback cues | Script-made, in `SCL_UI`. Drafts approved by @DunderGG on 2026-12-23. In-game listening check pending |

## Todo

| Sound | Trigger | Mood | Batch | Notes |
| --- | --- | --- | --- | --- |
| Drawing water | Drawing from the well, and from the dirty-water source once it exists, if it sounds different | Wet, mechanical | Water and equipment | |
| Sprinkler | Start, stop and a soft repeating spray or tick | Quiet; shared concurrency so many sprinklers don't build a wall of sound | Water and equipment | |
| Footsteps | Walking on field soil, grass and the farmhouse floor | Quiet and varied; surfaces only where the map has them; under the actions in level | Footsteps and movement | |
| Jump and land | Jumping and landing | Subtle; only if they stay useful | Footsteps and movement | |
| Night wind-down | Going to bed | Gentle; only if the sleep sequence feels abrupt without it | World ambience | |
| Interact | Using something, and an invalid target, where the prompt or message isn't enough | Soft confirmation | Farming and interaction cues | |
| Contamination | Cleaning contamination, or a mutation | A very light accent, only if it helps players notice | Farming and interaction cues | |
| Dialogue with Hob | Talk start, optional page or response advance, close | Quiet; text-led, no beep on every line. Only a handful of Hob's short barks and greetings are voiced, in his locked voice ([VoiceActing.md](../VoiceActing.md)); every other line stays text (@DunderGG, 2026-12-02, [GameDesign.md](../GameDesign.md) section 12) | Farming and interaction cues | |
| Hob moving and idle | Hob's movement and idling | Restrained, as Hob's character direction asks | Farming and interaction cues | |
| Menus | Navigate, confirm, back and error on the settings and pause screens | The title's `S_UI_*` sounds, in `SCL_UI` | Later | The title's menu has them. The settings rows and the pause screen need a design first |
| Doors and props | Doors and props with an audible action, as the farmhouse and town are built | Only sounds tied to an action, never decorative props | Later | |
| Crop ripening | A crop ripens near the player | Only if heard from nearby and not noisy | Later | |
| Weather, wildlife, robots, building | Weather impacts, wildlife, more robots and characters, placing and dismantling, once those systems exist | To plan with each system | Later | |
| Remaining score | Across the game | As [MusicDesign.md](../Design/MusicDesign.md) sets out | Later | The town, the seasons and other places, when they are built |
