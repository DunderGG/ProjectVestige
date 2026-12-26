# HUD design

**Status:** Living HUD design record, started 2026-12-14. It owns detailed HUD composition, exploratory visuals, and player-facing HUD behavior. [GameDesign.md sections 12](../GameDesign.md#12-presentation) and [14](../GameDesign.md#14-decision-log) are authoritative for player-facing presentation decisions and their rationale; keep them in sync with this document when a direction is settled or revised. This document does not define runtime ownership or Unreal implementation. Those technical decisions and their rationale belong in [Architecture.md, Part B](../Architecture.md#13-systems-and-ownership) and [DecisionLog.md](../DecisionLog.md). The HUD's exact sizes, insets and layers, like the rest of the Unreal UI guidance, are only in the [UI guide](../Systems/06-UserInterface.md): this document says what each part shows and what must stay readable, not how many units it takes. Interaction guidance belongs in [Systems/07-Interaction.md](../Systems/07-Interaction.md).

**Idle-card copy:** The [draft pool](../Spoilers/HUD/IdleCardPool.md) contains 20 spoiler-free level notes and 20 tips based on settled mechanics. The writer marked the 40 entries Ready for wording and continuity. Integration must check localized wrapping. The HUD layers are built from the AI-made frames and landmarks and the scripts' own drawing by [make_hud_layers.ps1](../../Art/HUD/make_hud_layers.ps1) and exported to [Art/Export/HUD](../../Art/Export/HUD). The art reviewer approved the panorama and the layers on 2026-12-16. Integrated UMG fit remains to be verified.

## Purpose

The HUD should keep farm work readable while giving the screen a visual identity drawn from Project Vestige's world. It should show the player where they are, what their current target is doing, and important changes in state without covering the farm view.

The pre-war interface style is established in the lore as friendly and homely: cream enamel, chrome and brass, rounded forms, warm orange glow tubes, and small print ([GameDesign.md section 12](../GameDesign.md#12-presentation); [Lore.md section 3](../Spoilers/Lore.md#3-before-the-war-the-automation-age)). The HUD should carry that style. The exact amount of wear and decorative treatment on its panels remains open for the artist's pass. Lore-specific illustrations should come from this game's places, machines, and characters rather than generic farm decoration.

## Saved concept image

![Exploratory HUD concept with a player-centred compass, matching corner cards, a level vignette, and general target information](../../Images/ConceptArt/HUDDesign-Concept-2026-12-14.png)

@DunderGG has approved this mockup as the visual fidelity target for the HUD pass. Match its warm brass-and-enamel finish, clearly glowing orange tubes, detailed horizon illustration, and richer farm vignette using separate production layers; keep changing labels and values live in UMG. This does not make the mockup itself production art or add destination markers, crop illustrations, or new gameplay states. Its provenance and license record are in [LicensingRecords.md](../LicensingRecords.md).

## Current layout direction

The player can set the interface scale ([GameDesign.md section 12](../GameDesign.md#12-presentation)), and the whole HUD scales with it on top of the existing DPI curve. The compass marker stays aligned with the projected player and may clip outside the band.

### Top: compass

- Place the compass along the top of the screen.
- At 100% scale the band is centred and takes a little under half of the viewport width. It shows enough of the horizon that four or five direction labels are readable at any heading, and nothing behind the player. Labels fade at the band's ends instead of being cut. Small tick marks stand at even steps between them.
- The panorama fills the band below the labels without touching them. Paint it close to the shape it is drawn at, so landmarks aren't stretched. The ridge and at least two landmarks must read as silhouettes at 1280x800. The broadcast tower's beacon is painted unlit, because red is reserved for danger.
- The heading marker is an orange pointer on the frame's top rim.
- On the home farm north is -Y, as the [home farm plan](../Levels/HomeFarm/README.md) has it: the farmer faces north at the start of a new game, and the farm road to the town runs east. Earlier builds called +X north, so the direction letters now stand 90 degrees from where play-testers saw them.
- Keep the compass band and its clipped viewport anchored in the top safe area, at a fixed authored size that the interface scale scales like the rest of the HUD. Anchor only the heading marker to the player's projected horizontal screen position; the strip itself does not follow the player, so an offset camera cannot drag it off-screen.
- Drive the bearing from the active camera/view's world yaw, ignoring pitch and roll. Do not use the pawn's body rotation or farm-aim direction. The view heading is the band's centre; the marker sits above the player, so it points at the heading while the farmer is centred on screen.
- Put the horizon panorama and every cardinal or intercardinal label on the same world-bearing axis. The zone's authored north yaw maps N; labels shift with the panorama, so N is at the band's centre only while the view faces north. Map each bearing to its shortest signed offset from view yaw in [-180°, 180°). Treat 0° and 360° as the same seam, wrap there without a jump, and clip at the viewport edge without clamping a bearing at the seam.
- In a later travel/discovery system, draw each eligible destination as its own icon above the panorama, positioned by its bearing relative to the player's heading. Show only destinations that system reports as discovered and currently reachable in this level; the compass communicates direction, not distance, and icons remain separate from the panorama. The current one-map slice has no runtime discovery or reachability provider, so its reversible placeholder is panorama and direction labels only, with no destination icons.

#### Exploratory home-farm landmark icons

This artist exploration turns the visible landmark types from the spoiler-free final table in [Region.md](../Spoilers/Region.md#seen-from-the-farm) into separate transparent images. The contact sheet below shows the original illustrated treatment; the individual exports can be placed independently by bearing if this direction is carried into a later HUD pass.

![Exploratory transparent compass-location icons for the home farm](../../Art/Export/Icons/CompassLocations/CompassLocation_ContactSheet.png)

In the sheet, the top row shows [farmstead ruin](../../Art/Export/Icons/CompassLocations/T_Compass_farmstead_ruin.png), [distant skyline](../../Art/Export/Icons/CompassLocations/T_Compass_city_skyline.png), [broadcast tower](../../Art/Export/Icons/CompassLocations/T_Compass_broadcast_tower.png), and [dam](../../Art/Export/Icons/CompassLocations/T_Compass_dam.png); the bottom row shows the [mountain range](../../Art/Export/Icons/CompassLocations/T_Compass_mountains.png), [power pylons](../../Art/Export/Icons/CompassLocations/T_Compass_pylon_line.png), [town settlement](../../Art/Export/Icons/CompassLocations/T_Compass_settlement.png), and [solar field](../../Art/Export/Icons/CompassLocations/T_Compass_solar_field.png). See the [32 px legibility preview](../../Art/Export/Icons/CompassLocations/CompassLocation_ContactSheet_32px.png) and the [source images and exact prompts](../../Art/Icons/CompassLocations/prompts.md); [prepare_icons.py](../../Art/Icons/CompassLocations/prepare_icons.py) builds the exports and sheets.

Since 2026-12-16 the compass panorama is assembled from these images, as @DunderGG allowed AI-made art in the HUD that day. As separate icons they remain prototypes for a later destination-marker feature. They do not add location data, discovery or reachability rules, waypoint behavior, or navigability to the current game; the current HUD has no destination icons. They also do not settle which destinations should receive compass markers. The mountain range, dam, and distant skyline are only visible in clear conditions, as described in [Region.md](../Spoilers/Region.md#seen-from-the-farm).

### Lower left: level and status

- About the left third of the card's content is a column: the clock's pill on top, then a picture of the level being played, keeping its proportions in the height left under the pill. Other levels use their own picture in the same place. The column is a third and not more so that "Stamina 100 / 100" stays on one line.
- To the right, from top to bottom with thin rules between: the date; stamina with a thin meter; coins. "No stamina" and "Exhausted" share a row under the meter that wraps when both show and don't fit, and it takes no space when neither applies. The clock stands in its own dark pill with orange digits, centred over the picture and left of the date. It does not sit beside the date, because at the card's smallest allowed text size the date and the pill don't fit on one line, and the card would then always grow.
- Both lower cards have the same width, the same minimum height and the same margin to the screen edges, and are low enough to leave the field in view. Their bottom edges line up with the hotbar's. Each has a small green enamel plate with a screw in its lower corner nearest the hotbar; it stays in that corner when the card grows, and no text touches it. A card that needs more room grows upward on its own: today that is the status card when the date wraps, when "No stamina" and "Exhausted" show together and don't fit one row, a longer translation, and the target card for a growing crop on contaminated soil.
- When the space beside the hotbar is too narrow, as at large interface scales, both cards move above it.
- Line limits: date two lines (the clock is one, in its pill, which keeps its offset from the card's top left corner when a long date grows the card upward), stamina and coins one each, target name two, target state three, idle note three, and the prompt at the target two. Text is at least 12 px tall at 1280x800 and 100% scale. Allow for translations 33% longer than English. Never clip, ellipsize, scroll or shrink text; reword it if it doesn't fit.

### Bottom centre: hotbar

- Nine square slots, each a dark, warm well with a cream and brass rim. Counts and slot numbers stay light on the dark well.
- The selected slot has a thick, glowing warm-yellow ring. The row stays level.
- The held item's name stands on a tab that rises from the centre of the frame's top edge and widens to fit. The use key stands to the left of the name when the item can be used. An empty hand shows no tab. The tab stops widening before it reaches the bag tab; longer text, such as a translated "Cabbage Seeds (10 days to ripen)", wraps to a second line or is reworded, and is never cut with an ellipsis, since the end of the label is the useful part.
- A small tab at the right of the top edge reads "Tab Bag" ("Y Bag" on a gamepad). On a gamepad, "LB" and "RB" sit as a pair of key caps above the frame's left end.

### Lower right: general target information

- Use this card for concise information about the current target. Its contents depend on what the player is targeting; it is not a plant-only panel.
- Resolve one target in this order: (1) the current focused interactable when it offers an interaction option, matching what the interaction component would use; (2) the current farm tile aimed by movement and facing. This keeps the card aligned with the action source first while still describing a farm tile when no usable interactable has focus. Do not add a camera-gaze target query ([GameDesign.md section 6](../GameDesign.md#6-farming); [interaction guide](../Systems/07-Interaction.md)).
- Show a target's name and the concise state or description available for it. If a valid target has no authored target information, keep the target visible and show its name when available, with `No further details.` under it only when it offers no action either; if it has no stable name, show `Target details unavailable.` The prompt at the target stays available. Do not replace an unsupported target with idle content.
- For an unripe crop, show `Growth 2 / 3` from completed growth days over days to maturity. `Grows tonight` means the current overnight tile update will increase its growth days before the nightly water fall: it must be planted and unripe, have water now, and this watered night must complete the crop's cadence at the tile's current contamination. Dry nights change neither growth days nor the accumulated watered-night count. If the crop is watered but this night does not complete its cadence, say `No growth tonight` and may show how many further watered nights the cadence needs. If its cadence is zero at this contamination, say `Cannot grow at this contamination`. The current assumed normal-crop cadence is one watered night per growth day on clean soil, two on lightly contaminated soil, and none on heavily contaminated soil; the cleaning crop has its own data. Keep those values data-driven. Do not estimate a harvest date from current conditions or promise future watering. The HUD formats the farm-owned next-night result and refreshes it when the target tile or relevant field state changes ([GameDesign.md section 6](../GameDesign.md#6-farming); [contamination guide](../Systems/27-Contamination.md)).
- A ripe crop shows `Ready to harvest`; the action cue is the prompt at its tile, `F Harvest`.
- Other targets should show the most useful short description or current state available for that target. The lower-right panel in the concept is general information, not an inventory-item description pasted onto every target. Inventory descriptions continue to describe the held or harvested item in the bag.
- Only when neither target source has a target, show one gameplay tip or spoiler-free lore note relevant to the current level. Start each level with a tip, then alternate tips and lore notes; if one type has no eligible note, use the other. The initial display interval is 45 seconds. Keep each full message still and readable while it is displayed; do not scroll it like a ticker.
- Target information immediately replaces the idle message. Pause rotation while a target is showing, a dialogue or menu is open, or the game is paused. When the card returns to idle, resume the same message with a fresh 45-second interval. If neither type has an eligible message and there is no target, use the neutral prompt `Walk toward an object or farm tile to see details.` Clear stale target details before showing idle content.
- Tips reinforce play and never replace the tutorial or stable control discovery. The writer authors lore notes in `Docs/Spoilers/`; keep major reveals and undiscovered people or places out of ordinary HUD content.
- The card shows, from top to bottom: the name as a title with a rule under it, and the state. It has no key prompt: that stands at the target itself ([the prompt at the target](#at-the-target-the-key-prompt)). A target's state text never repeats its prompt: with nothing to add, as at the bed, only the name shows.

| Target | Picture | Below the title |
|---|---|---|
| Growing crop | Its harvest item's icon | `Growth 2 / 3`, the growth meter, then one of `Dry · no growth tonight`, `Water 1 · grows tonight`, `No growth tonight · 1 more watered night` (`Slowed by contamination · 1 more watered night` where contamination slows the crop) or `Cannot grow at this contamination` |
| Ripe crop | The icon of the item it will give, mutated or not | `Ready to harvest`, the full meter |
| Withered crop | None | `Withered` |
| Grass or tilled soil | None | The water level |
| Shipping bin | None | `Pays 250 in the morning.` while it holds something that sells; `Buys your crops. Pays in the morning.` while it is empty |
| Seed dispenser | The seed's icon, with the seed's name as the title | `Grows in spring. 10 days to ripen.` |
| Machine dispenser | The machine's icon, with its name as the title | Nothing |
| Well | None | `Clean water. Refills overnight.` |
| Dirty spring | None | `Its water contaminates soil.` |
| Hob | None | `Looks after the house and the farm.` |
| Bed | None | Nothing |
| No target | None | `Field notes` as the title, then the note |

- A contaminated tile adds its level on a line of its own in the contamination colour. A clean tile adds nothing.
- Without a picture, the text uses the card's full width. A crop whose item has no icon is treated the same way. While an icon loads, its space stays empty so the text doesn't jump.
- The growth meter has one segment per growth day, filled green for completed days. Crops that need more than 12 days use one continuous bar, because the segments would be too thin to count. The numbers above the meter always give the exact count.

### At the target: the key prompt

- A small cream plate with a brass outline stands at the thing the interact key would use, with the key cap and a verb: `F Sleep`, `F Harvest`, `F Buy Turnip Seeds (10)`. At a dispenser with more than one offer, `Q / R Change` is a second line on the plate. An outline marks the thing itself, except a crop, whose tile frame does.
- Where it stands, when it hides and why are in [GameDesign.md, section 12](../GameDesign.md#what-f-would-use). It stays between the compass and the lower cards and hotbar, across the whole width of the screen.
- It uses the cards' text size and dark text colour, wraps to a second line and is never cut.

### Art layers

- Build the HUD from separate UMG image and text elements. Use artwork as image or brush layers behind live labels, values, prompts and target text; do not bake those changing elements into a complete HUD image.
- Keep the horizon panorama, lower-left level vignette, each transparent compass-location icon, and each panel frame as separate assets. This lets the panorama align to world bearings, the vignette identify the current level, markers move independently, and UMG render live content above the frame art.

### Assembled concept fidelity (2026-12-16)

The saved concept is the target for composition as well as finish: a side-by-side capture should read as the same HUD. It differs on purpose in six places: the compass shows four or five directions instead of eight, the status card has a stamina meter, its clock pill stands above the picture instead of at the right of the date, the radio tower's beacon isn't lit red, the green corner plates are plain unlit enamel, and no drawing runs under the status text.

#### HUD frames

These three frame images give the cream-enamel, chrome and brass treatment for the compass, hotbar, and status cards. They have transparent exterior pixels and blank enamel interiors; UMG supplies the heading labels, slots, values, prompts, illustrations, and other live content as separate elements.

**Compass surround** — wide frame for the player-centred compass. Its rails stay plain for nine-slice scaling.

![compass surround](../../Art/HUD/Source/CompassFrame-Codex.png)

**Hotbar surround** — shallow tray frame behind the separate item slots and selection state.

![hotbar surround](../../Art/HUD/Source/HotbarFrame-Codex.png)

**Status-card surround** — reusable frame for the lower-corner information cards.

![Status-card surround](../../Art/HUD/Source/StatusFrame-Codex.png)

These images are the sources of the HUD's frames, as @DunderGG allowed on 2026-12-16. They were generated with OpenAI's image-generation tool through Codex; the tool did not expose a model ID. The scripts in `Art/HUD/` cut, clean and scale them, and the textures are imported into Unreal. The compass and hotbar frames are used at their exact size, with their tubes painted lit. The card frame is nine-sliced, so its tube holders are not part of it and the lamp is a separate image on the card's outer edge. Source and licensing details are recorded in [LicensingRecords.md](../LicensingRecords.md).

The HUD uses these three frames. The compass and hotbar tubes are painted lit in the textures. The status card's lamp is a separate layer because it is live: UMG renders and animates it, following [State lights](#state-lights).

## State lights

The orange tubes in the frames glow steadily as part of the art, as in the concept: two on the compass, two on the hotbar, and one on the outer edge of each card. They carry no meaning.

One is live: the status card's tube. It glows steadily like the others while there is stamina. While stamina is zero, it swells slowly between almost dark and its full glow, and returns to the steady glow when stamina does. Only its opacity changes, not its hue. "No stamina", the `0` and the empty meter show at the same time, so neither colour nor motion is the only sign. If a reduced-motion setting is added later, the tube stays almost dark instead.

The rules below are for warnings that carry meaning. Never flash a light rapidly.

- Reserve red for an immediate threat close to the player: a hostile inside its effective threat range or an active environmental hazard that can harm the player now. Pair it with a threat or hazard symbol, or a short label; colour alone must not carry the meaning. The red warning light is future work and does not exist in the current slice.
- At zero stamina, show an explicit amber `No stamina` warning with the numeric `0` and an empty-meter shape. This is the current zero-value state, not the separate saved late-night `Exhausted` state; both may be true at once.
- Turn the hostile cue on when a hostile is within its effective threat range: the encounter-defined range from which it can detect, close on, or attack the player. Do not require line of sight, so walls and cover do not hide a nearby threat from the cue. For other immediate hazards, show the matching hazard symbol or label while its active warning state poses immediate risk.
- Keep the hostile cue active while at least one hostile qualifies. Use a slightly wider exit threshold than entry threshold to avoid flicker at the boundary; give a slow pulse when it first activates, then hold a steady glow until it clears. Nearby enemies and danger lights are future work, not part of the current slice.
- Keep the established water and contamination cues distinct. Pair important state colours with a shape, symbol, or text cue so the information remains readable without colour distinction.

## Confirmed direction and open decisions

**Direction from @DunderGG:** a level-specific picture in the lower-left card; general information about the current target in the lower-right card; small HUD lights that visibly glow and may pulse to communicate state; red for immediate nearby hostility or danger with a non-color cue, and amber `No stamina` with an empty-meter shape and `0` at zero stamina; a top compass centred over the player; equal-sized lower-corner cards; no separate tiny lower-right controls box in the current concept.

**Current slice decisions (2026-12-15):**

- Provide concise target details for tiles and crops, beds, wells, shipping bins, seed dispensers and Hob using their existing state and interaction information. Keep the documented fallback for other valid targets.
- Use the home-farm pool of settled mechanics and spoiler-free visible regional facts. Start with a tip and alternate with lore at the existing 45-second interval.
- Label rotating copy Field notes. Start with a tip and alternate with lore, keeping each entry still for 45 seconds. Preserve the entry through targets, dialogue, menus and pause, then give it a fresh interval. With no entries, show the neutral facing prompt. These presentation choices are reversible.
- Destination markers wait for a travel or discovery system, and red danger cues for real threats and hazards.

## Constraints for the visual pass

- Check legibility at 1280x800 and 1920x1080, including handheld layouts and translated text.
- Keep the world visible around the cards; keep illustrations behind empty portions of panels, away from live text.
- Follow the event-driven UMG practices in [Systems/06-UserInterface.md](../Systems/06-UserInterface.md): no per-frame widget bindings or Blueprint Tick, and only a few restrained HUD animations.
- Add manual checks for visual clarity and feel when the HUD pass is implemented. The [roadmap item](../Roadmap.md#46-interface-and-input) remains open.

**Image provenance:** the saved HUD concept image was generated with OpenAI's image-generation tool available through Codex; the tool did not expose a model ID. Its prompt used @DunderGG's HUD direction and referenced an existing gameplay screenshot, the Hob concept sheet, and the Hearthwell brand visual. The compass-location icons were generated separately with the same tool; their exact prompts and source-file mapping are in [Art/Icons/CompassLocations/prompts.md](../../Art/Icons/CompassLocations/prompts.md). The concept image is a visual reference only. The compass panorama is assembled from the landmark images. See the AI-generated-art notes in [LICENSING.md](../../LICENSING.md#ai-generated-images).
