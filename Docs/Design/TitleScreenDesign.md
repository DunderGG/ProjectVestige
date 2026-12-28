# Title screen design

**Goal.** Let the player spend a quiet moment with the farmer and robot, then get into the game with one press. Someone who starts immediately should never have to wait for an animation or a piece of music.

[Roadmap and open work](../Roadmap.md#title-screen-polish) · [Build order](#build-order) · [Verification](#verification) · [Handoff](#handoff)

![Title screen reference. A farmer and robot look over a valley at sunset. The logo and four choices sit on the right, with Continue selected.](../../Images/ConceptArt/TitleScreen-Concept-Codex.png)

[Open the full-size mockup](../../Images/ConceptArt/TitleScreen-Concept-Codex.png). This is the visual target selected by @DunderGG. It shows a **returning player**. On a first launch the same composition has a dim Continue and a bright New game. The [social preview](../../Images/Promotional/Vestige-Social-Preview-CGPT.jpg) explains the origin of the view. Follow the mockup wherever the two differ.

**How to use this document.** The picture and [roadmap](../Roadmap.md#title-screen-polish) set the direction. The numbered passes below are an implementation plan. Measurements, motion studies and proposed file names are starting points to test. The working menu has the painting, motion, enamel buttons, Settings and the saved day; [the UI guide](../Systems/06-UserInterface.md) says what is built. The mockup is a [design reference](../../LICENSING.md#ai-generated-images). It is one flat image. It contains neither hidden scenery behind the figures nor separate button assets. Keep it in `Images/ConceptArt/`. Create and review the production art separately.

## What the player sees

Think of the screen as three sheets viewed together. The lowest sheet fills the window. The two above it have transparent areas so you can see through to the scene. The menu must still work if the lower sheet is replaced with a plain colour.

| Back to front | What belongs here | What happens when the window changes |
|---|---|---|
| 1. Scene | Sunset, river, farm, farmer, robot, windmill and moving details | Fill the view. Extend or crop scenery at the edges. Keep the pair together. |
| 2. Logo | Project Vestige lettering, sun, rules, wheat, gear and their small shadows in one transparent image | Fit the whole mark above the menu without changing its proportions. |
| 3. Controls | Four buttons, selection lamp, live labels, status, warnings and confirmation | Allow labels to grow and keep every action reachable. |

These are **visual layers**. Common UI uses the word layer differently. Its Menu layer is a stack of interactive screens, like a pile of cards. Only the top screen should handle input. The scene and logo never take focus or block a click. Keep the existing Game and Menu stacks.

## How to see the starting point

1. Open `Vestige.uproject`. In the Content Browser open **Content → Maps → L_Title**. Choose **Play → Standalone Game**. Starting on `L_Farm` intentionally bypasses the title. Close the game after observing focus and Back. Use disposable data for any save tests.
2. In **Content → Vestige → UI**, open `WBP_Title` in the Designer. A Widget Blueprint is a saved layout of controls. Its native C++ class supplies behaviour. Click the button names in the Hierarchy and compare them with the C++ bindings below. Inspect without saving.
3. In **Content → Vestige → Blueprints**, inspect the Class Defaults of `BP_TitleHUD` and `BP_TitleGameMode`. The HUD here is the host that puts the screen in the window. The mode keeps the farm clock still. No playable farmer needs to spawn to show the two figures.
4. Close the editor before building. Set up a task folder under `Saved/AgentWork/` for the baseline, captures and test logs. Record the revision, display size, interface scale, graphics preset and save state for each comparison.

### Current wiring

Paths starting with `/Game/` correspond to `Content/` on disk. A Blueprint named `WBP_…` is a widget. A `BindWidget` property expects a child with the matching name and compatible type.

| Follow the request | Where to look | Preserve |
|---|---|---|
| Launch | [DefaultEngine.ini](../../Config/DefaultEngine.ini), [maps guide](../Systems/20-MapsAndMenus.md), [title mode](../../Source/Vestige/Game/VestigeTitleGameMode.cpp) | Game opens L_Title, editor opens L_Farm. No pawn. The mode releases its own clock hold on exit. |
| Display | [Title HUD](../../Source/Vestige/UI/VestigeTitleHUD.cpp), [layout](../../Source/Vestige/UI/VestigeLayoutWidget.h) | Create WBP_Layout once per local screen, push WBP_Title on Menu, restore navigation on teardown. Keep the farm a soft destination reference. |
| Choose | [Title widget](../../Source/Vestige/UI/VestigeTitleWidget.cpp), [button](../../Source/Vestige/UI/VestigeSettingButton.cpp) | The widget owns focus, labels and confirmation. The HUD receives requests, guards duplicate travel and handles failure and Quit. |
| Enter the farm | [Save subsystem](../../Source/Vestige/Save/VestigeSaveSubsystem.cpp), [saving guide](../Systems/01-Saving.md) | Probe before choosing. Load or reset only through the guarded request. Keep the existing day-one checkpoint and two-file recovery rules. |
| Rebuild the layout | [SetUpTitle.py](../../EditorScripts/SetUpTitle.py) | The script rebuilds the tree and reapplies defaults. A Designer-only edit can disappear on the next run. |

## Artwork inventory

The generated originals are in `Art/Title/Source/`. `Art/Title/clean_title_cutouts.py` makes the textures to import from them, in `Art/Export/Title/`: it clears the stray pixels around the cutouts, spaces the wheel's blades evenly and centres its hub. Import from `Art/Export/Title/` and never edit the files there; change the script and run it again.

They were generated with OpenAI's image tool through Codex, after the [selected mockup](../../Images/ConceptArt/TitleScreen-Concept-Codex.png), and @DunderGG approved them for the game on 2026-12-23 ([record](../LicensingRecords.md#interface-and-title-art), [terms](../../LICENSING.md#ai-generated-images)). Keep the mockup for comparison only. Follow [pass 3](#3-produce-the-scene-and-logo) for import. The painting is smaller than 1080p. Inspect fine edges and softness at actual display size.

### File map

Use pixels from the top left, with Y increasing downwards. A source rectangle is (left, top, width, height). An anchor is the point on a piece that stays attached to its destination. Keep transparent padding when using these numbers.

| File | Pixels | How to use it |
| --- | --- | --- |
| `T_Title_Scene.png` | 1672 × 941 | The painting, for the moving and the still version. The farmer and Hob are painted in. The windmill has its tower, axle and tail; the wheel and the birds are separate. For a still, stop the wheel. |
| `T_Title_Logo.png` | 1672 × 941 | Transparent raster wordmark. Start with a 590 × 332 box centred at (1344, 198) on the reference layout. Keep it clear of the moving layers and ignore pointer hits. |
| `T_Title_Buttons.png` | 1774 × 887 | Blank enamel faces. Green (56, 134, 1658, 308) and focused cream (56, 471, 1658, 308). Start near 384 × 78 per face. Preserve the rounded ends and stretch only the centre. |
| `T_Title_Lights.png` | 2172 × 724 | Unlit (447, 110, 480, 480) and lit (1240, 110, 480, 480). Start at 32 × 32 centred 14% across each button at half height. Use live Common UI text and the states in pass 4. |
| `T_Title_Rotor.png` | 1254 × 1254 | Face-on wheel with transparent gaps. The hub is the exact centre of the picture. Place it on the tower's axle at (242, 91). Start with a 166 × 166 box including padding. |
| `T_Title_Birds.png` | 2172 × 724 | Three right-facing poses in one row. Each cell is 724 × 724. Split at X = 724 and 1448. Use one pose at a time for each bird. |
| `T_Title_Grass.png` | 1254 × 1254 | Golden foreground tuft. Place the root near (594, 1230) at (919, 950) with a 123 × 123 box. |
| `T_Title_Flowers.png` | 1254 × 1254 | Pink wildflowers near the right rock. Place the root near (626, 1188) at (1460, 950) with a 106 × 106 box. |

### Assemble the motion study

1. **Keep the scene together.** Scale the painting and all four additions as a group to fill the viewport. Apply the same crop offset to each. For a square cutout, subtract the source anchor multiplied by display width divided by source width from the destination to find its top left. Clip to the painting. Keep the logo and interactive controls above this group with their own responsive layout.
2. **Turn the wheel.** Put the pivot at the bearing before rotating. At rest the visible diameter should be about 145 pixels. Check a quarter turn and a full turn against the stationary axle. For a fixed cap, cover the turning centre with a stationary circular sample of the hub. The painted highlights turn with the wheel. If they distract, use the silhouette as a modelling reference for the [3D study](#2-prove-the-movement-on-a-small-sample).
3. **Register the birds.** Within each cell use approximate shoulder anchors of (402, 375) for up, (374, 367) for glide and (380, 362) for down. Draw each cell about 32 pixels wide. Check the body stays in place while stepping up → glide → down → glide at a fixed point. Try 0.1 seconds per pose with longer glide holds. Fly three birds on a smooth arc through (353, 147), (629, 109) and (962, 178) over eight seconds. Vary height by up to 20 pixels and stagger starts. Fade at the ends in clear sky, before the lettering. These poses suit distant birds. Use articulated wings for close views.
4. **Bend the plants.** The extra clumps sit in front of the fence and rock. Their roots are deliberately below the bottom edge. Attach each texture to a subdivided strip with the bottom pinned. Increase sideways movement gradually up the stem. Ease the tips 3–5 pixels left and back, delaying the flowers by about half a second. Inspect both extremes for a cut edge or exposed base. The field and the hair stay part of the painting; the painting's own material moves them (see below).
5. **Compare at rest.** Freeze the wheel, settle the plants and hide the birds for reduced motion. Keep the same background throughout that switch. Check the axle, roots and button focus at both layout sizes before expanding the study. These files supply artwork only. The animation, masks and runtime integration still need building.

## Build order

Take one numbered pass at a time. Start each with the preceding accepted result, keep an independent fallback and compare the result before continuing. A later pass may expose a problem in an earlier one. Fix the earliest failing pass first.

| Pass | Smallest useful result | Who prepares it |
|---|---|---|
| [1. Layout](#1-establish-a-baseline-and-a-still-layout) | Two window sizes with the controls in place | Artist and test author |
| [2. Movement](#2-prove-the-movement-on-a-small-sample) | Matching still and moving studies, with costs | Artist, architect and implementer |
| [3. Art](#3-produce-the-scene-and-logo) | Rebuildable scene pieces and a clean transparent logo | Artist |
| [4. Controls](#4-build-the-controls-in-common-ui) | One working button in every state, then the whole column | Artist and implementer |
| [5. Settings](#5-connect-settings-and-verify-every-choice) | Open, change a setting, go back and repeat | Implementer and test author |
| [6. Saved morning](#6-show-the-saved-morning-safely) | A preview that agrees with Continue | Implementer and test author |
| [7. Sound](#7-add-music-and-menu-sounds) | One seamless loop, then the handoff to the farm | Audio designer, implementer and test author |

**Example assignment for a fresh session**

> Work on pass 1 of Docs/Design/TitleScreenDesign.md only. Read AGENTS.md, the roadmap's Title screen polish section and the current wiring in the guide. Inspect the reference at full size. Capture the working title before changing anything. Produce the two layout studies in the task folder, compare them with the ruler, record any fit problems and leave the handoff at the end of the guide. Keep production assets unchanged.

For later passes, substitute the pass number, its smallest result and the path to the previous handoff. Give the implementer the approved design and review findings for that pass. A missing decision should come back to its owner before production code depends on a guess.

Use [AGENTS.md](../../AGENTS.md) for each change. These proposals do not approve new runtime ownership. Before introducing a new owner, field, cross-class interface, dependency, persistent preference, per-frame or timer work, use Lane C with the applicable [system guides](../Systems.md), [ownership table](../Architecture.md#13-systems-and-ownership) and [decision log](../DecisionLog.md). Review even a disposable prototype under the project rules. Record settled presentation choices in [GameDesign.md](../GameDesign.md#12-presentation). Keep experiments out of the shipped maps and assets.

### 1. Establish a baseline and a still layout

**Why first?** A striking painting can make a poor menu if the buttons cover the figures. Find out with simple shapes before anyone paints final art.

1. Capture the current title at 1920×1080 and 1280×800. Record launch and frame measurements as described under [Verification](#verification). Get fresh and returning save states using the isolated fixtures.
2. Make a separate layout study at 1920×1080. Use a dark block for the right side, silhouettes for the pair, a rectangle for the logo and four live or placeholder button shapes. Compare with the mockup at the same size. Do not import the reference into the game.
3. First look at the screen from across the room. Can you pick out the pair, read the name and identify the selected action in that order? Then hide the buttons. The landscape should still make a coherent picture.

**How to get the comparison images.** Follow the off-screen capture example in [Coding Guidelines §13](../CodingGuidelines.md#13-testing). For the default launch omit its explicit farm map, find the world at `/Game/Maps/L_Title.L_Title` and skip the farm commands. Use `Shot ShowUI` through the game viewport. A high-resolution scene capture can leave out the entire menu. Run `r.SetRes 1280x800w`, wait for the layout to settle and take another shot. Allow several real seconds to finish saving before Quit. Check the PNG dimensions under the isolated run's `user/Saved/Screenshots/WindowsEditor/` and label each copy with its size and save state.


#### Layout ruler

Approximate bounds measured from the 1672×941 reference. The second column uses a 1920×1080 design canvas at 100% interface scale. Coordinates start at the upper left and increase right and down. To convert a point, multiply its x by 1920/1672 and its y by 1080/941. For example, the sun at (741, 276) lands near (851, 317).

| Feature | Design coordinates | What to watch |
|---|---|---|
| Windmill axle | (263, 110) | Blades may leave the top edge. Keep the hub visible. |
| Farmer's hair tie | (456, 388) | Fixed point for the ponytail. Leave light between the two heads. |
| Sun | (851, 317) | Keep the brightest sky clear of the lettering. |
| Visible logo including rays | x 1232–1853, y 49–404 | About 621×355. Preserve the rays, wheat tips and shadow. |
| Four button faces | x 1332–1771, top edges 451, 561, 670, 780 | About 439×88 each, with 21–22 units between. Centre the column near 81% of screen width. |
| First focus lamp | (1392, 495) | About 60 units in from the left. Reserve equal padding on both ends for centred labels. |
| Status | Below the last face ending near y 868 | Use the empty space for the farm date or a short explanation. A warning can use the space freed by the hidden choices. |

**Fit the picture and controls differently.** The picture fills the window without stretching. For a centred 16:9 picture filling 16:10, about 5% disappears from each side. Paint extra scenery around the edges. At ultrawide ratios extend the sides or adapt framing before losing the heads or rotor. The controls must stay inside the window. Unreal's DPI scaling converts layout units into screen pixels. Check the actual available size after scaling, without multiplying by the player's scale a second time.

Start with an upper-right anchored column, centre the buttons under the mark and keep a safe inset. On a smaller usable canvas let the column expand towards the centre, reduce empty gaps and fit the logo into the remaining height first. Keep text at the player's chosen scale. Switch to a compact arrangement with a smaller mark and room for wrapped labels when necessary. Recalculate on layout or settings changes. Check [the current scale range](../../Source/Vestige/Core/VestigeSettingsLocal.h) at 60%, 100% and 150%, including a label one third longer than the English version. If the warning and both confirmation buttons cannot be seen together, fix the layout before adding art.

**Pass when** the mock layout stays readable at both sizes, the pair stays visible and every choice can be reached. Save a clean capture and one with the design bounds marked for the artist.

### 2. Prove the movement on a small sample

**Question to answer.** Can a fixed view feel alive without loading a second farm? Try a **2.5D** study first. The distant landscape is a painting. A few foreground pieces have real shape and joints. The camera never moves, so an artist can spend detail on what is visible.

1. In a disposable Blender scene, place a fixed camera facing a rough painted valley, a fence and the two silhouettes. Lock its transform. Use the same camera and sunset direction for every render. Start with one plant clump, one ponytail, a windmill and a test bird. Make an identical still pose.
2. In Blender, model a stem with enough segments to bend. Fix its base, give the next sections increasing freedom and attach the leaves to the stem. Pose a slight bow and release. Give the ponytail a short chain of joints anchored to the band. Let the middle follow the base and the tip follow the middle. Scrub frame by frame and check that the roots and band stay attached.
3. Put the rotor origin on the axle, separate the fixed hub cover and rotate the blades around the axle. For an angled wheel, turn it in 3D before projecting it into the picture. Pose the bird's wings around the shoulders, with a folded upstroke, spread downstroke and a glide. Move the body along a shallow arc. Check the bird passes behind the skyline.
4. Render a short preview at the intended framing. Compare with the still at normal speed and quarter speed. Look for rigid sliding, rubbery faces, detached leaves, coincident motion and obvious resets. Never bend the whole reference image to fake local movement.

   **Worked example for the rotor.** In Blender, a keyframe saves a pose at a chosen frame. At 24 frames per second, a 24-second turn spans 576 frame intervals. Set a local Euler rotation key at 0° on frame 1 and 360° on frame 577 about the axle. In the Graph Editor choose linear interpolation for that rotation so it turns at constant speed. Preview frames 1–576 on repeat. Frame 577 repeats the starting pose, so including it in the loop would introduce a tiny pause. Use eased motion for the plants so they slow down as they change direction.

5. After design review, reproduce the small study in an isolated Unreal test with the real menu scale, plus a still fallback. A candidate is a painted distant plate with a few local animated meshes or small masked materials. A material is a drawing recipe on the GPU. A mask marks the parts allowed to move. A weight of zero at a stem's root and a smooth increase towards its tip keep it planted. Test one approach per element before duplicating it.
6. Compare the still and moving builds on the same hardware. Check [cost and responsiveness](#verification), silhouette quality, loop seams and the ability to stop movement cleanly. If only the hair fails, try a small articulated mesh or local authored frames for the hair. A full cinematic, playable farm or permanent video dependency would need a separate cost and design review. Record the chosen approach and rejected tests before producing the rest.

#### Motion study values

These are trial values at the design size. Run a minute or more with the menu untouched. Motion should be easiest to notice when looking away from the controls.

| Element | First experiment | Reject if |
|---|---|---|
| Crop rows and flowers | Bow tips by 3–6 pixels in the middle distance. Stagger neighbouring groups by 0.3–0.7 seconds, carry a gust across the field and let it settle. | Every row rises together or a root slides. |
| Hair and clothing | Follow the same breeze with a slight delay at the loose ends. Keep the figures' weight on their feet. | The face, shoulders or whole figure stretch. |
| Windmill | One turn in about 24 seconds. Compare the same angle one turn apart. | The tower rocks, the axle wanders or the turn jumps at the seam. |
| Birds | Three to five silhouettes over 6–10 seconds in the clear sky. Stagger wing beats and glides. Leave long empty stretches. | They cross the lettering, pop into view or reappear like a metronome. |
| Sky and water | Start still. Try a slow glint on the river only if it adds depth. | A flicker draws the eye away from focus. |

**As built (2026-12-24).** The painting's material bends the field and the ponytail through a mask, with no new art. The ponytail reaches at most 3 painting pixels. The first crop movement, also 3, was too small to see (@DunderGG, 2026-12-24): the field now bends up to 10 pixels where a gust front passes and its leaves turn lighter there, and the painted sunflowers, pink flowers and right-hand branches each nod as one piece, up to about 8. The wind blows right to left, as the painted ponytail streams: a gust crosses the field every 7.3 seconds with calm between, in waves several plants wide that lean downwind. The ponytail swings from its tie in the same gust, a moment later; the shirt under it is masked out. The fences, figures, crate, tomatoes, mug, table, cloth and bench stay still, and so do the two sunflowers in front of the crate and the two beside the table, whose soft edges bent them (@DunderGG, 2026-12-26); one fence post and the stones may still shift slightly within about 30 pixels of another sunflower head. The hair is judged in play: `HairAmplitude` 0 stops it if it looks rubbery.

**Reduced motion.** Compose a still with the rotor at a pleasing angle, crops at rest and birds out of frame. Use that pose from the first visible frame when reduced motion is enabled. Stop decorative work, retain instant focus feedback and leave audio levels independent. Plan the option and its persistence through the [settings guide](../Systems/17-Settings.md) before adding a preference. Test toggling both ways, reopening Settings and relaunching. A still is also the fallback when moving pieces are unavailable.

**Pass when** the art reviewer has seen both previews, the technical reviewer has measurements and the proposed method can run while the game clock is held. Do not start the full asset set on the strength of a still screenshot.

### 3. Produce the scene and logo

1. **Make a clean background.** Paint the uninterrupted sky, mountains, valley, river, bridges and distant buildings. Keep the brightest reflection below the sun. Paint behind the hair, blades, plants and birds through their entire range of travel. When an object moves away, the viewer should see the scenery that was behind it.
2. **Arrange depth.** From far to near, compose sky, birds, distant land, fields, barn and tower, rotor and cap, farmer and robot, fence and foreground flowers. Use the right hillside and foliage to darken the menu area naturally. Avoid signs, spoilers and a hard split down the screen. Merge surfaces that never move relative to one another when nothing crosses between them.
3. **Register the parts.** Give each piece the same full-frame origin during authoring. Record the cropped rectangle, attachment point and pivot in the export recipe. Include clearance for motion and filtered edges. Match the sunset highlight along the pair's shoulders and leave the robot's silhouette distinct from the barn.
4. **Create the logo separately.** Draw a clean scalable master with the sun and rays, widely spaced PROJECT, larger arched VESTIGE, wheat and gear. Check spelling at thumbnail size. Export a transparent colour PNG with unassociated alpha, meaning opacity is stored separately from colour. Keep clear holes inside letters and a few pixels of padding around the outer shadow. Try a 1024-pixel-wide export preserving the aspect ratio. Inspect on black, white and the actual hillside for fringes and lost rays.
5. **Prepare reproducible sources.** Suggested locations are `Art/Title/Source/` for layered masters, `Art/Blender/` for geometry, `Art/Export/Title/` for exports and `/Game/Vestige/UI/Title/` for UI textures such as `T_Title_Logo`. The 2D art is in the first and third; the others are proposals. Keep scene geometry with its approved world-art owner. Follow [CONTRIBUTING.md](../../CONTRIBUTING.md) and record origins and rights in [CREDITS.md](../../CREDITS.md) and [LicensingRecords.md](../LicensingRecords.md). Get the maintainer's yes before using third-party or paid material, or images from an AI tool LICENSING.md doesn't cover yet.
6. **Import and inspect.** Use [the HUD layer builder](../../Art/HUD/make_hud_layers.ps1) and [HUD importer](../../EditorScripts/SetUpHudArt.py) as examples for a separate title recipe. For small colour UI textures try the existing UI group, Editor Icon compression, sRGB, Clamp on both axes, SimpleAverage mip generation and Never Stream. Mips are smaller copies that reduce shimmer when scaled down. Check the imported mip chain, alpha and cooked size. Keep numeric masks linear. Evaluate streaming and compression separately for the landscape.
7. **Budget the picture.** A single uncompressed 1920×1080 image with four bytes per pixel costs about 7.9 MiB before mips. Many transparent full-screen sheets still cost memory and redraw the same pixels. Crop small moving parts and measure the cooked result. Justify higher resolutions with a side-by-side capture.

**Pass when** the artist can rebuild the exports, the reviewer can match the composition with the controls hidden, and the same scene shows no holes at the extremes of motion. Keep the scene independent of `L_Farm`, its pawn, weather, clock and save. Use the [animation](../Systems/13-Animation.md) and [content](../Systems/02-Content.md) guides where applicable.


### 4. Build the controls in Common UI

**Why use real controls?** The picture shows one moment. In play, Continue may be unavailable, labels may wrap and the player can move focus. Focus means the action that will respond if the player presses Enter or the gamepad's bottom face button.

#### First style study

Representative sRGB midtones from the reference are deep backdrop `#1A2B29`, green enamel `#1F3B29`, cream `#F1CF9C`, brass `#DAAC61` and dark focus text `#142E13`. Keep highlights local to the bevel. Start with the project's bold face and compare the visible capital letters with the reference, roughly 34–36 pixels tall at 1080p and 100%. Unreal's font size field is not a measurement of visible letter height. Measure a capture.

| State | Face and label | Additional cue |
|---|---|---|
| Available | Green, cream label | Raised rim, unlit lamp |
| Focused | Cream, very dark label | Lit amber lamp with a bright centre and visible ring |
| Pressed | Retain readable contrast | The focused face, darker, with the lamp still lit; immediate response, same outer size |
| Disabled | Muted, still legible | Lamp off, no focus or press, explanation in status area |

1. Draw blank button faces, rim, rivets and lamp. Use a nine-slice brush, which divides an image into corners, edges and centre. Preserve the rounded ends, stretch only the plain middle horizontally and keep rivets outside the stretch area. Place the lamp independently so it can light without moving the label. Inspect the narrowest and widest buttons.
2. Keep the title-specific style. `WBP_TitleButton` (`UVestigeTitleButton`) extends the settings button, whose native class moves focus and writes `LabelText`, and changes the face, lamp and label together in all four states. Apply, Keep and Revert stay `WBP_SettingButton`. Reset visuals when focus, enabled state or press changes, including release outside a button.
3. In the layout study, use this tree as a visual guide. Bracketed names indicate a proposed addition or group. Scene placement depends on the approved prototype. If the scene sits behind the UI, remove the old opaque full-screen fill that would hide it. Keep a plain fallback for missing scenery.

```text
WBP_Layout
  Menu stack
    WBP_Title
      [full-window overlay]
        [right column]
          [Logo image] or TitleText fallback
          [normal choices]
            ContinueButton (with the saved day as its second line)
            NewGameButton
            [SettingsButton]
            QuitButton
          MessageText
          [confirmation choices]
            CancelButton
            ReplaceButton
```

Position the message in the reserved space below the ordinary choices in the final layout, or above Cancel and Replace during confirmation. Give decorative images hit-test-invisible visibility. Keep the parent that contains the buttons interactive. Hiding an entire subtree from hit testing also hides its children from the mouse.

4. **Update the generator alongside the widget.** In [SetUpTitle.py](../../EditorScripts/SetUpTitle.py), follow `make_title`, `configure_input` and `main`. Keep a predictable root that the next run removes. The script temporarily changes the parent class while rebuilding required parts. Reapply the native parent and defaults after creating the controls. Preserve `TitleText` as a fallback because `NativeOnInitialized` currently writes it unconditionally. When the mark is present, show one title and retain an accessible name. Ensure only the visible choice group participates in layout and focus.
5. Coordinate native changes, widget names, types and [header bindings](../../Source/Vestige/UI/VestigeTitleWidget.h). Rebuild the editor with it closed before running the revised script. Use the script's commandlet instructions with the project and script paths resolved on this machine. A commandlet runs editor work unattended. Review the saved package list, compile the Blueprints and check the log for missing bindings. Rerun on the same inputs and check for duplicate children, mappings or lost references. Inspect `BP_TitleHUD`, `BP_TitleGameMode` and the map override after regeneration.
6. Keep strings as localized `FText` with stable keys. Follow [UI](../Systems/06-UserInterface.md) and [input](../Systems/05-Input.md). Leave Menu input, visible cursor, no mouse capture, real pointer movement for mouse focus and the existing mapping priority intact. Use input events for appearance changes. Never poll for focus in Tick.

**Pass when** keyboard, mouse and gamepad produce the same selection and press states, a stationary pointer cannot steal focus, and the in-game Settings buttons still look and behave as before.

### 5. Connect Settings and verify every choice

1. Read [the farm HUD's ShowSettings and PushScreen](../../Source/Vestige/UI/VestigeHUD.cpp) for the stack pattern. Inspect [the Settings widget](../../Source/Vestige/UI/VestigeSettingsWidget.cpp), [settings guide](../Systems/17-Settings.md) and [settings setup](../../EditorScripts/SetUpSettings.py). The existing setup assigns the class on the farm HUD only. Verify the proposed title host reference to `/Game/Vestige/UI/WBP_Settings` survives regeneration and cooking. Avoid pulling in `BP_HUD` or the gameplay controller.
2. Follow the existing choice delegate pattern. Let the title widget signal Settings and the title host push one Settings instance onto the same Menu stack. Keep it separate from save choices. The stack may return an old instance. Bind once per instance, unbind on replacement and teardown, and ignore repeated open requests. Reuse the existing display confirmation, scale controls and volume application.
3. Remember that Settings was chosen. When the title reactivates, restore focus to that button once. `NativeGetDesiredFocusTarget` returns Cancel while confirming, else the remembered choice: Continue, New game or Settings. Prevent Back from reaching a hidden screen. Settings holds and releases its own clock reason. Closing it must leave the title hold active. Do not copy farm-only prompts, sounds or gameplay input changes.
4. Keep `IA_TitleBack` in `IMC_Title`. In `UpdateChoices` include Settings among the ordinary choices hidden during replacement. Keep the separate Cancel/Replace group. Test first launch, several open/close cycles, a display change and another open after changing interface scale.

| Starting state | Action | Expected result |
|---|---|---|
| No files | Start, then accept New game | Continue dim, New game focused. No replacement warning. Farm opens with the first morning saved before sleep. |
| Loadable farm | Start, accept Continue | Continue focused. Actual saved morning restored without writing a fresh checkpoint. |
| Existing or protected farm | Choose New game | Ordinary buttons disappear. Warning explains loss. Cancel focused. A second quick accept cannot replace the farm. |
| Confirmation | Activate Cancel, press Escape or gamepad B | Return to New game. Both files unchanged. Back again leaves the title open. |
| Confirmation | Deliberately move to Replace and accept | Use the existing guarded reset. Only a successful reset produces a fresh checkpoint. |
| Newer or unreadable save | Start, then inspect New game | Explain the problem. Skip Continue during navigation. Require explicit replacement consent. |
| Settings | Change a volume, scale and display mode | Hear and see the applicable changes. Exercise Apply, Keep, Revert and the 15-second timeout in standalone. Back returns to Settings on the title. |
| Travel in progress | Repeat accept or click a second action | One request. Immediate visible response. Failure restores input, message and a valid focus target. |
| Main choices | Activate Quit | Local game exits cleanly. No save mutation. |

**Pass when** each row has a recorded result, no duplicate delegates fire and returning from Settings preserves the scene and music. Use the fixture in [Verification](#verification) for any test that writes files.

### 6. Show the saved morning safely

**The trap.** The title's clock is held at its own value. Displaying that value could label a week-old farm as day one. The two physical files are recovery copies of one farm. File modification time is not the selection rule.

1. Inspect `ProbeTitleSave`, `ReadSlots` and `DecideLoad`. The public probe returns `FVestigeTitleSave`: the outcome and, for a save it would load, the saved day. Keep the existing selection, version and refusal policy in the save system. Reuse the chosen record from that probe. Never have a widget open save files or apply them to the live registry.
2. Keep the responsibilities separate. The save subsystem selects the file and stays unaware of record layouts. Through that interface, let the clock owner interpret the selected save's `Base.Clock` record without changing the running clock. Check the record version against `FVestigeClockSaveData::Version` separately from decoding. Return an optional day only after a successful read and a positive day. Keep folder dependencies one-way. No new save keys, writes or migrations are needed for this proposal.
3. Use the existing [calendar](../../Source/Vestige/Content/VestigeCalendar.h) with that day. `GetDate` yields the day of season. `GetSeasonName` supplies the translated name. Format the pair with localized text. If metadata is absent or invalid, omit the date. Continue eligibility still follows the loader. Never invent a date or overrule a refusal.
4. Give failure and replacement warnings priority over the date. Refresh on relevant state changes or a rejected request. Leave the existing checks at submission, destination and checkpoint intact. A file may arrive after the player has pressed New game.
5. Test two files with different save sequences and different days, a newer incompatible file, a missing or bad clock record, the season boundary and a file arriving during travel. Assert that the title leaves the registry and files untouched and that the displayed date agrees with the continued farm.

**Pass when** a returning player can tell which morning will open without entering the farm, and missing preview data never destroys a working Continue path.


### 7. Add music and menu sounds

**Listen for space.** The player may leave the menu open for several minutes. Start with music alone. The visible birds and wind do not require a constant bed of effects. Follow the [audio guide](../Systems/14-Audio.md) and the Menus and Title theme rows in the [sound list](../Systems/14-AudioSounds.md#todo).

1. Have the audio designer prepare an original listening study. Try a four-note phrase on soft electric piano, a warm held backing and long gaps. Sixteen bars of four beats at 64 beats per minute last one minute. Vary the second half gently. Compare at the same volume with the farm morning cue. Keep the title at or a little below its perceived level. Follow the project approval and sourcing rules before any generated audio, outside assets or expense.
2. Let the final decay overlap the beginning in the source edit. Audition three consecutive copies. Listen for a click, gap, level jump or an obvious ending. Put the startup fade on playback, so it only happens once. Check peak at or below −3 dBFS, DC offset, duration and relative average level. A minute of 48 kHz stereo 16-bit PCM is about 11.52 MB before compression.
3. Use [the morning generator](../../Art/Audio/make_farm_morning_music.py) and [farm importer](../../EditorScripts/SetUpFarmMusic.py) as examples. Keep a separate source and import recipe. A proposed path is `Art/Export/S_Music_Title.wav` to `/Game/Vestige/Audio/Music/S_Music_Title`. Test looping, PCM (the project codec leaves a gap at the loop), Prime On Load and `SCL_Music` in the packaged build. Priming prepares the start while allowing the rest to stream. Confirm the title map's reference brings the cue into the package.
4. Plan one map-local playback instance through the audio design review. Start gently after [the volume subsystem](../../Source/Vestige/Audio/VestigeVolumeSubsystem.cpp) has applied saved Master and Music. Use non-spatial playback, with no distance falloff. Keep the same play position through Settings and confirmation. Avoid a second gain multiplier, autoplay at full volume and any dependency on the farm's morning schedule.
5. For navigation try a 50 ms dry switch, 140 ms rising confirmation, 120 ms falling Back and 180 ms muted refusal. Keep them quiet and short. Start with mono UI one-shots, Retain On Load, no attenuation. Play once for a deliberate focus change. Suppress automatic initial focus, focus restoration and duplicate hover events. Test rapid repeats. Menu sounds are in `SCL_UI`, which [SetUpVolumeBuses.py](../../EditorScripts/SetUpVolumeBuses.py) routes to Master and Effects. Confirm that Music at zero leaves menu effects and Effects at zero leaves the theme.
6. **The exit is a short wait, then travel.** `RequestStart` shows that the farm is loading, ignores further presses and fades the theme over 0.2 s; the HUD's own timer submits the start after 0.25 s, or on the next tick when nothing plays. A fade begun in EndPlay would be cut off. Nothing waits for an audio callback. All save safety checks stay. A failure restores the choices and one playing theme; teardown stops playback. Quit stays immediate.

**Pass when** saved mute is silent from the first frame, the theme survives repeated Settings visits without doubling, transitions have no audible seam or overlap with the morning cue, and a missing sound cannot block play. Check assets, routing and lifetime automatically. Leave the final listening judgement to @DunderGG.

## Verification

### Repeatable checks for the implementer

1. Follow [TestStrategy.md](../TestStrategy.md) and [the coding guidelines](../CodingGuidelines.md#13-testing). Add rule tests to the owning suite. For a regression, demonstrate it with a failing test before the fix. Keep the editor closed during builds. Run Unreal steps one at a time from the repository root.
2. Extend [VestigeTitleTests.cpp](../../Source/Vestige/Tests/VestigeTitleTests.cpp). `Vestige.Title.StartupAssets` currently checks the default and both map packages. Add coverage for the final references, required children and class defaults. Check the cooked build directly as well. A package existing on the development machine does not prove it was included in the distribution.
3. Extend `Vestige.TitleInput` for the table in pass 5. Update the current New game → Down → Quit expectation to include Settings. Verify Up and Down on keyboard and D-pad, Enter and the bottom face button, Back, mouse movement, click, rapid double accept and restoration after Settings. Keep the existing button names or update the fixture in the same change. The title mode owns the clock hold. Preserve [the shared screen tests](../../Source/Vestige/Tests/VestigeScreenTests.cpp) and check release on farm arrival in the real title test.
4. Preserve `VestigeTestGame::IsVerifierSaveDirectory()` before any slot operation. The [game test runner](../../Tools/VerifyVestige/Tests.ps1) launches on the farm with a disposable user directory. The fixture travels to the title. Never point destructive fixtures at a player's saves. If travel submission is delayed, seed the late file **after the real request and before arrival**. Test a file arriving before submission separately.
5. Extend [the audio tests](../../Source/Vestige/Tests/VestigeAudioTests.cpp) for sound class, routing, looping and asset references. Use separate audio-enabled runs for decoded seams, overlapping playback and listening. The standard off-screen input runs use `-nosound`.
6. Use the applicable gates below on the final revision. Run each line separately and inspect its `VERIFY:` summary before proceeding. The full command builds the editor and Development game, then runs the editor suite. The game commands actually exercise input or gameplay in an off-screen window.

```powershell
.\Tools\Verify-Vestige.ps1 -Task title-polish -GameTarget
.\Tools\Verify-Vestige.ps1 -Task title-polish -Game -Filter Vestige.TitleInput
.\Tools\Verify-Vestige.ps1 -Task title-polish -Game -Filter Vestige.BagInput
.\Tools\Verify-Vestige.ps1 -Task title-polish -Game -Filter Vestige.SettingsInput
.\Tools\Verify-Vestige.ps1 -Task title-polish -Game -Filter Vestige.Smoke
```

7. Launch a second, isolated game **without a map argument**. Check the log for L_Title and capture the screen with UI. Exercise Quit in its own process and verify a clean exit from the button. Run the [milestone packaging checks](../../AGENTS.md) before the packaged play-test, including Shipping and cook logs. Test the packaged executable without an editor, again with disposable data. Verify that Settings works before any farm exists and that exiting after New game and relaunching permits Continue before sleep.

### Visual and performance comparison

| Capture | Check in the result |
|---|---|
| 1920×1080 High, 100%, returning | Compare the logo, lamp, sun, hub and hair tie with the ruler. Alternate the capture and mockup at the same size. Record intentional differences such as the date. |
| 1280×800 Low, 60%, 100%, 150% | Check first launch, Continue, warning, refusal, Settings and longest labels. No cut-off rays, invisible focus, overlapping controls or missing Back action. |
| Wider window and live resize | Keep the pair together, the horizon stable and the menu reachable. Check a resolution change, timeout and rollback. |
| Reduced motion and normal motion | Take matching stills, then a clip through at least one full cycle of each repeated motion. Look for halos, holes, seams, sliding feet or roots and doubled motion after reopening Settings. |
| Missing optional assets | A plain backdrop, readable title fallback and usable controls remain. No extra save or travel request. |

For a fair comparison use the same machine, power mode, build type, preset, resolution, scale, save state and frame cap. Follow [PerformanceBaseline.md](../PerformanceBaseline.md) and the [project budget](../Architecture.md#10-performance-by-design). Record the baseline, still, motion and reduced-motion variants separately.

- **Launch.** Time from starting the executable to the first successful navigation response. Use a timestamped input and focus trace in the test harness. Report the first launch separately from three repeat launches and their median. Also measure accept to controllable farm. The SSD farm load budget is 10 seconds. It covers entering the farm, a different interval from opening the menu.
- **Idle.** Capture at least a minute including birds and a music loop. Use `stat unit` to see which thread limits the frame and Unreal Insights or the project's CSV workflow for frame spikes, memory and waits. Record typical and worst frame, game thread, GPU, working set and video memory. Compare with the 16.6 ms target at 1080p High and the provisional 33.3 ms handheld Low target at 1280×800. Flag hitches against the [hardware-specific limits](../Architecture.md#checking-the-budget-without-the-target-hardware).
- **Diagnose.** If the still is already slow, inspect imported texture sizes, transparency and startup loads. If only motion is slow, disable one group per run and remeasure. If opening Settings raises the cost permanently, check duplicate audio, widgets and bindings. After travel verify title-only components stop and release their references. Record any regression and its cause before accepting the pass. Label missing hardware measurements as unknown.

### Human checks

Automate correctness and inspect captures first. Add only remaining feel, appearance, listening and real-device questions to [PlayTest.md](../PlayTest.md) with the actual change. These three checks can share a milestone session.

1. From normal playing distance, can you tell what is selected and what Replace would lose? Try the real controller through Settings and back.
2. After a minute, does the view feel alive without pulling attention away from the words? Does the still version feel complete?
3. Can you hear the loop point, does repeated navigation become tiring, and does entering the farm sound natural?

## Handoff

For each pass leave the next person a short record in the task folder. Use this template so they can reproduce a result without reading the whole conversation.

```text
Pass and revision
Files changed and how to regenerate them
What works now and what is still a placeholder
Capture paths, window size, scale, preset and save state
Measurements before and after, hardware and unmeasured items
Tests, exact commands, results and log paths
Author, reviewer, verdict and remaining approvals
Next smallest step and the check that proves it works
```

Keep approved source art, exports and runtime assets in their project locations. Leave scratch studies and logs in Saved. Update the relevant guides and the [roadmap](../Roadmap.md#title-screen-polish) as each item actually lands. The [day-one test](../Roadmap.md#47-starting-and-testing-the-slice) can already use the first pass. The separate polish work stays open until the packaged checks above are complete.
