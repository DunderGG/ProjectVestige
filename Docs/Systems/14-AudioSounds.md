# 14a. Sound list

The sounds the game has and the ones planned for it, with what plays each one, how it should feel and whether it is in. How sounds are played, named, made and imported is in the audio guide, [14-Audio.md](14-Audio.md); this file is only the list.

**How to read it:** a planning list for the game's current and near-term systems, not a promise to give every state change a sound. Prefer a few clear, quiet cues with some variation, and keep repeated HUD refreshes and background bookkeeping silent. *Done* means the sound is imported and assigned in `Content/Vestige/Audio/`; a done sound can still have a listening check open in [PlayTest.md](../PlayTest.md) or a replacement planned (the notes say so). *Todo* means it isn't imported and assigned yet; source creation may already be complete, as noted in the row. The Trigger column gives full `GameplayCue.*` tags and short feedback tags with the `Vestige.Feedback.` prefix omitted. The farming actions share a related material character but stay easy to tell apart. The batch names the [Roadmap.md](../Roadmap.md) item that makes it; *later* means it waits for a feature that isn't in the current slice.

When a sound goes in, the commit that imports it sets its row to done and names the asset; a new planned sound gets a row here, not an item of its own in the roadmap.

## Done

| Sound | Trigger | Mood | Notes |
| --- | --- | --- | --- |
| `S_Water_FillCan` | The can fills at the well (`Water.CanFilled`, `Water.WellRanDry`) | A short slosh with small bubbles | Script-made. Play-tested 2026-11-21: right level and timing, but it sounds artificial, with a metallic cling at the start. A replacement is todo below |
| `MSS_Farm_Till` | The hoe tills a tile (`GameplayCue.Farm.Till`) | Earthy, short | Four shovel-dirt takes. Listening check passed |
| `MSS_Farm_Plant` | A seed goes into a tilled tile (`GameplayCue.Farm.Plant`) | A brief sound of soil settling | Picks from four filtered till takes without immediate repeats. Listening check pending |
| `MSS_Farm_Water` | The can waters a tile (`GameplayCue.Farm.Water`) | A light pour, soft across repeated use | Five watering takes. Listening check passed |
| `S_Farm_Harvest` | A ripe crop goes into the bag (`GameplayCue.Farm.Harvest`) | A short, satisfying pull | CC0 Pull Plant recording. Listening check passed |
| `MSS_Farm_ClearWithered` | The bare hand clears a withered crop (`GameplayCue.Farm.ClearWithered`) | A dry, dull pull | A lower, filtered version of the harvest take. Listening check passed |
| `S_Morning_Slept` | Waking after sleeping (`Day.Slept` and its `LastDay` and `NewSeason` rows) | Light, gentle bell arpeggio | CC0 bell arpeggio, raised a semitone and brightened. Listening check passed |
| `S_Morning_StayedUp` | A morning after staying up all night (`Day.StayedUp` and its `LastDay` and `NewSeason` rows) | The same bells, plainer and heavier | The original CC0 bell arpeggio. Listening check passed |
| `S_Shop_Purchase` | A purchase succeeds (`Shop.Bought`, `Shop.BoughtIntoBag`) | Soft, rising, quietly pleased | Script-made. Listening check passed 2026-11-28 |
| `S_Shop_InsufficientFunds` | A purchase refused for money (`Shop.NotEnoughMoney`) | Quieter and lower, settling down; no alarm or buzz | Script-made. Listening check passed 2026-11-28 |
| `S_Feedback_ActionRefused` | Empty watering can (`Water.CanEmpty`), full bag (`Inventory.Full`), seeds needing empty tilled soil (`Farm.CantPlant`), out-of-season seed (`Farm.OutOfSeason`), or unsuitable contamination (`Farm.NeedsContamination`, `Farm.TooContaminated`) | Two low, closely spaced pulses with a short decay | Plays with the failure message. An empty can reports once per hold, and a tile refusal reports on the initial press. Listening check pending |
| `MSS_Money_CountTick` | One tick per change of the Coins line's number as it counts the bin's payout up (at most one every 60 ms, the last always), played by `WBP_Money` (`CountTickSound`), never by a feedback row | A short, light coin clink, a little different each time; not a jackpot; heard through the morning bell but under it | Four takes of a real coin clink with its ring (265 to 400 ms, ringing out into silence, up to eight overlapping at the fastest ticks), from syncopika's CC0 recording, picked without repeats at a random pitch. Listening check passed |

## Todo

| Sound | Trigger | Mood | Batch | Notes |
| --- | --- | --- | --- | --- |
| Well splash, replaced | As `S_Water_FillCan` | Water into a tin can, without the metallic cling | Water and equipment | |
| Drawing water | Drawing from the well, and from the dirty-water source once it exists, if it sounds different | Wet, mechanical | Water and equipment | |
| Sprinkler | Start, stop and a soft repeating spray or tick | Quiet; shared concurrency so many sprinklers don't build a wall of sound | Water and equipment | |
| Footsteps | Walking on field soil, grass and the farmhouse floor | Quiet and varied; surfaces only where the map has them; under the actions in level | Footsteps and movement | |
| Jump and land | Jumping and landing | Subtle; only if they stay useful | Footsteps and movement | |
| Day ambience | Daytime on the farm | A low bed: soft wind, sparse birds and insects as one-shots, not a busy loop | World ambience | |
| Night ambience | Night on the farm | Calmer and darker than the day, not louder | World ambience | |
| Night wind-down | Going to bed | Gentle; only if the sleep sequence feels abrupt without it | World ambience | |
| Interact | Using something, and an invalid target, where the prompt or message isn't enough | Soft confirmation | Farming and interaction cues | |
| Shipping bin | An item goes into the bin | A light thunk | Farming and interaction cues | |
| Contamination | Cleaning contamination, or a mutation | A very light accent, only if it helps players notice | Farming and interaction cues | |
| Dialogue with Hob | Talk start, optional page or response advance, close | Quiet; text-led, no beep on every line and nothing that sounds like a voice | Farming and interaction cues | |
| Hob moving and idle | Hob's movement and idling | Restrained, as Hob's character direction asks | Farming and interaction cues | |
| Menus | Navigate, confirm, back and error on the title, settings and pause screens | Interface sounds in a UI class of their own | Later | |
| Doors and props | Doors and props with an audible action, as the farmhouse and town are built | Only sounds tied to an action, never decorative props | Later | |
| Crop ripening | A crop ripens near the player | Only if heard from nearby and not noisy | Later | |
| Weather, wildlife, robots, building | Weather impacts, wildlife, more robots and characters, placing and dismantling, once those systems exist | To plan with each system | Later | |
| Music | Across the game | A sustained score, planned separately from the one-shots | Later | |
