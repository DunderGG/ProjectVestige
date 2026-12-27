# Project Vestige play-test archive

Play-test headings whose checks have all passed, moved unchanged from [PlayTest.md, section 2](PlayTest.md#2-pending-checks) (or with checks dropped because tests replaced them, as the heading's note says), oldest first: the record of what was checked by hand and what was seen. Open checks stay in `PlayTest.md`.

### Code clean-up, 2026-10-29

- [x] **Sleep and passing out** (758f81c, 9d77ee1): N starts the next day. Letting the clock reach 02:00 passes the farmer out into the next day.
- [x] **Key hints** (6805d86, 812ea57): the bottom line reads "1 Hoe   2 Seeds   3 Watering Can   4 Hand   |   E Use tool   |   N Sleep   |   F9 New game". The tool names come from the tool data assets.
   - This works, but we need a much better toolbar.
- [x] **Clock** (812ea57): the status line shows the day, a 24-hour clock in 10-minute steps and the tool in hand.
- [x] **Counts** (812ea57): planting lowers the seed count by one, and harvesting a ripe crop raises the harvest count by the crop's yield. Both update at once.
- [x] **Old save** (9cdf0ac, 8fff295): your existing save loads with its day, inventory and planted crops. A save from before 2026-10-29 is copied to `Farm_Version0.sav` first. Each new day saves to whichever of `Farm.sav` and `Farm2.sav` doesn't hold the newest save.
- [x] **Lighting** (42f3a44): at High and at Epic, days look as before and nights are properly dark. Epic may differ slightly, since only Epic uses hardware ray tracing now. **How: while playing, open the console (§, or see [Before you test](PlayTest.md#1-before-you-test)), type `scalability 2` for High, look at a day and a night, then `scalability 3` for Epic and look again ([Before you test](PlayTest.md#1-before-you-test)).** Let the clock run to get from day to night; sleeping (N) brings back the morning.
- [x] **Content validation** (139e88d): right-click `Content/Farm` > Validate Assets reports no errors, and the Output Log at editor start has no "is used by more than one asset" error.

### Smooth turning, 2026-10-30

Replaces the tap to turn, walking and feel checks of the tile targeting change, after @DunderGG's notes that turns snapped round and the farmer stood still before walking. Walking now eases in over 0.25 s from a press, and every turn goes through the movement component at 540 degrees per second (GameDesign.md, section 6). Both are @DunderGG's tuning from play.

- [x] **Tap** (a3e118b): a quick tap of W, A, S or D turns the farmer smoothly toward that tile, with no pop, and he moves no more than a few centimetres. The frame moves to the neighbouring tile in that direction, and after a tap he is still on his own tile.
- [x] **Walking** (a3e118b): holding a key walks at once, with no pause before he starts, and the frame stays one tile ahead in the direction of travel.
- [x] **No double turn** (a3e118b): turn the camera to an angle to the field (about 30 degrees) and tap or walk. The farmer turns once, without snapping one way and sliding back.
- [x] **Settling** (a3e118b): after walking at an angle and letting go, he finishes turning to face the framed tile.
- [x] **Tuning** (a3e118b): if a tap moves too far or the walk feels slow to start, change Move Ramp Seconds on `BP_Farmer` in `Content/Farm/Blueprints` (Details panel, Farming > Input; lower walks sooner, higher keeps taps smaller). If turns feel slow or too snappy, change Rotation Rate Z on its Character Movement component (Details panel, select CharacterMovement, Character Movement (Rotation Settings)). Note the values that feel right.
   - @DunderGG tuned them in play on 2026-10-30 (300 degrees per second and 0.5 s felt heavy; 540 and 0.25 feel good), and they are now the C++ defaults. Still open for more tuning.

### Message boxes, 2026-10-30

Replaces the earlier messages check (c87081e), after @DunderGG's note that messages stacked in one box read like a log.

- [x] **Separate boxes** (826f80b): every message shows in a small box of its own, stacked above the key hints with a gap between them. Sleeping shows "You slept. Day N begins." and "Game saved." as two boxes.
- [x] **Own timers** (826f80b): each box fades in, stays about three seconds and fades out on its own. Use a tool, wait a second and use it again: the first box fades a second before the second.
- [x] **At most three** (826f80b): with three boxes showing, a fourth message pushes out the oldest. Tilling and planting quickly is the easiest way to get there.

### Unreal Engine 5.8.4 build, 2026-10-30

The project now builds only with 5.8. The rest of the upgrade (assets, rendering, documents) is in [RoadmapArchive.md, section 4.1, Engine](RoadmapArchive.md#41-foundations).

- [x] **Editor start** (674adff): double-clicking `Vestige.uproject` opens the 5.8 editor straight away, with no "Target Upgrade Required" or "missing modules" prompt, and the Output Log at start has no `LogVestige` errors.
- [x] **Walking** (de2e2c2): a tap of W, A, S or D still turns the farmer with barely a step, and holding a key walks as before.
- [x] **Visual Studio plugin** (ae539f7): with the Development Editor configuration, open `Source/Vestige/Player/VestigePlayerCharacter.h` and, if needed, Project > Rescan UE Blueprints. After a minute, grey hints such as "1 derived Blueprint" appear above `UCLASS`, `UPROPERTY` and `UFUNCTION` lines, and `Vestige.uproject` still has `"Optional": true` on the plugin.
   - Works once Tools > Options > Text Editor > CodeLens > Show Unreal Engine Blueprints References (C++) is ticked; it was off. Visual Studio's own asset reader logs "Unexpected EOF" for some assets during the rescan, which doesn't affect the hints.

### Source folders, 2026-10-30

- [x] **Solution** (adef4a7): after regenerating the project files, the solution shows `Core`, `Content`, `Time`, `Farming`, `Save`, `Player`, `UI`, `Template` and `Tests` under `Source/Vestige`.
- [x] **Editor start** (adef4a7): the editor opens `L_Farm` with no errors about missing classes, and the farmer Blueprint (`Content/ThirdPerson/Blueprints/BP_ThirdPersonCharacter`), `BP_FarmTile`, the crops and the tools open normally.

### Tile highlight material, 2026-10-31

After the upgrade to 5.8 the frame drew dark, because its engine material wasn't flagged for instanced meshes and 5.8 draws the default grey material instead. It now uses `Content/Farm/Materials/M_TileHighlight`, made by script, so the editor hasn't shown it yet.

- [x] **Bright frame** (a397e1c): in Play in Editor and in Standalone Game, the frame around the targeted tile is bright yellow by day and still clearly visible at night, as before the upgrade.
- [x] **No warning** (a397e1c): the Output Log (Window > Output Log) has no "missing usage flag" warning after playing.
- [x] **Asset** (a397e1c): `M_TileHighlight` opens in the material editor with Blend Mode Opaque, Shading Model Unlit and Usage > Used with Instanced Static Meshes ticked, and the editor doesn't ask to save it.

### Inventory, 2026-10-31

Seeds and harvests are now items in an inventory on the player state. `BP_PlayerState` was made, and `BP_ThirdPersonGameMode` and `BP_Farmer` were changed, by a headless editor script, so the editor hasn't shown them yet. Back up `Saved/SaveGames/` first: your save is upgraded to version 2 on the first new day.

- [x] **Old save** (a3ace26): pressing Play loads your farm, and the HUD's inventory line reads "Bag: Turnip Seeds N   Turnip M" with the seed and harvest counts you had. Sleep once: the game saves, and stopping and playing again brings the same bag back.
- [x] **New game** (a3ace26): F9 starts with "Bag: Turnip Seeds 10".
- [x] **Planting and harvesting** (a3ace26): planting lowers the seeds by one; harvesting a ripe turnip adds a Turnip stack (or raises it). With no seeds left, the seeds tool says "Out of seeds." and the Turnip Seeds entry disappears from the line.
- [x] **Assets** (a3ace26): `Content/Farm/Blueprints/BP_PlayerState` opens; its **Inventory** component shows Slot Count 24 and Starting Items with `FarmItem:Base.TurnipSeeds` × 10. `BP_ThirdPersonGameMode` shows Player State Class `BP_PlayerState`. `BP_Farmer`'s **Farming** component shows Seed Item Id `FarmItem:Base.TurnipSeeds`, and its picker lists only items. None of them asks to be saved when you close it.
- [x] **Solution** (a3ace26): after regenerating the project files, the solution shows the new `Inventory` folder under `Source/Vestige`.

### Vestige rename, 2026-11-01

The general C++ types lost their `Farm` prefix (`AFarmHUD` is now `AVestigeHUD`, `AFarmerCharacter` is `AVestigePlayerCharacter`, the full list is in the Architecture decision log). The level, `BP_Farmer` and the tool and item assets still name the old classes until they are saved, and `[CoreRedirects]` in `Config/DefaultEngine.ini` map them. A headless check loaded them all without warnings, and the tests load a save that names the old classes, but the editor hasn't shown them yet. Back up `Saved/SaveGames/` first.

- [x] **Solution** (74bff97): regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files). The solution lists the renamed files (`Player/VestigePlayerCharacter.h`, `UI/VestigeHUD.h`...) and no `FarmHUD` or `FarmDayCycle` files.
- [x] **Old save** (74bff97): pressing Play loads your farm as you left it: the day, the clock, the bag and the tiles. Sleep once; stopping and playing again brings the same farm back.
- [x] **Assets** (74bff97): `BP_PlayerCharacter` opens and compiles without errors, and its Class Settings show Parent Class `Vestige Player Character`; its components include **Rest** (`Vestige Rest Component`) and **Character Movement** (`Vestige Character Movement Component`). In `L_Farm`, the day cycle actor shows class `VestigeDayCycle` with its settings as before. `DA_Tool_Hoe` and `DA_Item_TurnipSeeds` open with their values. The Output Log has no "Failed to load" or "can't find class" lines after opening them and playing. If the editor asks to save any of them, saving is fine: they then store the new names.
- [x] **Settings** (74bff97): Edit > Project Settings > Game lists **Vestige HUD** (no more Farm HUD) with the same values.
- [x] **Asset types** (1849c74): the tool, item and crop assets, `BP_PlayerCharacter` and `BP_PlayerState` were re-saved by script with the new types. `BP_PlayerCharacter`'s **Farming** component shows Toolbar Ids `VestigeTool:Base.Hoe` to `VestigeTool:Base.Hand` and Seed Item Id `VestigeItem:Base.TurnipSeeds`; `BP_PlayerState`'s **Inventory** shows Starting Items `VestigeItem:Base.TurnipSeeds` × 10; `DA_Crop_Turnip` shows Harvest Item Id `VestigeItem:Base.Turnip`. Each picker still lists only its own kind of asset, and none of them asks to be saved when you close it.
- [x] **Season tags** (1849c74): `DA_Crop_Turnip`'s Seasons picker offers `Vestige.Season.Spring` to `Vestige.Season.Winter`.
- [x] **Content folder** (35975de): our assets were moved by script from `Content/Farm` to `Content/Vestige`, with the same subfolders; `L_Farm` and `BP_ThirdPersonGameMode` were re-saved to point at them. The Content Browser shows `Content/Vestige` and no `Farm` folder (if an empty one shows, right-click `Content` > Fix Up Redirectors in Folder, then delete it). The grid in `L_Farm` still spawns `BP_FarmTile` tiles with the soil meshes, and the targeted tile's frame is bright yellow. Right-click `Content/Vestige` > Validate Assets reports no errors.
- [x] **Player Blueprint** (c101b8f): `BP_Farmer` is now `Content/Vestige/Blueprints/BP_PlayerCharacter` (renamed by script, no redirector left), with Parent Class `Vestige Player Character`. `BP_ThirdPersonGameMode` shows Default Pawn Class `BP_PlayerCharacter`, and pressing Play spawns the player as before.
- [x] The [smoke test](PlayTest.md#3-smoke-test).

### Stamina, 2026-11-01

The player now has stamina, through the Gameplay Ability System (Systems.md, section 9). Using a tool is an ability: a use that changes the farm costs the tool's Stamina Cost (hoe and watering can 2, seeds and hand 1, out of 100), and every use takes the tool's Use Seconds (0.4 s) before the next one can start, twice as long at zero stamina. Sleeping refills stamina, and the save stores it. `DA_AbilitySet_Player` was made and `BP_PlayerState` and the four tool assets changed by a headless editor script, so the editor hasn't shown them yet. Back up `Saved/SaveGames/` first: your save is upgraded to version 3 on the first new day.

- [x] **Editor start** (1bfe8f1): the editor opens without asking to enable a plugin or rebuild, and the Output Log at start has no errors from `LogAbilitySystem` or `LogVestige`. Edit > Plugins shows **Gameplay Abilities** enabled.
- [x] **HUD** (1bfe8f1): under the status line, the HUD reads "Stamina 100 / 100". Tilling a tile drops it to 98 at once.
- [x] **No cost for nothing** (1bfe8f1): watering bare grass or using the hand on an unripe crop shows its message and leaves stamina where it was.
- [x] **Use time** (1bfe8f1): E uses the tool once per press (holding it does nothing more). Pressing it quickly uses the tool about twice a second, no faster: presses that come too soon are ignored. Walking isn't slowed while a use is under way. Say if 0.4 s feels sluggish or too quick: it is Use Seconds on each tool asset in `Content/Vestige/Tools` (Details panel, Farming).
   - Corrected 2026-11-01: this check first said holding E repeats the use. It doesn't: E is bound to the press only, and the agent wrote the check wrong.
- [x] **Out of stamina** (1bfe8f1): keep tilling and watering until the HUD reads "Stamina 0 / 100". The message "You're out of stamina. Everything takes longer until you sleep." appears once, the tools still work, each use now takes about twice as long, and stamina stays at 0.
- [x] **Sleep** (1bfe8f1): sleeping (N) brings the HUD back to "Stamina 100 / 100", and so does passing out at 02:00.
- [x] **Saving** (1bfe8f1): spend some stamina, then stop and play again: stamina is full, because the game saves at the start of each day, after sleeping. Your old save loads with full stamina.
- [x] **Assets** (1bfe8f1): `Content/Vestige/Abilities/DA_AbilitySet_Player` opens with Attribute Sets `VestigeStaminaSet` and Abilities `VestigeGameplayAbility_UseTool`. `BP_PlayerState` shows Ability Sets with `DA_AbilitySet_Player`, and its components include **AbilitySystem**. `DA_Tool_Hoe` shows Stamina Cost 2 and Use Seconds 0.4. None of them asks to be saved when you close it.
- [x] **Tuning** (1bfe8f1): over a few in-game days, say whether 100 stamina and these costs feel right: running out should happen on a busy day, not every day. Tell the agent the numbers you settle on.
- [x] **Solution** (1bfe8f1): after regenerating the project files, the solution shows the new `AbilitySystem` folder under `Source/Vestige`.

### Blueprint extension points, 2026-11-01

Blueprints, and later mods, can now hear of a new day, a harvest and a tool use ([Architecture.md, section 12](Architecture.md#extension-points-today)). The tests check that the events fire; these checks are for how they look in the editor. Don't save the Blueprints you try them in: close them with Don't Save.

- [x] **Events in the Details panel** (7e84ca8): open `BP_PlayerCharacter` (`Content/Vestige/Blueprints`), select **FarmingComponent** in the Components panel, and scroll the Details panel to Events: **On Crop Harvested** and **On Tool Used** are listed with a + button. Pressing + on On Tool Used adds an event node with **Tool** and **Tile** pins.
- [x] **Content ID** (7e84ca8): drag from the Tool pin and search "Get Content Id"; the node is there. Wire it into a Print String from the On Tool Used node, compile and play: tilling grass prints `Base.Hoe`, watering bare grass prints nothing. Harvesting a ripe crop with the hand also fires **On Crop Harvested**.
- [x] **New day** (7e84ca8): in the same Event Graph, right-click and search "Get Day Cycle", drag from its return value and search "Assign On New Day" (or "Bind Event to On New Day"). Wire it from Event BeginPlay to a Print String of the Day, compile and play: sleeping (N) prints 2. Close the Blueprint with Don't Save afterwards.

### Interaction and the bed, 2026-11-01

The player now sleeps in a bed, by walking up to it and pressing **F** ([Systems.md, section 7](Systems.md#7-interaction)). N stays as a test key that skips to the next day anywhere. The tests check the rules (focus, the first option, the bed sleeping the player, the ability); these checks are for how it looks and feels. The commit is the one titled "Add the interaction interface and a bed to sleep in".

- [x] **The bed**: a placeholder bed (a flat grey box, 2 m long) lies lengthwise along the near edge of the field, to the left of where the farmer starts, outside the tiles. The farmer can't walk through it.
- [x] **Prompt**: walking up to the bed shows a box reading "F Sleep" below the middle of the screen. It appears when the farmer is about a step from the bed, not from across the field, and disappears again when he walks away. Say if the reach feels too short or too long: it is Interaction Radius on the farmer's **Interaction** component (100 cm), and the bed's Interaction Volume box.
- [x] **Sleeping**: pressing F by the bed starts the next day at 06:00 with "You slept. Day 2 begins.", full stamina and "Game saved.", the same as N did. F away from the bed does nothing.
- [x] **Key hints**: the bottom line reads "... | E Use tool | F Interact | N Skip day (test) | F9 New game".
- [x] **Tool by the bed**: standing on the edge tile next to the bed, facing into the field, the prompt shows and E still uses the tool on the framed tile, not the bed. (Moved 2026-11-01: the bed first stood too far from the field to test this.)
- [x] **Assets**: `DA_AbilitySet_Player` lists `VestigeGameplayAbility_Interact` under Abilities, and `Content/Vestige/Blueprints/BP_Bed` opens with a cube **BedMesh** and an **InteractionVolume** box. Project Settings > Engine > Collision lists an Object Channel **Interactable** (default response Ignore) and a preset **VestigeInteractable**. None of them asks to be saved when you close it.
- [x] **Solution**: after regenerating the project files, the solution shows the new `Interaction` folder under `Source/Vestige`.

### Logging, 2026-11-02

Our log lines are now split into one category per system, and each line starts with its sender and function ([Systems.md, section 21](Systems.md#21-logging)). The tests check the line format and that no code logs around the macro; these checks are for the Output Log itself. The commit is the one titled "Split the log into a category per system with a sender macro".

- [x] **Colours**: with Category Colorization Mode set as in [Before you test](PlayTest.md#1-before-you-test), `LogFarm`, `LogVestigeSave`, `LogVestigeFeedback` and the others each show in their own colour. Say which mode you settle on.
   - Chose the mode "Colorize whole line"
- [x] **Lines**: playing a day and sleeping shows `LogVestigeFeedback` lines such as `[L_Farm] UVestigeFeedbackSubsystem::Notify: Game saved.`, and a load at Play shows `LogVestigeSave: [VestigeSaveSubsystem_0] UVestigeSaveSubsystem::LoadFarm: Loading day ...`. No line shows `{` braces or a field name instead of its value.
- [x] **Filters**: after a Play, the Output Log's Filters > Categories menu lists `LogVestigeSave` and `LogVestigeFeedback`, and ticking only `LogVestigeSave` hides the feedback lines. `LogFarm` and the other categories appear in the menu only once they have written a line, which they don't in a level that is set up right. (Corrected 2026-11-02: this check first said to tick `LogFarm`.)
- [x] **Console**: `log list` in the console lists our categories, and `log LogVestigeSave Warning` hides the save's `Loading day` line on the next Play (`log reset` brings it back).
- [x] **Solution**: after regenerating the project files, each layer folder shows its new log header (`Farming/FarmLog.h`, `Save/VestigeSaveLog.h` and so on) and `Core/VestigeLog.h`.

### Out of stamina on the HUD, 2026-11-02

The stamina line turns red while the player is out of stamina. The HUD follows the set's out-of-stamina tag, so it changes colour exactly when the "You're out of stamina" message appears. The commit is the one titled "Show the stamina line in red while out of stamina".

- [x] **Red at zero**: keep tilling and watering until the HUD reads "Stamina 0 / 100". The line turns red at the same moment as the out-of-stamina message, and stays red while you keep working.
- [x] **White again**: sleeping (F at the bed, or N) brings the line back to white with "Stamina 100 / 100".
- [x] **Colour**: say if the red is hard to read on the dark backdrop, or too loud. It is `VestigeHudStyle::Warning` in `UI/VestigeHudWidget.cpp`.

### Late nights, 2026-11-02

The late-night rules from [GameDesign.md, section 5](GameDesign.md#5-time-days-and-seasons): no pass-out at 02:00, a stamina drain from midnight, and exhaustion after going to bed at 00:00 or later. The tests cover the rules; these checks are for how they feel and read. The commit is the one titled "Add the late-night rules: drain, exhaustion and warnings". Back up `Saved/SaveGames/` first: your save is upgraded to version 4 on the first new day. To get to the night quickly, lower Real Seconds Per Game Hour on the `VestigeDayCycle` in `L_Farm` for the session (Details panel, Farming > Time), and put it back afterwards.

- [x] **Warnings**: at 22:00 a message says it's getting late, and at 00:00 one says it's past midnight and stamina drains until you sleep.
- [x] **Drain**: after midnight the stamina number counts down by itself, about 10 per game hour, even standing still. It stops at 0, the line turns red, and the out-of-stamina message appears once.
- [x] **Late bed**: sleeping (F at the bed, or N) after midnight shows "You slept. Day N begins.", then "You went to bed late and wake up exhausted.", then "Game saved.". The HUD reads "Stamina 75 / 100   Exhausted", and the drain has stopped.
- [x] **Early bed**: the next night, sleeping before midnight shows "A good night's sleep. You're no longer exhausted." and the HUD reads "Stamina 100 / 100" without "Exhausted".
- [x] **All night**: staying up until 06:00 starts the next day where the farmer stands, with "You stayed up all night. Day N begins." and the exhausted message. Nothing jumps: the sun rises as the new day starts.
- [x] **Saving**: go to bed late, then stop and play again: the HUD still says "Exhausted", with 75 stamina.
- [x] **Feel**: say whether 10 per game hour pushes you toward bed without feeling harsh, and whether 75% is enough of a cost. Both are settings on `BP_PlayerCharacter`'s **Rest** component (Details panel, Farming > Rest), as are the warning and late-night hours.

### Holding E, 2026-11-02

Holding E keeps using the tool: the next use starts when the last one has finished or when the framed tile changes, and only if it would change that tile. The tests cover the rule; these checks are for the feel. The commit is the one titled "Repeat the tool use while E is held".

- [x] **A row**: with the hoe, hold E and walk along a row of grass. Every tile you pass is tilled, one "Tilled the soil." message each, and walking doesn't need to stop.
- [x] **Quiet skips**: hold E with the hoe while standing still facing a tile you just tilled. Nothing more happens and no message repeats. Walk on with E still held, and the next grass tile is tilled.
- [x] **The press says why**: press E once facing tilled soil with the hoe. "Only grass can be tilled." shows once, not again while you hold E.
- [x] **Release**: let go of E halfway along a row. The use under way finishes, and no tile after it changes.
- [x] **Watering and planting**: holding E with the watering can waters a row of tilled soil, and with the seeds plants a row until the seeds run out, then stops quietly.
- [x] **Speed**: say whether walking with E held outruns the 0.4 s use (tiles left behind unworked). If so, the use time or the walk speed needs tuning.

### Slower walk while holding E, 2026-11-03

After @DunderGG's play-test: the farmer walks at half speed while E is held, so a row is worked evenly. The tests check the speed; these checks are for the feel. The commit is the one titled "Walk at half speed while E is held".

- [x] **Slower**: holding E while walking along a row moves at about half speed, and every tile of the row is worked. Letting go brings back the normal walk at once.
- [x] **No E, no change**: walking without E, and jumping or falling with E held, feel as before.
- [x] **Feel**: say if half is too slow or not slow enough. It is Tool Use Speed Scale on `BP_PlayerCharacter`'s **CharacterMovement** component (Details panel, Farming > Movement).

### No tools in the air, 2026-11-03

After @DunderGG found that jumping got round the slower walk: tools don't work while the farmer is in the air, a held E carries on when he lands, and a jump with E held is slowed like the walk. The tests cover the rules. The commit is the one titled "Keep tools on the ground".

- [x] **Jumping**: hold E with the hoe and jump along a row of grass. No tile changes while he is in the air, and the tile he faces when he lands is tilled.
- [x] **No speed-up**: with E held, jumping along the row is no faster than walking it.
- [x] **Press in the air**: press E once during a jump without holding it. Nothing happens, and no message shows.

### Tile highlight material from the Blueprint, 2026-11-03

The frame's material, `M_TileHighlight`, is now set on `BP_PlayerCharacter`'s highlight component (by script) instead of in C++. The test checks the Blueprint has it; these checks are for how it looks. The commit is the one titled "Set the tile highlight material on the player Blueprint".

- [x] **Asset**: open `Content/Vestige/Blueprints/BP_PlayerCharacter`, select its **TargetHighlight** component: Highlight Material is `M_TileHighlight` (Details panel, Farming > Visuals). The Blueprint doesn't ask to be saved when you close it.
- [x] **Frame**: in Play in Editor the thin yellow frame around the target tile (the tile itself doesn't change color) is a flat, bright yellow, in daylight, in shadow and at night alike: its material is unlit, so light and shadow don't darken it, and the Output Log has no "No Highlight Material" warning and no "missing usage flag".

### Details categories, 2026-11-03

The general types' settings moved out of the `Farming` categories into ones named for their topic; the farm types (tiles, grid, crops, the farming component and the highlight) keep `Farming`. Only display names changed, so nothing needs saving. The commit is the one titled "Name the general types' Details categories by topic".

- [x] **Sky lighting**: the `VestigeSkyLighting` (until 2026-11-05 `VestigeDayCycle`) in `L_Farm` shows its settings under **Lighting** only (Night Post Process too). It had a **Time** category for the sunrise and sunset hours until they moved to the clock settings on 2026-11-05.
- [x] **Player Blueprint**: in `BP_PlayerCharacter`, Move Ramp Seconds is under **Input** with the template's input actions, the **Rest** component's hours and drain under **Rest**, and the **CharacterMovement** component's Tool Use Speed Scale under **Movement**.
- [x] **Assets**: a tool data asset shows **Content**, **Tool** and **Visuals**; an item shows **Content**, **Item** and **Economy**; a crop shows **Content** and **Farming** with Growth, Harvest and Visuals.
- [x] **Blueprint menus**: in any Blueprint's graph, right-click and search: Get Vestige Clock is there (it replaced Get Day Cycle on 2026-11-04), Get Content Id under **Content**. In Add Component, the Vestige Rest component is listed under **Rest**.

### Test keys as console commands, 2026-11-04

F9 (new game) and N (skip day) are no longer keys: they are the console commands `NewGame` and `SkipDay`, which only development builds have. The tests check the commands exist on the game's player controller and that `SkipDay` starts the next day; these checks are for the console and the keys. The commit is the one titled "Move the test keys F9 and N into a cheat manager".

- [x] **Key hints**: the bottom line ends "... | E Use tool | F Interact", with no N or F9. Pressing N or F9 in the game does nothing (F9 may still take an editor screenshot).
- [x] **SkipDay**: open the console ([Before you test](PlayTest.md#1-before-you-test)), type `SkipDay` and press Enter. The next day starts as it does in the bed: "You slept. Day 2 begins." and "Game saved." The console's suggestions should list `SkipDay` and `NewGame` as you type them.
- [x] **NewGame**: back up `Saved/SaveGames/` first. Type `NewGame`: the map reopens on day 1 at 06:00 with the starting bag.

### Save versions restart, 2026-11-04

The save upgrades are gone and the save version starts again at 1, so your current farm (a version 4 save) can't be loaded any more. The tests cover what loading decides; these checks are for the real files. The commit is the one titled "Delete the old save versions and their upgrades".

- [x] **Old save refused**: before deleting anything, press Play. The game says "The save is from a newer version of the game. It is kept as it is, and the game won't save until you start a new game." and the Output Log has a `LogVestigeSave` error naming slot `Farm` and version 4. Sleeping doesn't save.
- [x] **Delete the development saves**: run the console command `NewGame` (it deletes `Farm.sav` and `Farm2.sav`), then stop the game and delete the old upgrade backups `Farm_Version0.sav`, `Farm_Version2.sav` and `Farm_Version3.sav` from `Saved/SaveGames/` by hand. Nothing makes backups any more.
- [x] **New save round trip**: play from day 1, plant and water a tile, sleep ("Game saved."), stop and play again: "Welcome back. Day 2." with the bag, the tool in hand, the stamina and the tile as you left them. `Saved/SaveGames/` holds only `Farm.sav` (and `Farm2.sav` after a second night).

### Benchmark field, 2026-11-04

The console command `BenchmarkField` makes the farm a field of ripe crops for the performance baseline. The tests cover that every tile gets a ripe crop and that an unknown crop changes nothing; these checks are for how it looks and plays. The commit is the one titled "Measure the first performance baseline".

- [x] **Field**: back up `Saved/SaveGames/` first. Press Play, open the console and type `BenchmarkField 20 Base.Turnip`. The 8 by 8 field becomes a 20 by 20 field of ripe turnips with the same corner, and the frame around the targeted tile follows you across it.
- [x] **Harvest**: the hand tool harvests the ripe turnips, and the bag fills as usual.
- [x] **Back to normal**: type `NewGame`. The map reopens on day 1 with the normal 8 by 8 grass field.

### Sun in steps, 2026-11-04

The sun (and the moon at night) now turns in quarter-degree steps instead of every frame, so the shadows it casts stay cached between steps. The tests cover the steps and that a new day moves the sun at once; these checks are for how it looks. The commit is the one titled "Turn the sun in small steps".

`L_Farm`'s day cycle runs a game hour in about 1.5 seconds, which turns the sun every few frames anyway. To see the steps at the normal pace, select the `VestigeDayCycle` in `L_Farm` and set **Real Seconds Per Game Hour** (Details panel, **Time**) to 40 for these checks, then set it back without saving the level, or tell me if 40 should stay.

- [x] **Midday shadows**: press Play and watch the farmer's and the crops' shadows for a game hour around midday. They creep along as before, with no visible jumps or flicker.
- [x] **Sunrise, sunset and moonlight** (2026-11-05: @DunderGG saw small jumps at 0.25 and 0.1 degrees with the clock at 40 seconds per game hour; 0.05 looks smooth and is now the default): watch the long shadows just after 06:00, before 20:00, and the moon's shadows after 20:00. They move in small hops about every half second. Say whether the hops are noticeable; if they are, lower **Sun Step Degrees** on the `VestigeDayCycle` (Details panel, **Lighting**) and tell me which value looks smooth.
- [x] **Smooth fades**: the warm sunrise colour, the evening dimming and the darkening into night still fade without steps.
- [x] **New day**: sleep in the bed. The morning starts with the sun at its sunrise position at once, not turning there over a few seconds.

### No hardware ray tracing, 2026-11-04

Hardware ray tracing is off for the whole project, so Epic now lights the farm with software Lumen like High does. The test `Vestige.Rendering.HardwareRayTracingIsOff` covers the setting; these checks are for how it looks. The commit is the one titled "Turn off hardware ray tracing".

- [x] **Editor start**: the first time you open the editor after this change it recompiles shaders, which can take a while (the count is at the bottom right). After that, the Output Log has no warnings about ray tracing.
- [x] **High**: press Play, open the console and type `scalability 2`. A day and a night look as before, and the nights are still properly dark.
- [x] **Epic**: type `scalability 3` and look at a day and a night again. Epic may look a little different from before, mostly in shadowed corners and reflections, since it no longer uses hardware ray tracing. Say if anything looks worse than High or clearly worse than it used to.

### Cheaper clouds below Epic, 2026-11-04

The volumetric clouds take fewer samples at High, Medium and Low, set in `Config/DefaultScalability.ini`. The tests cover the settings for each level; these checks are for how the clouds look while they move, which screenshots can't show. The commit is the one titled "Make the volumetric clouds cheaper below Epic".

- [x] **High**: press Play, open the console and type `scalability 2`. Watch the clouds through a morning and an evening, turning the camera now and then. They look as before, perhaps a little grainier at the edges, with no flicker, crawling noise or smearing when the camera turns. Say if it bothers you; High can take more samples.
- [x] **Medium and Low**: type `scalability 1`, then `scalability 0`, and look again. The edges are grainier; the clouds shouldn't flicker or break up.
- [x] **Back to Epic**: after Low, type `scalability 3`. The clouds are smooth again, as before this change.

### Clock and fields in the game instance, 2026-11-04

The clock and the farm moved out of the level into the game instance; the grid, its tiles and the day cycle's lighting now only show them. The rules are covered by tests; these checks are for the editor and play. The commit is the one titled "Move the clock and the farm data into the game instance".

- [x] **Leftover nodes** (done by @DunderGG, 2026-11-05): open `BP_PlayerCharacter`. It shows compile errors from the Print String nodes left from the extension point checks (Get Day Cycle, Bind Event to On New Day, Print String in the Event Graph). Delete those nodes, compile and save. This also finishes the housekeeping item in [Roadmap.md, section 3](Roadmap.md#3-housekeeping). Until then the test `Vestige.Farming.AFullBagLeavesTheCropInTheGround`, the first to load the Blueprint, fails on the compile errors.
- [x] **Old save refused**: press Play. The HUD says the save couldn't be read and saving is off (the save version is now 2). Type `NewGame` in the console; the map reopens on day 1.
- [x] **Clock settings**: Project Settings > Game > **Vestige Clock** shows Real Seconds Per Game Hour (40), Day Start Hour (6) and Day End Hour (30). The sky lighting actor in `L_Farm` (`VestigeDayCycle` until 2026-11-05) shows only **Lighting**; since 2026-11-05 the sunrise and sunset hours are in the clock settings (see Sky lighting, 2026-11-05). The clock now runs at 40 seconds per game hour; `slomo 20` in the console speeds it up for testing. Tell me if L_Farm's old fast clock should come back as the project setting.
- [x] **Grid**: the `FarmGrid` in `L_Farm` shows **Field Id** `Base.Farm` under **Farming**.
- [x] **A day of farming**: till, plant and water a few tiles, sleep, and check that the watered crops grew and the soil dried, as before. Stop, press Play again: the field, the day and the time come back from the save.
- [x] **Pause**: with the clock running, open the pause or console with the game paused (`pause` in the console). The clock on the HUD stops, and runs again after `pause` once more.
- [x] **New game**: after a few days, `NewGame` reopens the map on day 1 at 06:00 with grass everywhere.
- [x] **Benchmark field**: `BenchmarkField 20 Base.Turnip` still makes a 20 by 20 field of ripe turnips.

### Jump to a time, 2026-11-06

The console command `SkipToTime` runs the clock forward to a time today, for checks at a time of day. The tests cover reading the time, after midnight, refusing earlier or unreadable times, and that the hours passed are broadcast; these checks are for the console. The commit is the one titled "Add a console command to jump to a time of day".

- [x] **Evening**: press Play, open the console and type `SkipToTime 1930`. The HUD clock shows 19:30 and the light turns warm and dims toward 20:00. `SkipToTime 1800` afterwards does nothing and the Output Log says the clock only runs forward.
- [x] **Late night**: type `SkipToTime 2359`. The 22:00 warning shows; a minute later the midnight warning shows and stamina starts to drain. `SkipToTime 559` takes you to just before 06:00, where the day ends as if you had stayed up.

### Save registry, 2026-11-06

Every owner now saves its own part under a key through the save registry, the save is read once per game, and the player's data crosses a map change. The tests cover the registry's rules, an outdated or newer part, unknown parts being kept, a new game, and the player's bag, stamina, exhaustion and tool surviving the map being reopened; these checks are for the real files and a real map change. The commit is the one titled "Save the game through a registry of owners".

- [x] **Old save refused once**: press Play with your current save (version 2). The game says "The save couldn't be read. It is kept as it is, and the game won't save until you start a new game." and the Output Log has a `LogVestigeSave` warning that slot `Farm` holds an older save, version 2. Then type `NewGame` in the console: the map reopens on day 1 with the starting bag.
- [x] **Round trip**: plant and water a tile, choose the watering can, use some stamina, and sleep ("Game saved."). Stop and press Play again: "Welcome back. Day 2." with the bag, the watering can in hand, the stamina and the tile as you left them, and no "Some saved things..." message. The Output Log has a `LogVestigeSave` line "Loaded day 2 from save slot ... 6 parts".
- [x] **Reopening the map keeps the day**: mid-morning, after tilling a few tiles and changing the bag, type `open L_Farm` in the console. The map reopens at the same time of day (it doesn't jump back to the morning's save), the tiles you tilled since the morning are still tilled, and the bag, stamina and tool in hand are as they were. You start at the player start, which is expected.
- [x] **Exhaustion and the late night cross a map change**: go to bed after midnight (`SkipToTime 0030`, then the bed) so the next day starts exhausted, then type `open L_Farm`: the HUD still shows "Exhausted". Then `SkipToTime 0030` and `open L_Farm` again: stamina keeps draining in the reopened map.
- [x] **No reload on a new game**: type `NewGame`, play until the first night and sleep: "Game saved." shows and `Saved/SaveGames/` gets a new `Farm.sav`.

### Game mode and player controller, 2026-11-06

The game mode and the player controller are ours now (`Game/` in the source, `BP_GameMode` and `BP_PlayerController` in `Content/Vestige/Blueprints`), and the template's Blueprints and `Content/ThirdPerson/` are gone. The game mode starts the next day when the clock says the day has ended; the bed only asks the clock to end it. The tests cover the day's end with and without a body, the messages, exhaustion and the save; these checks are for the editor, input and a packaged build. The commit is the one titled "Give the game its own game mode and player controller".

- [x] **Editor start**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files), since `Game/` is new and the template's game mode and controller files are gone. Open the editor: the Output Log has no "Failed to load" or "can't find" line for `BP_ThirdPersonGameMode` or `BP_ThirdPersonPlayerController`. Project Settings > Maps & Modes shows **Default GameMode** `BP_GameMode`, and its **Selected GameMode** shows **Player Controller Class** `BP_PlayerController`, **HUD Class** `VestigeHUD`, **Player State Class** `BP_PlayerState` and **Default Pawn Class** `BP_PlayerCharacter`. `L_Farm`'s World Settings have no **GameMode Override**.
- [x] **Controls**: press Play. Walking, the mouse turning the camera, jumping, the farming keys (1 to 9, E) and F all work as before (the moving and looking keys now come from `BP_PlayerController`'s **Default Mapping Contexts**, `IMC_Default` and `IMC_MouseLook`). The HUD shows as before. Typing `SkipDay` in the console still works.
- [x] **Going to bed**: in the evening, use the bed: "You slept. Day 2 begins." and "Game saved.", stamina full. After midnight (`SkipToTime 0030`, then the bed): "You slept. Day 3 begins.", then "You went to bed late and wake up exhausted.", then "Game saved.", stamina at 75%.
- [x] **Staying up**: `SkipToTime 559` and wait a moment: at 06:00 "You stayed up all night. Day N begins." and the exhausted message, and the clock runs again from 06:00.
- [x] **Rest on the player state** (commit "Move the rest component to the player state"): open `BP_PlayerState` (`Content/Vestige/Blueprints`): its Components panel lists **Rest**, with **Late Warning Hour** 22, **Late Night Hour** 24, **Late Night Drain Per Game Hour** 10 and **Exhausted Refill Fraction** 0.75 under **Rest**. `BP_PlayerCharacter` no longer lists **Rest**, and opening it shows no warning about a missing component. In Play, the 22:00 and midnight warnings, the drain, the bed and the exhaustion work as in the checks above.
- [x] **Packaged build**: package a Development build (as for the benchmark) and start it: it opens `L_Farm` with the HUD, the farmer and working controls, so the packaged game uses `BP_GameMode`.

### Tools as abilities, 2026-11-07

Each tool's behaviour is now its own gameplay ability, named on the tool asset and granted while the tool is in hand; holding E repeats inside that ability ([Systems.md, section 9](Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system)). A headless editor script set the four tool assets and `DA_AbilitySet_Player`, so the editor hasn't shown them yet. Look at the commit "Make each tool's behaviour its own gameplay ability" if something is wrong.

- [x] **Assets**: open `Content/Vestige/Tools/DA_Tool_Hoe`: under **Tool**, **Ability** is `FarmGameplayAbility_Till` (Seeds `FarmGameplayAbility_Plant`, Watering Can `FarmGameplayAbility_Water`, Hand `FarmGameplayAbility_Harvest`), and there is no **Action** any more. `Content/Vestige/Abilities/DA_AbilitySet_Player` lists only `VestigeGameplayAbility_Interact` under Abilities. Right-click `Content/Vestige/Tools` > Validate Assets: no errors.
- [x] **Each tool as before**: the hoe tills, the seeds plant and use a seed, the watering can waters, the hand harvests a ripe crop, with the same messages and the same stamina costs (hoe and watering can 2, seeds and hand 1). A use that changes nothing ("Only grass can be tilled.") costs nothing.
- [x] **Holding E**: hold E with the hoe and walk along a row: each grass tile you reach is tilled, one use every 0.4 s, and nothing is posted for tiles already tilled. Releasing E stops it. Pressing E again quickly, while the last use is finishing, carries on.
- [x] **Jumping**: jump with E held over grass: nothing is tilled in the air, and the tile in front is tilled when you land.
- [x] **Switching tools**: hold E with the hoe on a row, then press 3: the repeat stops, and the watering can starts on the next press of E. Switching right after a use and pressing E at once waits for that use's 0.4 s first.
- [x] **Print String**: the tests' log shows `LogBlueprintUserMessages: [BP_PlayerCharacter_C_0] DA_Tool_Hoe` on every tool use, which looks like a Print String on **On Tool Used** in `BP_PlayerCharacter`. If it was only for checking the event, remove it, since it shows on screen in development builds.

### Stamina effects as GE_ assets, 2026-11-07

The four stamina effects are now gameplay effect Blueprints in `Content/Vestige/Abilities/`, named by a new game data asset, `Content/Vestige/DA_GameData`, that the asset manager loads at startup ([Systems.md, section 9](Systems.md#9-abilities-attributes-and-effects-gameplay-ability-system), effects as `GE_` assets). A temporary headless commandlet made the five assets, so the editor hasn't shown them yet. Look at the commit "Make the stamina effects GE_ assets" if something is wrong.

- [x] **Startup**: the Output Log at editor start has no "The game data ... didn't load" error (search for `LogVestigeContent`).
- [x] **Game data**: open `DA_GameData`: under **Stamina**, the four effects are `GE_StaminaCost`, `GE_StaminaRefill`, `GE_LateNightDrain` and `GE_Exhausted`. Right-click `Content/Vestige` > Validate Assets: no errors.
- [x] **The effects**: open each and look at its Class Defaults. `GE_StaminaCost`: Duration Policy Instant, one modifier on `VestigeStaminaSet.Stamina`, Add, Set By Caller with the tag `Vestige.Data.StaminaCost`. `GE_StaminaRefill`: Instant, Override, `Vestige.Data.StaminaRefill`. `GE_LateNightDrain`: Infinite, Period 1, **Execute Periodic Effect On Application** unticked, Add, `Vestige.Data.StaminaDrain`. `GE_Exhausted`: Infinite, no modifiers, and under Components a **Grant Tags to Target Actor** component that adds `Vestige.State.Exhausted`. Close them without saving unless something is wrong.
- [x] **Stamina as before**: tool uses cost the same (hoe and watering can 2, seeds and hand 1). `SkipToTime 2330`, then let the clock pass midnight: the stamina counts down, about 10 per game hour. Sleep (bed or N) after midnight: you wake at 75 and "Exhausted". Sleep before midnight the next night: full stamina, and the exhaustion goes.
- [x] **Tuning in the editor**: set `GE_LateNightDrain`'s Period to 2, play past midnight: the stamina now drops every 2 seconds, still about 10 per game hour. Set it back to 1 (or don't save).
- [x] **Packaged build**: package a Development build and play past midnight: stamina drains and tools still cost stamina, so the cook included `DA_GameData` and the effects.

### The hotbar, 2026-11-07

The toolbar is now the bag's first nine slots: keys 1 to 9 select a slot, and the item in it is in hand. The hoe and the watering can are items, an empty slot (or a turnip) is the hand, which harvests, and seeds plant from the stack in hand. The aim moved into a targeting component of its own ([Systems.md, section 8](Systems.md#8-inventory-and-items), the hotbar). A temporary headless commandlet made `DA_Item_Hoe` and `DA_Item_WateringCan`, added a tool fragment to `DA_Item_TurnipSeeds` and set `BP_PlayerState`'s starting items and `BP_PlayerCharacter`'s Hand Tool Id, so the editor hasn't shown them yet. An older save has a version 1 bag, which is left out: you start with the new starting items, and the Output Log says "The saved Base.Inventory is version 1, older than this build's 2" once. Look at the commit "Make the toolbar the inventory's hotbar" if something is wrong.

- [x] **Assets**: open `Content/Vestige/Items/DA_Item_Hoe`: Content Id `Base.Hoe`, Display Name "Hoe", Max Stack Size 1, and under Fragments a **Vestige Tool Fragment** with Tool Id `VestigeTool:Base.Hoe` (`DA_Item_WateringCan` the same with `Base.WateringCan`). `DA_Item_TurnipSeeds` has its seed fragment and a tool fragment with `VestigeTool:Base.Seeds`. `BP_PlayerState`'s **Inventory** has the starting items Hoe 1, Turnip Seeds 10, Watering Can 1, and `BP_PlayerCharacter`'s **Farming** has Hand Tool Id `VestigeTool:Base.Hand` and no Toolbar Ids or Seed Item Id. Right-click `Content/Vestige` > Validate Assets: no errors.
- [x] **New game**: `NewGame`. The status line ends in "Hoe", the bag reads "Bag: Hoe 1   Turnip Seeds 10   Watering Can 1", and the key hints read "1 Hoe   2 Turnip Seeds   3 Watering Can   |   E Use tool   |   F Interact" (or with your other action hints).
- [x] **Selecting**: 1, 2 and 3 put the hoe, the seeds and the watering can in hand: the status line and the mesh in the farmer's hand cxhange with each. 4 shows "Empty hand" and no mesh.
- [x] **Each tool as before**: the hoe tills, the seeds plant, the watering can waters, and with 4 (the empty hand) E harvests a ripe crop, with the same messages and stamina costs. The harvested turnips land in slot 4 (the first empty slot), so a "4 Turnip" hint appears and slot 4 still harvests.
- [x] **The last seed**: plant until the seeds run out. After the last one the status line shows "Empty hand", the 2 hint disappears and the farmer's hand empties; the next E with 2 does what the hand does.
- [x] **Holding E with seeds**: with 2 seeds left, hold E with the seeds and walk along two tilled tiles: both are planted, then the repeat stops quietly.
- [x] **Can you tell how to harvest?** Empty slots have no hint, and the 4 Hand hint is gone. Play a little as a new player would: is it clear that an empty slot (or holding a crop) harvests? Write what you think; a hint for the hand can come with the UMG hotbar.
   - No, it wasn't clear (@DunderGG, 2026-11-07). Harvesting moved to F, with a prompt on the ripe crop: [Harvesting with F](#harvesting-with-f-2026-11-07) below.
- [x] **Saving**: select the watering can (3), sleep in the bed, stop and play again: the watering can is still in hand.

### Harvesting with F, 2026-11-07

Facing a ripe crop now shows "F Harvest", and F harvests it whatever is in hand; E only uses the item in hand, and an empty hand does nothing ("Nothing in hand to use."). What F uses is what the farmer faces: a ripe tile in front of him, or the bed when he looks at it ([Systems.md, section 7](Systems.md#7-interaction), harvesting with F). The farming component's Hand Tool Id is now Harvest Tool Id; a redirect in `DefaultEngine.ini` and a temporary commandlet carried `BP_PlayerCharacter`'s value over. Look at the commit "Harvest ripe crops with F" if something is wrong.

- [x] **Asset**: `BP_PlayerCharacter`'s **Farming** shows Harvest Tool Id `VestigeTool:Base.Hand`, and the Output Log at editor start has no warning about it.
- [x] **The prompt**: grow a crop until it's ripe (water it and `SkipDay`). Facing it, the prompt reads "F Harvest"; facing an unripe or empty tile, there's no prompt. The prompt appears within a moment of turning to the crop and goes as soon as you've harvested.
- [x] **Harvesting**: F harvests the ripe crop with the hoe, the seeds or nothing in hand: the turnips go in the bag, the tile is tilled soil again, and the stamina drops by 1.
- [x] **E with nothing in hand**: select an empty slot and press E: "Nothing in hand to use.", nothing changes, and holding E doesn't slow the walk.
- [x] **Next to the bed**: walk along the field edge past the bed with an unripe crop in front of you and press F: nothing happens (you don't sleep). With a ripe crop in front of you, beside the bed, F harvests. Turn to face the bed: the prompt reads "F Sleep", and F sleeps.
- [x] **Walking**: with a row of ripe crops, walk along it and press F as you pass: each time the crop in front of you is harvested (holding F doesn't repeat yet).

### Feedback reports, 2026-11-08

Gameplay no longer writes the player's messages: it reports what happened as a tag, and the HUD shows the text `DA_FeedbackResponses` (`Content/Vestige/UI`) gives it ([Systems.md, section 15](Systems.md#15-visual-effects-and-feedback), feedback reports). The texts are the same as before. The commit is the one titled "Report feedback as tags and let the HUD pick the text".

- [x] **Solution**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files): the solution lists `UI/VestigeFeedbackResponses.h` and `.cpp`.
- [x] **Quiet work**: hold E with the hoe across a row of grass, then plant, water and harvest it. No message shows for any use that worked.
- [x] **Reasons**: one press of E shows its reason once for each of these: the hoe on tilled soil ("Only grass can be tilled."), the watering can on grass ("Nothing to water here."), seeds on grass ("Seeds need empty tilled soil."), an empty hotbar slot ("Nothing in hand to use."), and any tool facing away from the field ("Stand facing a farm tile."). F on a ripe crop with a full bag shows "No room in your bag." and the crop stays. Holding E on such a tile shows the reason once, not again and again.
- [x] **Day and stamina**: sleep: "You slept. Day N begins." shows, and "Game saved." no longer does. (Passed; @DunderGG then gave the row the text "Game Saved!", which shows after it.) Running out of stamina, 22:00, midnight and waking exhausted show their messages as before, and a Play with a save shows "Welcome back. Day N."
- [x] **Log**: the Output Log, filtered on `LogVestigeFeedback`, shows a line per report such as `UVestigeFeedbackSubsystem::Report: Vestige.Feedback.Day.Slept Day=2`, also for the save (`Vestige.Feedback.Save.Saved`), which showed nothing on screen until @DunderGG gave it a text.
- [x] **Edit without a build**: open `DA_FeedbackResponses` (`Content/Vestige/UI`), give the `Vestige.Feedback.Save.Saved` row the text "Game saved.", save and Play, then sleep: the text shows. Put it back afterwards, or tell the agent to keep it. (Kept as "Game Saved!", 2026-11-08.)
- [x] **Missing row**: remove the `Vestige.Feedback.Farm.CantWater` row, Play and water grass: nothing shows, and the Output Log has a `LogVestigeFeedback` warning naming the tag and `DA_FeedbackResponses`. Close the asset without saving.
- [x] **No grid**: in a level without a `BP_FarmGrid`, Play: no message on screen, and the Output Log warns that the level has no FarmGrid.

### Content catalogue, 2026-11-08

Content is loaded once per game by the new content catalogue (`UVestigeContentCatalog`, [Systems.md, section 2](Systems.md#2-content-and-the-asset-manager)) instead of by the inventory, the farming component and the field one by one. Nothing should look or play differently. The commit is the one titled "Load content once in a shared content catalogue".

- [x] **Solution**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files): the solution lists `Content/VestigeContentCatalog.h` and `.cpp` and `Tests/VestigeContentCatalogTests.cpp`.
- [x] **Start**: Play. The Output Log, filtered on `LogVestigeContent`, has one line "Loaded 9 content definitions." and no warning or error; the HUD shows the hoe in hand and the bag as before.
- [x] **Tools and crops**: till, plant, water and harvest with each tool, and switch through the hotbar: the held meshes show, the turnip shows its growth stages, and nothing hitches when a tool first comes into hand.
- [x] **Saved field**: with turnips growing, sleep, stop and Play again: the crops come back at their stages, and the Output Log has no warning about a missing crop.
- [x] **Benchmark**: the console command `BenchmarkField 8 Base.Turnip` fills the field with ripe turnips at once, as before.
- [x] **A new item in the editor**: duplicate `DA_Item_Turnip`, give the copy the Content Id `Test.Turnip2`, save, and Play: the log says "Loaded 10 content definitions.". Delete the copy afterwards.

### Late-night drain on game time, 2026-11-11

After midnight stamina now drains a little every game minute, following the clock, instead of once per real second ([CodeReview.md, M7](Reviews/CodeReview.md#m7--game-time-events-run-on-real-time)). The commit is the one titled "Drain stamina on the clock's game minutes".

- [x] **The effect asset**: open `Content/Vestige/Abilities/GE_LateNightDrain`. Its Duration Policy is **Instant**, it has one modifier (Stamina, Add, Set By Caller `Vestige.Data.StaminaDrain`), and **Compile** shows no warning or error.
- [x] **Steady drain**: Play, run `SkipToTime 2355` in the console and watch the stamina line. Nothing drains before 00:00; after it the number falls by about 1 every 6 game minutes (about every 4 real seconds), and the "past midnight" message appears at 00:00 as before.
- [x] **A skip drains**: from 00:00 run `SkipToTime 0300`: stamina drops by about 30 at once, and the clock shows 03:00.
- [x] **Slomo**: after midnight run `slomo 4`: the clock and the drain both go four times as fast, so stamina still falls about 10 per game hour. `slomo 1` afterwards.
- [x] **Sleep stops it**: go to bed after midnight. You wake exhausted at 75%, and stamina doesn't fall during the new day.
- [x] **Output Log**: no warning or error from `LogFarm` or `LogGameplayEffects` during the night.

### Potato and cabbage, 2026-11-13

Two more crops with their own meshes and materials, and their seeds in the starting bag (hotbar keys 4 and 5): "Add potato and cabbage crops to the starting seeds". The rules (growth, harvest, stamina, the five starting stacks, valid data) are automated tests; these checks are only for how it looks and feels. Start with the console command `NewGame`.

- [x] **Each stage reads** (why a person: a new look the first time): till a few tiles, plant a potato (4), a cabbage (5) and a turnip (2) and water them. The seedlings are visible from where you stand. Step days with `SkipDay`, watering each time: every new shape is clearly different from the one before, the cabbage's blue-green seedling and early shapes especially. Check dry and watered soil and at night (`SkipDay` to dusk, or wait). No crop, at any stage, shows the grey default material (the tests check the materials, but not how they draw in the game).
- [x] **The early nights show growth** (why a person: feel, it is what the last play-test failed on): after 2 watered sleeps the cabbage has visibly grown; after 4 watered sleeps the potato and the cabbage have each changed visibly at least 3 times (counting each new shape). A tile left dry doesn't change.
- [x] **Ripe is unmistakable** (why a person: a new look the first time): each ripe crop reads as ripe at a glance, and the ripe potato's tubers read as potatoes, not pebbles.
- [x] **Five-slot hint row** (why a person: HUD as seen): the bottom line names all the hotbar keys ("1 Hoe   2 Turnip Seeds   3 Watering Can   4 Potato Seeds   5 Cabbage Seeds") and stays readable in the window.
- [x] **A full first day** (why a person: feel): till, plant and water all 16 seeds on day 1. It leaves about 20 stamina, which should feel like a full day's work, not a chore and not too easy.

### 28-day season, 2026-11-14

The calendar has four seasons of 28 days. The HUD's status line shows the season and the day counting up, for example "Spring, Day 3   06:40   |   Hoe", and the morning message gives the days left and says once when a season changes: "Add a 28-day season with the date and days left on the HUD" (8600bb0) and "Count the HUD date up and give one morning message on a season change", which moved the days left into the message and fixed the double message on a season's first morning. The date maths, which message each kind of morning gets, its values and the `SetDay` command are automated tests, and the agent looked at the HUD and the morning messages off-screen on spring 3, spring 28 (the last day) and summer 1: one message each morning, such as "You slept. Spring is over, and summer has begun. 27 days left." on summer 1. These checks are only for how it reads and feels. `SetDay <day>` jumps the calendar without growing crops or saving, so plant first if you want crops in the test, and sleep once to save.

- [x] **Reads at a glance** (why a person: HUD as seen, feel): on spring 1 work a bit, then glance at the top-left status line ("Spring, Day 1"). Can you read the date without looking for it, and is the line too long beside the clock and the item in hand?
- [x] **Planning near the end** (why a person: feel): run `SetDay 23` in the console, then sleep in the bed each evening up to day 27 and read the morning message ("You slept. Spring, day 24 begins. 4 days left."). Does the countdown in the message make you weigh what to plant, and does it reach you without the HUD showing it? (Nothing happens at the season's end yet except the change of season, so this tells whether the countdown is useful or just noise.)
- [x] **The change of season** (why a person: feel, how the messages read): run `SetDay 27` and sleep: the morning says "You slept. Spring, day 28 begins. It's the last day of spring.". Then sleep again: one message, "You slept. Spring is over, and summer has begun. 27 days left.", then "Game Saved!". Is that one message enough to notice the season change, and did spring feel like it ended? (This decides whether the end-of-season recap is needed.) (at the smoke test)

### Out-of-season seeds and the late-planting warning, 2026-11-19

Planned commit: "Refuse out-of-season seeds and warn before planting too late". Seeds are refused outside spring, a planting that can't ripen before the season ends is warned about once per crop per day (press again to plant anyway), and a seed in hand shows its days to ripen on the status line. The rules, the reason order, the texts' numbers (1 day / 8 days) and that a warning is not repeated are automated tests; these checks are for how it reads and feels. `SetDay <day>` jumps the calendar (a 28-day spring: day 20 has 8 days left).

- [x] **The hand label** (why a person: HUD as seen, first look): on spring 1 select the cabbage seeds (key 5 or the number of their hotbar slot). The status line reads "Cabbage Seeds (10 days to ripen)" style. Does it read as growth time, not as a count of seeds, and is the line too long beside the date, the clock and the stamina at 1920x1080? (If too long the fallback is "(10 days)".)
   - The UI needs a rework when we have the functionality implemented anyway.
- [x] **The warning and the second press** (why a person: feel): run `SetDay 20`, till a tile, select cabbage seeds and hold E. One warning appears ("These seeds need 10 days to ripen, but only 8 days are left before summer. Press again to plant anyway."), nothing is planted, and holding does not plant. Release and press E again: the seed goes in with no message. Does the warning get noticed, and does "Press again to plant anyway" read clearly?
- [x] **The held press stays quiet** (why a person: feel): after the warning, still holding E, walk onto another tilled tile: nothing is planted and no second message appears. Then hold E starting on grass (or a planted tile) and walk onto an empty tilled tile with the late seeds: nothing is planted and no warning appears. Also, during a held press, switch to other late seeds: nothing is planted and no warning. Is this silence confusing, or is a new press an obvious way to proceed? @DunderGG judges whether a repeat should be able to report a reason the press didn't (if so, a roadmap item for the base tool rule).
- [x] **Out of season** (why a person: how it reads): run `SetDay 29` (the first day of summer), select any seeds and press E on tilled soil: "These seeds don't grow in summer. Plant them in spring." and nothing is planted. Does it read as a refusal you understand?

### Water level on each tile, 2026-11-20

Each tile now holds up to two water steps instead of being wet or dry: every press of the watering can adds one, a crop grows on any night its tile has water, and each night takes one step. Holding E waters each tile once; a tile at two steps says "The soil is already soaked." and costs nothing (commit "Track a water level on each farm tile"). The rules, the save (old saves load dry) and the look's data are covered by tests; these checks are for how it looks and plays.

- [x] **The soil steps by day** (why a person: first look of a new material): in Play in `L_Farm`, till a tile and water it once, then again (release E between presses). Dry, one step and two steps are each clearly different: darker and a little glossier with each step, in daylight. The third press shows "The soil is already soaked." and the stamina doesn't change.
- [x] **The soil steps at night** (why a person: the art review wants it readable in the dark): type `SkipToTime 2200` in the console, then compare dry, one step and two steps on tilled tiles, with a planted tile too. The three still read apart (moonlight only; a torch is not needed).
- [x] **Holding E along a row** (why a person: feel; at the smoke test): till three tiles in a row, hold E and walk along them. Each gets one step, none gets two while you stand on it, and releasing and pressing again adds the second step.
- [x] **Does a second watering feel worth it?** (why a person: fun; at the smoke test): water a crop once and sleep: it grows and the soil is dry in the morning. Water it twice and sleep: it grows, the soil is still a step wet in the morning, and it grows a second night too. Note whether the second press feels like a choice or a chore, and whether "The soil is already soaked." reads clearly.

### Out-of-season crops wither, 2026-11-20

Crops that don't grow in the new season wither at 06:00 on its first day; ripe crops don't. A withered crop stays as a dead plant, which F clears for 1 stamina. The commit is titled "Wither out-of-season crops when the season changes". The rules, their order and the save are tested; these checks are the looks and the reading. Setup for all three: in `L_Farm`, console `SetDay 28`; till four tiles in a row; plant turnip seeds in three and water them (plant the third last, just before sleeping, so it is still a Stage 0 seedling); in the fourth, grow a turnip until it is ripe (plant it, `SkipDay` while watering until ripe, then `SetDay 28` again). Then sleep in the bed.

- [x] **The withered look** (why a person: a new look the first time, judged under Lumen): this must be the `BP_FarmGrid` placed in `L_Farm` (its own settings may override the Blueprint's default), seen from the game camera by day and again at night (`SkipToTime 2000`, then wait, or `SetDay 28` and sleep at dusk) under Lumen. The withered turnips read as dead plants: dull brown-grey, slumped to about three quarters of their height, clearly unlike dry or wet soil and unlike the live ripe turnip beside them, and the withered seedling (Stage 0) is still visible and not sunk into the soil or hidden. Nothing flickers or turns black in the dark.
- [x] **The morning lines** (why a person: how the text reads on the HUD): after sleeping, the message log shows the day message first ("You slept. Spring is over, and summer has begun. 27 days left.") and then the withered line right after it, with the right count (three), before any other message. With nothing planted out of season (clear the field first, or start over with only the ripe crop), no withered line appears.
- [x] **F Clear and feel** (why a person: feel of an action): facing a withered tile the prompt says "F Clear", facing the ripe turnip beside it it says "F Harvest" and the prompt changes as you turn between them. Pressing F on the withered one feels like a harvest (same timing and stamina, no turnips appear), leaves tilled soil with its water, and the hoe and seeds on a withered tile say "Clear the withered crop first." instead.

### Straw-brown withered crops, 2026-11-20

Withered crops are now a dry straw-brown instead of the grey-brown that looked like the well's stone (commit "Make withered crops straw-brown"). Setup as in the archived "Out-of-season crops wither" check: `SetDay 28`, plant and water a few turnips (one planted last, so it is a Stage 0 seedling), sleep.

- [x] **The new colour by day and at night** (why a person: a new look under Lumen): in `L_Farm` from the game camera, the withered crops read as dead straw, not as stone or rubble next to the well, and clearly apart from dry and wet soil and the living crops. Look again at night (`SkipToTime 2200`). Can you see a withered Stage 0 seedling from the normal camera against dry soil? The renders show it fairly faint; if it's hard to spot, the art reviewer's fix is a slightly brighter value of the same hue (about 0.30, 0.22, 0.10 linear).

### The well and the watering can's water, 2026-11-20

The watering can now holds 8 waterings and the new well in the service yard fills it (24 waterings a day, back in full each morning); the HUD shows "Watering Can (5/8)" in hand. The commit is the one titled "Fill the watering can from the well". Rules (the numbers, the texts, saving, finding the can in the bag, the ring's focus box) are automated tests; these are what a person has to judge. [Systems.md, section 24](Systems.md#24-water-sources-and-the-watering-can).

- [x] **The well's first look** (why a person: a new look, first time): open `L_Farm` and press Play. Walk to the far side of the field, away from the bed (X about 1880, Y about 360). A stone well with a teal pump, a brass fitting and a rust-coloured collar stands alone on the floor. It should read as a well at a glance, sit on the ground without floating or sinking, and look like it belongs with the rest of the farm. Say if the stone or the rust looks wrong next to the ground.
- [x] **The walk and the prompt** (why a person: feel): empty the can first (water until it says it is empty; a full can says "Your can is already full."), then walk from the field to the well with the can in hand. About 9 m is the design; say if it feels too long or too short for a trip you will make every few minutes. Stand against the well on each side, and at the corners, facing it: the prompt "F Fill can (24 left)" shows from every side you can stand on. Press F: "Can filled." appears, the hand reads "Watering Can (8/8)", and the prompt then reads "(16 left)".
- [x] **Running dry reads right** (why a person: how it reads): water until "Your can is empty. Fill it at the well." appears, and check you can tell what to do next. Fill and empty the can three times to use up the well's 24: the fourth press at the well says "The well is dry. It refills overnight." (the half-way case, "The well ran dry before your can was full.", is an automated test). Sleep in the bed: the well says "(24 left)" again.
- [x] **Holding E on a row** (why a person: feel): hold E along the field with a half-empty can. It waters tile after tile and, when the can runs out, says so once and stops, without spamming the message or locking up the key.
- [x] **The hand label** (why a person: how it reads on screen): the status line shows "Watering Can (5/8)" after five waterings, updates on each watering and fill, and the bag line still says "Watering Can 1".
- [x] **Saving the water (at the smoke test)** (why a person: real save files): half-empty the can, draw some from the well, sleep ("Game saved."), stop and play again: the can and the well's count come back.

Passed 2026-11-21: @DunderGG play-tested all six checks and reported they work.

### Selling the harvest from a shipping bin, 2026-11-22

A shipping bin stands in `L_Farm`'s service yard beside the well: F with a crop in hand ships the whole stack, and at every new day the bin pays at each crop's price into the coins on the HUD ([Systems.md, section 25](Systems.md#25-selling-and-money)). The prices, the purse, the sale, the saving and the morning message's text are automated tests; these are what a person judges. The commit is the one titled "Sell the harvest from a shipping bin".

- [x] **Money line in the HUD** (why a person: the first look; @DunderGG added `MoneyText` to `WBP_Hud` on 2026-11-22): in Play, "Coins 100" shows on its own line under the stamina, reads well at 1920 by 1080 and doesn't crowd the status panel.
- [x] **The bin's look and place** (why a person: first look): open `L_Farm`. The shipping bin stands in the service yard beside the well, with its gear plate facing the field; it reads as a bin and as part of the machines' kit (teal paint, brass), and you can walk between it and the well without catching.
- [x] **Facing it from each side** (why a person: feel): walk up to the bin from each of its four sides. Facing it shows "F Ship" and turning away hides it; next to the well, facing each one shows its own prompt. Against a corner you can't focus it (the aim steps in four directions, so the ray passes beside the hopper); step along a side and it works. Say if the corner feels wrong in play.
- [x] **Shipping** (why a person: feel and reading): with turnips in hand press F at the bin: "Shipped: Turnip ×10. The bin pays in the morning." and the stack leaves the bag. With a tool, seeds or an empty hand F says "Hold a crop to ship it." and nothing changes. Holding F ships once.
- [x] **The morning line** (why a person: how it reads and whether it fits the box): ship a stack and sleep. The day message ends "... days left. The bin paid 250." as one sentence, fits its box, and the lines that follow (the withering line on a season's first day, waking, "Game Saved!") are readable in the time they show. A morning without a sale reads as before. Staying up until 06:00 pays the same way.
- [x] **A season against the budget** (why a person: game design; at the smoke test): play the first days with the starting purse and seeds, shipping what you harvest. By day 14 you should have about 1,000 to 1,500 coins ([GameDesign.md, section 9](GameDesign.md#economy)). Say if it feels too slow or too easy.
   - Play-tested by @DunderGG on 2026-11-22: all works.

### The seed shop, 2026-11-22

Three seed dispensers stand in a row beside the shipping bin in the service yard (stand-in cubes until the real mesh comes): F buys one packet of seeds per press with the coins from the bin ([Systems.md, section 26](Systems/26-Shops.md), [GameDesign.md, section 9](GameDesign.md#economy)). The commit is the one titled "Buy seeds from a seed shop". The buying rule, the prompts, the messages, the refusals and which dispenser a farmer facing the row focuses are automated tests; an off-screen run saw "F Buy Turnip Seeds (10)" in front of the turnip dispenser and no prompt in the gap between two. Telling the three seeds apart at a glance is the real mesh's check, later.

- [x] **Walking the row** (why a person: feel; at the smoke test): walk from the bin to the row, along the front of the three cabinets and back. The farmer doesn't catch on the cabinets or the bin, and the row reads as one shop beside the bin. Facing each cabinet shows its own "F Buy ... (price)"; between two there is no prompt until you step in front of one. Say if that gap feels wrong.
- [x] **Buying on day 1 and after a sale** (why a person: how the messages read in play; at the smoke test): on day 1 buy a few turnip seeds (100 coins buy ten), then ship a harvest, sleep and buy cabbage seeds. The Coins and Bag lines change at once, and "Bought: ..." reads well next to the morning's messages; with too few coins the message says what the seeds cost.
- [x] **One seed per press** (why a person: feel; one per press is decided in [GameDesign.md, section 9](GameDesign.md#economy), with hold-to-repeat as the fallback): replant a usual 2 to 10 tiles by buying their seeds. Say whether pressing F once per seed feels fine or tedious; holding F to repeat is the fallback.

### Contaminated soil and mutated crops, 2026-11-22

Tiles now have a contamination level (clean, lightly, heavily) that slows or stops growth, shown by magenta cracks on the soil; a new game starts with the two columns nearest the bed clean, the next four lightly and the far two heavily contaminated. Normal crops ripening on light soil mutate 1 in 4, and a new cleaning crop (Sinkwort, seeds from a fourth dispenser) takes one level off its tile per harvest ([Systems/27-Contamination.md](Systems/27-Contamination.md)). The commit is the one titled "Grow crops in irradiated soil, with a mutated crop". The rules (growth on each level, the refusals, the mutation roll, the cleaning, the saves, the starting bands of `L_Farm` and which side is clean, the HUD's level names) are automated tests; an off-screen run saw "48 tiles of field Base.Farm start contaminated" in the log and the cracks on the far columns. To set any tile's level while playing, type `SetTileContamination X Y Level` in the console (X is the column counted from the bed's side, Y the row, both from 0 to 7).

- [x] **Add the tile line to the HUD** (why a person: an editor-only step): open `Content/Vestige/UI/WBP_Hud`, drag a **Text** from the Palette into the Hierarchy just under `PromptBox` (where `MoneyText` was added before), rename it `TileText` (it must be exactly that), give it the same font and shadow as the prompt, Compile and Save. Then the test `Vestige.UI.TheHudWidgetHasTheTileLine` passes. In Play, facing a tile of the far columns shows "Heavily contaminated", the middle ones "Lightly contaminated", and a clean tile or no tile shows nothing.
- [x] **The tile line's place** (why a person: first look of a new HUD line; at the smoke test): with the line added, walk along the field. The line sits under the prompt, doesn't cover it or crowd "F Harvest", and changes the moment the frame moves to another tile. Say if it should sit elsewhere.
- [x] **Light and heavy soil told apart** (why a person: first look, and reading at a glance): in Play, stand at the bed's end of the field and look along it, with a clean, a light and a heavy tile in view (or set three neighbouring tiles with `SetTileContamination`). At noon (`SkipToTime 1200`) and at dusk (`SkipToTime 1930`), on dry soil and on soil watered twice, and on grass before tilling: you can tell clean, light and heavy apart from the play camera without walking up to them. The cracks should read as sick soil, not as a texture glitch, and not be mistaken for the yellow target frame.
- [x] **Light and heavy without the colour** (why a person: colour-blind players; the cracks' density, not only their hue, must carry the level): in the editor, Edit > Editor Preferences > General > Appearance, **Color Vision Deficiency Preview Type** under Accessibility (search the preferences for "color vision" if it isn't there), try Deuteranope, Protanope and Tritanope while playing. Then take a screenshot (`Shot` in the console, saved in `Saved/Screenshots/WindowsEditor`) and look at it in greyscale in any image viewer. Light and heavy still differ by how dense the cracks are. Set the preference back to Normal Vision afterwards. If the light/heavy boundary is hard to see at a distance, say so: the art reviewer flagged it.
- [x] **Mutated crops look mutated** (why a person: first look; waits for the mutated crop art and `MI_Crop_Mutated`, which wait for your answer to question 4 in GameDesign.md, section 15; the test `Vestige.FarmFieldMeshes.TheGridBlueprintsMutatedMaterialIsAnInstanceOfTheCropMaterialForInstancedMeshes` passes once they are in): plant a row of turnips on lightly contaminated soil, water them every day and sleep until they ripen (six watered nights on light soil); about one in four ripens mutated. Next to normal ripe turnips they clearly look mutated, and nothing like the withered look. Harvesting one gives a Bloom Turnip.
- [x] **The cleaning crop's stages** (why a person: first look of new art; at the smoke test): buy Sinkwort Seeds at the fourth dispenser, plant them on a lightly contaminated tile (on clean soil they are refused), water and sleep: each stage and the ripe plant stand on the soil, grow without a jump in size, and read as a plant that is drawing something out of the soil.

### Editor-only level survey, 2026-11-14

The one-shot `EditorScripts/SurveyLevel.py` tool surveys only the currently open Editor world and writes Markdown, versioned JSON and a completion manifest under `Saved/LevelReports/`. Its embedded-Editor behavior still needs validation. The commit is titled "Add the first read-only level survey".

- [x] **Enable the Editor Python plugin** (why a person: editor-only setup): if it is not already enabled, open Edit > Plugins, search for **Python Editor Script Plugin**, enable it and restart the Editor. Review any `Vestige.uproject` change the Editor makes; the script implementation itself does not change project configuration.
- [x] **Run on two maps and inspect reports** (why a person: editor-only integration, first look): with the Editor open on `/Game/Maps/L_Farm`, choose Tools > Execute Python Script and select `EditorScripts/SurveyLevel.py`. Repeat on an empty or structurally different map. In `Saved/LevelReports/`, confirm each run has a Markdown report, JSON report and `.complete.json` sidecar; each report names the full map package path and describes the actors the Outliner API returned. Check that the bounds are useful for level work, remembering they are axis-aligned component bounds, not a walkable footprint or level boundary.
   - It's actually in "Tools > Execute Python Script"
   - ~~In the output log it says "LogPython: [SurveyLevel] Failed: SurveyError: Unreal Paths did not return an absolute project Saved directory."~~
- [x] **Leave editor state alone** (why a person: editor-only state): before running, note the selected actor and whether the map is already marked unsaved. Run the survey and confirm selection and the map's dirty/unsaved state are unchanged. If the test map has an actor with a blank label, confirm it remains blank in the Outliner and is reported as unavailable; do not rename or save the actor to make the check pass.
- [x] **Same short name, separate output** (why a person: editor-only integration): open two maps from different folders that share the same asset name, running the script on each. Confirm their reports are in separate hash-suffixed folders under `Saved/LevelReports/` and neither run overwrites the other's files.

### Item data assets, 2026-10-30

Items exist as data but nothing in play uses them yet, so the game itself should behave exactly as before.

- [x] **Validation** (46bf244): right-click `Content/Farm` > Validate Assets reports no errors, and the Output Log at editor start has no "is used by more than one asset" error.
   - Checked in 5.8 on 2026-10-31 by the agent with the `DataValidation` commandlet: all 23 assets under `Content/Farm` are valid, and the editor logs have no duplicate content ID error.

The three checks still open on 2026-11-24 (item assets, turnip crop, no change in play) were dropped without being played, because tests cover them: `Vestige.Item.TheTurnipSeedsPlantTheTurnip`, `Vestige.Item.TheTurnipCropYieldsTheTurnipItem`, `Vestige.Item.TheHarvestsSellAtTheirPrices`, `Vestige.Content.EveryCropAndItemPassesValidation`, and the Crop Id's `AllowedTypes = "FarmCrop"` in `FarmSeedFragment.h`; the smoke test covers planting and harvesting.

### Instanced farm tiles, 2026-11-05

The tile actors are gone: the grid's new meshes component draws the whole field with instanced meshes, and `L_Farm` now places `BP_FarmGrid` instead of the C++ grid with `BP_FarmTile` (commit "Draw the farm tiles with instanced meshes"). The rules and the instance counts are covered by tests; these checks are for how it looks.

- [x] **Level**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files), since `FarmTile.h` is gone and `FarmFieldMeshesComponent.h` and `FarmTileLooks.h` are new. Open `L_Farm`. The Outliner shows the grid as a `BP_FarmGrid` in the same place, with **Field Id** `Base.Farm` and the same width and height under **Farming**, and the Output Log has no warning about `BP_FarmTile` or a missing `FarmTile` class.
- [x] **The art**: open `BP_FarmGrid` (`Content/Vestige/Blueprints`), select its **Meshes** component: **Farming > Visuals** shows `SM_Soil_Tilled`, a soil surface height of 6 and `M_FarmPlaceholder` (the water look is now in the soil mesh's own material, `MI_FarmSoil_Tilled`; see "Water level on each tile").
- [x] **Looks as before**: press Play. Grass tiles are green slabs with small gaps; the hoe shows the Blender soil, watering darkens it a step at a time, the seeds plant a turnip sprout standing on the soil, and it grows a stage each watered day until it is ripe. No tile or crop is grey (a grey tile means a material is missing **Used with Instanced Static Meshes**; the Output Log then says "missing usage flag"). Shadows look as they did.
- [x] **Frame**: the yellow frame still sits on the tile in front of the farmer and follows him, and hides at the field's edge.
- [x] **`On Tool Used` in `BP_PlayerCharacter`**: the Blueprint compiles. Its **On Tool Used** event's **Tile** pin is now an Int Point (the tile's coordinates) instead of a tile; if anything was wired to the old pin, the Blueprint shows an error there.
- [x] **Big field**: in Play, `BenchmarkField 60 Base.Turnip` makes a 60 by 60 field of ripe turnips at once, without a long freeze.

The optional placeholder colors check (clear **Tilled Soil Mesh** on the grid's Meshes component) was dropped on 2026-11-24 without being played, because `Vestige.FarmTileLooks.WithoutSoilArtThePlaceholderShowsTilledAndWateredColors` and `Vestige.FarmFieldMeshes.TheGridBlueprintSetsTheArtAndAPlaceholderMaterialForInstances` cover it.

### Tile targeting, 2026-10-30

The frame sits on a neighbouring tile chosen by the movement direction (GameDesign.md, section 6). The tap, walking and feel checks moved to [Smooth turning](PlayTestArchive.md#smooth-turning-2026-10-30), now in the archive; the results that led to it are in commit 8932448.

- [x] **Field edge** (ce1f1dc): standing on an edge tile and turning to face outwards hides the frame; turning back shows it again.
- [x] **Tools** (ce1f1dc): the tools act on the framed tile, never on the one the farmer stands on.
- [x] **Gamepad** (ce1f1dc), if you have one: a flick of the left stick turns the farmer with barely a step, and holding it walks, the same as the keys.
   - Unable to test Gamepad support now. Save this for later, when we have a gamepad to test with.

### Sky lighting, 2026-11-05

The day cycle actor is renamed `VestigeSkyLighting` for its one job, the lighting. `L_Farm` still names the old class until it is saved, and a redirect in `Config/DefaultEngine.ini` loads it as the new one; a test checks the redirect. The commit is the one titled "Rename the day cycle to sky lighting".

- [x] **Level** (why a person: editor-only save; `L_Farm` still stores the old class name, `FarmDayCycle`): regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files) so the solution lists `Time/VestigeSkyLighting.h`. Open `L_Farm`. The Outliner still shows the actor as `FarmDayCycle` (its label), and selecting it shows class `VestigeSkyLighting` in the Details panel, with Sun Step Degrees and the other **Lighting** settings as before. The Output Log has no "can't find class" or "Failed to load" lines for it. Play: the sun, the night and the morning look as before. Save `L_Farm` (Ctrl+S) so it stores the new name, and commit the level.
- [x] **Sun hours in the clock settings** (commit "Move the sunrise and sunset hours to the clock"; why a person: how the light looks; the hours rule is `Vestige.SkyLighting.SunRisesAndSetsAtTheClocksHours`): Project Settings > Game > **Vestige Clock** shows **Sunrise Hour** (6) and **Sunset Hour** (20) under **Sun**, and the sky lighting actor in `L_Farm` no longer has a **Time** category. With `slomo 20`, the sun comes up just after 06:00, the light warms and fades out toward 20:00, and the moon takes over after it, as before. For a quick check, set Sunset Hour to 12 for a session: the evening light and the moon arrive at noon. Put it back to 20 and don't commit the change to `Config/DefaultGame.ini`.

### The HUD in UMG, 2026-11-08

The HUD is UMG now instead of C++ Slate: `WBP_Hud` and `WBP_HudMessage` in `Content/Vestige/UI`, named by the new `BP_HUD`, which `BP_GameMode` uses as its HUD class ([Systems.md, section 6](Systems.md#6-user-interface)). It should look and behave exactly as before. The commit is the one titled "Move the HUD to UMG".

- [x] **Solution**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files): the solution lists `UI/VestigeHudMessageWidget.h` and `.cpp` and `Tests/VestigeHudWidgetTests.cpp`.
- [x] **Looks as before**: press Play. Top left, the status panel reads the day, clock and item in hand, then "Stamina 100 / 100" and the bag line, on the dark backdrop; the key hints run along the bottom; facing the bed shows "F Sleep" below the farmer, and a ripe crop "F Harvest". Fonts, sizes, colours, shadows and spacing match what you had. Say if anything moved or changed size.
- [x] **Smaller window**: play in a smaller window (Play > New Editor Window, then resize it): the HUD scales down the same way it used to and nothing overlaps.
- [x] **Messages**: sleep (F at the bed). "You slept. Day N begins." and the messages after it each appear in a box of their own, stacked above the key hints, fade in, and fade out one after another. Harvesting several crops quickly shows at most five boxes.
- [x] **Out of stamina**: keep tilling and watering until "Stamina 0 / 100": the stamina line turns red with the out-of-stamina message, and goes white again after sleeping.
- [x] **The mouse isn't caught**: while playing, the mouse still turns the camera everywhere on screen, including over the status panel and the messages.
- [x] **Designer**: open `Content/Vestige/UI/WBP_Hud`. The Hierarchy shows the overlay with `StatusPanel`, `PromptBox`, `MessageList` and `KeyHintsText`, and the Designer shows the HUD with preview texts. Select `StatusPanel`, change its Brush Color, Compile and press Play: the panel shows the new colour without building. Then put the colour back (or close without saving). `WBP_HudMessage` opens too and shows "Game saved." in its box.
- [x] **Widget Reflector**: while playing, press Ctrl+Shift+W, then **Pick Hit-Testable Widgets** and hover over the HUD: it picks the game viewport, never a HUD widget. **Pick Painted Widgets** over the status line finds `StatusText` inside `WBP_Hud`.
- [x] **No widget class**: open `Content/Vestige/Blueprints/BP_HUD` and clear **HUD Widget Class**, Compile, and press Play: no HUD shows and the Output Log has the error "No HUD Widget Class is set, so the HUD shows nothing". Then set it back to `WBP_Hud` (or close without saving).

### Gamepad key hints, 2026-11-08

The key hints and the prompt name the keys of the device you used last, keyboard and mouse or gamepad, told by Common Input, part of the CommonUI plugin, which is now on ([Systems.md, section 5](Systems.md#5-input), gamepad key hints). The gamepad checks need an Xbox-style (XInput) pad: Unreal on Windows doesn't see plain HID pads such as the HORI Switch pad and the Stadia controller (support for those is a nice to have in [Roadmap.md, Later still](Roadmap.md#later-still)). Without one, do the checks that need no gamepad and leave the rest until one is at hand. The commit is the one titled "Key hints follow the device used last".

- [x] **Solution**: regenerate the project files (right-click `Vestige.uproject` > Generate Visual Studio project files): the solution lists `Player/VestigeKeyHints.h` and `.cpp`.
- [x] **Editor starts**: the editor opens without asking about plugins, and Edit > Plugins shows **Common UI Plugin** ticked. The Output Log at start has no `LogUIActionRouter` error (one Display line, "Found 0 derived classes", is expected).
- [x] **Keyboard first**: press Play and use only the keyboard and mouse. The hints read as before, "1 Hoe   2 Turnip Seeds   3 Watering Can   |   E Use tool   |   F Interact", and the bed shows "F Sleep".
- [x] **Switch to the gamepad** (why a person: input on real hardware; the hint device and the hotbar hint are `Vestige.UI.TheHintDeviceFollowsTheInputType` and a `Vestige.PlayerCharacter` test): press any gamepad button, a trigger or push a stick all the way. The hints change at once to "LB / RB Hotbar   |   X Use tool   |   B Interact", and facing the bed shows "B Sleep" (a ripe crop "B Harvest"). The gamepad plays exactly as before: X uses, B interacts, the shoulders step the hotbar, A jumps, the sticks walk and look.
- [x] **Back to the keyboard** (why a person: input on real hardware): press a key, click, scroll or move the mouse: the keyboard hints come back. Switch back and forth a few times; the hints follow each time and don't flicker while you use only one device.
- [x] **No cursor** (why a person: input on real hardware): after using the gamepad, Alt-Tab out of the editor and back, click into the game and move the mouse: the camera turns and no mouse cursor shows. Then use the gamepad and stop Play (Esc): the editor's mouse cursor shows. If it stays hidden, it comes back with the next Play; say so.

### The splash at the well, 2026-11-21

Filling the watering can at the well now plays a splash (the first sound in the game, a script-made one: [Systems.md, section 14](Systems.md#14-audio)), along with the "Can filled." message. The rules (which rows play it, a short mono one-shot, sound classes, nothing looping) are automated tests; the path from the HUD to the sound playing is not automated or seen in a run, so the first check also confirms it plays at all. The commit is the one titled "Play a splash when the can fills at the well".

- [x] **The splash sounds like water into a can** (why a person: hearing, a new sound for the first time): in Play in Editor with speakers or headphones on, half empty the can and press F at the well. The splash plays at once (if you hear nothing, check the Output Log with `log LogVestigeFeedback Verbose` for "Playing S_Water_FillCan" and say which it was), about two thirds of a second, and sounds like water poured into a tin can (a slosh, small bubbles, a faint ring), with no click at the start or the end. If it sounds like a synthesizer, say so: the fallback is a recording.
   - There is a weird metallic cling sound at the start of the splash, and the water sound sounds very artificial. This can be refined later on.
   - Kept open for the roadmap item "Replace the well splash with one that sounds like water into a can" (@DunderGG, 2026-11-21).
- [x] **The level is right** (why a person: loudness, hardware): it is clearly audible at your normal volume, not startling, and not buried. There is no other sound yet, so judge it against silence.
- [x] **Both fills** (why a person: hearing): use the well up until it runs dry part-way through filling the can (the message says it ran dry): the splash plays with that message too. A full can ("The can is full") and a dry well make no sound.
- [x] **Pause** (why a person: feel; only if the game can be paused): pause during the splash: it pauses with the game and goes on when you resume.

### Hob and the dialogue box, 2026-11-26

Hob is in `L_Farm` with a placeholder body, and talking to Hob opens a Common UI dialogue box (the HUD widgets moved onto Common UI too). The commit is the one titled "Add Hob and data-driven dialogue with a Common UI dialogue box". The rules (which conversation plays, the choices, "met" saved and "talked today" not, the clock held during a talk, the prompt and key hints hidden, the box's input config and context priority, Hob's focus and the farmer's facing, Hob's place in the level) are automated tests (`Vestige.Dialogue`, `Vestige.DialogueBox`, `Vestige.Robots`, `Vestige.UI`, `Vestige.Level`, `Vestige.Clock`), and an off-screen run showed the box, the held clock (06:20 before and during a talk) and the hidden hints. What is left is input on real devices and how it looks and feels. Regenerate the project files first (new `Characters/` folder).

- [x] **Hob's look** (why a person: a new look for the first time): press Play. From where the farmer starts, Hob is in view ahead and to the left, a cream robot about 1.5 m tall with olive panels. Walk up: Hob's head shows a dark face screen with two cyan eyes that blink now and then, and Hob doesn't float or sink. The cyan reads as clearly greener than the water's azure. If the face screen or the eyes don't show from any side, say so.
- [x] **Keyboard talk** (why a person: input on real hardware): walk to Hob and face the robot; the prompt reads "F Talk to Hob" and F opens the box (bottom centre, name tab "Hob", the line typing out, a hint at the bottom right such as "F Next"). While a line is typing, F, Space, Enter or a left click shows the whole line and does nothing else; the next press goes on. On the reply line, the arrow keys or the mouse move the highlight, F, Enter or a click picks one, and Hob answers. Escape ends the talk at any point. No single press skips a line.
- [x] **While talking** (why a person: input feel): you can't walk, look, use E or F on the world; the clock and date don't move while you read, and the prompt and the key-hint line are hidden. If W was held when you pressed F, the farmer doesn't keep walking after the box closes. The mouse cursor shows during the talk and is gone afterwards, and the camera follows the mouse again.
- [x] **Turning and typing feel** (why a person: feel): Hob turns to the farmer and the farmer to Hob in about a third of a second, and Hob turns back when the talk ends; the typing speed is comfortable, and the line wrapping to a new row while it types doesn't distract. Hob is solid: the farmer walks round him.
- [x] **Which line** (why a person: reading it as a player): the first talk is the meeting, with three replies; a second talk the same day gives a short "again" line; sleep, and the next talk is a greeting for the time of day; after midnight the greeting is the late one. After a save and reload the greeting plays again (expected).
- [x] **Gamepad** (why a person: input on real hardware; when an Xbox-style pad is at hand): B opens the talk and advances it, A advances too, B never closes it, Start (the menu button) ends a talk early, and the D-pad or the left stick moves the reply highlight; no mouse cursor shows. The hint reads "B Next". In the editor (PIE), the pad works at once without clicking into the viewport first, and the D-pad reaches the first reply as soon as the replies show.
- [x] **The box at a small size** (why a person: layout; at the smoke test): in a 1280 by 800 window the box is readable, the three replies fit, and the name tab and hint don't overlap the text.
- [x] **At night** (why a person: lighting; at the smoke test): with `SkipToTime 2130`, Hob is easy to find by Hob's eyes and still reads as a robot, not a pair of floating lights.

### The controls after a talk, 2026-11-27

The commit is the one titled "Give the farmer back the controls after a talk, and make Hob's eyes glow". After a talk the HUD takes the Game input config back (it had stopped being the router's leaf); an off-screen run showed the config change and the hidden cursor, and `Vestige.HudInput` covers the rule.

- [x] **Controls after a talk** (why a person: the router needs a real viewport, and movement can't be injected off-screen): talk to Hob and end the talk three ways, by its last line, by Escape and by gamepad Start. Each time the farmer walks and looks around at once, the mouse cursor is hidden, and the tool works.
- [x] **Hob's eyes, again** (why a person: a look): by day and at night (`SkipToTime 2130`) Hob's eyes are visibly cyan, greener than the water's azure, not white in the centre.

### Hob's trust track, 2026-11-27

Hob's trust grows when the player asks Hob's opinion on a farm topic and with the farm's firsts, and Hob's talks change at 3, 7 and 10 points: an attentive talk, an "I'd like to" talk (Hob offers to water a few tiles by the door at dawn) and a first memory. The rules (the points, the steps and their order, the topics and their spacing, the dawn watering and its tiles, saving) are automated tests (`Vestige.Dialogue`, `Vestige.HobTrust`, `Vestige.Milestones`, `Vestige.Robots`, `Vestige.Farming`, `Vestige.Shipping`, `Vestige.Cheats`). The commit is the one titled "Add Hob's trust track". What is left is how it reads and feels. To get to a step without playing for days: the console commands `AddTrust Base.Hob <points>` (for example `AddTrust Base.Hob 7`), `ReachMilestone Vestige.Milestone.Farm.Cleaned` and `SetDay <n>`; each step plays on the next talk, and two steps reached at once play on following days. The Output Log (category `LogVestigeDialogue`) says "Trust with Base.Hob is now ..." and which flag was set, which is the readout for the notes below; nothing is on screen on purpose.

- [x] **The attentive talk reads as caused by you** (why a person: how it reads): new game, talk to Hob on day 1, then `SetDay 3`. Talk to Hob, choose the reply that asks for Hob's view (not the order, and not the leave reply; it is not always first) in the farm topic Hob opens, then `AddTrust Base.Hob 2` and `SetDay 4`. The next talk is the attentive one: Hob offers a view of their own, unasked. It should read as a reaction to you asking, not a random line, and nothing about trust shows on screen.
- [x] **The first watered morning is noticed** (why a person: look, and whether it is noticed): `AddTrust Base.Hob 7`, then talk on three following days (`SetDay` between): the attentive talk, then "I'd like to" (choose the first reply, the yes) and a quiet day. Till and plant seeds on five or six tiles and leave them dry. Sleep. At 06:00 the soil of the four tiles nearest Hob is darker, and the first talk that morning has Hob say they watered. Check that you notice the darker soil before the line, that it points at Hob, and that the other tiles are still dry. The well's count (F at the well) is four lower than 24.
- [x] **The memory lands as a moment** (why a person: how writing reads, and the writer asked for this): `AddTrust Base.Hob 10`, `ReachMilestone Vestige.Milestone.Farm.Cleaned`, then talk on three following days (`SetDay` between): the attentive talk, "I'd like to" and, on the third, the memory. Read it in the box: do the lines come at a good pace, are the three replies at the end the replies you would want to give, and does Hob's silence and what they do not say read as intended? Nothing is given and no message announces it. Tell the writer which line, if any, felt flat or explained too much, and note the day of the memory (a normal play-through is expected around days 14 to 16).
- [x] **No meter wanted** (why a person: whether the design works without one): across the checks above, was there a moment you wanted to see a trust number or a bar? If so, say where. The design wants Hob's lines and the watering to be the whole signal.
- [x] **Pace** (why a person: feel; at the smoke test): play a few real days, asking Hob's opinion whenever a topic is offered, and note the day each step landed (attentive about day 4, "I'd like to" about day 10, the memory around days 14 to 16 in the design). Say whether the spacing of topics (one every other day at most) feels right or like a chore.

### Hob's short lines on farm events, 2026-11-27

**For the milestone 2 play-test.** Hob says one short line in passing, as a caption with his name and no dialogue box, on three events: the first harvest and the first Bloom crop (on the day they happen) and the first time you are near him after midnight ([Systems/11-Dialogue.md, "Passing lines"](Systems/11-Dialogue.md)). Every rule is automated (`Vestige.PassingLines`, `Vestige.HobPassing`, `Vestige.Caption`, `Vestige.Milestones`): due days, once per game, one a day, earshot, the quiet after a talk, the topics waiting a day, saves, and the caption showing, hiding and fading. Only how it looks and reads is left. Start from `NewGame` and meet Hob; look at the commit "Add Hob's short lines on farm events" if something is wrong.

- [x] **The caption's look** (looks): when a line shows, it reads as the same family as the dialogue box and the message boxes, stays readable over the field while you walk, at 1280 by 800 too, and doesn't cover the key hints.
- [x] **The harvest and Bloom lines read as Hob noticing** (feel): with Hob nearby, harvest the first crop, and on a later day the first Bloom crop (or `ReachMilestone Vestige.Milestone.Farm.HarvestedMutated`). Each reads as him noticing in passing, not as a prompt, and the next day's Bloom topic still has something to add.
- [x] **The late line is kindly, not nagging** (feel; the writer's check): near Hob, `SkipToTime 0100` on a day with no line yet. It reads as someone noticing you are still up, never as telling you off.

### The bed mesh, 2026-11-27

`BP_Bed` uses the new `SM_Bed` mesh instead of the engine cube. Its mesh, scale and the interaction volume containing it are automated (`Vestige.Interaction.TheBedBlueprintHasItsMesh`). **For the milestone 2 play-test.** Look at the commit "Import the bed mesh and use it on BP_Bed" if something is wrong.

- [x] **Look and walk** (why a person: first look and feel): open `/Game/Maps/L_Farm` and press Play. From the game camera the bed reads as a bed, its colours sit well on the ground in the morning light, and the farmer walks around it without snagging.

### The ripe crop glow, 2026-11-29

A ripe, unwithered, unmutated crop gets a soft warm-cream rim that swells and fades (2.4 s, out of step crop to crop), fainter at night, drawn by the crop's own material from custom data 5 and the new `MPC_World.NightFade`. The rules are automated (`Vestige.FarmTileLooks.*Glow*`, `Vestige.FarmFieldMeshes.*Glow*`, `Vestige.SkyLighting.NightFade*`, `Vestige.Level.TheSkyLightingWritesTheWorldParameters`). An off-screen run of L_Farm with `BenchmarkField 8 Base.Turnip` at 12:00 and 00:00, 1920x1080, with the glow on and off, showed the shaders compile with no log errors, the rims pulse out of step between neighbours, the night rim is fainter than the tile frame and the soil is unchanged; stills are in `Saved/AgentWork/ripe-crop-glow/shots/` (not committed). The tuning is `RipeGlowDayStrength` 3.0 and `RipeGlowNightScale` 0.15 in `EditorScripts/SetUpRipeGlow.py`. **For the milestone 2 play-test.** Look at the commit "Make ripe crops glow softly so they read as ready to harvest" if something is wrong.

- [x] **Ready from across the field, by day** (why a person: first look): in `L_Farm` run `BenchmarkField 8 Base.Turnip` and look at the field from the game camera by day (`SkipToTime 12`), at 1920x1080 and in a 1280x800 window: the ripe turnips read as ready from across the field with a soft shimmer that is out of step from plant to plant, and nothing reads as the yellow tile frame or as the magenta contamination. If it is too faint or too strong, tell the agent: it is a few numbers in `EditorScripts/SetUpRipeGlow.py`. If the ripe plants look bleached rather than rimmed, try `RipeGlowDayStrength` at about 2.0 first.
- [x] **A faint warm edge at night** (why a person: first look, lore read): at `SkipToTime 2400` the same field shows a faint warm edge on each crop that finds them without lighting the soil or making the night less dark, dimmer than the tile frame, and reads as a warm shimmer, not a self-lit radioactive glow.

### The good and bad morning sounds, 2026-11-28

The setup assigns the lighter CC0 bell arpeggio after sleeping and the original arpeggio after staying up all night. Both are imported and assigned to their six morning rows (the first commit missed the import). **For the milestone 2 play-test.** Look at the commit "Set morning sounds by how the night ended" if something is wrong.

- [x] **The two morning cues** (why a person: listening and feel): sleep in the bed to start a day and listen for the lighter, more welcoming cue; on another day stay up until 06:00 and listen for the original cue alongside the exhausted-waking message. Both should be distinct, gentle, and quiet enough not to intrude.

### The shop purchase cue, 2026-11-28

The sound asset is imported and configured, and the two successful purchase feedback rows use it. The cue is a soft two-note confirmation, including when a buy starts a stack in the bag. **For the milestone 2 play-test.** Look at the commit "Add a shop purchase cue" if something is wrong.

- [x] **Purchase sound** (why a person: listening and feel): buy a seed from a dispenser and listen for a brief, pleasant confirmation that sits with the purchase message without overpowering it; repeat with the hotbar full so the item goes to the bag. A full-bag refusal should remain silent; an insufficient-funds refusal uses the separate cue below.

### The insufficient-funds cue, 2026-11-28

The shop setup assigns a softer, lower cue to `Vestige.Feedback.Shop.NotEnoughMoney`. **For the milestone 2 play-test.** Look at the commit "Add an insufficient-funds cue" if something is wrong.

- [x] **Insufficient-funds sound** (why a person: listening and feel): attempt a seed purchase without enough coins. The cue should acknowledge the refusal clearly but gently, contrast with the rising purchase chime, and avoid sounding harsh, scolding or urgent. A full-bag refusal should stay silent.

### The hotbar and the bag on screen, 2026-11-28

The HUD now has the hotbar row (item icons, counts, the selected slot raised, the can's water bar, the item-in-hand label above it) and the bag screen (Tab or gamepad Y) for moving items between its 27 slots. Everything that is a rule is automated (`Vestige.Hotbar.*`, `Vestige.Bag.*`, `Vestige.ItemSlot.*`, `Vestige.ItemIcons.*`, the inventory moves and the "Added to your bag" report); an agent looked at 1280x800 screenshots of the HUD with the hotbar and with the bag open (`OpenBag` cheat; the layout fits, the slots, counts, icons and key hints are there and not clipped), so the checks below cover only how it looks and feels in play. **For the milestone 2 play-test.** Look at the commit "Show the hotbar and the bag on screen" if something is wrong.

- [x] **Readability at 1280x800** (why a person: first look): press Play with the Play window at 1280x800 (Play dropdown > Advanced Settings > New Editor Window, or the handheld). Judge what a still image can't: the icons are recognisable at a glance in motion, the selected slot is easy to spot against the grass, the soil and the night, and the can's water bar and the counts read without squinting while you walk and work.
- [x] **Move and ship in about 10 seconds** (why a person: feel, input on real hardware): with a gamepad only, then with the mouse, open the bag, move a stack from the bag rows into the hotbar (gamepad: A on the stack, A on the slot; mouse: click, click, and a drag), close it and ship that item at the bin, about 10 seconds. The focus starts on the item in hand and stops at the edges; B or Esc cancels a pick and then closes. Test Esc in a standalone game, not in Play in Editor (there it stops the game).
- [x] **Finding the bag** (why a person: does it read to a new player): fill the hotbar's nine slots (console, with the game running: `AddItem Base.Turnip 1`, `AddItem Base.Potato 1` and so on until row 1 is full), then `AddItem Base.MutatedTurnip 1` or buy something new. "Added to your bag" or "Bought ... Added to your bag." makes you look for the bag, and the key hint "Tab Bag" is enough to find it.
- [x] **Bag keys on real hardware** (why a person: input on a real keyboard and gamepad; added 2026-11-28 with the commit "Close the bag with Tab while a slot has focus", after Tab moved the focus instead of closing the bag): in Play in Editor open the bag with Tab, move the focus with the arrows or the D-pad, and close it with Tab; then open it and close it with Y, then with B. The bag closes each time and the arrows still move the focus. Escape is covered by the automated `Vestige.BagInput` tests (in Play in Editor it stops the game).

### Message settings, 2026-10-30

The message cap and time are project settings. The cap rule, its clamps and the log line of each report are automated (`Vestige.HudMessages`, `Vestige.HudSettings`, `Vestige.Feedback.TheLogShowsAReportsClauses`), and the stack of at most five boxes was checked under "The HUD in UMG" below.

- [x] **Settings** (77a2218; why a person: tuning by feel): Edit > Project Settings > Game > **Vestige HUD**, category **Messages**, shows Max Messages (5) and Message Seconds (3). Changing them takes effect the next time you press Play, and is saved to `Config/DefaultGame.ini`; tell the agent the values you settle on.

### Input as assets, 2026-11-07

The farming keys are input assets now: `IA_` actions and `IMC_Farming` in `Content/Vestige/Input`, with `DA_InputConfig_Player` naming the action for each input tag. `BP_PlayerCharacter` adds the moving, looking and farming contexts while it is possessed, instead of the player controller. New: the mouse wheel and the gamepad shoulders step through the hotbar, gamepad X uses the item in hand and B interacts ([Systems.md, section 5](Systems.md#5-input)). Look at the commit "Move the farming input to assets bound by tag" if something is wrong.

- [x] **Keys as before**: E uses the item in hand (holding it repeats and slows the walk), F interacts and harvests, and 1 to 9 select hotbar slots, all as before.
- [x] **Mouse wheel**: one notch down selects the next hotbar slot and one notch up the previous one, wrapping from the last slot to the first and back; empty slots count. One notch is one step. Scrolling fast may skip fewer slots than notches, which is acceptable.
- [x] **Gamepad** (why a person: input on real hardware; when a gamepad is at hand), if you have one: the right shoulder (RB) steps to the next slot and the left (LB) to the previous one, one press one step; X uses the item in hand (holding it repeats); B interacts; A still jumps; the left stick moves and the right stick looks.
- [x] **Key hints unchanged**: the bottom line still names the hotbar keys with their items ("1 Hoe   2 Turnip Seeds ...") and "E Use tool", and the prompt reads "F Harvest" or "F Sleep". No gamepad key shows in any hint.
- [x] **Move, look and jump**: with the keyboard (WASD, arrows, space) and the mouse, as before.
- [x] **The assets**: open `Content/Vestige/Input`. Each `IA_` action is Boolean and has **Player Mappable Key Settings** with a Name such as `Vestige.Input.UseTool` and a display name; `IA_UseTool` and `IA_Interact` have the descriptions "Use tool" and "Interact". `IMC_Farming` lists each action with its keyboard or mouse key first and its gamepad key second (the slots have no gamepad key). `DA_InputConfig_Player` lists thirteen actions, each with its `Vestige.Input` tag, and right-click > Validate Assets on the folder reports no errors. `BP_PlayerCharacter`'s **Input** shows Input Config `DA_InputConfig_Player` and Mapping Contexts `IMC_Default` (0), `IMC_MouseLook` (0) and `IMC_Farming` (1); `BP_PlayerController` has no mapping contexts any more.
- [x] **Contexts don't stack**: while playing, open the console and type `showdebug enhancedinput`. `IMC_Default`, `IMC_MouseLook` and `IMC_Farming` each show once. Then have the farmer possessed again and check that each still shows once. There is no console command that only re-possesses: try F8 twice in Play in Editor (eject, then possess); if `showdebug enhancedinput` shows the contexts the whole time, ejecting didn't unpossess him, so tell the agent, and a `RepossessPlayer` cheat or an automated test takes this check's place ([Roadmap.md, 4.0](Roadmap.md#40-structure-from-the-code-review)).
- [x] **Packaged build** (why a person: hardware; at the first packaged build): a packaged Development build has working input: move, look, jump, E, F, 1 to 9 and the mouse wheel. The HUD shows as in the editor, and the key hints switch between keyboard and gamepad the same way.

### The mutated crop glow, 2026-11-29

A ripe mutated crop's rim glows in the contamination magenta (`D63A9C`) instead of cream, breathing slower and deeper (3.6 s, down to 25%) than the cream glow, from custom data 6. The rules are automated (`Vestige.FarmTileLooks.*Glow*`, `Vestige.FarmFieldMeshes.*Glow*`). An off-screen `NewGame` + `CropShowcase` run at noon and 23:30 showed the magenta rim not washed to white, a faint magenta edge at night and no shader errors; stills in `Saved/AgentWork/mutated-glow/user/Saved/Screenshots/WindowsEditor/` (not committed). The tuning is `MutatedGlow*` in `EditorScripts/SetUpRipeGlow.py`. **For the milestone 2 play-test.** Look at the commit "Make ripe mutated crops glow in their own colour" if something is wrong.

- [x] **Magenta and slower, not an alarm** (why a person: feel and first look): in `L_Farm` run `NewGame`, `CropShowcase`, then `SkipToTime 12` and `SkipToTime 2400` and look at the ripe mutated column (pink) beside the ripe one (cream). By day a mutated crop reads magenta and different from the cream ones by its slower, deeper breath, not as an alarm (the slower breath is best judged at dusk or at night; by day the pulse is faint); at night it is a faint edge that doesn't light the soil. A crop with no mesh of its own (the placeholder cylinder) has no visual check here: the tests cover it.

### The farm action sounds in play, 2026-11-29

Hoeing a tile, watering a tile and harvesting a ripe crop now play their recordings where the tile is: hoeing and watering pick one of their takes (four and five) without playing the same take twice in a row, harvest has one take, at most two of these sounds overlap, and each is at full volume within 5 m of the camera and fades out linearly to silence at 15 m. Refused uses, clearing a withered crop and having no target stay silent. The assets and their settings are checked automatically (`Vestige.Audio.FarmActionCueAssetsAreReady`); how they sound can only be heard. **For the milestone 2 play-test.** Look at the commit "Import the farm action sounds and wire their cue notifies" if something is wrong.

- [x] **The three actions sound right together** (why a person: hearing): in Play in Editor (not the MetaSound editor's preview, where the no-repeat doesn't apply), hoe and water a row of six or more tiles each and harvest a few ripe crops: each sound starts with the tool's hit on screen, none sounds like the same take twice in a row, watering stays quieter than hoeing without getting lost, harvest isn't louder than hoeing, and a quick run of uses doesn't pile up or cut off harshly.
- [x] **The sounds sit in the field** (why a person: hearing): face left, right and toward the camera while you use the tools: each sound comes from the tile's side of the screen and is at full volume at the camera's usual distance (inside the 5 m where nothing fades). Every action is next to the farmer, so the fade beyond 5 m can't be heard yet; say so if a sound seems faint, muffled or stuck in one ear.

### Recorded farm action clips, 2026-11-29

The prepared source clips for hoeing, watering and ripe harvest. Unreal sound assets and gameplay cue dispatch remain separate work. **For the milestone 2 play-test.** Look at the commit "Add recorded farm action clips" if something is wrong.

- [x] **The recordings fit the actions** (why a person: hearing): listen to all four hoe clips, five watering clips and the Pull Plant harvest clip; the hoe hits feel like soil being worked, the watering takes blend into repeated field work without getting irritating, and the harvest feels like a short plant pull. Check that the fades don't click and the level differences work together.

### A duller pull when a withered crop is cleared, 2026-11-29

Clearing a withered crop with the bare hand now plays a variant of the harvest recording: pitched down four semitones and low-passed at 2 kHz, so it is lower, drier and a little longer (0.50 s against 0.40 s). It plays only when the clear succeeds, through the same mix as the other farm sounds. The tag, dispatch and assets are checked automatically (`Vestige.Farming.ClearingWitheredDispatchesCue`, `Vestige.Audio.FarmActionCueAssetsAreReady`); how it sounds can only be heard. **For the milestone 2 play-test.** Look at the commit "Play a duller pull when a withered crop is cleared" if something is wrong.

- [x] **The clear sounds like removing, not rewarding** (why a person: hearing): in Play in Editor, clear a few withered crops and harvest a few ripe ones in turn: the clear is clearly duller and lower than the harvest but the same family, it isn't muddy or lost on small speakers (try laptop speakers if you can), and its slightly longer tail doesn't feel like a reward.

### The payout tick, 2026-11-29

The tick of the coin count was never heard: the copy of the coin line inside `WBP_Hud` had no sound set, only `WBP_Money` did. Now `SetUpMoneyLine.py` sets both, and `Vestige.MoneyLine.TheMoneyLineInTheHudHasATickSound` checks the HUD's copy. The tick is `MSS_Money_CountTick`, which picks one of four real coin clinks (syncopika's CC0 "coin sounds", 265 to 400 ms each, ringing out fully, `S_Money_CountTick_01` to `_04`, so up to eight ring together during a count like coins piling up, played uncompressed because the default codec turned their ring into noise) without repeating the last one and shifts its pitch by up to a semitone. It sits about 9 dB under the morning bell, in the bright range the bell leaves empty. @DunderGG found the first, synthesized tick didn't sound like money (2026-11-29), so it was replaced. How it sounds can only be heard. **For the milestone 2 play-test.** Look at the commits "Make the payout count tick audible" (the HUD wiring), "Tick the payout count with a recorded coin" (the sound), "Let the payout tick's coins ring" (the take lengths), "Play the payout tick's coins uncompressed" (the codec) and "Let the payout tick's coins ring out" (the full rings) if something is wrong.

- [x] **The tick sounds like coins and fits the morning** (why a person: hearing, an agent can't hear): ship a stack of turnips and sleep: each tick is heard through the morning bell without covering it, reads as a soft metallic coin rather than a beep or an interface click, the pitch variation sounds natural rather than wobbly, the overlapping rings read as coins piling up rather than a wash of noise, and a full 1.2 s count doesn't grate. If an editor was open before the sound changed, restart it first.

### The coin count on the morning payout, 2026-11-29

When the shipping bin pays in the morning, the HUD's Coins line counts up from the old total to the new one (half a second after the morning message, 1.2 s whatever the amount, easing out, one soft tick per change) instead of jumping. Purchases, a new game and a load still jump. The rules are automated (`Vestige.MoneyCount.*`, `Vestige.MoneyLine.*`, `Vestige.Wallet.*Change*`, `Vestige.Shipping.TheSalePaysAsAPayout`). An off-screen run (60 turnips shipped, `SkipDay`) showed the line mid-count ("Coins 775" on the way from 100 to 1,600) and ending on "Coins 1,600"; stills in `Saved/AgentWork/ticking-payout/` (not committed). The tick is heard under "The payout tick" above. **For the milestone 2 play-test.** Look at the commit "Count the coins up when the bin pays" if something is wrong.

- [x] **The count reads as the bin paying** (why a person: feel): ship a few turnips (a small payout) and sleep, then ship a full stack (a large one) and sleep: the Coins line starts counting half a second after the morning message, the speed feels satisfying for both and the ticks keep pace with the numbers without a buzz, and nothing waits for it (you can walk and open the bag during the count).

### The night sky, 2026-11-28

The stars are an additive, unlit dome over the atmosphere's sky (the atmosphere still draws the sky and the sun or moon disk), fading in after sunset and out before sunrise, with variant B's generated starfield. The rules are automated (`Vestige.SkyLighting.*Stars*`, `Vestige.SkyDome.*`). An off-screen run of L_Farm in the editor's Play in Editor, 2026-11-28, showed the stars draw at 23:00 (the dome shown against hidden differs in thousands of point-like pixels, the sky's median colour matches with no uniform rise), the ground and the moon disk are unchanged, the dome is hidden at 12:00 and the log has no warnings; thick cloud hides the stars and ordinary night cloud dims them only a little. Stills are in `Saved/AgentWork/night-sky/check/shots/` (not committed). What is left is how it looks and moves. **For the milestone 2 play-test.** Look at the commit "Add a generated night starfield to the farm sky" if something is wrong.

- [x] **The night sky looks right** (why a person: first look): in `L_Farm` at 23:00 (`SkipToTime 2300`) look up from the farm: the stars are soft and many, with a faint Milky Way band, the moon disk is there, no star reads as azure or magenta, the night is as dark as before, and stars show faintly through thin cloud but are hidden by thick cloud.
- [x] **Steady stars in motion** (why a person: feel, hardware): at night turn the camera slowly near the zenith and across the sky, at 1920x1080 and in a 1280x800 window: the stars stay steady (no sparkle or crawling), round at the zenith, with no seam line.
- [x] **Dusk and dawn** (why a person: feel): failed on 2026-11-30 (the sky jumped at 20:00 and 06:00, the moon vanished and the sun appeared instead of meeting the horizon); replaced by the checks under "A sun and a moon" below.

### A sun and a moon, 2026-11-30

One light was both sun and moon, so at 20:00 and 06:00 it jumped across the sky (your note on the old "Dusk and dawn" check). Now the sun sets below the horizon and rises from it, the moon is its own light opposite the sun, and the stars and the evening glow follow how far down the sun is. The rules are automated (`Vestige.SkyLighting.*`, `Vestige.Level.TheFarmSkyLetsTheSunSet`). Off-screen runs of L_Farm showed no step in the sky's colour from 19:50 to 21:20 and 04:40 to 05:58 (stills in `Saved/AgentWork/sun-and-moon/shots/`, not committed). What is left is how it looks and feels. **For the milestone 2 play-test.** Look at the commit "Give the sky a sun and a moon that set below the horizon" if something is wrong.

- [x] **Dusk** (why a person: feel): `SkipToTime 1930`, then watch to about 21:30 facing the sunset: the sun sinks into the horizon, the sky reddens and darkens with no step, the stars come out and the moon rises opposite and shows as a clear, round, softly glowing disk (look up at it at 21:00 and again at 23:00). The hand-over of the shadows at about 20:08 shouldn't draw the eye.
- [x] **Dawn** (why a person: feel): `SkipToTime 0430` and watch to the end of the night: the reverse, with the sun coming up out of the horizon, and the sky never jumping.
- [x] **Evening light and the night** (why a person: looks): late afternoon (16:00 to 20:00) isn't washed out now that the sun no longer fades before sunset, and 23:00 is still properly dark.

### Four variations of the planting cue, 2026-12-01

@DunderGG heard a metallic clang in the first planting cue. Planting now picks among four softer soil tails from the tilling takes. **For the milestone 2 play-test.** Look at the commit "Vary the planting sound across four till takes" if something is wrong.

- [x] **The planting takes sound like soil settling** (why a person: hearing). In Play in Editor, till several tiles, then plant a row. Listen for a short, soft sound when each seed goes in. The takes should feel varied, close in volume, and free of any metallic clang or ring.

### Refused action cue, 2026-12-01

@DunderGG found the initial cue too light for a refusal. A lower, shorter cue now plays with selected refusal messages, including the message that seeds need empty tilled soil. **For the milestone 2 play-test.** Look at the commit "Give blocked actions a firmer cue" if something is wrong.

- [x] **The cue feels firm and quiet** (why a person: hearing). With in-season seeds, try planting on an untilled tile, then till and plant it successfully. Also try watering with an empty can. Listen for whether the low double pulse reads as a blocked action during normal play.

### Recorded well-fill cue, 2026-12-01

The well uses @DunderGG's approved 2.2 s pour excerpt with a gradual fade. **For the milestone 2 play-test.** Look at the commit "Replace the well splash with a recorded pour" if something is wrong.

- [x] **The pour fits the refill in play** (why a person: hearing). Fill a partly empty can at the well and listen for a prompt start, a comfortable level beside the farm sounds, and a tail that settles without an abrupt cutoff.

### Shipping-bin thud, 2026-12-01

The bin plays a quiet thud when a stack goes in. **For the milestone 2 play-test.** Look at the commit "Play a wooden thud when shipping a stack" if something is wrong.

- [x] **The thud reads as produce landing in the hopper** (why a person: hearing). Ship a crop stack in Play in Editor. Listen for a prompt, damp impact at a comfortable level beside the other farm sounds.

### Daytime farm ambience, 2026-12-02

The farm plays three breezes and seven robin phrases with quiet gaps. **For the milestone 2 play-test.** Look at the commit "Add daytime ambience to the farm" if something is wrong.

- [x] **The farm sounds calm during chores** (why a person: hearing). Tend crops for a few minutes during daylight. Listen for breeze and robin endings that settle naturally, enough quiet between calls, and tilling and watering sounds that remain clear when a breeze or bird plays.

### Night ambience on the farm, 2026-12-02

**For the milestone 2 play-test.** Commits `Continue farm breezes after sunset`, `Add distant owl calls to the farm at night` and `Make nighttime farm breezes easier to distinguish`.

- [x] **Breezes after dusk** (why a person: listening and feel): play `L_Farm` and use `SkipToTime 1900`. Stand in the same spot in the field and listen before sunset and for about a minute afterwards. Compare a couple of gusts on each side of sunset. Night gusts should be noticeably softer, with more quiet between them. A gust already playing at sunset should finish naturally.
- [x] **Owls after dusk** (why a person: listening and feel): stay in the field for about a minute after sunset, or use `SkipToTime 2030` from an earlier hour. Listen for an owl behind the wind, with enough space between calls for the farm to feel quiet. Check that the quieter takes are still audible and the louder ones feel as far away.

### Farm morning music, 2026-12-02

The approved Farm sketch plays during eligible mornings in `L_Farm`, in the commit "Play the first Farm morning music cue". **For the milestone 2 play-test.**

- [x] **Music over morning chores** (why a person: timing and volume in the farm mix are a listening judgment). Sleep at the bed and listen as you go out to till or water. Check that the music entrance feels natural after the wake-up sounds and that the tools and outdoor ambience are easy to hear. Listen on a few mornings to see whether the recurring tune still feels welcome.

### Farm music fades, 2026-12-04

The Farm morning music now fades in over 3 seconds, and out over 4 at dusk, in the commit "Fade the Farm morning music in and out". **For the milestone 2 play-test.** The rules (the fade lengths on the placed actor, a fade instead of a cut at dusk) are automated tests; no test can hear the fade itself.

- [x] **The music's entrance** (why a person: whether a fade sounds natural is a listening judgment). Sleep at the bed and listen to the music start a few seconds after waking. Check that it rises in gently rather than starting at full volume, and that 3 seconds feels neither abrupt nor sluggish. If it doesn't, the length is `Fade In Seconds` on the `VestigeFarmMusic` actor in `L_Farm` (Details > Music).

### Hob's first voiced lines, 2026-12-02

Six of Hob's short texts now play as voice with their usual text (box or caption), in the commit "Voice Hob's first barks and greetings". **For the milestone 2 play-test.** The rules (which clip, stopping, loading, the clip fitting its caption, the recorded words matching the text) are automated tests; only how it sounds is left.

- [x] **Hob's six lines in the game** (why a person: how voices sound and feel over the ambience can't be judged by a test or a screenshot): in `L_Farm`, hear all six: the first meeting (`Hob.Meet.010`), a morning and an evening greeting (`Hob.Greet.Morning.1`, `Hob.Greet.Evening.2`), a repeat talk (`Hob.Again.1`) and the two passing lines (`Hob.Passing.Harvest` after a harvest, `Hob.Passing.Late` late in the day), by talking to him and walking near him. Look for: each voice plays in time with its text and is clear over the ambience (the wind, the night sounds); a passing line fades sensibly as you walk away from Hob and isn't heard from far off; and the last word of `Hob.Greet.Morning.1`, `Hob.Greet.Evening.2`, `Hob.Passing.Harvest` and `Hob.Passing.Late` is not cut off.

### Farm-grid placement, 2026-12-03

Select a sprinkler in the hotbar to preview its tile and coverage. E or gamepad X places it. See the commit "Add persistent placement on the farm grid". **For the milestone 2 play-test.**

- [x] **Preview and controls** (why a person: readability at the game camera and input on a physical controller). In a test session in `L_Farm`, enter `AddItem Base.Sprinkler 2` in the console. Select a sprinkler and aim at an empty tile, a tile at the field edge, and an occupied tile after placing one. Check that the ghost, the coverage outline and the blocked mark are easy to tell apart by day and at night. Try with a gamepad and judge whether aiming and pressing X to place feel consistent with using a tool.

### Settings menu, 2026-12-03

Escape (gamepad Menu) opens a settings screen with four volumes, graphics quality, window mode, resolution and V-sync, in the commit "Add a settings menu with volume and display options". **For the milestone 2 play-test.** The rules (the rows and their order, clamping, saving on close, the clock held, the HUD hidden, the buses set from the volumes, the keys through Slate) are automated tests; an off-screen screenshot at 1920x1080 and 1280x800 shows the screen drawn, so only what a person must hear, see on a real monitor and feel is left. Run these in Standalone Game or the packaged game: Escape ends Play in Editor.

- [x] **Listening to the volumes** (why a person: no agent can hear, and `-nosound` leaves the buses silent). Open the settings (Escape) in `L_Farm`. Check that Music changes the morning cue, Effects the tools, feedback and the farm ambience, and Voice Hob; that Master changes all of them; that 0% is silent and the 10% steps feel even (neither a jump near the top nor nothing near the bottom).
- [x] **Display changes and the Apply step on the real monitor** (why a person: a window change on real hardware, how the 15 s revert and the screen feel at a glance). In a standalone game: stepping Window mode or Resolution changes nothing until you press Apply (F, gamepad X, or the button); Apply changes the display once and shows the Keep / Revert confirm with the countdown; Keep stays, Revert and letting the 15 s run out go back, and Escape or B reverts without closing the screen; volumes, quality and V-sync still change at once; after Keep and closing, the mode is the same after restarting. Resolution is greyed in Borderless. Look at the screen at 1280x800 too: labels readable, the focused row stands out, the confirm reads clearly.
- [x] **Gamepad feel** (why a person: input on real hardware). Menu opens, the D-pad and the left stick move between rows and change a value (held repeat speed feels right), and B and Menu close.

### Sprinkler, 2026-12-04

The farm shop sells sprinklers for 500 coins. Placed sprinklers water at dawn. See "Water farm tiles with sprinklers at dawn" and "Sell sprinklers at the farm shop". **For the milestone 2 play-test.**

- [x] **First sprinkler in a normal season** (why a person: whether the price feels reachable and the change to the morning routine is noticeable). Use the starting seeds and buy the first sprinkler when the purse feels ready. Place it beside growing crops and a few empty tilled tiles. On the next morning, judge whether the wet soil makes it clear which pours you can skip, and whether the saved work feels worth the coins and field space.

### Dirty water, 2026-12-04

See "Add a placeable dirty-water source" and "Make the dirty-water source a spring". **For the milestone 2 play-test, after the home-farm blockout places the spring in `L_Farm`.**

- [x] **The water choice** (why a person: how the source and warning read at a glance and how much the shorter walk matters). On a normal morning, walk from the field to the spring and to the well. Check whether the rock seep reads as the pool's source from the game camera and whether the prompt makes the soil cost clear before filling. Use the dirty can and then switch back at the well. Check whether the can label and the soil's contamination cues make it clear which water you are using and why a normal crop on heavy soil has stalled. Then, with some clean water still in the can, face the spring: check that its prompt and its refusal read clearly and that the refusal sound fits (commit "Keep the dirty water source from spoiling clean water").

### Home farm blockout, 2026-12-05

The farm is laid out in `L_Farm` as a grey-box (farmhouse in the west with the bed indoors, the field, the well, bin, dispensers and the dirty-water spring in the east, Hob beside the farmhouse door, a visible edge all round), in the commit "Lay out the home farm blockout in L_Farm". **For the milestone 2 play-test.** The distances, routes, clear fronts, the closed room, the boundary and the light are automated tests (`Vestige.Level`); off-screen screenshots showed the first view, the room by day and by night and the night outside, so only how it feels is left. Run these in Standalone Game or the packaged game.

- [x] **The morning walk** (why a person: how long a walk feels). Start a new game, walk from the bed out of the farmhouse door to the field, then across it to the well and back. The planned walk is about 1.5 s from the door to the field and about 5 s from the door to the well. Does it feel short enough for a chore, or a trudge, or too short to feel like a place?
- [x] **The yard, empty or roomy** (why a person: whether space reads as breathing room or as nothing). Stand at the start and walk to the edge of the farm in each direction. The farm is 50 by 35 m with only the house, the field and the yard props in it. Does the space feel like room to build in later, or empty? Is the low edge ridge easy to see before you touch the invisible wall?
- [x] **The camera and the light in the farmhouse** (why a person: camera comfort and how the room feels). Failed on 2026-12-05: the room was "very very tiny" and its light white and clinical, "like stepping into a hospital". In the commit "Make the farmhouse bigger with a warm light" the room grew from 6 by 8 m to 10 by 10 m with 3.5 m walls (the door and the walk to the field unchanged) and its light became a warm lamp (about 3000 K) at the room's centre (a script bug had swapped its red and blue, so it rendered bluish-white); it stays a room in `L_Farm`, not a separate level. Walk in through the door, to the bed and into each corner, turning around, by day and after 21:00 (`SkipToTime 2130`). Is the camera comfortable now, and does the room read as a warm home rather than a clinic? If it is still cramped, the next step is hiding the roof and near walls while inside, a design of its own.

### Farm action feel: the hit lands with the swing, 2026-12-09

Each tool use now plays an upper-body animation and the farm changes (and the sound plays) when the tool meets the soil, in the commit "Land farm actions at the tool's impact, with a montage per tool". Retimed on 2026-12-10 after @DunderGG played it (too fast, the till sound late), in the commit "Give the farm actions a longer wind-up and a sound on the hit": a use is now 0.5 s with a longer wind-up and a short hold, the hit at 0.30 to 0.32 s, and the till and harvest sounds trimmed so the hit is at their start. Play both checks again on the new timing. **For the milestone 2 play-test.** The timing, the locked tile, the dropped hits, the cue swap, the slot name and the blend times are automated tests; an off-screen run showed `AM_Farm_Till` playing while the farmer kept walking at full speed and tilled soil behind him. The particle bursts have their own check below.

- [x] **The hit lands with the swing** (why a person: timing feel). In Standalone Game, use each tool once on a tile in front of you (hoe, seeds, watering can, and E on a ripe or withered crop). Does the soil change and the sound play at the moment the tool reaches the ground, not before the arm moves and not after it has finished? Is the short delay between the key and the result comfortable, or does the tool feel late? Do harvesting and clearing a withered crop still sound like a pull, not a bare click?
- [x] **Working along a row** (why a person: how the animation reads in motion). Hold the use key with the hoe and walk along the field, then again with the watering can. Do the legs keep walking while the arms swing, and does each swing read as one clean stroke per tile, without sliding or snapping back?

### Farm action bursts, 2026-12-10

Each farm action now throws a small burst of particles at the impact (soil clods and dust for the hoe, seeds and a puff for planting, drops for watering, green bits for harvest, straw bits for clearing), in the commit "Make the farm action bursts with an editor tool". **For the milestone 2 play-test.** That every burst plays once, every emitter runs, the materials and bounds are right and the cues point at the bursts are automated tests; off-screen stills showed the clods and drops on tilled soil by day.

- [x] **The bursts read and stay quiet** (why a person: how they look in play). In Standalone Game, use each tool on a tile in front of you by day, then again after 22:00. From the normal camera behind the farmer, can you see each burst, or does the farmer's body hide the one in front of him? Is planting's burst noticeable at all? At night, do the bits stay dark like the soil rather than glowing? Holding the use key along a row, are the bursts a pleasant accent or busy?
   - The till burst is visible from the normal camera, but not planting and watering.

Retuned on 2026-12-10 after that play-test, in the commit "Spread the planting and watering bursts past the farmer": planting, watering, harvesting and clearing now toss their bits up from about hand height past the farmer's shoulders, and every bit renders about twice as bright (the particle material's normal now faces up). Off-screen stills from behind the farmer show the seeds and drops beside his neck by 0.3 s; the farmer in them stood upright, so in play, bowing into the action, they should show earlier. **For the milestone 2 play-test.** Changed again the same day, in the commit "Throw the farm action bursts up from the soil", after @DunderGG saw them start in mid-air: every burst now starts on the soil, and the fastest bits rise to about 2 m.

- [x] **The bursts read from behind the farmer** (why a person: how they look in play). In Standalone Game, by day, plant, water, harvest and clear a tile in front of you from the normal camera. Can you see each burst over or beside the farmer? Do they still read as seeds, a splash, leaves and straw? Do they start on the soil, and does the toss look too high (a fountain)? Harvest's leaves were the faintest in the stills: are they enough? Then water and plant after 22:00: the drops and seeds may be visible, but no brighter than a pale object under moonlight; they shouldn't look like they glow.

### The level look, exposure range and night bias, 2026-12-11

For the milestone 2 play-test. Commit "Add BP_LevelLook and set up the farm's sun, sky light, fog and night exposure". The farm gets one level look (exposure range, adaptation speeds, vignette) and the night's exposure bias goes from -2.5 to -1.0 to match the new exposure floor. Everything that can be measured is automated or was checked off-screen: at High and Low the night's stills are as dark as before outside and the farmhouse room shows no sheen from the sky.

- [x] **The night and the farmhouse adaptation** (why a person: how the eye adaptation feels in motion, and how it looks on your monitor): in Play in Editor at High, `SkipToTime 2200`. Outside it should be as dark as before (stars, a dark yard, only the farmhouse door and window glowing). Then walk in and out of the farmhouse a few times at night and by day: the picture should settle at a speed that feels natural, neither snapping nor lagging for seconds.
- [x] **The lit room at night is not too bright** (why a person: a look judgment; my call as the test author): the farmhouse room at night now measures about 1.5 stops brighter than before (the floor on the exposure range lets the camera open further indoors). Stand inside at 22:00 and 02:00: the room should read as a warm lamp-lit room, not as a room lit by day. If it is too bright, tell the agent; the fix is the exposure floor in `EditorScripts/SetUpLevelLook.py`.

### Mutated crops show their own meshes, 2026-12-13

For the milestone 2 play-test. Commit "Show the mutated meshes on mutated crops". A mutated ripe turnip, potato or cabbage now has its own taller, twisted mesh (with the magenta glow) instead of the ripe mesh alone. That every crop that can mutate has such a mesh, taller than the ripe one, at most 0.6 m wide and drawn with instancing-ready materials is automated (`Vestige.FarmCrop.*`).

- [x] **Mutated crops read as mutated** (why a person: a look and feel judgment while moving): in Play in Editor at High, get some ripe crops to mutate (plant on contaminated soil) and walk round them by day. They should read as overgrown and twisted, odd but not unpleasant (no gore), stay clearly a turnip, a potato or a cabbage, and not crowd their neighbours.

### The hoe in his hand, 2026-12-27

**For the milestone 2 play-test.** The farmer now holds a real hoe, with a new two-handed swing that reaches the soil, and the hotbar shows its new icon (`Put the hoe in the farmer's hand with a swing that reaches the soil`). When the soil changes is automated (`Vestige.Farming.*`); the blade's height and both hands on the handle are checked by the script that makes the swing. Press Play on the farm with the hoe in hand.

- [x] **Hoeing a row** (why a person: looks and feel in motion): till a few tiles standing still, then hold E and walk along a row, then till the tile behind him. Does it look as if the blade does the work, seen from behind too, where his legs hide about half of it?
- [x] **Running with the hoe** (why a person: looks): run across the farm with the hoe in hand, seen from behind and from the side. The hoe swings up close to his face. Does it bother you?

### The pause menu, 2026-12-27

**For the milestone 2 play-test.** Escape or the gamepad Menu button opens Continue, Settings, Quit to title and Quit to desktop (`Open a pause menu with Continue, Settings and Quit on Escape`, `Quit to the title from the pause menu`). Keys, focus, the clock, the quit question and that quitting saves nothing are automated (`Vestige.PauseMenu.*`, `Vestige.PauseMenuInput.*`). Start the farm in Standalone Game, since Escape ends Play in the editor.

- [x] **In and out of the menu** (why a person: feel and hearing): open the menu with Escape and with the gamepad's Menu button, go into Settings and back, and close it. Does it feel quick, and do the sounds suit the farm as well as the title?
   - @DunderGG, 2026-12-27: it does what he expects with the keyboard and a gamepad. He missed a way back to the title screen, which the menu has since then. He didn't mention the sounds.
- [x] **The question before quitting** (why a person: tone): choose Quit to title and read the question, then go back and read Quit to desktop's. Is it clear what you would lose, without sounding alarming?
- [x] **There and back** (why a person: feel and hearing): from the farm, Quit to title, wait a moment, then Continue. Do it twice. After the last press the game waits a quarter of a second, so its sound can finish. Does the step to the title feel quick and clean, or slow? Does the farm's sound stop too abruptly?
   - @DunderGG, 2026-12-27, in the packaged build: going to the title is OK, and the farm's sound doesn't stop too abruptly.


### The bag in the HUD's frames, 2026-12-27

**For the milestone 2 play-test.** The grey squares behind the bag's slots are gone, the bag stands in the same cream and brass frame as the cards, and the hotbar stays where it is when the bag opens (`Draw the bag's slots like the hotbar's`). That the slots have no grey button and don't move is automated (`Vestige.Bag.*`). Press Play on the farm.

- [x] **The bag at a glance** (why a person: looks, real keys and pad): open the bag with Tab, then with gamepad Y, and move a stack. Does it look like part of the HUD, and is it clear which slot you are on (dark brown) and which stack you picked up (green)?
   - @DunderGG, 2026-12-27: yes to all, but he would like the dark brown in the yellow of the aiming frame.
- [x] **The yellow mark** (why a person: approving a new look): the slot you are on now has a yellow line with a thin dark edge instead of dark brown (`Mark the bag's focused slot with the aim's yellow`). Move over the slots, then onto the item in hand and pick up a stack. Is the yellow easy to follow, and do you still see at a glance which item is in hand?
   - @DunderGG, 2026-12-27: yes to both.


### Hob's real body, 2026-12-24

**For the milestone 2 play-test.** Hob's placeholder cubes are now his textured model, with the same cyan eyes (`Give Hob his real body`). That the model and eye material are on him, with no collision, is automated (`Vestige.Robots.HobsBodyIsTheImportedModelWithNoCollision`, `Vestige.Robots.HobsEyeSlotGlows`). Press Play on the farm; Hob stands by the farmhouse door.

- [x] **Hob in the game's light** (why a person: looks and first look): walk up to Hob by day and again late at night (type `SkipToTime 2300` in the console), from the Player Start and then at talking distance. Does he look like someone you would talk to, and can you still make him out at night, or are only his eyes left?


### The title's music and menu sounds, 2026-12-24

**For the milestone 2 play-test.** (`Play a theme on the title`, `Give the title menu its sounds`). Start in Standalone Game on `L_Title`.

- [x] **Pleasant to stay with** (why a person: listening): stay for three loops (the theme repeats every minute), move through the choices and enter the farm. Can you hear the loop point at 1:00, do the menu sounds grow tiring, and does the change to the farm sound natural?


### The moving title scene, 2026-12-23

**For the milestone 2 play-test.** The windmill, birds and nearest plants now move (`Bring the title screen's windmill, birds and plants to life`), and so do the crops in the field and the farmer's ponytail (`Let wind move the title's crops and hair`), more strongly and with the painted flowers and branches in front (`Make the title's plants move enough to see`). Start in Standalone Game on `L_Title`.

- [x] **Alive but calm** (why a person: feel and first look): leave the title alone for a minute. Does the view feel alive without pulling your eye from the choices, and do the crops, the sunflowers and the hair look like wind rather than water or rubber, with the crate, fence post and stones beside the big flowers looking still? The two sunflowers by the crate and the two by the table are now held still (`Hold the sunflowers beside the crate still`): do they look natural among the moving plants, or frozen? Then turn on Reduced motion and look at the title again. Does the still view feel complete?


### Title screen painting, 2026-12-23

**For the milestone 2 play-test.** A painting and logo now stand behind the title menu (`Put the painting and logo behind the title menu`).

- [x] **The painting on your own monitor** (why a person: looks, on real hardware). Open `Content/Maps/L_Title` and choose Standalone Game from the Play menu, fullscreen at your monitor's own resolution. Does the painting look sharp enough, or visibly soft?

