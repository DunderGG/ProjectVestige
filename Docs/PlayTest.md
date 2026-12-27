# Project Vestige play-testing

The one place for what to check by hand in the editor.

- **[Before you test](#1-before-you-test)**: building, the automated tests, starting the game and handling saves.
- **[Pending checks](#2-pending-checks)**: what recent changes still need you to look at: feel and looks only, at most three per feature, played together at the end of each milestone.
- **[Smoke test](#3-smoke-test)**: an automated run over every system, then a five-minute pass for looks and feel, before pushing and at the end of each milestone.
- **[What isn't manual](#4-what-isnt-manual)**: what the automated tests cover instead.

---

## 1. Before you test

- **New or moved source files:** regenerate the Visual Studio project files (right-click `Vestige.uproject` in Explorer > Generate Visual Studio project files), so the solution shows them.
- **Building:** an agent working on this PC builds `VestigeEditor` (Development Editor, Win64) and runs the tests before every commit, so after its changes the editor is ready to open; the agent says so. Rebuild yourself only after changing C++ yourself, after pulling code nobody built on this PC, or when the editor says the Vestige module is missing or out of date (answer Yes to rebuild it, no Visual Studio needed). For C++ that adds classes, `UPROPERTY`s or `UFUNCTION`s, close the editor and build in Visual Studio; Live Coding can't add those, it only patches function bodies.
- **Run the automated tests first.** With the editor closed, in PowerShell in the project folder: `Tools\Verify-Vestige.ps1` builds the editor and runs the whole `Vestige` suite, then `Tools\Verify-Vestige.ps1 -Game -Filter Vestige.Smoke` plays the [smoke test](#3-smoke-test)'s rules in an off-screen game on `L_Farm` (no window, no sound, your saves untouched). Each prints a last line starting with `VERIFY: OK` when everything passed. In the editor, Tools > Test Automation, filter on `Vestige` and Start Tests runs the editor suite only; the smoke run needs the off-screen game.
- **Start the game:** open `/Game/Maps/L_Farm` (Content Browser > `Content/Maps`, double-click), then Play (Alt+P) for Play in Editor. For what players get, and for any performance numbers, use the arrow next to Play > Standalone Game instead.
- **Graphics settings (scalability):** the quickest way, which works in Play in Editor and in Standalone Game, is the console ([see below](#1-before-you-test)). While playing, open it, type `scalability 2` and press Enter for High, or `scalability 3` for Epic (0 is Low, 1 Medium). Everything switches at once. The project has no hardware ray tracing at any level; typing `r.RayTracing` on its own prints 0. New players start at **High**. The level viewport keeps its own setting between sessions (its Settings menu > Engine Scalability Settings); the console changes it too.
- **Saves** live in `Saved/SaveGames/`: `Farm.sav` and `Farm2.sav` are the two slots saves alternate between. Before testing anything that writes saves, copy the folder somewhere safe, and copy it back afterwards to get your farm back. The console command `NewGame` replaces the old slots with a day-one morning save once the farm has reopened. You can quit before the first sleep and still load that morning; progress made later in the day is not saved until sleep or the next day. Until the first public build, saves aren't upgraded: when a change makes older saves unreadable, the game says it couldn't read the save and won't save, and `NewGame` starts over.
- **Logs:** Window > Output Log. Each of our systems has its own category (`LogFarm`, `LogVestigeSave`, `LogVestigeFeedback` and the others in [Systems.md, section 21](Systems.md#21-logging)), and each line starts with who wrote it, as in `[FarmGrid_1] AFarmGrid::SpawnTiles: ...`. What each part of a line means (the time, the frame number, the category, the sender) is in [Systems.md, section 21, Reading a line](Systems.md#21-logging). To see only ours, type `LogVestige` or `LogFarm` in the search box, or open the Output Log's **Filters** menu > **Categories** and tick ours. That menu only lists the categories that have written a line since the editor started, so `LogFarm`, which only warns about setup problems, is usually missing from it; the search box always works. To give each category its own colour, open Edit > Editor Preferences > General > Output Log and set **Category Colorization Mode** to **Colorize Whole Line** (chosen 2026-11-02; warnings and errors keep their yellow and red). Both are your own editor settings and aren't committed. To see a system's tracing lines, type `log LogFarm Verbose` in the console (and `log reset` to go back). Note any warning or error even if the game looks fine; the full log of the last run is `Saved/Logs/Vestige.log`.
- **Console**, for `scalability`, `stat fps`, `stat unit`, our developer commands (`NewGame` starts a new game, `SkipDay` sleeps where you stand, `SkipToTime 2130` runs the clock forward to 21:30; [Systems.md, section 19](Systems.md#19-debugging-and-cheats)) and similar commands. While playing, press **§** (the key under Esc on a Swedish keyboard) or the key left of Backspace (´ and `), the US layout's console key. If neither works, press Shift+F1 to free the mouse, click the **Cmd** box at the bottom of the editor (in the Output Log panel, or the status bar at the bottom left), type the command there and press Enter; it goes to the game you are playing. Click back into the game viewport afterwards.

## 2. Pending checks

**The rule for manual checks** (@DunderGG, 2026-11-27): anything a test can check gets an automated test, never a manual check; a manual check covers only feel and looks, at most three per feature; and they are played together in one batched play-test at the end of each milestone, not after every feature, so each new heading says which milestone's play-test it is for. Editor steps a change can't do without a person are asked for in the agent's reply, not listed here.

Checks for recent changes that haven't been confirmed in the editor yet. Each names the commit to look at if something is wrong. When a check passes, tick it (or tell the agent, who ticks it); once every check under a heading has passed, the heading moves to the end of [PlayTestArchive.md](PlayTestArchive.md), unchanged except that its links to this file's own headings (such as `#3-smoke-test`) get the `PlayTest.md` prefix. The agent that edits this file next archives every heading whose checks have all passed, so headings ticked by hand move too. When one fails, write what you saw under it; it is fixed before new work starts.

**Play-test notes** (@DunderGG, since 2026-12-27): he writes what he notices while playing in his own notes document, "Project Vestige play-test notes", which is private and kept outside this repository. An agent working for him finds the link in the project's memory, or asks him for it.

1. **Before a play-test,** the agent adds a session under "New notes": the build, a few questions from the pending checks below, and room for anything else.
2. **While playing,** he writes one line per thing he notices, in any words and any order. `?` marks a question, `+` something to keep.
3. **When he says he is done,** the agent reads the new notes and turns each one into a fix, a tick or a new check in this file, an item in [Roadmap.md](Roadmap.md), or an answer to his question.
4. **Afterwards,** the agent moves the session to "Handled notes" with a table that says where each note went, and leaves his own words under it unchanged.

### The farmhouse from its building kit, 2026-12-27

**For the milestone 2 play-test.** The box house is now a real one, in the same spot: peeling white boards, a teal tin roof with a rusty patch, and an open roof inside (`Build the farmhouse from its kit`). That the walls are closed, the doorway is 1.5 m wide, the bed stands inside with room to turn and nothing else on the farm moved is automated (`Vestige.Level.*` and the script tests).

- [ ] **First look at the house** (why a person: approving a new look): walk round it and into it by day, at sunset (`SkipToTime 1900`) and at midnight. Do the colours and the wear fit the farm, and is Hob easy to see in front of the white wall? Does the roof shimmer as you walk at sunset?
   - @DunderGG, 2026-12-27: the outside walls pass. The inside walls don't: every section shows the same cracks ([roadmap 4.6](Roadmap.md#46-interface-and-input)). The rusty roof sheet didn't either: it stood at the same place on both slopes, so the two sides looked alike. It has moved on one of them (`Move the rusty sheet on the farmhouse's back slope`). Later that day, in the packaged build: no shimmer on the roof at sunset. Still open: Hob in front of the white wall, and the house at midnight.
- [x] **In and out of the door** (why a person: movement and camera feel): walk in, round the room and out again, turning the view as you go. Does the camera behave under the open roof, and does anything jolt or catch at the doorway?
   - @DunderGG, 2026-12-27: the camera behaves.

### The pause menu, 2026-12-27

**For the milestone 2 play-test.** Escape or the gamepad Menu button opens Continue, Settings, Quit to title and Quit to desktop (`Open a pause menu with Continue, Settings and Quit on Escape`, `Quit to the title from the pause menu`). Keys, focus, the clock, the quit question and that quitting saves nothing are automated (`Vestige.PauseMenu.*`, `Vestige.PauseMenuInput.*`). Start the farm in Standalone Game, since Escape ends Play in the editor.

- [x] **In and out of the menu** (why a person: feel and hearing): open the menu with Escape and with the gamepad's Menu button, go into Settings and back, and close it. Does it feel quick, and do the sounds suit the farm as well as the title?
   - @DunderGG, 2026-12-27: it does what he expects with the keyboard and a gamepad. He missed a way back to the title screen, which the menu has since then. He didn't mention the sounds.
- [ ] **The question before quitting** (why a person: tone): choose Quit to title and read the question, then go back and read Quit to desktop's. Is it clear what you would lose, without sounding alarming?
- [ ] **There and back** (why a person: feel and hearing): from the farm, Quit to title, wait a moment, then Continue. Do it twice. After the last press the game waits a quarter of a second, so its sound can finish. Does the step to the title feel quick and clean, or slow? Does the farm's sound stop too abruptly?

### The bag in the HUD's frames, 2026-12-27

**For the milestone 2 play-test.** The grey squares behind the bag's slots are gone, the bag stands in the same cream and brass frame as the cards, and the hotbar stays where it is when the bag opens (`Draw the bag's slots like the hotbar's`). That the slots have no grey button and don't move is automated (`Vestige.Bag.*`). Press Play on the farm.

- [x] **The bag at a glance** (why a person: looks, real keys and pad): open the bag with Tab, then with gamepad Y, and move a stack. Does it look like part of the HUD, and is it clear which slot you are on (dark brown) and which stack you picked up (green)?
   - @DunderGG, 2026-12-27: yes to all, but he would like the dark brown in the yellow of the aiming frame.
- [ ] **The yellow mark** (why a person: approving a new look): the slot you are on now has a yellow line with a thin dark edge instead of dark brown (`Mark the bag's focused slot with the aim's yellow`). Move over the slots, then onto the item in hand and pick up a stack. Is the yellow easy to follow, and do you still see at a glance which item is in hand?

### Hob's real body, 2026-12-24

**For the milestone 2 play-test.** Hob's placeholder cubes are now his textured model, with the same cyan eyes (`Give Hob his real body`). That the model and eye material are on him, with no collision, is automated (`Vestige.Robots.HobsBodyIsTheImportedModelWithNoCollision`, `Vestige.Robots.HobsEyeSlotGlows`). Press Play on the farm; Hob stands by the farmhouse door.

- [ ] **Hob in the game's light** (why a person: looks and first look): walk up to Hob by day and again late at night (type `SkipToTime 2300` in the console), from the Player Start and then at talking distance. Does he look like someone you would talk to, and can you still make him out at night, or are only his eyes left?

### One seed dispenser, 2026-12-24

**For the milestone 2 play-test.** One Sure-Sprout cabinet now sells every seed: R and Q, or the D-pad, step through them, the seed's ripe plant stands in the window, and the card says when it grows. The sprinkler has a Hearthwell cabinet beside it (`Sell every seed from one dispenser`). Stepping, the keys, the hints, buying, the card's texts and that the item fits the window are automated (`Vestige.Shop.*`, `Vestige.Interaction.*`, `Vestige.Smoke.*`). Press Play on the farm; the cabinets stand next to the shipping bin.

- [ ] **The window at a glance** (why a person: looks and first look): by day, step through the four seeds from where you normally stand, then stand right in front. Can you tell which plant is in the window, or does the farmer hide it? Then do it again late at night (type `SkipToTime 2300` in the console): the window has a small warm lamp (`Light the dispensers' windows`). Do you like how bright and how warm it is, by day and at night, and are the window's upper corners light enough?
- [ ] **Finding a seed** (why a person: feel, real keys and pad): without reading this, go to the cabinet and pick the cabbage seeds, once with the keyboard and once with a gamepad. Do you notice the hint under the prompt, and do R and Q (D-pad right and left) feel like the obvious way round?
- [ ] **Replanting and the Sinkwort card** (why a person: tedium and whether the text misleads): buy 10 seeds one press at a time. Is it tedious? Then read the Sinkwort Seeds card: it says when the seed grows but not that it needs contaminated soil. Would you have expected it to grow on your clean field?

### The morning music on real instruments, 2026-12-24

**For the milestone 2 play-test.** The same morning tune now plays on recorded harp, piano and strings (`Play the farm's morning music on recorded instruments`). When it starts, fades and stops is automated (`Vestige.FarmMusic.*`).

- [ ] **The level in the game** (why a person: taste and hearing): sleep and stay on the farm for the first minute of the morning. It is about 3 dB quieter than the old cue. Is it easy to hear over the birds and breeze without getting in the way?


### The title's music and menu sounds, 2026-12-24

**For the milestone 2 play-test.** (`Play a theme on the title`, `Give the title menu its sounds`). Start in Standalone Game on `L_Title`.

- [ ] **Pleasant to stay with** (why a person: listening): stay for three loops (the theme repeats every minute), move through the choices and enter the farm. Can you hear the loop point at 1:00, do the menu sounds grow tiring, and does the change to the farm sound natural?

### The title's buttons and Settings, 2026-12-23

**For the milestone 2 play-test.** (`Give the title its enamel buttons and Settings`). Start in Standalone Game on `L_Title` with a saved farm.

- [ ] **Clear from a distance** (why a person: a real controller and reading distance): from your usual seat, with a gamepad, go to Settings and back, then to New game. Can you always tell what is selected, which day Continue opens, and what Replace would lose?

### The moving title scene, 2026-12-23

**For the milestone 2 play-test.** The windmill, birds and nearest plants now move (`Bring the title screen's windmill, birds and plants to life`), and so do the crops in the field and the farmer's ponytail (`Let wind move the title's crops and hair`), more strongly and with the painted flowers and branches in front (`Make the title's plants move enough to see`). Start in Standalone Game on `L_Title`.

- [ ] **Alive but calm** (why a person: feel and first look): leave the title alone for a minute. Does the view feel alive without pulling your eye from the choices, and do the crops, the sunflowers and the hair look like wind rather than water or rubber, with the crate, fence post and stones beside the big flowers looking still? The two sunflowers by the crate and the two by the table are now held still (`Hold the sunflowers beside the crate still`): do they look natural among the moving plants, or frozen? Then turn on Reduced motion and look at the title again. Does the still view feel complete?

### Title screen painting, 2026-12-23

**For the milestone 2 play-test.** A painting and logo now stand behind the title menu (`Put the painting and logo behind the title menu`).

- [ ] **The painting on your own monitor** (why a person: looks, on real hardware). Open `Content/Maps/L_Title` and choose Standalone Game from the Play menu, fullscreen at your monitor's own resolution. Does the painting look sharp enough, or visibly soft?

### Hob's reminder of crops at risk, 2026-12-23

**For the milestone 2 play-test.** Hob warns near the season's end about crops that can't spare a dry night or can't ripen in time (`Have Hob warn about crops at risk near the season's end`). When each line is due and how often is automated (`Vestige.HobCrops.*`). Setup: press Play on the farm, meet Hob if you haven't, type `SetDay 22` and `AddItem Base.PotatoSeeds 1` in the console, and plant the potato on clean soil near Hob. It is at risk at once; left dry overnight it can no longer ripen.

- [ ] **Noticing the caption while working** (why a person: attention): keep watering and working. Do you see the warning and understand it in time to act, without stopping what you do?
- [ ] **Help or nagging** (why a person: tone and pace): on day 22 also plant a cabbage (`AddItem Base.CabbageSeeds 1`; press again after the planting warning), which can't ripen. Play to day 27, talking to Hob each morning before watering (if he brings up something else, talk to him again), then watering the potato once a day so it stays at risk. Do the reminders feel like help?

### Title screen, 2026-12-22

**For the milestone 2 play-test.** The game opens on Continue, New game and Quit (`Add the Milestone 2 title screen`). Starting Play on the farm in the editor still skips the title.

- [ ] **Choosing a farm with a gamepad** (why a person: first look and real hardware). With a saved farm, open `Content/Maps/L_Title` in the Content Browser and choose Standalone Game from the Play menu. Use the D-pad and A to choose New game. Is it clear which button has focus and what you would lose? Press B to cancel, then choose Continue. Judge whether moving through the choices feels responsive.

<a id="hotbar-tiles-2026-12-18"></a>

### Movement and camera input, 2026-12-20

For the milestone 2 play-test. Commits "Migrate character input to tagged player actions" and "Decouple the player character from the template". The player now owns the camera arm and movement controls.

- [ ] **Control feel** (why a person: real hardware). Walk and turn with WASD and the mouse, then with both sticks. Try a light tilt, release the sticks and jump with Space or gamepad A. Check that walking still eases in, the camera feels familiar and neither stick drifts at rest.

### The hotbar as concept slot tiles, 2026-12-18

For the milestone 2 play-test. Commit "Rebuild the hotbar as concept slot tiles". The hotbar is one tray with a glowing ring on the selected slot (the row stays level), a tab above the frame naming the item in hand with its use key (shown only for a tool, seeds or a placeable), and a bag tab ("Tab Bag", "Y Bag"). The use rule, the keys per device, the long-label wrapping (at most two lines, never reaching the bag tab) and the tab layout are automated (`Vestige.Hotbar.*`, `Vestige.ItemSlot.*`, `Vestige.PlayerCharacter.*`); off-screen captures cover keyboard, gamepad, a long label and the bag open at 1280x800 and 1920x1080.

- [ ] **Ring and tab at a glance** (why a person: a look and a reading-speed judgment): while farming, on keyboard and then on a gamepad, change the item in hand. The selected slot's ring and the tab's name and key should read at once, without looking for them.

<a id="compass-strip-2026-12-17"></a>

### The compass as a 225-degree strip, 2026-12-17

For the milestone 2 play-test. Commit "Rebuild the compass as a 225-degree strip". The compass shows enough of the horizon for four or five direction labels, in a fixed-size frame that scales with the interface scale; the band is centred on where the camera looks, and only the orange marker follows the farmer on screen. Label placement, fading, the behind-the-player rule and the frame width at every scale are automated (`Vestige.Compass.*`, `Vestige.HudLayout.*`); off-screen captures cover north and south at 1280x800 and 1920x1080.

- [ ] **Labels in motion** (why a person: how the fades read while turning): at 1280x800 and on the handheld, turn the camera slowly, then quickly. Labels should fade in and out at the band's ends without popping and stay legible while moving.
- [ ] **One strip** (why a person: a look judgment): the ticks, the panorama's landmarks and the labels should read as one strip, and the band should not crowd the farm.

### UI scale, 2026-12-15

For the milestone 2 play-test. Commit "Add a persistent UI scale setting".

- [ ] **Reading comfort** (why a person: comfortable size on a real display depends on viewing distance and hardware): on the target handheld and PC, choose a comfortable UI scale while farming and navigating menus. Check that the larger HUD still leaves the field easy to see and the slider feels controllable.

<a id="hud-layout-2026-12-14"></a>

### HUD visual pass, 2026-12-16

For the milestone 2 play-test. Commits "Refine HUD illustrations" and "Improve HUD presentation after play-test". The compass panorama and farm vignette have more detail. Only the status card's lamp carries state (the zero-stamina warning); the compass, hotbar and target tubes are static frame art since "Remove the compass, hotbar and target lamp states", and the compass itself is checked under [its own heading](#compass-strip-2026-12-17). Automated tests cover layout and the stamina lamp. Off-screen captures cover 1280x800, 1920x1080 and representative longer text.

- [ ] **Readability on the intended screens** (why a person: reading comfort on the actual display): at 1280x800, 1920x1080 and on handheld hardware, glance between the compass and farm while walking and turning. Check the refreshed horizon and farm pictures remain recognizable and the direction labels and marker stay legible.
- [ ] **Visual balance** (why a person: the weight of the frames and cues in motion): walk and turn the camera, switch between the watering can and seeds, and check that the compass, hotbar and corner cards leave enough of the farm visible. The corner cards are smaller since "Author the HUD card layout in WBP_Hud" (they were a quarter of the screen's height): look at them on the handheld in particular.
- [ ] **Cue and reading pace** (why a person: the pulse's feel; since "Pulse the stamina lamp while stamina is zero"): use up all stamina and keep farming for half a minute. The slow swell of the lamp on the status card's left edge, about once every 2 seconds, is noticeable without nagging.

### The farm's ground is a Landscape, 2026-12-11

For the milestone 2 play-test. Commits "Add the farm's Landscape in place of the blockout floor", "Scatter dead grass over the Landscape" and "Improve landscape ground material detail". The grey blockout floor is replaced by a Landscape (a heightfield with four paint layers: dust, dead grass, path dirt, rubble), flat over the whole full farm and rolling gently out to 200 m. The flatness, the heights, the collision, the layer names and the Nanite build, the dead grass's settings and budget, the grass types stored in the map and the grass growing at High are automated (`Vestige.Level.*`, `Vestige.Rendering.*` and `Vestige.Ground.*`). Dead grass (two small tuft meshes, thinning out to 40 m) grows on the dead-grass layer, never on the field, the yard or around the farmhouse.

- [ ] **The ground's look** (why a person: first look at the finished ground, a judgment of colour and style): in Play in Editor at High, then Low, look around the farm at `SkipToTime 1200` and at `SkipToTime 1800`. Dust, paths and rubble should read as a worn wasteland around a kept yard; the field should stand out from its surroundings; grain and flecks should read up close but stay subtle from the player camera; and the colour variation should show no visible tiling or repeated pattern, near or far.
- [ ] **The land beyond the farm** (why a person: whether it reads as natural land, a look judgment): walk to the farm's edge and look out past the boundary. The gentle rolls should look natural, and the flat farm should read as land waiting to be reclaimed rather than a table top.
- [ ] **The dead grass while walking** (why a person: how it reads and moves past you, a look judgment): walk from the farmhouse out across the land in daylight, at High and at Low. It should read as dead grass, not as withered crops, and as it thins out there should be no visible line or popping where it ends, about 40 m away.

### Licensed PBR detail on farm ground, 2026-12-12

For the milestone 2 play-test. Commits "Add licensed PBR detail to farm ground", "Add gravel detail to the farm road" and "Reduce off-path gravel sampling cost on the farm". Off-screen captures and the material import script check the graph, texture settings, and dry/wet × clean/contaminated states; a person checks how the surfaces read in the camera and lighting.

- [ ] **Landscape surface detail** (why a person: close and player-camera look): at High and Low at `SkipToTime 1200`, inspect the Landscape from the player start and up close. Dust, dead grass, and rubble should stay distinct; fine Brown Mud detail should help the ground read, while the `PathDirt` road, routes and service pad should show Gravel Floor against their surroundings. Neither texture should tile obviously, and the farm should still read as worn, not paved.
- [ ] **Tilled soil state and cues** (why a person: how wetness, contamination, and crops read together): look at clean and contaminated tilled field tiles in both dry and wet states, with crops at their working distance and once close. Wet soil should read as damp without lacquer-like highlights; dry should remain visibly lighter and more matte; cracks, crop bases, and the ripe-crop cue should remain easy to pick out.

### Dry soil and thirsty crops, 2026-12-25

For the milestone 2 play-test. Commit "Make dry soil and thirsty crops read as dry". It replaces the paler look of 2026-12-13, which failed ("It is very hard to read them as 'dry'"). Dry tilled soil is now pale and cracked, and a dry crop lies at about half its height in a dull olive. Which crops are thirsty, the height, and what the materials read are automated (`Vestige.FarmTileLooks.*`, `Vestige.FarmFieldMeshes.*`); that dry tiles differ from watered, withered, ripe and contaminated ones was checked in off-screen shots.

- [ ] **Which crops still need water** (why a person: whether it reads at a glance, in motion): in Play in Editor at High, plant a few rows and water about half. Walk away and turn round. Can you point at the crops that still need water without walking up to them, and does the dry part look thirsty rather than dead?

### The prompt and outline on what the interact key would use, 2026-12-25

**For the milestone 2 play-test.** The "F ..." prompt moved off the card in the lower right corner and now stands at the thing the key would use (`Show the interact prompt at its target`), and that thing gets a yellow line round it (`Outline what the interact key would use`; a ripe tile keeps only its frame). When the two show and hide, which meshes are outlined, the fade, what the prompt reads, that it stays on screen and clear of the HUD, and that F waits out a tool use are automated (`Vestige.FocusMarker.*`, `Vestige.FocusPrompt.*`, `Vestige.PromptPlacement.*`, `Vestige.HudLayout.*`, `Vestige.Smoke.*`). Press Play on the farm.

- [ ] **The outline in motion** (why a person: first look, and whether it holds still to the eye): stand at a seed dispenser, move the camera round it with the mouse and walk about it, once by day and once at night (press the console key below Esc and type `SkipToTime 2300`). Is the line steady, easy to see and not in the way, also where the farmer stands in front of it? Then the same at Hob, whose thin parts would shimmer first.
- [ ] **The prompt while working** (why a person: feel, real hardware): harvest a row of ripe crops with F (grow them with `SkipDay`), and use a seed dispenser with a gamepad or on the handheld. Does the prompt keep up as you move from tile to tile, is it in the way, and does it read well?

### The bed's waking pause and longer messages, 2026-12-26

**For the milestone 2 play-test.** After a new day starts, the bed doesn't offer Sleep for 3 seconds (`Sleep once when the bed is pressed twice`), and a message now stays longer the longer its text is, 3 to 8 seconds (`Keep longer messages on screen longer`). The times, which message goes first, and that a second press ends no second day are automated (`Vestige.Rest.*`, `Vestige.HudMessages.*`, `Vestige.HudSettings.*`, `Vestige.Smoke.*`). Press Play on the farm.

- [ ] **Waking up** (why a person: feel): sleep in the bed in the farmhouse, then press F a few times at once, as an impatient player would. Does one night pass, and does the bed offer Sleep again soon enough that it never feels stuck?
- [ ] **Reading the messages** (why a person: feel): play a morning: sleep, fill the can, water, then try the hoe away from the field. Can you finish reading each message before it goes, and do the longer ones pile up or stay in the way?

### Aiming by looking, 2026-12-26

**For the milestone 2 play-test.** While the farmer stands still, turning the view now picks the tile or thing, and he turns to it when you press E or F (`Aim at tiles by turning the view while standing still`). A quick press on another tile during a swing is remembered (`Remember a press made during a tool use`). Walking and taps aim as before. The angles, the held key, what gets picked and when he turns are automated (`Vestige.ViewAim.*`, `Vestige.TileTargeting.*`, `Vestige.Farming.*`, `Vestige.Smoke.*`). Press Play on the farm.

- [x] **Picking a tile** (why a person: feel, real mouse and stick): stand in the field and till, then water, the tiles around you without walking, with quick presses, once with the mouse and once with a gamepad. Does the frame go where you look, without jumping when you only glance, and does every press count? Then hold E, look round and let go: is it all right that the frame waits and then jumps to where you look? And tap sideways to pick a tile and look around a little: does it keep your tile long enough?
   - @DunderGG, 2026-12-27: "the aiming feels good." He didn't say whether he also tried a gamepad.
- [ ] **Looking at things** (why a person: feel): stop near Hob, the bed and a seed dispenser and look from one side to the other. Is it clear in time what F will use, without looking at the card in the lower right corner?
- [x] **Turning to work** (why a person: looks): in the field, orbit the camera until you see his face, then press E on the tile behind him. Does he get round in time for the hit, and does it look natural? Try the tiles beside him too.

### Editor chores

Changes only the editor can make safely. None are open: the earlier ones (re-saving the template Blueprints, moving `BP_FarmTile` and the materials with redirectors fixed, the Android File Server token) are done and recorded in [RoadmapArchive.md, Housekeeping](RoadmapArchive.md#3-housekeeping). After an editor chore, run the [smoke test](#3-smoke-test).

## 3. Smoke test

Run it before pushing and at the end of each milestone, and after any editor chore. It has two parts.

**The automated run, first.** `Tools\Verify-Vestige.ps1 -Game -Filter Vestige.Smoke` (a few minutes, [Before you test](#1-before-you-test)) starts new games on the real `L_Farm` and plays what used to be most of this list, checking every result: the start (day 1 at 06:00, the HUD texts, the starting bag, no `LogVestige*` or `LogFarm` errors), the start point and the farm's edge, every tool with its messages and stamina, growing and harvesting, staying up past midnight and passing out at 06:00, saving in bed and loading again, the season change, seeds and the season, withering, the well, the prompt at what F would use, selling, stepping through the seed dispenser and buying, contamination, the talks with Hob and his trust, the bag and the settings screen. The tests are in `Source/Vestige/Tests/VestigeSmokeTests.cpp`. If it fails, the failed test's name says which part broke; tell the agent and skip the manual part until it is fixed.

**The manual part, about five minutes** in `L_Farm`, in Play in Editor at High, only for what a test can't judge. Back up `Saved/SaveGames/` first; the console commands are in [Before you test](#1-before-you-test).

1. **Starting and the HUD:** a new game (`NewGame`) shows the farmhouse, Hob and the field in view; the farm has a low visible edge all round, the ground is worn dust, paths and rubble on gently rolling land rather than a grey slab, and the farmhouse door leads straight into the room with the bed. The hotbar sits at the bottom centre with icons and counts, the selected slot raised with a yellow frame, the can's water as a bar and the item's name above the row, and the HUD reads well at a glance.
2. **Farming feel:** till, plant and water a few tiles. Each tool's swing looks right, the farm changes when the tool meets the soil, the legs keep walking, and the soil darkens visibly with each watering. A ripe crop (`SkipDay` a few times) has a soft warm rim that pulses, fainter at night. Harvest's leaves and, at night, watering's drops are still easy to see (the faintest bursts at the 2026-12-10 play-test).
3. **Day and night:** `SkipToTime 1900` and let the clock run (about one hour every 40 seconds). The sunset is warm, the night is properly dark with faint moonlight and stars, the farmhouse room is dark except for its warm light, and nothing lights the yard through the walls.
4. **Highlight:** walk along the field edge and turn. The frame is easy to see by day and at night, and with a sprinkler selected the ghost and the coverage outline are easy to tell apart from the mark on an occupied tile. Facing Hob, the bed or a dispenser puts a steady yellow line round it, with the key prompt at it.
5. **Looks of the farm's state:** the magenta cracks of the contaminated columns (dense on the two far columns, sparse on the four middle ones) read clearly, and after a sale the Coins line counts up with soft ticks, half a second after the morning message. Filling the can at the well makes a splash.
6. **Hob:** talk to Hob. The meeting reads well, each of its three replies gets a fitting answer, and the talk box is easy to read.
7. **Settings and sound:** in a standalone game, the gamepad Menu button opens the pause menu, and Settings in it opens the settings. Each volume step is heard, the window mode changes after Apply and its keep-or-revert question, and after a restart the values are the same and the game greets you with "Welcome back. ..." (the automated run can't start the game from a save).
8. **Performance:** `stat fps` and `stat unit`. In a busy part of the farm, by day and by night, the frame stays under 16.6 ms (60 fps), and sleeping shows no visible hitch ([Architecture.md, section 10](Architecture.md#10-performance-by-design)). Play in Editor adds its own cost, so check a doubtful number in Standalone Game. For a hitch on the new day, start the game with `-trace=default` and open the trace in Unreal Insights (`Engine\Binaries\Win64\UnrealInsights.exe`): `UVestigeClockSubsystem::StartNextDay` shows the whole new day, with the tiles, the save and the load inside it.
9. **Input on real hardware:** play a minute with a gamepad: the hotbar, Y for the bag, moving a stack and B to close all feel natural.

Put the save folder back afterwards if you want your farm as it was.

## 4. What isn't manual

- **Game rules are tested automatically**, by the `Vestige` automation tests: tile states and growth, tools and seeds, stamina (costs, the zero floor, the slower uses and the refill), the inventory's stacking and saving, the clock, sleeping and passing out, the save rules, content IDs, the include direction between source folders and the rendering settings. A rule is never covered by a manual check alone. If a check here ever finds a rule broken, the fix comes with a test that would have caught it.
- **This document is for what tests can't judge,** and it is kept as short as possible (@DunderGG, 2026-11-13). Before a check lands here, the test author tries an automated test, then checks it itself by running the game off-screen and reading the log or looking at screenshots. What is left for a person is how the game feels in play, whether it is fun or reads well, input on real hardware, approving a new look the first time, and steps only the editor can do. Each check says why it needs a person, and checks marked "(at the smoke test)" can wait for the milestone's smoke test.
- **When a change needs a manual check**, the commit that makes it adds a line to [Pending checks](#2-pending-checks) under a dated heading, with the commit and what to look for. A system that gains lasting behavior gets a test in `Vestige.Smoke` for its rules, and a line in the [smoke test](#3-smoke-test)'s manual part only for its looks or feel.
