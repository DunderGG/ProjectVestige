# Project Vestige play-testing

The one place for what to check by hand in the editor.

- **[Before you test](#1-before-you-test)**: building, the automated tests, starting the game and handling saves.
- **[Pending checks](#2-pending-checks)**: what recent changes still need you to look at: feel and looks only, at most three per feature, played together at the end of each milestone.
- **[Smoke test](#3-smoke-test)**: a five-minute pass over every system, before pushing and at the end of each milestone.
- **[What isn't manual](#4-what-isnt-manual)**: what the automated tests cover instead.

---

## 1. Before you test

- **New or moved source files:** regenerate the Visual Studio project files (right-click `Vestige.uproject` in Explorer > Generate Visual Studio project files), so the solution shows them.
- **Building:** an agent working on this PC builds `VestigeEditor` (Development Editor, Win64) and runs the tests before every commit, so after its changes the editor is ready to open; the agent says so. Rebuild yourself only after changing C++ yourself, after pulling code nobody built on this PC, or when the editor says the Vestige module is missing or out of date (answer Yes to rebuild it, no Visual Studio needed). For C++ that adds classes, `UPROPERTY`s or `UFUNCTION`s, close the editor and build in Visual Studio; Live Coding can't add those, it only patches function bodies.
- **Run the automated tests first.** In the editor: Tools > Test Automation, filter on `Vestige`, tick it and press Start Tests. Or from a command prompt with the editor closed:

  ```
  "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\Unreal Projects\Vestige\Vestige.uproject" -ExecCmds="Automation RunTests Vestige; Quit" -unattended -nopause -nullrhi -nosplash -testexit="Automation Test Queue Empty"
  ```

  Every test logs `Result={Success}`. Two `LogAutomationTest: Error: Condition failed` lines at startup come from the engine and can be ignored.
- **Start the game:** open `/Game/Maps/L_Farm` (Content Browser > `Content/Maps`, double-click), then Play (Alt+P) for Play in Editor. For what players get, and for any performance numbers, use the arrow next to Play > Standalone Game instead.
- **Graphics settings (scalability):** the quickest way, which works in Play in Editor and in Standalone Game, is the console ([see below](#1-before-you-test)). While playing, open it, type `scalability 2` and press Enter for High, or `scalability 3` for Epic (0 is Low, 1 Medium). Everything switches at once. The project has no hardware ray tracing at any level; typing `r.RayTracing` on its own prints 0. New players start at **High**. The level viewport keeps its own setting between sessions (its Settings menu > Engine Scalability Settings); the console changes it too.
- **Saves** live in `Saved/SaveGames/`: `Farm.sav` and `Farm2.sav` are the two slots saves alternate between. Before testing anything that writes saves, copy the folder somewhere safe, and copy it back afterwards to get your farm back. The console command `NewGame` deletes both slots and starts a new game on day 1. Until the first public build, saves aren't upgraded: when a change makes older saves unreadable, the game says it couldn't read the save and won't save, and `NewGame` starts over.
- **Logs:** Window > Output Log. Each of our systems has its own category (`LogFarm`, `LogVestigeSave`, `LogVestigeFeedback` and the others in [Systems.md, section 21](Systems.md#21-logging)), and each line starts with who wrote it, as in `[FarmGrid_1] AFarmGrid::SpawnTiles: ...`. What each part of a line means (the time, the frame number, the category, the sender) is in [Systems.md, section 21, Reading a line](Systems.md#21-logging). To see only ours, type `LogVestige` or `LogFarm` in the search box, or open the Output Log's **Filters** menu > **Categories** and tick ours. That menu only lists the categories that have written a line since the editor started, so `LogFarm`, which only warns about setup problems, is usually missing from it; the search box always works. To give each category its own colour, open Edit > Editor Preferences > General > Output Log and set **Category Colorization Mode** to **Colorize Whole Line** (chosen 2026-11-02; warnings and errors keep their yellow and red). Both are your own editor settings and aren't committed. To see a system's tracing lines, type `log LogFarm Verbose` in the console (and `log reset` to go back). Note any warning or error even if the game looks fine; the full log of the last run is `Saved/Logs/Vestige.log`.
- **Console**, for `scalability`, `stat fps`, `stat unit`, our developer commands (`NewGame` starts a new game, `SkipDay` sleeps where you stand, `SkipToTime 2130` runs the clock forward to 21:30; [Systems.md, section 19](Systems.md#19-debugging-and-cheats)) and similar commands. While playing, press **§** (the key under Esc on a Swedish keyboard) or the key left of Backspace (´ and `), the US layout's console key. If neither works, press Shift+F1 to free the mouse, click the **Cmd** box at the bottom of the editor (in the Output Log panel, or the status bar at the bottom left), type the command there and press Enter; it goes to the game you are playing. Click back into the game viewport afterwards.

## 2. Pending checks

**The rule for manual checks** (@DunderGG, 2026-11-27): anything a test can check gets an automated test, never a manual check; a manual check covers only feel and looks, at most three per feature; and they are played together in one batched play-test at the end of each milestone, not after every feature, so each new heading says which milestone's play-test it is for. Editor steps a change can't do without a person are asked for in the agent's reply, not listed here.

Checks for recent changes that haven't been confirmed in the editor yet. Each names the commit to look at if something is wrong. When a check passes, tick it (or tell the agent, who ticks it); once every check under a heading has passed, the heading moves to the end of [PlayTestArchive.md](PlayTestArchive.md), unchanged except that its links to this file's own headings (such as `#3-smoke-test`) get the `PlayTest.md` prefix. The agent that edits this file next archives every heading whose checks have all passed, so headings ticked by hand move too. When one fails, write what you saw under it; it is fixed before new work starts.

### Four variations of the planting cue, 2026-12-01

@DunderGG heard a metallic clang in the first planting cue. Planting now picks among four softer soil tails from the tilling takes. **For the milestone 2 play-test.** Look at the commit "Vary the planting sound across four till takes" if something is wrong.

- [ ] **The planting takes sound like soil settling** (why a person: hearing). In Play in Editor, till several tiles, then plant a row. Listen for a short, soft sound when each seed goes in. The takes should feel varied, close in volume, and free of any metallic clang or ring.

### Refused action cue, 2026-12-01

@DunderGG found the initial cue too light for a refusal. A lower, shorter cue now plays with selected refusal messages, including the message that seeds need empty tilled soil. **For the milestone 2 play-test.** Look at the commit "Give blocked actions a firmer cue" if something is wrong.

- [ ] **The cue feels firm and quiet** (why a person: hearing). With in-season seeds, try planting on an untilled tile, then till and plant it successfully. Also try watering with an empty can. Listen for whether the low double pulse reads as a blocked action during normal play.

### Recorded well-fill cue, 2026-12-01

The well uses @DunderGG's approved 2.2 s pour excerpt with a gradual fade. **For the milestone 2 play-test.** Look at the commit "Replace the well splash with a recorded pour" if something is wrong.

- [ ] **The pour fits the refill in play** (why a person: hearing). Fill a partly empty can at the well and listen for a prompt start, a comfortable level beside the farm sounds, and a tail that settles without an abrupt cutoff.

### Shipping-bin thud, 2026-12-01

The bin plays a quiet thud when a stack goes in. **For the milestone 2 play-test.** Look at the commit "Play a wooden thud when shipping a stack" if something is wrong.

- [ ] **The thud reads as produce landing in the hopper** (why a person: hearing). Ship a crop stack in Play in Editor. Listen for a prompt, damp impact at a comfortable level beside the other farm sounds.

### Daytime farm ambience, 2026-12-02

The farm plays three breezes and seven robin phrases with quiet gaps. **For the milestone 2 play-test.** Look at the commit "Add daytime ambience to the farm" if something is wrong.

- [ ] **The farm sounds calm during chores** (why a person: hearing). Tend crops for a few minutes during daylight. Listen for breeze and robin endings that settle naturally, enough quiet between calls, and tilling and watering sounds that remain clear when a breeze or bird plays.

### Editor chores

Changes only the editor can make safely. None are open: the earlier ones (re-saving the template Blueprints, moving `BP_FarmTile` and the materials with redirectors fixed, the Android File Server token) are done and recorded in [RoadmapArchive.md, Housekeeping](RoadmapArchive.md#3-housekeeping). After an editor chore, run the [smoke test](#3-smoke-test).

## 3. Smoke test

About five minutes in `L_Farm`, in Play in Editor at High. Run it before pushing and at the end of each milestone, and after any editor chore. Back up `Saved/SaveGames/` first.

1. **Start:** a new game (the console command `NewGame`) starts on day 1 at 06:00. The HUD shows the date ("Spring, Day 1"), the clock, the item in hand ("Hoe"), the stamina ("Stamina 100 / 100"), the bag ("Bag: Hoe 1   Turnip Seeds 10   Watering Can 1   Potato Seeds 4   Cabbage Seeds 2") and the key hints; the Output Log has no `LogVestige` errors.
2. **Tools:** with each tool on the tile in front of you: the hoe (1) tills grass, the seeds (2) plant in tilled soil and use a seed, the watering can (3) darkens the soil one step per press (twice at most, a third press says "The soil is already soaked." and costs nothing), and takes one water from the can each time (the can empties after eight waterings and says so), and E with an empty slot (6) says "Nothing in hand to use.". The item in hand changes with each key. Each action shows a short message, and each one that changes the farm lowers the stamina; facing away from the field says "Stand facing a farm tile." and costs nothing.
3. **Growing:** water a planted tile and sleep in the bed (walk up to it, F), a few times; the console command `SkipDay` skips a day the same way. The crop grows a little each night its tile has water and changes stage every few nights; a dry tile doesn't grow, and the soil is one step drier each morning (one watering feeds one night, two feed two). Face the ripe crop ("F Harvest") and press F; a Turnip stack appears in the bag or grows. Each night in bed refills the stamina. A ripe crop has a soft warm rim that pulses, fainter at night; a growing one has none.
4. **Day and night:** let the clock run through an evening (it moves about one hour every 40 seconds unless Project Settings > Game > Vestige Clock is set faster). The sun sets with warm light, the night is properly dark with faint moonlight and stars, a message warns at 22:00 and another at midnight, and after midnight the stamina number falls a little every game minute. Don't go to bed: at 06:00 the next morning the day ends where the farmer stands, a message says he stayed up all night and the next day begins, another says he wakes exhausted, and stamina shows 75 of its 100. To get there faster, type `SkipToTime 0550` in the console after midnight (the drain still counts the skipped time).
5. **Saving:** sleep in the bed ("Game saved."), stop the game and play again. The day, the bag, the selected hotbar slot and every tile, crops included, come back.
6. **Highlight:** walk along the field edge and turn. The frame is bright yellow, by day and at night, follows the tile in front of you and disappears off the field.
7. **Performance:** in the console, `stat fps` and `stat unit`. In a busy part of the farm, by day and by night, the frame stays under 16.6 ms (60 fps), and sleeping shows no visible hitch ([Architecture.md, section 10](Architecture.md#10-performance-by-design)). Play in Editor adds its own cost, so check a doubtful number in Standalone Game. For a hitch on the new day, start the game with `-trace=default` and open the trace in Unreal Insights (`Engine\Binaries\Win64\UnrealInsights.exe`): `UVestigeClockSubsystem::StartNextDay` shows the whole new day, with the tiles, the save and the load inside it.
8. **Season:** in the console `SetDay 27`, then sleep in the bed: the next morning reads "You slept. Spring, day 28 begins. It's the last day of spring.". Sleep again: the status line reads "Summer, Day 1" and one message says "You slept. Spring is over, and summer has begun. 27 days left.". Stop the game and play again: the date comes back the same ("Welcome back. Summer, day 1. 27 days left." among the messages).
9. **Seeds and the season:** with seeds in hand the status line shows their days to ripen ("Cabbage Seeds (10 days to ripen)"). `SetDay 20`: pressing E with cabbage seeds on tilled soil warns once and plants nothing; pressing again plants. `SetDay 29`: seeds are refused ("These seeds don't grow in summer. Plant them in spring.").
10. **Withering:** `SetDay 28`, with watered crops of every kind planted and one ripe crop, then sleep in the bed: the next morning says summer began and then that the crops withered. The spring crops stand as dead plants ("F Clear" on them), the ripe one is still harvestable, and "F Clear" leaves empty tilled soil.
11. **Water:** with the can half empty, walk to the well in the service yard and press F: the can fills with a splash ("Can filled.", "Watering Can (8/8)") and the prompt counts the well's water down from 24. Use the well up ("The well is dry. It refills overnight."), sleep, and it is full again.
12. **Selling:** with turnips in hand press F at the shipping bin beside the well ("Shipped: Turnip ×10. The bin pays in the morning."), sleep: the morning message ends "The bin paid 250." and the HUD's "Coins" line counts up by 250 with soft ticks, starting half a second after the message. A morning without a sale has no such clause.
13. **Buying:** at the row of seed dispensers beside the bin, face the turnip one ("F Buy Turnip Seeds (10)") and press F: "Bought: Turnip Seeds ×1 for 10.", the Coins line drops by 10 and Turnip Seeds in the bag rise by 1. With fewer than 40 coins the cabbage one says "Not enough coins. These seeds cost 40." and takes nothing.
14. **Contamination:** on a new game the two field columns farthest from the bed show dense magenta cracks and the four in the middle sparse ones; facing them, the HUD reads "Heavily contaminated" or "Lightly contaminated". Turnip seeds on a heavy tile are refused ("This soil is too contaminated for these seeds to grow."), Sinkwort Seeds (fourth dispenser, 15) on a clean tile too ("These seeds only grow in contaminated soil."). A Sinkwort grown on a heavy tile and harvested says "The soil here is cleaner now." and the tile turns light.
15. **Hob:** walk to Hob beside the field (Hob is in view from the start): "F Talk to Hob", and the first talk is the meeting with three replies; each reply is answered and the box closes at the end. The clock doesn't move during a talk. A second talk the same day gives a short line. Escape ends a talk at once.
16. **Hob's trust:** `SetDay 3`, `AddTrust Base.Hob 3` and talk to Hob: the attentive talk plays (no number or trust message on screen), and the Output Log says "Trust with Base.Hob is now 3". `AddTrust Base.Hob 7`, `SetDay 4`, talk: "I'd like to", with a yes and a no reply. With the yes, plant a few seeds, leave them dry and sleep: at dawn the nearest dry tiles (up to four) are darker and Hob mentions it on the first talk.
17. **Hotbar and bag:** the hotbar row sits at the bottom centre with icons and counts, the selected slot raised with a yellow frame, the can's water as a bar, and the item's name above the row. Tab (gamepad Y) opens the bag with the clock stopped; moving a stack to another slot works, Esc (B) cancels or closes, and the state comes back after saving and loading.

Put the save folder back afterwards if you want your farm as it was.

## 4. What isn't manual

- **Game rules are tested automatically**, by the `Vestige` automation tests: tile states and growth, tools and seeds, stamina (costs, the zero floor, the slower uses and the refill), the inventory's stacking and saving, the clock, sleeping and passing out, the save rules, content IDs, the include direction between source folders and the rendering settings. A rule is never covered by a manual check alone. If a check here ever finds a rule broken, the fix comes with a test that would have caught it.
- **This document is for what tests can't judge,** and it is kept as short as possible (@DunderGG, 2026-11-13). Before a check lands here, the test author tries an automated test, then checks it itself by running the game off-screen and reading the log or looking at screenshots. What is left for a person is how the game feels in play, whether it is fun or reads well, input on real hardware, approving a new look the first time, and steps only the editor can do. Each check says why it needs a person, and checks marked "(at the smoke test)" can wait for the milestone's smoke test.
- **When a change needs a manual check**, the commit that makes it adds a line to [Pending checks](#2-pending-checks) under a dated heading, with the commit and what to look for. A system that gains lasting behavior also gets a line in the [smoke test](#3-smoke-test).
