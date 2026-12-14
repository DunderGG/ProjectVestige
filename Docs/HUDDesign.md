# HUD design

**Status:** Living design record, started 2026-12-14. This captures the HUD direction and sketches-in-progress; it is not an implementation specification. [GameDesign.md section 12](GameDesign.md#12-presentation) remains the source for the game's overall presentation style. When a direction below is settled or revised, update this document and the game design decision log.

## Purpose

The HUD should keep farm work readable while giving the screen a visual identity drawn from Project Vestige's world. It should show the player where they are, what their current target is doing, and important changes in state without covering the farm view.

The pre-war interface style is established in the lore as friendly and homely: cream enamel, chrome and brass, rounded forms, warm orange glow tubes, and small print ([GameDesign.md section 12](GameDesign.md#12-presentation); [Lore.md section 3](Spoilers/Lore.md#3-before-the-war-the-automation-age)). The HUD should carry that style. The exact amount of wear and decorative treatment on its panels remains open for the artist's pass. Lore-specific illustrations should come from this game's places, machines, and characters rather than generic farm decoration.

## Current layout direction

### Top: compass

- Place the compass at the top centre of the screen.
- Align its midpoint and current-heading marker with the player's screen centreline, directly above the character. The direction strip moves around that centre marker as the player turns.
- Cardinal and intercardinal directions are the starting scope. Small silhouettes of established landmarks are an optional visual idea from the sketches; they do not imply waypoints or a map system.

### Lower left: level and status

- Keep the date, clock, stamina, and coins in a compact information card at the lower left.
- Reserve a small picture area in the card for an illustration of the level currently being played. The home-farm sketch uses a farmhouse and field vignette; its exact picture is still to be planned. Other levels should use pictures that identify those places.
- Match the lower-left and lower-right cards in outer size and in their distance from their respective screen edges. Align their bottom edges and leave a clear gap around the bottom-centred hotbar.

### Bottom centre: hotbar

- Keep the hotbar at the bottom centre, with the held-item label above it and the selected slot clear at a glance. Its current layout and readability requirements remain in [GameDesign.md section 12](GameDesign.md#12-presentation) and the [interface guide](Systems/06-UserInterface.md).

### Lower right: general target information

- Use this card for concise information about the current target. Its contents depend on what the player is targeting; it is not a plant-only panel.
- In the current game, farm targeting follows movement and facing, and the target tile is outlined ([GameDesign.md section 6](GameDesign.md#6-farming); [interaction guide](Systems/07-Interaction.md)). The panel should follow that target or the current interaction focus, rather than inventing a separate camera-gaze rule.
- A growing plant can show its name, growth progress, and whether it can grow tonight; for example, `Turnip · Growth 2/3 · Dry — no growth tonight`. Use actual growth state rather than a calendar-days estimate: dry nights pause growth, and contamination can slow it.
- A ripe crop can show `Ready to harvest`; keep the existing specific interaction prompt, such as `F Harvest`, as the action cue.
- Other targets should show the most useful short description or current state available for that target. The lower-right panel in the concept is general information, not an inventory-item description pasted onto every target. Inventory descriptions continue to describe the held or harvested item in the bag.
- The separate fixed lower-right controls box is omitted from the current concept. Specific action prompts remain. Where always-available hints such as `E Use item` and `Tab Bag` belong is still open.

## State lights

The small lights in the HUD frame should read as illuminated indicators with a visible glow. They have meaning: they can pulse to give a quick visual cue for the current game state, rather than serving as static decoration.

- @DunderGG's example is a nearby-enemy cue that could glow red. Enemies are future work, not part of the current slice.
- Red already marks the low-stamina warning in the HUD guide. If a future threat cue uses red, it needs a distinct symbol or shape as well; colour alone must not carry the meaning.
- Keep the established water and contamination cues distinct. Pair important state colours with a shape, symbol, or text cue so the information remains readable without colour distinction.
- **Recommendation to review:** use a steady glow while a state remains active and a slow, smooth pulse for a new or attention-worthy state. Avoid rapid flashing; retain a readable non-animated signal. The final pulse behaviour and which states get lights are open decisions.

## Confirmed direction and open decisions

**Direction from @DunderGG:** a level-specific picture in the lower-left card; general information about the current target in the lower-right card; small HUD lights that visibly glow and may pulse to communicate state; a top compass centred over the player; equal-sized lower-corner cards; no separate tiny lower-right controls box in the current concept.

**Still to decide before implementation:**

- The artwork and format for each level picture. The current home-farm vignette is a sketch, not approved final art.
- Which target types get information, how the panel behaves when there is no useful target, and how it handles targets without authored text.
- Where persistent non-contextual controls hints belong, if they remain on the HUD.
- Which game states deserve a light, their unique colour and symbol, and when they glow or pulse. Nearby enemies are a future example; red cannot be the sole cue because it already warns about low stamina.
- Whether compass landmark silhouettes stay in the design. Direction labels and the player-centred heading marker are the current core.
- Pulse timing, intensity, and the accessibility option for reduced motion.

## Constraints for the visual pass

- Check legibility at 1280x800 and 1920x1080, including handheld layouts and translated text.
- Keep the world visible around the cards; keep illustrations behind empty portions of panels, away from live text.
- Follow the event-driven UMG practices in [Systems/06-UserInterface.md](Systems/06-UserInterface.md): no per-frame widget bindings or Blueprint Tick, and only a few restrained HUD animations.
- Add manual checks for visual clarity and feel when the HUD pass is implemented. The [roadmap item](Roadmap.md#46-interface-and-input) remains open.
