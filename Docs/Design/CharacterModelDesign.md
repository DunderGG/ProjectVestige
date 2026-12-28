# Character model design

How the game's characters should look as 3D models, and how to make one. It is written from the first one, Hob (December 2026), so the next robot doesn't repeat the same mistakes.

**What it can't tell you yet.** One finished model is one example. Most of this has been seen only in Blender, on a model without a skeleton. The rules marked *(untested)* are recommendations that Hob didn't prove. What the game itself shows goes into [section 8](#8-what-the-game-showed), and it wins over anything here.

This guide covers robots with hard armour. Humans need a different method, see [section 7](#7-humans).

Related: the art direction is in [GameDesign.md, section 12](../GameDesign.md#12-presentation), the commands and import steps in [Art/README.md](../../Art/README.md), robots in the game in [Systems, section 10](../Systems/10-Robots.md). The characters themselves are in [Spoilers/](../Spoilers/README.md).

## 1. The look

- **A step simpler than the concept art** (@DunderGG, 2026-12-24). Keep the shapes, the parts and the kinds of wear. Leave out the smallest cables, scratches and grime, which turn to noise at the distance the game is played from.
- **The game camera decides.** It hangs 4 m behind the farmer, so a character is farther away than that, and it doesn't move closer for a talk. From there a player sees the outline, two or three colours and the face, so those have to work before any detail is added. In a talk Hob is about 270 pixels tall on a 1080p screen, and rivets, stitching and thin cables are mostly lost. The antennas do show, because they stand out against the sky and the ground. Stop when the next bolt no longer shows from where people play.
- **The face comes first.** Hob's head and hands are a little larger than on the concept sheet, so the face reads from the game camera. Do the same for the others.
- **Real thickness.** Armour is a plate with an edge, a gap to its neighbour and something dark behind it. This did as much for Hob as the textures: a plate that is only a painted line looks like a toy.
- **Wear has a reason.** Paint chips on edges and round bolts, dirt collects in corners, cloth hangs in uneven folds. Evenly spread rust looks like a pattern.
- **The body tells the history.** Hob's slate and orange parts are spares from other machines. Give each character one or two such facts that a player can see without being told.

## 2. Telling the characters apart

This is the biggest risk with the current concept art. Hob, the [engineer](../../Images/ConceptArt/Engineer-CGPT.png) and the [archivist](../../Images/ConceptArt/Archivist-CGPT.png) are drawn as close relatives. The heads and the builds differ, but all three have chipped cream plates with brown spots, the same round knees and ankles, pouches on a belt, a cloth at the hip and an antenna. From the game camera those shared parts are most of what shows.

The written lore already has the answer. Each robot belongs to a maker, and the makers build differently ([Lore.md, section 7](../Spoilers/Lore.md#7-the-robot-makers)). Hob is a Hearthwell, the archivist a Civitas and the engineer an Ironside. The models follow the maker, and where a concept sheet disagrees, the sheet is redrawn. The words in *italics* are added here, the rest is from the lore:

| Maker | Outline | Main colour and material | Face |
| --- | --- | --- | --- |
| **Hearthwell Mechanical** (Hob) | Rounded, *large head* | Cream enamel, brass trim | Friendly: *a screen with two eyes* |
| **Civitas Automata** | Upright, *slim*, uniformed, numbered | Polished steel, *one enamel colour for the job* | *Lenses, lamps or a narrow visor in a plain metal face* |
| **Ironside Dynamics** | Angular, armoured, *wide shoulders* | Olive and black | Hardly any: *a slit or a visor* |

Three rules follow (decided by the main session, for @DunderGG to overrule, [GameDesign.md, section 14](../GameDesign.md#14-decision-log)):

1. **Cream belongs to Hearthwell.** A robot from another maker may carry a cream or ivory part, never a mostly cream body. The archivist's written description has ivory plates on a steel frame, so there the steel has to lead.
2. **The outline test.** Fill the new robot and every finished one with black, side by side, at the size they have on screen. Whoever can't be named from the outline changes shape before getting any detail.
3. **Eyes are never water's azure `58AEFF`.** That colour means water and nothing else ([GameDesign.md, section 12](../GameDesign.md#12-presentation)). Most robot sheets show blue eyes. Hob's greener cyan is the one approved exception, and should stay Hob's. Raspberry-magenta means contamination, and on the HUD red means danger, so a friendly robot has neither. Each character's own eye colour is settled with its new sheet, together with what is already written about it.

## 3. What a concept sheet has to show

Hob's sheet is a fine painting and a hard one to build from. The light is warm and comes from one side, so the real colours were guesses. The pose is a walk, and there is no side view, so the depth of the head and chest was invented. The next sheet should have:

- front, side and back at the same scale, standing straight, arms a little away from the body
- even, neutral light on a plain background
- the finished Hob beside it for height
- the maker's outline and colours from section 2
- the face large, in each expression the character needs
- the hands, and what is carried, in close view

One atmospheric picture beside these is still useful, for the mood and the wear.

## 4. Decide before modelling

| Question | Why it can't wait |
| --- | --- |
| **Does it walk?** | Hob only stands and turns, so Hob is one rigid mesh with no skeleton. A character with a daily schedule walks. It needs the skeleton from the start, and other limits on detail ([section 6](#6-cost)). |
| **Which expressions does the face have?** | Hob's eyes are two raised shapes. They can glow and blink, but not become the happy arcs on the sheet without rework. A new face screen is one smooth surface with its own slot and texture layout, so a material can draw any eyes on it *(untested)*. |
| **How tall, and how wide is the capsule?** | The capsule is what the player bumps into. Everything but small tips stays inside it. |
| **What crosses a joint?** | Rigid parts follow one bone and bend nothing. Cables, aprons and cloths cross joints and are the difficult part to animate, so use few. |

**Joints.** Build every limb part round the centre of its own joint, and list the centres in the script, as `JOINTS` does in `make_hob.py`. Give every robot that walks on two legs the same bones, with the same names, in the same order from the hips outwards, and the same standing pose. Unreal can then share a skeleton, or carry an animation over to a body with other proportions (retargeting) *(untested; the architect decides it with the first walking robot)*.

## 5. Making one

The first version of Hob passed its art review and still looked rough and cheap to @DunderGG. The review measured it against the written rule of that time, flat colours and few triangles, which was only meant for the early days. A finished model was also the first thing @DunderGG saw. The order below prevents both.

1. **Outline.** Plain grey blocks at full size, next to Hob and the farmer, from the game camera. Do the outline test. Changing a shape is cheap here and expensive later.
2. **Bend it,** if it will walk. Turn the grey blocks at the shoulders, elbows, hips and knees as far as walking, sitting and kneeling need, and see that no plate cuts into another. Hob was never tested this way *(untested)*.
3. **One finished part.** Take the head to its final quality, texture included, and put it beside the concept art. This settles the level of detail for the rest of the body.
4. **Show @DunderGG both** the outline and the part. The work goes on meanwhile. The point is that a wrong direction shows up after one part and not after the whole model.
5. **The rest of the body,** with `vestige_art/plates.py` for the shapes and `vestige_art/surfaces.py` for the materials. Render after each part.
6. **Test it in the game** with a quick 1024 texture: in the sun, in shade and at night beside a lit door. Correct the colours here, before the textures are finished. Hob skipped this step, and it showed ([section 8](#8-what-the-game-showed)).
7. **Full textures,** then the comparison picture: concept and model side by side, front and back, at the same height.
8. **Art review,** then the final import into Unreal.

Work in short rounds. A small test texture takes seconds and shows the shapes. A 1024 one takes under a minute and shows the wear. The full bake of Hob takes about seven minutes, so run it only when the rest is settled.

### What went wrong with Hob

| Problem | What to do instead |
| --- | --- |
| Rounded parts showed corners | Give round parts enough sides from the start. Hob went from 8,000 to 65,000 triangles, mostly for this and the plate edges |
| Bolts floated just off the surface, or hung over an edge | Place bolts with `Part.bolts` on the plate's own `Skin`, with the same lift as the plate. Check from the side, close up |
| A part was see-through from behind | Unreal hides the back of a surface and Blender shows it. Close every shape, and turn on back-face culling in the check render |
| Cutting a hole in a shell failed | The shell must be one closed solid before `carve` |
| Patches of second colour had blocky borders | The plate needs enough points for the border to follow: lower `step` or `most` |
| Chips and rust hardly showed at first | Judge wear from the game camera, and make it stronger than looks right close up |
| At night the body was a dim shape and only the eyes read | The light causes this, so more texture detail doesn't help. Rely on the outline and a glowing face. Larger pale areas, dark metal and leather made lighter than looks right in Blender, and a second small glow may help too *(untested)* |
| Cloth looked like a pleated curtain | Uneven folds of different width and depth, and a torn hem |
| The texture broke up into thousands of small pieces | Let `plates.py` lay out its own strips. Only leftovers go to the automatic layout |
| Black from the empty parts of the texture can bleed into the edges at a distance (a risk the import's art review named, not visible in the shots) | Fill the gaps between the pieces with the nearest colour. `surfaces.py` fills only 16 pixels round each piece at 2048 today |
| The quick check failed because its texture was too small | The pieces need gaps. Hob needs at least 512 for the check |

### Before the review

- Render the **exported** FBX and textures, not the Blender scene. That is what Unreal gets.
- Look from the front, side, back, above and below, and close up at the face, hands, feet and hips.
- Compare with the concept art and with every finished character.
- Run `make_<name>.py --check-only`, and `check_vestige_art.py` if a shared helper changed.
- Add the [LicensingRecords.md](../LicensingRecords.md) row, naming the concept images the model follows.

## 6. Cost

| | Hob | For the next robot |
| --- | --- | --- |
| **Triangles** | 65,494 | 20,000 to 30,000, spent on the outline, the head and the hands (the art review's estimate). Hob has more than the camera can show, and stays that way because Unreal's Nanite simplifies a rigid mesh with distance by itself. The project draws characters with a skeleton without Nanite ([Architecture.md, section 10](../Architecture.md#10-performance-by-design)), so a walking robot also needs simpler versions for distance. Measure one before making the rest *(untested)*. The automatic check for skeleton meshes in `vestige_art` stops at 8,000 triangles and knows only the farmer's body, so it needs extending first |
| **Textures** | One set of three at 2048 | 1024, unless the character gets real close-ups. At 270 pixels tall, 2048 is more than the screen shows (the art review's estimate, the two weren't compared). The [decision log](../DecisionLog.md) chose 2048 for Hob so that chips stay sharp in a talk, before Hob's size on screen was known. Bake at 2048 once, compare both in the game and keep the smaller one if nobody sees the difference. A 2048 set is about 11 MB in memory and a 1024 set about a quarter of that (calculated, not measured) |
| **Material slots** | 2: body and eyes | The same. Each slot is a separate draw |
| **Wasted texture** | 41% empty, and 18% of the used part on faces nobody can see | Most of the texture goes to the face and chest, and faces nobody sees are deleted. Fix the layout first ([Roadmap.md, 4.4](../Roadmap.md#44-the-caretaker-robot)) |

**Background robots** should share one body per maker, with other heads, colours and carried things, and not be modelled one by one *(untested)*.

## 7. Humans

Nothing here shows how to make a person. Plates, bolts and chipped paint hide hard edges and stiff parts, while a human face, hair, skin and bending clothes hide nothing, and players notice small faults in a face at once. Scripts are good at machines and poor at faces.

So don't start on a human character by adapting `make_hob.py` or building from Python primitives: build humans as proper `.blend` sources (hand-modelled or adapted from a verified CC0 realistic/semi-realistic human base mesh), and use `Art/Blender/vestige_art/`'s skeletal helpers only to validate weights, budgets, UVs and export. Try one head first and judge it, before planning the rest. The farmer is the natural first case, since the player sees them all the time ([Roadmap.md, "The farmer"](../Roadmap.md#the-farmer), [character creation](CharacterCreationDesign.md)). Whatever is chosen has to stand beside Hob and look like the same game.

## 8. What the game showed

Hob has been in the farm since 2026-12-24. These are the findings of that import and its art review, from off-screen shots at 1080p. The sections above are already corrected to match.

- **By day** Hob reads well from the game camera: a small, patched, cream and green robot with clear cyan eyes. The two or three large colours and the face do the work, the small parts don't.
- **At night,** beside the lit farmhouse door, Hob is a dim orange-brown shape and the eyes carry the character. The art review measured this as a matter of the light, not of the materials. Nights stay properly dark, so a character has to be built for them.
- **Size and detail** were more than the camera can show, in both triangles and texture ([section 6](#6-cost)).
- **Feet.** A standing character floats about 2 cm above the ground in Unreal, so Hob's body sits at -77 in its capsule and not at -75. Check the feet and their shadow in a shot.
- **Every material** on a Nanite mesh needs "Used with Nanite" switched on, which was missing on Hob's eyes. The editor hides the mistake, and a packaged game draws the engine's default material instead. A walking robot needs "Used with Skeletal Mesh" in the same way.
- **Import with `-AllowCommandletRendering`.** With `-nullrhi` no material is compiled and no error is reported. `EditorScripts/ImportProp.py` now refuses to import textures that way.

Still open. Add a dated line for each answer, and correct the sections above when one proves them wrong:

- **Whether Hob looks right in this light** to @DunderGG, with the head and hands beside the farmer
- **What Hob costs** in the frame, which hasn't been measured
- **How it looks on a handheld screen** at 1280x800, where Hob is smaller still
