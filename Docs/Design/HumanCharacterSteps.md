# Human character, step by step

The order of work for making one person for the game, from a picture to someone you can play or meet on the farm. It is written so that an agent who wasn't there can follow it for another character.

[HumanCharacterDesign.md](HumanCharacterDesign.md) is the other half: why it is done this way, what failed, the hair in detail and the outside tools. Read its sections 1 to 4 before you start, and section 5 before step 4. The marks **Proven**, **Blender only**, **Failed** and **Untested** mean the same here.

**How far you can trust it (31 December 2026).** The steps are what was done for one person, the farmer, a young woman with a ponytail. She was played in a trial copy of the game first, by day, and is the game's player character since the same day. Steps 1 to 3 have also been tried on a man's sheet, as far as a bald head with its first skin. Nobody has followed the whole page for a second person yet. What will probably change is listed [at the end](#what-may-still-change).

## Before you start

### Four things to settle first

1. **Is this person worth it?** People are rare in the game ([GameDesign.md, section 8](../GameDesign.md#humans)). Expect several days and more than one round with @DunderGG.
2. **Commit nothing made this way before its licence records are in.** On 31 December 2026 @DunderGG said yes to the **farmer's** ready-made body (MIT) and head tool (Apache 2.0) in the public repository. That covers her only: ask again for the next person, also when the sources are the same. Until the yes and the records are there, work in ignored folders ([licences](HumanCharacterDesign.md#10-what-is-still-open)).
3. **The person's own brief** in [Docs/Art/](../Art/README.md) wins on height, colours, clothes and what is approved. This page wins on the method: [Farmer.md](../Art/Farmer.md) is the farmer's.
4. **One agent uses Unreal at a time.** Check that no Unreal is running before each run, and never close one that you didn't start.

### What you need

| Need | Which | Notes |
|---|---|---|
| Blender's Python | 5.3 (`bpy`; [Setup.md](../Setup.md) may name an older one), with `numpy`, `opencv-python` and `Pillow` | All scripts run without a window |
| GNM | [Google's repository](https://github.com/google/GNM), Python 3.12 or newer, `pip install -e ".[predict-all]"` | In an environment of its own. Never `pip install gnm`, which is another tool. Downloads about 3.5 GB of models the first time and needs about 10 GB of memory |
| A ready-made body | [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox), MIT | The `_facial.fbx` of a body, with its textures. Keep the licence file beside everything made from it |
| The mannequin's bones | `Art/Blender/make_farm_action_animations.py`, in this repository | `build_armature()`, `pick_bone_axes()` and `export_animation()` are used as they are |
| Unreal | 5.8, with the plugin `AlembicHairImporter` switched on for the run | On the maintainer's PC only |
| A picture sheet | See step 1 | |

### Where the farmer's scripts are

All in this repository:

- [`Art/Blender/person_head/`](../../Art/Blender/person_head/): **for any person.** `fit_head.py` makes the head from a sheet (steps 2 and 3), `make_head.py` turns it into a file for Blender and pictures to look at.
- [`Art/Blender/make_farmer.py`](../../Art/Blender/make_farmer.py) and the nine steps in [`farmer/`](../../Art/Blender/farmer/): **the farmer only.** One command builds her files from the ready-made body in about two minutes. On 1 January 2027 it was run from an empty folder: the same triangles, hair and pose as the farmer in the game, with 77 of her 44,918 points more than 0.1 mm away and none more than 1.5 mm.
- [`ImportFarmer.py`](../../EditorScripts/ImportFarmer.py) and [`SetUpFarmer.py`](../../EditorScripts/SetUpFarmer.py): the import into the game.

Use the farmer's scripts as a worked example, not as a program to run on someone else. They are full of measurements in metres and pixels that fit only her, and their short names come from the days of trying things out. Run them once before you start, so you know your setup works. Then take the method, and measure again.

Three things are still only on @DunderGG's laptop, in `Saved/AgentWork/`: the scripts that compare an outline with the sheet (`sil.py`, `outl.py`, `cmp.py`) and carry points from the pictures to the head (`pose.py`, `gen.py`), in `human-character-guide/build-scripts/`, the face shapes' script (`gnm_face_shapes.py`) in the same place, and the trial's Unreal scripts (`run.ps1`, `ue_*.py`) in `farmer-character/ready-farmer-round3d/`.

### Rules for every step

- **Units.** Metres in Blender, Z up, the person facing -Y, feet at 0, and her left side at +X. Turn to centimetres only in the export.
- **One folder per version.** Never overwrite the version that the next one is compared with.
- **Every script prints what it measured** (points moved, millimetres, triangles) and stops with an error when a number is impossible.
- **Follow the sheet, and add no ideas of your own.** @DunderGG rejected extras that weren't on the sheet.
- **A step is finished when its check passes**, not when the script ends.

## The steps

| Step | Makes | How far it is tried | Show @DunderGG |
|---|---|---|---|
| [1. Sheet](#1-check-and-measure-the-sheet) | Pictures that agree, and a list of measurements | Done for the farmer | If a view has to be redrawn |
| [2. Head shape](#2-fit-the-head) | The bare head | Proven for her, Blender only for a man | |
| [3. Face](#3-paint-the-face) | The bald head with its skin | Proven for her by day. For a man only the first point | **Yes. Don't go on without a yes** |
| [4. Hair](#4-make-the-hair) | Strands | Proven by day, a ponytail only | **Yes** |
| [5. Body](#5-pick-and-clean-the-body) | One clean body from ready-made parts | Proven, women's bodies only | |
| [6. Shape](#6-reshape-the-body-to-the-sheet) | The body with the sheet's outline | Proven, the torso best | |
| [7. Clothes](#7-make-clothes-and-shoes) | Clothes as layers of their own | Proven, thin clothes only | |
| [8. Neck](#8-join-the-head-to-the-body) | Head and body as one surface | Proven | |
| [9. Pictures](#9-paint-skin-and-cloth) | Colour, relief and roughness | Proven by day | |
| [10. Bones](#10-put-it-on-the-games-bones-and-export) | The FBX, on the mannequin's bones | Proven | |
| [11. Standing](#11-make-a-standing-pose) | An upright idle | Proven | **Yes**: everything so far, in Blender |
| [12. Unreal](#12-import-into-unreal) | Mesh, materials, hair, Blueprint | Proven | |
| [13. Playable copy](#13-make-a-copy-to-play) | A version to walk around with | Proven | |
| [14. Tests](#14-test-it-in-the-game) | Measurements and pictures | Proven, except at night | **Yes**: to play |
| [15. Hand over](#15-hand-over) | Report, licences, open points | Not finished yet | |

**The farmer's scripts run in another order in places.** Her skin is finished inside `paint_pictures.py`, after the neck is joined. The order above is the one to use, because it shows the face and the hair to @DunderGG before days go into the body. For that, take the painting of the face and the scalp out of `paint_pictures.py`, and `openness()` out of `join_head.py`. They pick their areas by height on the joined body, so they need new limits on a bare head.

### 1. Check and measure the sheet

**Do**

1. Check the sheet against [section 3 of the guide](HumanCharacterDesign.md#3-the-pictures-to-start-from). It must have the head from the front, three-quarter and side, large, and the whole body from the front, side and back. `SleeperM-Codex.png`, for example, has **no large side view of the head**, and its small heads all make a face. A fit to it is a test only. **Record missing views in the person's brief for whoever makes the pictures (normally Codex) and wait for them.** He needs a neutral three-quarter and a neutral side view, both large.
2. Find the scale of the body views: the height written on the sheet, divided by the pixels from the soles to the top of the head. Hair makes that about a centimetre or two uncertain. For the man it is 1.82 m over about 709 pixels, or 2.6 mm each, so nothing on the sheet can be measured finer than that.
3. Measure the torso's outline every 1 to 2.5 cm of height: half the width from the front, and how far front and back stand out from the side. The background is one flat colour, so a script can find the edge (`sil.py`). For arms and legs, measure how thick they are across, at several places along their length. A ready-made body stands in another pose, so their outlines can't be compared directly.
4. Write down what isn't an outline: the neckline, the armholes, the hem, the waistband, the shoe's height, the hairline, the eye colour, and the skin and cloth colours.

**Ends when** the views of the head line up at eyes, nose, mouth and chin, the front and side views of the body agree on the heights, and the measurements are in a file.

### 2. Fit the head

**Do**

1. Cut each head view out of the sheet. Scale each so that crown to chin is 518 pixels. **Crown means the skull, guessed under the hair**, about the same amount below the hair's top in every view. Put it in the middle of an empty square of 3,400 pixels in the sheet's background colour. `fit_head.py` does this from a small file with each view's box, crown and chin; its first lines show one.
2. Fit all views together as one person: scenario `SINGLE_PERSON_IMAGES` with `same_person_preset()` (`fit_head.py` again).
3. Look at `fit_on_views.jpg`, where it draws the fitted head over each picture.
4. Save the shape with the neck straight, all 253 person numbers and the expression, and the **original number of every point**, as a whole-number attribute on the points, so that it survives cutting and joining. Face shapes need it later. `make_head.py` keeps it in the `.blend` as `gnm_point`. An FBX can't hold it, and the farmer's head was made before this, so hers doesn't have it.
5. **Save the camera of each picture**, which the fit gives too. A ray from it through any spot in the picture meets the head at the right place. That is how the hairline, the hair tie and the ponytail's line get from the sheet to the head (`pose.py`, `gen.py`).
6. Export the skin and eyes, and leave out the shoulders. For anyone who will speak, keep the mouth lining, teeth and tongue too, which `make_head.py` leaves out.

**Ends when** eyes, nose, mouth, jaw and ear lie on the picture in every view, and the head doesn't look like someone else from any side.

**Tried on two people on 2026-12-31, on an ordinary computer without a graphics card.** One fit takes about five minutes.

- **The farmer** (`SleeperF-Codex.png`): the face ended 0.8 mm on average from the head that she already has, and 1.7 mm or less over 95 % of it.
- **A man** (`SleeperM-Codex.png`): eyes, nose, mouth, jaw and ears lie on all three pictures. His side view was only about 90 pixels tall, and a second picture showed him looking up. The fit coped with the shape, but **his eyes came out narrow**, probably because the views make different faces. Neutral pictures should avoid that.

What to know about the result:

- GNM gives **one** set of person numbers and a separate expression for each picture. Use the average of the expressions, so leave out any picture with a smile or a frown.
- **The eyes look slightly crossed** when the irises come from the picture. The farmer's eyes were turned about 4.5 degrees outward each, by moving the eyes' picture (`join_head.py`).
- The skull is a guess, and hair hides that. Check the crown from the side against the sheet before step 4.

### 3. Paint the face

**Do**

1. Lay the pictures onto the head: each part of the skin from the picture that sees it most directly, and an unseen side mirrored from the other (`fit_head.py` paints it, and `make_head.py` renders it bald). That gives a face with plain skin where the hair was, in under a minute. **It is where the painting starts, not the finished face.**
2. **Take the light out of the picture.** A concept picture has shade painted under the nose, in the eye corners, under the lip and between the lips. In the game it turns into dark lines that never move. Replace it with the skin beside it (`paint_pictures.py`).
3. Remove what doesn't belong to the skin: smudged freckles, and hair at the temples, which stays behind as a dark streak. Leave real sideburns and brows, unless strands will replace them.
4. The picture comes out at 2,048 pixels. The farmer's was enlarged to 4,096, sharpened a little and given a very fine grain, so that skin close up isn't blurry. Enlarging adds no detail, so try 2,048 first.
5. Add freckles or marks as a layer of its own, sized in millimetres. The farmer has about 1,700, most of them 0.15 to 0.6 mm in radius, thickest over nose and cheeks.
6. Darken the folds that the game's light can't see into: inside the ears, the nostrils and beside the nose. Work out how open each point is to its surroundings (40 directions, 3 cm far) and use that, instead of painting by eye (`openness()` in `join_head.py`).
7. Paint the eyes as a picture of their own, seen from the front: iris, dark ring, pupil, and a shadow under the upper lid.

**Ends when** the bald head stands beside the concept at the same size, front, three-quarter and side, in fair light ([section 7](HumanCharacterDesign.md#7-judging-it-fairly)). **Show it and wait for the answer.** An agent's approval isn't enough here.

### 4. Make the hair

The hair is made on the bald head, so it doesn't have to wait for the body. The joined neck, the hair tie and the painted scalp do need the hair: they read its files.

**Do**

1. Take the hairline, and for long hair the tie and the hair's middle line, from the sheet with the cameras saved in step 2.
2. Follow [section 5 of the guide](HumanCharacterDesign.md#5-the-hair), which has the recipe, the attributes, the numbers and the traps.
3. Keep the strands in the head's own space, and save the hairline and the tie as files of their own. The strands are moved with the head later, in steps 8 and 10.
4. Paint the scalp in the hair's colour, darker at the roots, with a soft, uneven edge along the hairline. Without it, gaps between the strands look like bald patches.
5. Once the body is there, move long hair clear of the neck and back, and look again.

**For short or loose hair** *(untested)* the farmer's layout can't be reused. `lay_hair.py` places every strand by its angle around the ponytail's tie, and all of them run to that tie. A man with short waves needs a new layout: directions drawn on the scalp from the sheet's views, a whorl at the crown, and a length for each area. The locks, the attributes, the export, the material and the binding do carry over. Make a rough trial on the bald head first, since this is the largest unknown for a second person.

**Ends when** the hairline, temples, crown and outline look right close up, beside the sheet. **Show it.**

### 5. Pick and clean the body

**Do**

1. **Pick a body that is bare wherever the sheet shows skin**, and wears something close-fitting elsewhere. These bodies are one surface: under a jacket there is no arm. Among those, choose by build and posture. The face doesn't matter. For the man on `SleeperM-Codex.png`, look at `Sports_Male_01` to `04` first *(not looked at yet)*.
2. Parts can be swapped between bodies with the same joints. The farmer is one body above the waist and another below. Her three sources agreed; print the difference for others.
3. Bring the bodies in, apply their transforms and save the joint positions (`joints.json`). Every later step uses them.
4. Cut off the head, hair, jewellery and any part that isn't wanted.
5. Remove the stored normals and sharp edges, merge double points, and split the mesh once. The original is coarse, and corners show on arms and legs.
6. Give each face a label for what it is: skin, top, shorts, neck. Later steps go by these names.
7. **Look for what the original wore.** The skin pictures keep the marks of straps, a watch or a ring. Paint them out with the skin beside them (`finish_pictures.py`).

**Ends when** there is one clean body with named parts, no head and no leftovers, and a saved table of joints.

### 6. Reshape the body to the sheet

**Do**

1. Move points by formula, not by hand, so that a number can be changed and the step run again.
2. Torso: scale width and depth by height, with smooth curves through the measurements from step 1.
3. Arms and legs: scale around each bone's own axis, by the place along the bone. Weight every move by the bones, so nothing tears where parts meet.
4. Then work on the forms between the numbers: chest, seat, shoulders, the small of the back. Follow the **whole outline** from the side. A body can match the widths and still be wrong in between.
5. Smooth only where you changed something. After smoothing, lay the area on the measured form again, because smoothing flattens it.

**Check** (`outl.py`, `cmp.py`): render the model straight on, with no perspective, at the sheet's scale, and lay it over the sheet. For this, line up two marks that both have and that hair doesn't hide. We use the top of the shoulder strap and the top of the waistband. Print the difference in millimetres at each height. Then look at the side view **without hair**.

**Three sizes are in play, so say which one you measure.** The body is shaped at one size, step 10 makes it 1.05 times thicker and gives it the **mannequin's** limb lengths, and Unreal scales it again. So a match here can be lost there: **repeat this check on the exported file after step 10.**

**Ends when** the torso's outline is close to the sheet from the side and the front, and the bare back is one calm curve. Aim for 5 mm, which is about two pixels of the sheet. It has been checked this way for the torso only.

**Trap:** comparing at two different sizes. It happened twice (once 11 % too large), and both times correct parts were reported as faults.

### 7. Make clothes and shoes

**Do**

1. Cut each garment out of the body's own surface along curves that you draw as formulas: neckline, armhole, hem. Then it fits by itself.
2. Lift it off the skin and give its edge a thickness. Give all points along one edge the same direction, or a thin trim gets ragged.
3. Pull the skin **in** under the cloth instead of deleting it right at the edge.
4. Let the cloth's open edges go on inward until they are 3 mm **under** the skin, with that skin's own bone weights (`lip()` in `fit_to_mannequin.py`). Otherwise light shows through at the armpit. This is the **last** change to the shape: do it in step 10, after the mesh is made finer.
5. Grow shoes from the person's own feet, then give them the sheet's height at toe, tongue and heel. Without that they come out flat.
6. Let cloth hang and span. A top doesn't follow every hollow of the body under it.

**Ends when** no skin shows through and no gap shows from the front, side, back and above, standing and with the arms raised.

**Loose clothes, or clothes that hide most of the body** (overalls, a coat), are untested. They need a shape of their own and can't be cut from the body. The [plan](CharacterCreationDesign.md#23-showing-the-look) is to hide the skin below them and to swap outfits on one body.

### 8. Join the head to the body

**Do**

1. Scale the head by the sheet: the share that crown to chin has of the whole height. For the farmer that was 1.03 times GNM's own size.
2. Place it by the eye height and by the line from the neck into the shoulder, seen from the side.
3. Cut head and neck level, about 4 mm apart. Give both cut edges the same outline, halfway between the two, and fade that change out over about 3 cm.
4. Close the 4 mm with a strip of faces that **shares** its points with both sides. Two meshes that only touch show a line.
5. Smooth the neck's sides and the shoulders until they run on in one line. Keep the chin out of it.
6. Share the bones over the neck: fully head at the jaw and under the chin, blending to neck over about 3 cm in front and 7 cm at the back.
7. Move the hair with the same scale and place as the head (`place()` in `lay_hair.py` and `join_head.py`).
8. Make the small things now: lashes along the upper lid, the hair tie from the place that step 4 saved, corrections to lips and ears.

**Ends when** no line or step shows at the neck in low light from the side, also with the head turned.

### 9. Paint skin and cloth

**Do**

1. Give the whole skin one tone. Take the face's as the reference, and shift arms, neck and legs to it in linear light, not in the picture's own values.
2. Fade the change over a wide area by **place on the body**. A change by place in the picture shows as straight seams.
3. Paint cloth from measurements: rib width, stitch length, trim width, all in millimetres on the body.
4. Make the relief from heights in metres, so its strength is right at any picture size. Save it in **DirectX** form.
5. Put roughness into the colour picture's fourth channel. The farmer has skin about 0.60, face 0.56, cloth 0.88 and trim 0.80.
6. Fill every unused part of the picture with the nearest used colour (`finish_pictures.py`). Seen from afar Unreal blends neighbours, and skin colour leaked onto the shorts' seams.

**Ends when** there are no seams at neck, shoulders or waist, and no pattern that runs crooked over the body.

### 10. Put it on the game's bones and export

**Do**

1. Build the mannequin's bones with `build_armature()`.
2. For every body bone, move its part of the mesh so that its two joints land on the mannequin's two joints. Stretch only along the bone. Arms, legs and spine get the mannequin's lengths. Keep one overall thickness (1.05 for the farmer).
3. Exceptions: the head stays level, the feet only turn about the vertical so the soles stay flat, and the last finger joints aren't stretched.
4. Rename the weights to the mannequin's bones. Face bones go to `head`.
5. Even out the weights where neighbours differ: neck, shoulders, and the trim with the skin under it. These must move **exactly** alike.
6. Split long edges once more and round the arms, legs and back. Let cloth move only in or out, so that its ribs stay straight.
7. Move the hair with the head's own matrix, so that it lands in the same place.
8. Close the clothes' edges under the skin (step 7, point 4).
9. **Turn to centimetres, in this order**, because Unreal must not find a scale on the bones: multiply the mesh by 100, delete the bones, build them again with `build_armature(scale=100.0)`, and tie the mesh to them. Skip this, and the person comes out 100 times too small.
10. Export with these settings:

| Setting | Value |
|---|---|
| `global_scale`, `apply_scale_options` | 0.01, `FBX_SCALE_NONE` |
| `axis_forward`, `axis_up` | `X`, `Z` |
| Bone axes | From `pick_bone_axes()` |
| `object_types` | `ARMATURE` and `MESH` |
| `add_leaf_bones`, `bake_anim`, `use_mesh_modifiers` | All off |
| `mesh_smooth_type`, `colors_type` | `FACE`, `LINEAR` |
| Material slots | One per material, with its final name |

**Check:** read the file back into Blender. The person must be about as tall as intended (the farmer 1.81 m). The skeleton as a whole reads back with a scale of 0.01, which is right. A person of about 1.8 **centimetres** means that point 9 was skipped. Play `Art/Export/AS_Farm_Till.fbx` on it, and look at shoulders, armpits, hips and knees in the swing. Set a run and a deep bend by hand too, as still poses. The rest pose must agree with the animation file's. Then repeat the outline check from step 6.

**The size in Unreal** is the wanted height divided by the height of the exported person. The farmer comes out about 1.81 m tall and is scaled by 0.96 to 1.74 m. A man of 1.82 m needs his own number.

**Ends when** nothing tears, no skin shows through and both hands reach the hoe. Note the triangles and the most bones on one point. The plan is at most 40,000 with hair and four bones. The farmer has 85,531 without hair and up to eight, which is **not** a figure to copy: our own check, `validate_skeletal_asset`, refuses more than four.

### 11. Make a standing pose

The template's idle leans forward with one foot ahead, which reads as a bad back. The farmer's own (`make_pose_and_hair_file.py`) is a breathing loop of 4 seconds at 50 pictures a second on the same bones: hips and shoulders square, spine upright, arms hanging, feet slightly out, and about one degree of movement per bone in chest and shoulders.

It can be tried as it is for another person on the same bones, since only the pose is in it *(untested)*. An older or tired character needs another posture, and posture tells more about a person at our camera distance than the face does.

**Ends when** front, side and back stand like the sheet. **Show everything so far**, beside the sheet, before going into Unreal.

### 12. Import into Unreal

**First, prove that the folder for the new assets is ignored by Git.** Use a new folder under `Content/MetaHumans/`, where the farmer's trial is too, and run `git check-ignore -v Content/MetaHumans/x.uasset`. **If it prints nothing, stop.** The folder's name is historical. Nothing in it has to be a MetaHuman.

Copy the folder to a dated backup before every import. Run the full editor off-screen, not the commandlet:

```text
UnrealEditor.exe Vestige.uproject -RenderOffScreen -unattended -nosplash -nosound -NoVerifyGC -nop4
  -EnablePlugins=AlembicHairImporter -ExecCmds="py <script>" -abslog=<log>
```

`run.ps1` is the pattern to copy. It refuses to start while another Unreal runs, waits for the process and gives up after a time limit. The Python script must do three things itself, or the run never ends or runs twice: wait for the editor to be ready with a tick callback, guard against being started again meanwhile, and call `quit_editor()` at the end, **also after an error**.

**Do, in this order** (`ue_ready_farmer_test.py`, `ue_round3_parts.py`)

1. **Mesh**, through Interchange, onto the skeleton `SK_Mannequin`: `recompute_normals` off, `import_morph_targets` on, no materials, no animations. No physics asset for a trial; a person who goes into the game gets `PA_Mannequin`, as `ImportFarmer.py` does it. Check that half the height is between 85 and 105 cm and that the triangles are the new file's.
2. **Pictures**: colour as sRGB with BC7, relief as a normal map without sRGB.
3. **Materials**, one per slot. Reading a slot out of the mesh gives a copy, so build the whole list again and set it back, then read it once more to prove it.

| Material | Settings (proven by day) |
|---|---|
| Skin, face | Colour, roughness from the fourth channel, relief, specular 0.35 |
| Cloth of the top | The same with specular 0.2. Shorts and shoes share the skin's material |
| Eyes | Colour, roughness 0.08, specular 0.5 |
| Lashes | Nearly black, two-sided, roughness 0.8, specular 0.1. Masked, with a *Shadow Pass Switch* that gives 0 for shadows: their shadow drew streaks on the cheek |
| Hair tie | One colour, roughness 0.85, specular 0.2 |
| Hair | [Section 5](HumanCharacterDesign.md#colour-and-light-proven-only-by-day) |

4. **Idle.** Two faults to repair after the import, both in the script: the root bone comes in 100 times too large (set its scale to 1), and the foot targets `ik_foot_l` and `ik_foot_r` still stand where the mannequin's feet were (move them to the feet), or the game pulls the feet away.
5. **Hair**, then its width, its material, its detail mode and its swing, as in section 5.
6. **Binding** of the hair to the face's material slot. **Update an old binding in place**, as `ImportFarmer.py` does, and check its slot number after a new body. Deleting it while Unreal runs makes Unreal keep the old one and quietly make `Binding1` beside it. Only in a trial that will be thrown away may you delete the old binding and Blueprint instead, as files, before Unreal starts.
7. **A Blueprint** with the body and the hair. Never delete and make the same Blueprint in one session: it comes back without its body.

**Ends when** the status file says every part is there, the hair's position agrees with Blender's within about 1 mm, and the first pictures in `L_Farm` show a whole person. Eyes, skin that lets a little light in, and simpler versions for distance are still plain or missing here *(untested)*.

### 13. Make a copy to play

Never change the real player Blueprint, the real game mode or a map for a trial (`ue_farmer_playable.py`):

1. A **child of the animation Blueprint** `ABP_Unarmed`, with only the idle replaced, like `ABP_Farmer`. A copy would miss every later change to the moves.
2. A **child of `BP_PlayerCharacter`** with the new mesh, that animation Blueprint, the scale from step 10, and the hair. The child inherits the farmer's body and her `Hair` component: **change that component, and don't add a second one**, or the person wears two heads of hair.
3. A **copy of `BP_GameMode`** that spawns that child.
4. A start file that opens the farm with `?game=<that game mode>` and **a save folder of its own** (`-userdir=`), so that nobody's real save is touched. Give the same game mode as the default for that run too, with `-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GlobalDefaultGameMode=<that game mode>`, or the mannequin comes back after the first night. It is an argument in the start file: no config file changes.

A person who isn't the player, such as a neighbour, needs steps 1 to 12, and a Blueprint and rules designed as code work under [AGENTS.md](../../AGENTS.md) *(untested)*.

**Ends when** the start file itself has been run once off-screen: start, one night, back to the title, and the farm again, each time as this person.

### 14. Test it in the game

Drive the person with the real controls from a script, and save pictures and numbers (`ue_farmer_drive.py`).

| Test | Good when |
|---|---|
| Beside the sheet at the same scale, front, side and back (`compare.ps1`) | The same outline as in Blender |
| Standing, close up: neck, armpits, hem, waistband, hairline, eyes | No gap, no skin through the cloth, no dark line in the face |
| Walking, running, turning, stopping, jumping | Nothing tears, feet on the ground |
| Every tool, and above all bending to sow | Hands on the tool, hair outside the back, no smudges |
| A tight circle for 20 seconds, both ways, with the hair measured | Never more than 5 % longer |
| From the game camera, near and far | Shape and colours hold, no seams at a distance |
| In sun, in shade, at sunrise and **at night** | Hair and skin keep their colour. For the farmer, pictures show it; @DunderGG hasn't judged her night yet |
| Frame time against the mannequin, in one run, plugged in | A difference that you can report. The farmer: about 3.5 ms on High on the laptop |

Look at the pictures enlarged. Agents called edges fixed that @DunderGG saw at once.

**Ends when** every row has a number or a picture, and what still looks wrong is written down. Then **let @DunderGG play**, and take the notes as the next round's list. Stop after the number of rounds you agreed on beforehand.

### 15. Hand over

1. A report with what changed, what still looks wrong, where each file is and how to undo it.
2. The inputs of every script, not only the scripts, and **one run of everything from an empty folder**, compared with what is in the game. Python's sets and Blender's mesh elements come in a new order on every run, so a script that depends on it makes a slightly different person each time: sort, or keep the order things came in. The farmer's head can't be fitted again, because the files its first script read were never saved. The head itself is kept (`Art/Blender/data/farmer_head.fbx`).
3. The licences: the ready-made body, GNM and the concept picture, with their rows in the [licensing records](../LicensingRecords.md). @DunderGG's yes for this person, too.
4. New lessons, dated, in this page and in the guide.
5. The art review, then the import for real into `Content/Vestige/`. [`ImportFarmer.py`](../../EditorScripts/ImportFarmer.py) is the pattern: it updates every asset in place, checks each one and saves only then.

## What changes for another person

| If the person has | Then |
|---|---|
| A man's build | The head works the same way (tried). Pick a male body in step 5 and measure all of step 6 again. Broad shoulders make the armpit and the shoulder weights harder |
| An older face | The fit is made from pictures, so wrinkles have to be in them. Fine ones belong in the relief, not in the shape *(untested)* |
| Darker skin | Measure the tone from the sheet and never reuse the farmer's colours. Watch for a grey cast in shade, and make the folds darker by less *(untested)* |
| Short or loose hair | A new layout, see step 4 *(untested)* |
| A beard | Strands like the hair, in a group of their own, bound to the same skin. It has to follow the jaw once the mouth moves *(untested)* |
| Other clothes | New curves in step 7, for thin clothes. Loose ones are a new method |
| A part to speak | Face shapes, a mouth lining, teeth and lashes that follow the lid ([section 4](HumanCharacterDesign.md#4-the-head)) *(untested on a finished person)* |

## When something looks wrong

| What you see | Usual cause | Do |
|---|---|---|
| Dark lines at the nose, eyes or lips | Shade from the concept picture | Step 3, point 2 |
| Dark, moving smudges at the jaw | Unreal's bounced light, not the model | Leave the model alone. The cure changes the light of the whole game, so it is @DunderGG's to decide |
| Light through the armpit or neckline | The cloth's edge ends above the skin | Step 7, point 4 |
| Far too small in Unreal | The mesh and bones weren't turned to centimetres | Step 10, point 9 |
| Skin through the cloth in motion | Cloth and skin follow the bones differently | Step 10, point 5 |
| Skin colour on seams, only from afar | Unused parts of the picture | Step 9, point 6 |
| Hair that can hardly be seen | Its width is 100 times too thin | Section 5 |
| Hair tilted or beside the head | Bound to teeth or to an old head | Section 5 |
| Orange or grey patches in the hair | Indirect light | Section 5 |
| Bent back or strange stance | The template's idle | Step 11 |
| Feet slide or cross | Foot targets of the mannequin | Step 12, point 4 |
| The person is 170 m tall, or gone | The idle's root scale | Step 12, point 4 |
| The mannequin is back after a night | Only the start address names the game mode | Step 13, point 4 |
| An old version keeps showing | An old binding or Blueprint was kept | Step 12, points 6 and 7 |
| Two heads of hair | A second hair component on a child of the player's Blueprint | Step 13, point 2 |

## What may still change

- **The farmer herself.** @DunderGG called her alright for now on 31 December. Her performance, looks, physics and animation come later ([Roadmap.md, "The farmer"](../Roadmap.md#the-farmer)).
- **Steps never done:** face shapes on a finished person, simpler versions for distance, skin that lets light in, and hair for low settings and handhelds.
- **The numbers of triangles and bones** have to come down, and that may change steps 6 and 10.
- **The farmer's scripts** should become one set that takes a person's measurements from a file. That is worth doing for the second person, not before: only then is it clear what two people have in common.
