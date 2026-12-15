# HUD design

**Status:** Living HUD design record, started 2026-12-14. It owns detailed HUD composition, exploratory visuals, and player-facing HUD behavior. [GameDesign.md sections 12](GameDesign.md#12-presentation) and [14](GameDesign.md#14-decision-log) are authoritative for player-facing presentation decisions and their rationale; keep them in sync with this document when a direction is settled or revised. This document does not define runtime ownership or Unreal implementation. Those technical decisions and their rationale belong in [Architecture.md, Part B](Architecture.md#13-systems-and-ownership) and [DecisionLog.md](DecisionLog.md); Unreal UI and interaction implementation guidance belongs in [Systems/06-UserInterface.md](Systems/06-UserInterface.md) and [Systems/07-Interaction.md](Systems/07-Interaction.md).

**Idle-card copy:** The [draft pool](Spoilers/HUD/IdleCardPool.md) contains 20 spoiler-free level notes and 20 tips based on settled mechanics. Entries remain Draft pending layout, localization, and licensing review.

## Purpose

The HUD should keep farm work readable while giving the screen a visual identity drawn from Project Vestige's world. It should show the player where they are, what their current target is doing, and important changes in state without covering the farm view.

The pre-war interface style is established in the lore as friendly and homely: cream enamel, chrome and brass, rounded forms, warm orange glow tubes, and small print ([GameDesign.md section 12](GameDesign.md#12-presentation); [Lore.md section 3](Spoilers/Lore.md#3-before-the-war-the-automation-age)). The HUD should carry that style. The exact amount of wear and decorative treatment on its panels remains open for the artist's pass. Lore-specific illustrations should come from this game's places, machines, and characters rather than generic farm decoration.

## Saved concept image

![Exploratory HUD concept with a player-centred compass, matching corner cards, a level vignette, and general target information](HUDDesign-Concept-2026-12-14.png)

This is the latest exploratory mockup, saved as a design reference rather than approved production art. Its provenance and license record are in [LICENSING.md](../LICENSING.md#ai-generated-images).

## Current layout direction

### Top: compass

- Place the compass along the top of the screen.
- Keep the compass band and its clipped viewport fixed in the top safe area. Anchor only the heading marker to the player's projected horizontal screen position; the strip itself does not follow the player, so an offset camera cannot drag it off-screen.
- Drive the bearing from the active camera/view's world yaw, ignoring pitch and roll. Do not use the pawn's body rotation or farm-aim direction. The marker sits at the view heading above the player's horizontal screen position.
- Put the horizon panorama and every cardinal or intercardinal label on the same world-bearing axis. The zone's authored north yaw maps N; labels shift with the panorama under the marker, so N is at the marker only while the view faces north. Map each bearing to its shortest signed offset from view yaw in [-180°, 180°). Treat 0° and 360° as the same seam, wrap there without a jump, and clip at the viewport edge without clamping a bearing at the seam.
- In a later travel/discovery system, draw each eligible destination as its own icon above the panorama, positioned by its bearing relative to the player's heading. Show only destinations that system reports as discovered and currently reachable in this level; the compass communicates direction, not distance, and icons remain separate from the panorama. The current one-map slice has no runtime discovery or reachability provider, so its reversible placeholder is panorama and direction labels only, with no destination icons.

#### Exploratory home-farm landmark icons

This artist exploration turns the visible landmark types from the spoiler-free final table in [Region.md](Spoilers/Region.md#seen-from-the-farm) into separate transparent images. The contact sheet below shows the original illustrated treatment; the individual exports can be placed independently by bearing if this direction is carried into a later HUD pass.

![Exploratory transparent compass-location icons for the home farm](../Art/Export/Icons/CompassLocations/CompassLocation_ContactSheet.png)

In the sheet, the top row shows [farmstead ruin](../Art/Export/Icons/CompassLocations/T_Compass_farmstead_ruin.png), [distant skyline](../Art/Export/Icons/CompassLocations/T_Compass_city_skyline.png), [broadcast tower](../Art/Export/Icons/CompassLocations/T_Compass_broadcast_tower.png), and [dam](../Art/Export/Icons/CompassLocations/T_Compass_dam.png); the bottom row shows the [mountain range](../Art/Export/Icons/CompassLocations/T_Compass_mountains.png), [power pylons](../Art/Export/Icons/CompassLocations/T_Compass_pylon_line.png), [town settlement](../Art/Export/Icons/CompassLocations/T_Compass_settlement.png), and [solar field](../Art/Export/Icons/CompassLocations/T_Compass_solar_field.png). See the [32 px legibility preview](../Art/Export/Icons/CompassLocations/CompassLocation_ContactSheet_32px.png) and the [source images and exact prompts](../Art/Icons/CompassLocations/prompts.md); [prepare_icons.py](../Art/Icons/CompassLocations/prepare_icons.py) builds the exports and sheets.

These are prototype illustrations for a later compass feature. They do not add location data, discovery or reachability rules, waypoint behavior, or navigability to the current game; the current HUD has no destination icons. They also do not settle which destinations should receive compass markers. The mountain range, dam, and distant skyline are only visible in clear conditions, as described in [Region.md](Spoilers/Region.md#seen-from-the-farm).

### Lower left: level and status

- Keep the date, clock, stamina, and coins in a compact information card at the lower left.
- Reserve a small picture area in the card for an illustration of the level currently being played. The home-farm sketch uses a farmhouse and field vignette; its exact picture is still to be planned. Other levels should use pictures that identify those places.
- Match the lower-left and lower-right cards in outer size and in their distance from their respective screen edges. Align their bottom edges and leave a clear gap around the bottom-centred hotbar.
- Give each card a fixed outer frame covering one quarter of the viewport's width and height: 320x200 px at 1280x800 with a 24 px edge margin, and 480x270 px at 1920x1080 with a 36 px margin. Use a 16 px inner text inset at 1280x800 (24 px at 1920x1080); preserve equal card bounds at each resolution. This is a narrow exception to the general localization rule against fixed-size text boxes: the outer card stays fixed, while its live text wraps within a measured region.
- Let date and clock use up to two lines together, stamina and currency one line each, target name two lines, target details three lines, and idle copy four lines. Card text must render at least 12 px tall at 1280x800 and must not shrink below that floor at 1920x1080. Fit translations up to 33% longer than the English copy by wrapping within these limits; never clip, ellipsize, scroll or auto-shrink the text. If localized wording still exceeds its line cap, rewrite it to a concise equivalent or adjust the interior layout while keeping the full meaning and the fixed outer frame.

### Bottom centre: hotbar

- Keep the hotbar at the bottom centre, with the held-item label above it and the selected slot clear at a glance. Its current layout and readability requirements remain in [GameDesign.md section 12](GameDesign.md#12-presentation) and the [interface guide](Systems/06-UserInterface.md).

### Lower right: general target information

- Use this card for concise information about the current target. Its contents depend on what the player is targeting; it is not a plant-only panel.
- Resolve one target in this order: (1) the current focused interactable when it offers an interaction option, matching what the interaction component would use; (2) the current farm tile aimed by movement and facing. This keeps the card aligned with the action source first while still describing a farm tile when no usable interactable has focus. Do not add a camera-gaze target query ([GameDesign.md section 6](GameDesign.md#6-farming); [interaction guide](Systems/07-Interaction.md)).
- Show a target's name and the concise state or description available for it. If a valid target has no authored target information, keep the target visible and show its name when available followed by `No further details.`; if it has no stable name, show `Target details unavailable.` Its normal action prompt remains available. Do not replace an unsupported target with idle content.
- For an unripe crop, show `Growth X/Y` from completed growth days over days to maturity. `Grows tonight` means the current overnight tile update will increase its growth days before the nightly water fall: it must be planted and unripe, have water now, and this watered night must complete the crop's cadence at the tile's current contamination. Dry nights change neither growth days nor the accumulated watered-night count. If the crop is watered but this night does not complete its cadence, say `No growth tonight` and may show how many further watered nights the cadence needs; for example, on a fresh two-night cadence, `No growth tonight — needs 1 more watered night`. If its cadence is zero at this contamination, say `Cannot grow at this contamination`. For example, `Turnip · Growth 2/3 · Dry — no growth tonight`. The current assumed normal-crop cadence is one watered night per growth day on clean soil, two on lightly contaminated soil, and none on heavily contaminated soil; the cleaning crop has its own data. Keep those values data-driven. Do not estimate a harvest date from current conditions or promise future watering. The HUD formats the farm-owned next-night result and refreshes it when the target tile or relevant field state changes ([GameDesign.md section 6](GameDesign.md#6-farming); [contamination guide](Systems/27-Contamination.md)).
- A ripe crop can show `Ready to harvest`; keep the existing specific interaction prompt, such as `F Harvest`, as the action cue.
- Other targets should show the most useful short description or current state available for that target. The lower-right panel in the concept is general information, not an inventory-item description pasted onto every target. Inventory descriptions continue to describe the held or harvested item in the bag.
- Only when neither target source has a target, show one gameplay tip or spoiler-free lore note relevant to the current level. Start each level with a tip, then alternate tips and lore notes; if one type has no eligible note, use the other. The initial display interval is 45 seconds. Keep each full message still and readable while it is displayed; do not scroll it like a ticker.
- Target information immediately replaces the idle message. Pause rotation while a target is showing, a dialogue or menu is open, or the game is paused. When the card returns to idle, resume the same message with a fresh 45-second interval. If neither type has an eligible message and there is no target, use the neutral prompt `Face an object or farm tile to see details.` Clear stale target details before showing idle content.
- Tips reinforce play and never replace the tutorial or stable control discovery. The writer authors lore notes in `Docs/Spoilers/`; keep major reveals and undiscovered people or places out of ordinary HUD content.
- The separate fixed lower-right controls box is omitted from the current concept. Specific action prompts remain. Where always-available hints such as `E Use item` and `Tab Bag` belong is still open.

### Art layers

- Build the HUD from separate UMG image and text elements. Use artwork as image or brush layers behind live labels, values, prompts and target text; do not bake those changing elements into a complete HUD image.
- Keep the horizon panorama, lower-left level vignette, each transparent compass-location icon, and each panel frame as separate assets. This lets the panorama align to world bearings, the vignette identify the current level, markers move independently, and UMG render live content above the frame art.

#### Exploratory HUD frame candidates

These three frame images explore the cream-enamel, chrome and brass treatment for the compass, hotbar, and status cards. They have transparent exterior pixels and blank enamel interiors; UMG supplies the heading labels, slots, values, prompts, illustrations, and other live content as separate elements.

**Compass surround** — wide frame for the player-centred compass. Its rails stay plain for nine-slice scaling.

![Exploratory compass surround](../Images/ConceptArt/HUDFrames/CompassFrame-Codex.png)

**Hotbar surround** — shallow tray frame behind the separate item slots and selection state.

![Exploratory hotbar surround](../Images/ConceptArt/HUDFrames/HotbarFrame-Codex.png)

**Status-card surround** — reusable frame for the lower-corner information cards.

![Exploratory status-card surround](../Images/ConceptArt/HUDFrames/StatusFrame-Codex.png)

These are exploratory candidates, not imported or integrated production assets. They were generated with OpenAI's image-generation tool through Codex; the tool did not expose a model ID. Source and licensing details are recorded in [CREDITS.md](../CREDITS.md) and [LICENSING.md](../LICENSING.md#ai-generated-images). The independent art review approved the three candidates with one low-priority follow-up: confirm the nine-slice margins and status-card fit at actual UMG dimensions. The status frame has a taller aspect than the concept mockup; nine-slice can expand its plain center without distorting the rounded corners, but the result still needs checking in the assembled widget.

The frame end caps are deliberately unlit in these static images. The separate state-light elements carry live status meaning and should be rendered and animated by UMG, following [State lights](#state-lights).

## State lights

The small lights in the HUD frame should read as illuminated indicators with a visible glow. They have meaning: they can pulse to give a quick visual cue for the current game state, rather than serving as static decoration.

- Reserve red for an immediate threat close to the player: a hostile inside its effective threat range or an active environmental hazard that can harm the player now. Pair it with a threat or hazard symbol, or a short label; colour alone must not carry the meaning. The red warning light is future work and does not exist in the current slice.
- At zero stamina, show an explicit amber `No stamina` warning with the numeric `0` and an empty-meter shape. This is the current zero-value state, not the separate saved late-night `Exhausted` state; both may be true at once. The current HUD turns the stamina text red at zero; replace that color cue during the visual pass without removing the warning.
- Turn the hostile cue on when a hostile is within its effective threat range: the encounter-defined range from which it can detect, close on, or attack the player. Do not require line of sight, so walls and cover do not hide a nearby threat from the cue. For other immediate hazards, show the matching hazard symbol or label while its active warning state poses immediate risk.
- Keep the hostile cue active while at least one hostile qualifies. Use a slightly wider exit threshold than entry threshold to avoid flicker at the boundary; give a slow pulse when it first activates, then hold a steady glow until it clears. Nearby enemies and danger lights are future work, not part of the current slice.
- Keep the established water and contamination cues distinct. Pair important state colours with a shape, symbol, or text cue so the information remains readable without colour distinction.
- For state lights other than the immediate-danger cues above, **recommendation:** use a steady glow while a state remains active and a slow, smooth pulse for a new or attention-worthy state. Avoid rapid flashing; retain a readable non-animated signal. Their final pulse behaviour and which states get lights are open decisions.

## Confirmed direction and open decisions

**Direction from @DunderGG:** a level-specific picture in the lower-left card; general information about the current target in the lower-right card; small HUD lights that visibly glow and may pulse to communicate state; red for immediate nearby hostility or danger with a non-color cue, and amber `No stamina` with an empty-meter shape and `0` at zero stamina; a top compass centred over the player; equal-sized lower-corner cards; no separate tiny lower-right controls box in the current concept.

**Current slice decisions (2026-12-15):**

- Keep the existing stacked action hints immediately above the right card, separate from rotating copy. Hide them with dialogue and menus as today.
- Provide concise target details for tiles and crops, beds, wells, shipping bins, seed dispensers and Hob using their existing state and interaction information. Keep the documented fallback for other valid targets.
- Use the home-farm pool of settled mechanics and spoiler-free visible regional facts. Start with a tip and alternate with lore at the existing 45-second interval.
- Keep normal status quiet. Show an amber light and empty meter at zero stamina; show tile water as Dry, Water 1 or Water 2 and contamination as Clean, Light contamination or Heavy contamination, using azure and magenta respectively alongside the existing soil cues. These are text cues, not additional illuminated lights. Pulse once smoothly when zero stamina begins, then hold steady. The slice has no reduced-motion setting or provider. When one becomes available, use a steady cue throughout for reduced motion; do not add a setting in this pass.
- The artist supplies the panorama, vignette, marker and frames, with assembled-size review before integration. Destination markers and crowded-bearing behavior await a travel/discovery provider. Red danger cues and their thresholds await authoritative threat and hazard states.

## Constraints for the visual pass

- Check legibility at 1280x800 and 1920x1080, including handheld layouts and translated text.
- Keep the world visible around the cards; keep illustrations behind empty portions of panels, away from live text.
- Follow the event-driven UMG practices in [Systems/06-UserInterface.md](Systems/06-UserInterface.md): no per-frame widget bindings or Blueprint Tick, and only a few restrained HUD animations.
- Add manual checks for visual clarity and feel when the HUD pass is implemented. The [roadmap item](Roadmap.md#46-interface-and-input) remains open.

**Image provenance:** the saved HUD concept image was generated with OpenAI's image-generation tool available through Codex; the tool did not expose a model ID. Its prompt used @DunderGG's HUD direction and referenced an existing gameplay screenshot, the Hob concept sheet, and the Hearthwell brand visual. The compass-location icons were generated separately with the same tool; their exact prompts and source-file mapping are in [Art/Icons/CompassLocations/prompts.md](../Art/Icons/CompassLocations/prompts.md). Both are visual references for planned HUD integration; neither is imported into Unreal yet. See the AI-generated-art notes in [LICENSING.md](../LICENSING.md#ai-generated-images).
