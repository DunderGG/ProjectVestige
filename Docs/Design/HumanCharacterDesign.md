# Human character design

How to make a person for the game: the head, the hair, the body and the clothes, and which outside tools can help. It is written from the work on the farmer (28 to 31 December 2026), done by several agents with different tools, and it includes what failed. Robots have their own guide, [CharacterModelDesign.md](CharacterModelDesign.md), and its rules about the game camera, the light and showing work early hold here too.

**To make a person, follow [HumanCharacterSteps.md](HumanCharacterSteps.md)**, step by step. This page is the reason behind each step, the hair in detail, and what failed.

**What it can't tell you yet.** The farmer isn't finished. @DunderGG called her alright for now on 31 December 2026, and performance, looks, physics and animation come later. The route recommended below runs in the game: she is the player character. So every claim here carries one of these marks:

| Mark | Meaning |
|---|---|
| **Proven** | Done here, and the result was looked at or measured in Unreal |
| **Blender only** | Done here and looked at, but never run in Unreal |
| **Failed** | Tried here and given up, with the reason |
| **Untested** | Read about or worked out, not tried here |

The scripts that make a head and the farmer are in [`Art/Blender/`](../../Art/Blender/); [the steps](HumanCharacterSteps.md#where-the-farmers-scripts-are) say which is which. The test pictures and a few measuring scripts are only on the maintainer's laptop, in `Saved/AgentWork/`, which Git ignores.

## 1. The short version

1. **Humans are rare in this game**, by design ([GameDesign.md, section 8](../GameDesign.md#humans)). Make the farmer well, then each person as a special case. Don't build a factory for crowds.
2. **Start from pictures that agree with each other**: front, three-quarter and side, same person, same light ([section 3](#3-the-pictures-to-start-from)).
3. **Fit a head to those pictures with Google's GNM and use that head itself**, with small corrections by hand. Don't convert it to a MetaHuman if it has to look like the picture ([section 4](#4-the-head)).
4. **Make the hair as real strands** in Blender. Hair strips made by script looked like plastic ([section 5](#5-the-hair)).
5. **Take a ready-made body with a skeleton**, reshape it to measurements taken from the sheet, and make the clothes as a separate layer ([section 6](#6-body-clothes-and-pose)).
6. **Show @DunderGG the head after one round**, beside the concept picture, in fair light. Two early detours came from showing it late and from judging it in bad light.

## 2. Three routes, and which to take

| Route | What happened | Mark | Use it for |
|---|---|---|---|
| **GNM head, ready-made body, own hair** | Closest to the picture so far. On the game's own skeleton she walks, runs and uses every tool, and is the game's player character (31 December) | Proven | **Anyone who has to look like a concept picture.** First choice |
| **MetaHuman** | Worked from start to finish, four versions of the farmer. Good skin and eyes, but she never looked like the concept | Proven | A person with no picture to match, or a stand-in for a devlog picture. Not in the public repository, see below |
| **A finished ready-made character** | A freely licensed one was running quickly and cheaply. Her own face was thin and nobody we knew, and hair made for another head left gaps | Proven | The body only |
| **MakeHuman (MPFB) in Blender** | Clean mesh, approved by an agent's art review, rejected by @DunderGG at first sight: a dated face and plastic hair | Failed | Nothing on its own |

**Why not simply MetaHumans, the obvious tool?** Two reasons, both found the hard way:

- **Likeness.** The MetaHuman's head shape ended about 1 mm from the fitted head on average, and it still didn't look like her. Epic's skin, brows, eyes and hair carry as much of the likeness as the shape does, and those can only be picked from Epic's own range or replaced one by one.
- **Licence.** On Unreal 5.8 a MetaHuman can't go into this public repository (our reading of Epic's licence, not confirmed by Epic). The 5.9 licence looks looser. Ask Epic before the first commit.

Cost is **not** a reason yet. On the laptop with integrated graphics, at 1080p in `L_Farm`, the middle frame time was 11.2 ms with nobody, 11.5 ms with a first ready-made character (19,840 triangles, hair as strips) and 14.7 ms with the finest MetaHuman (42,400 hair strands). The farmer recommended here is much heavier than that first one: about 85,000 triangles without the hair (31 December), where the [plan](CharacterCreationDesign.md#3-art) is at most 40,000 with it, and about 53,400 strands. In the game she costs about 3.5 ms more per frame than the mannequin on High, and the hair explains all of it (1 January 2027) ([section 5](#making-it-cheaper-proven-compared-in-still-pictures)).

For the farmer, looks count for more than frame time (@DunderGG, 2026-12-30). That holds only for the farmer.

## 3. The pictures to start from

The face can't be better than its pictures. The farmer's first sheet showed one jaw in the large portrait and another in the standing view, and time went into matching a person who didn't exist.

Ask for one sheet with:

- the head from the **front, three-quarter and side**, at the same scale and height, and clearly the same person
- **even, soft light** from the front and a plain background. Shadows in the picture end up painted on the skin
- a neutral face, mouth closed, eyes open, looking straight ahead in the front view
- hair **off the face**, with the hairline and the ear visible, and no drawn marks or scars that aren't meant to stay
- the whole body standing straight, front, side and back
- the feet and hands clearly drawn

Check it before any 3D work: lay the views on top of each other at the same height, and see that eyes, nose, mouth and chin are on the same lines. Redraw a view that doesn't fit. That is far cheaper than any later step.

## 4. The head

### Fitting it with GNM (proven, by day)

[GNM](https://github.com/google/GNM) is Google's free mathematical model of the human head (Apache 2.0). Its Head Prediction part turns pictures into a 3D head: 17,821 points with skin, eyes, teeth and tongue, described by 253 numbers for the person and 383 for the expression. It runs on an ordinary computer without a graphics card.

- **Get it from Google's repository.** The package called `gnm` on PyPI is something else entirely (a statistics tool), so `pip install gnm` installs the wrong thing.
- **Fit all three pictures together**, as one person, with GNM's own setting for that (`same_person_preset`). It takes about five minutes. On the farmer's sheet the face came within 0.8 mm on average of the one that she has, and it worked for a man's sheet on the first try (2026-12-31, looked at in Blender only). Her own head was made earlier with a script of ours, which can't be run again because its inputs were never saved. Fitting all views instead of the front alone brought the eyes, nose, mouth and jaw closer to the picture from the side (from 1.6 to 0.6 mm off on average) and in the three-quarter view (from 1.0 to 0.6). The front stayed at 0.5. That is measured in the flat pictures. It can't check places that no picture shows, and a small number doesn't mean that it looks like the person.
- **Put each picture on a large empty canvas** (we used 3,400 pixels for a head 518 pixels tall). GNM guesses the camera from the picture's size. On a tight crop it assumes a camera very close to the face and bends the head to match.
- **Paint the skin from the three pictures**, each where it sees the face most directly, and mirror a side that no picture shows. The skin then contains the concept picture itself, which has licensing steps of its own ([section 10](#10-what-is-still-open)).
- **Correct by hand what looks wrong afterwards.** The farmer's lips came out thin and were made fuller. Keep such changes small, and check them from the side too.
- **Paint the picture's own shade out of the skin.** Shade under the nose, at the eye corners and between the lips looked right in Blender. In the game it became dark lines that never moved. The freckles in the picture were smudges too, and were replaced by new ones, sized in millimetres.
- **Darken deep folds on purpose**: inside the ears, the nostrils and beside the nose. The game's light can't see into them, so they glow. Compute it from how open each point is, and don't paint it by eye.
- **Lashes cast no shadow.** Theirs drew streaks on the cheek.
- **The skull under the hair is a guess.** Hair needs it, so check the crown from the side against the sheet.

### Blinking, talking and smiling (first test, not in Blender or Unreal)

The farmer's head has no face shapes yet, so it can't blink or talk. Sculpting them isn't needed. Google ships a second model file, `gnm_openxr_head.npz`, on exactly the same mesh, with 68 ready shapes: eyes closed, jaw down, lip corners up and so on.

We added them to the farmer's fitted head on 2026-12-30 and looked at plain shaded pictures. The eyes close (a spot of about 2 mm² showed through one lid), the mouth opens and the corners lift into a smile, both tested at half strength. This was the bare fitted head, without lashes, the fuller lips or the join at the neck. For the finished character:

- **Keep each point's original number** through cutting and joining the head, or the shapes can't find their points again. Let each shape's movement fade to nothing before it reaches the neck, so the seam stays still.
- **Move the eyelashes with the lid.** Ours are separate strips that GNM knows nothing about, so they would stay open over closed eyes. Copy the movement of the nearest lid points to them.
- **Keep the mouth lining, teeth and tongue**, or an open mouth is a hole. The current farmer lacks them.
- **Take only the shapes the game uses.** A blink, a few mouth shapes and a smile are enough at our camera distance.

The names are not the 52 that Apple's face tracking uses. That matters only if we want to drive faces with a phone, and then a translation is needed.

### What a MetaHuman needs, if you make one (proven, Unreal 5.8)

The steps: make the head as above, give it to Epic's own fitting (`conform_to_target_meshes`), set the body measurements, let Epic's online service make the skeleton and skin, assemble, then replace brows and hair. The fitting itself takes a few minutes. A whole rebuild takes about ten minutes.

| Trap | What to do |
|---|---|
| Half of it fails when run without a window | Use the full editor with `-RenderOffScreen` and `-ExecCmds="py <script>"`. The commandlet can't bake the textures |
| Nothing happens, or it hangs, inside an agent's sandbox | It needs the graphics card, the network and a signed-in Epic account |
| The script starts twice | Epic's calls let the editor tick while they run. Set a "busy" flag first |
| It stops on a harmless Control Rig warning | Python raises it as an error. Catch it, then check that the Blueprint exists, and save |
| Medium quality looks poor however much you tune it | It leaves out the three finest of a MetaHuman's eight detail levels. The face has 4,065 points, the hair is flat strips and there are no real lashes. Judge looks at the high quality |
| Textures are huge | Cap them. The body colour alone was 85 MB at 8192, and is about 5 MB at 2048 |
| A colour setting does nothing | Names are exact (`hairMelanin`, not `Melanin`), and a wrong one fails silently. Eye colour can also be baked: switch off `Use Baked Material` |
| Brows glow white at night | `hairDye` strength must be 0 |
| Blending Epic's ready faces to get the likeness | Gives a pleasant stranger. Nothing in it measures the picture. Fit the head |
| Freckles or red marks look like a rash | Compare several of Epic's skins side by side. No freckles beat bad ones |

## 5. The hair

Hair took more attempts than the face, and a poor hairline ruins a good head. The farmer's hair (31 December 2026) is the version to start the next person from. It is in the game, on the player character. @DunderGG has played with it: it no longer stretches, but the swing is a little stiff.

| Tried | Result | Mark |
|---|---|---|
| Epic's own hairstyles | No high ponytail among them, and the low one looked terrible | Failed |
| Strips with a hair picture on them, laid out by script | Looks like plastic. Kept only as a backup | Failed |
| Strands from about 780 guide hairs, copied into tufts | Bald patches, and a hairline like a doll's | Failed |
| Strands with about 25,000 roots of their own on the scalp, 42,400 strands in all | Import and position right, but one flat yellow, with a hard edge at the temple | Proven for the import |
| **About 53,400 strands in two groups, head and ponytail, sorted into locks, with 19 smooth guide strands for the swing** | Closest to the sheet. Tried in `L_Farm` by day, standing and moving | Proven. **Start here** |

### In short: the recipe

1. Make the strands in Blender, sorted into locks, with the head and the ponytail as two groups.
2. Add about 20 smooth guide strands to the ponytail, without waves. Only these are simulated.
3. Write the lock's shade, the group and the guide mark onto the strands, and export as Alembic.
4. Import, set the width, make the material, bind to the head's skin.
5. Turn on automatic detail by screen size, and the even sky light for hair.
6. Turn on the swing with the settings below.
7. Run the [tests](#testing-hair-that-moves) before showing it, the small circle first.

### Making strands that look like hair (proven, except where marked)

1. **Measure the hairline** on the sheet, from the crease of the ear and not from its outer rim. That mistake alone left a 3 cm shaved band.
2. **Make the edge soft and uneven**, with the short hairs at the temple swept back. A straight edge looks like a wig.
3. **Paint the scalp in the hair's colour** under the strands, darker at the roots. Then a gap reads as shadow and not as skin.
4. **Give it volume.** Strands lift from almost nothing at the hairline to about 10 mm on top. Flat looks painted on, and evenly thick looks like a helmet.
5. **Sort the strands into locks, each with its own wave.** The farmer's ponytail has 34 large locks, each with nine smaller ones of 60 strands. Each lock has its own wave: most are 11 to 18 cm long, measured along the strand, and swing 1 to 2 cm to each side, and about 260 single hairs lie loose round them. One wave shared by all strands catches the light in stripes, and strands that each go their own way look like a broom.
6. **For a ponytail**, pulled hair takes the shortest way over the skull to the tie. A rounder path left a mound at the crown. Model the band as a real one with thickness, so the join doesn't look like a lump.
7. **Vary the strands' length** (here most reach between 55 % and 95 % as far as the longest), so the tail ends in a soft point. Lengths that all stop at one limit look cut with a knife.
8. **Let the tail hang clear of the back** at rest. Its middle line is one curve, and its length comes from the sheet.

### Getting it from Blender to Unreal (proven)

- Use Blender's hair curves, of the type **Poly**. With the smooth *Catmull-Rom* type, Blender's exporter wrote a file that Unreal refused.
- Blender's *Frizz* node: switch off *Cumulative Offset*, or the hair explodes into spikes.
- **Write three values onto every strand before exporting**, as attributes on the curve. Colours seen in Blender don't come along by themselves.

| Attribute | Type | Holds |
|---|---|---|
| `groom_root_uv` | two decimals | First: how light or dark this strand's lock is, 0.5 being neutral. Second: a random number. This cured the flat yellow |
| `groom_group_id` | whole number | 0 for the hair on the head, 1 for the ponytail and its guides, so that only the ponytail is simulated |
| `groom_guide` | whole number | 1 for a guide strand, which is never drawn, otherwise 0 |

- Export as Alembic with hair on, as curves and at scale 100. The thickness doesn't follow that scale and comes in 100 times too thin: set the width in Unreal instead, here 0.012 cm for the thickest strand.
- Switch on the `AlembicHairImporter` plugin and set `task.factory = unreal.HairStrandsFactory()`. Otherwise Unreal imports the file as an ordinary mesh and fails.
- In the import's conversion settings, set the rotation to (90, 0, 0) and the scale to (1, -1, 1). Then **compare the size and position with Blender's**. Ours agreed within 0.06 cm.
- **Check which group is the ponytail after every import.** Unreal doesn't always list the groups in the same order, and `GroupID` can read 0 for both. Go by the name, `Group_1`, or by the number of strands (18,620 in the farmer's tail).
- Set the interpolation quality to low while testing. High took about 20 minutes.
- **Bind it to the head.** Binding ties each strand to a spot on the skin, so the hair follows the head. Pick the part of the face mesh that is **skin**. Once the teeth were picked by mistake, and the hair tilted by about 10 degrees.
- **The binding rebuilds itself when the body or the hair is imported again in place.** Its slot number doesn't follow a new body, so check it. Don't delete the binding to make it again.
- In the editor the farmer's hair is drawn about 10 cm too high. In the running game it sits right, so judge its place there.
- If the hair was made on an older version of the head, give that older head to the binding as its **source**. A new fit had moved our head by 2 cm.

### Colour and light (proven, only by day)

- Use a material with Unreal's **Hair** shading, marked for hair strands. The parents made for strips don't work.
- The import makes no material slot. Add one to the groom **with an empty name** and put the material there: both groups look for that slot.
- Mix **three colours**, dark, middle and light, from the lock's shade (`groom_root_uv`), a little chance per strand, and the way from root to tip, so roots are darker. The farmer's warm blonde is dark (0.150, 0.084, 0.040), middle (0.600, 0.350, 0.155), light (0.980, 0.640, 0.330).
- **Choose the colours in Unreal, in the farm, in sun and in shade.** Blender's colours came out copper red there, and two sets that looked blonde on paper turned ash green.
- Roughness 0.88, specular 0.08, backlit 0.30 and scatter 0. Python can't name the backlit input, so the script goes through *Make Material Attributes*, where it is called ClearCoat and scatter is Metallic. At specular 0.35 the sky's reflection turned the crown silver.
- **Orange and grey patches** come from indirect light: orange is sun bounced off the ground, grey is the sky. `r.HairStrands.SkyLighting.IntegrationType=1` removes both. It stands under `[SystemSettings]` in `Config/DefaultEngine.ini`, because the quality levels set it too and only that section outranks them ([Systems/13-Animation.md](../Systems/13-Animation.md#the-farmers-body-and-hair)).

### Making it cheaper (proven, compared in still pictures)

The hair, not the body, is what a person costs. It was timed on 1 January 2027 in the game: the laptop plugged in, 1080p on High, the play camera in `L_Farm`, four rounds. The same case timed twice differed by 0.5 ms on average and 1.2 ms at most. Low wasn't timed again; on 31 December she cost 3.3 ms more than the mannequin there. The laptop is much weaker than a normal desktop, so the numbers show causes and set no limit.

- **Her body** costs no more than the mannequin's, and a quarter of its triangles was no faster.
- **Her hair** costs about 3.9 ms a frame, 3.6 ms of it on the graphics card (GPU). The hair's own drawing steps take about 2.1 ms of that. Lumen's indirect light takes 1.7 ms more with hair on screen, temporal super resolution 0.5, the swing's simulation 0.5 and projecting the shadows 0.3. Two steps get cheaper: the deferred lighting by 1.2 ms and drawing the shadow maps by 0.3. Lumen runs beside other work on the graphics card, so some of its time may belong to other steps.

The savings below are indications. They are no larger than the noise in the whole frame, so they were read from the drawing steps that changed in every round. Looks were judged in still pictures, not in motion.

| Setting | Saves | Looks |
|---|---|---|
| `r.HairStrands.SkyLighting.SampleCount=4` | about 0.3 ms | No difference seen |
| `r.HairStrands.Visibility.MSAA.SamplePerPixel=1` | about 0.3 ms | No difference from the play camera, slightly rougher up close |
| `r.HairStrands.AutoLOD.Bias=-0.3` or `-0.6` | about 0.5 ms, the same for both | Specks, and gaps where the scalp shows |
| `r.HairStrands.Voxelization=0` | about 0.6 ms | Pale, flat hair |
| `r.HairStrands.Simulation=0` | about 0.3 ms | No swing |
| `r.HairStrands.Visibility.ComputeRaster=1` | Nothing: slower, and one round took 154 ms a frame | Not compared |

None of them is switched on.

- Set the groom's detail mode to **Auto** with a bias of **-0.1**. Unreal then draws fewer and thicker strands the smaller she is on screen, instead of jumping between fixed levels. It more than halved the hair's cost, measured on battery, and still pictures from the game camera showed no difference. It hasn't been watched while the camera zooms.
- Never compare times taken on battery with times taken plugged in. The same scene took from about 1.2 to 3.5 times as long on battery, so there is no factor to convert with.

### Making it swing (proven, still a little stiff)

The first swing looked fine in still pictures and failed as soon as @DunderGG played: in a tight circle the ponytail grew to between 1.5 and 4 times its length. There were three likely causes. They were changed together, so nobody knows which mattered most:

- **Nothing kept the strands at their length.** *Project stretch* is off unless it is switched on.
- **The hair felt all of her turning**, as an outward pull.
- **Unreal had chosen its own strands to simulate, waves and all.** Pulling those waves straight would make the tail longer *(not measured)*. With smooth guides the waves stay, because each drawn strand keeps its own offset from the guides.

| Setting | Value | Where |
|---|---|---|
| Simulation on | ponytail group only | groom, physics |
| Guides | `IMPORTED`, 19 of them, all reaching as far down as the longest strand | groom, interpolation |
| Solve stretch, project stretch | both on, stiffness 10, damping 0 | groom, stretch constraint |
| Steps and iterations | 5 and 10 | groom, solver |
| Gravity preloading | 1.0 | groom, solver |
| Bend stiffness and damping | 0.4 and 0.02 | groom, bend constraint |
| Air drag | 0.5 | groom, external forces |
| Points per strand | 16 | groom, strands |
| Collision radius | 1.0 | groom, collision constraint |
| What it collides with | `PA_Mannequin`, set as the physics asset | groom component |
| Local simulation | on, **relative to the bone `head`** | groom component |
| Linear and angular velocity scale | 0.3 each | groom component |

- Relative to the root bone instead of the head, the tail fanned out each time she straightened up from sowing.
- With so few guides, the swing's cost was too small to measure.
- **To loosen it**, change one thing at a time and run the tests after each: first the two velocity scales, in steps to about 0.5, then a slightly lower bend stiffness. Leave project stretch on. *(Untested with this setup.)* With the first swing, a bend of 0.05 was frizzy, and at 0.1 the tail splayed and went into her back when she bent down, so go down from 0.4 in small steps.
- Two of Unreal 5.8's traps: it stops with an assertion if a groom without simulation data is duplicated, so import the file again instead. It stops too if the simulation is switched on before the guides are built. So set `hair_groups_physics` and `hair_groups_interpolation` with `PropertyAccessChangeNotifyMode.NEVER`, then change a value in `hair_groups_lod` in the normal way, which builds the guides (`ue_farmer_swing.py`).

### Testing hair that moves

Still pictures of a few turns don't show stretching. Before anyone plays with new hair:

1. **Run a tight circle for 20 seconds**, in both directions, with the real controls. Measure the ponytail at 0, 5, 10 and 20 seconds and after stopping. The farmer's stays within 3 %. More than 5 % longer is a fault.
2. Sudden stops, sharp turns, a jump, and **every tool**, above all those where she bends down.
3. Measure instead of judging by eye: paint coloured rings across the tail with a test material, and find them from two cameras that follow her.
4. Compare **moving** pictures too, or say plainly that nobody has watched it move.

### Still open

- **The scripts lay the farmer's hair, not yet another person's.** [`lay_hair.py`](../../Art/Blender/farmer/lay_hair.py) gives the same strands on every run. It reads the tie, the hairline and the tail's middle line from `Art/Blender/data/farmer_hair_measurements.json`, which were read from our own earlier version of her hair, made after her sheet and fitted over a MetaHuman head. The next person needs their own, and their own placement on the head.
- **A cheap version.** On Windows every quality level draws strands, Low too (31 December). A handheld or a weak graphics card may not, or not fast enough, and a head without hair isn't acceptable there. Every hairstyle needs strips for those, made from the strands. That is the best use for an outside tool ([section 9](#9-outside-help)), since our own strips failed.
- The farmer's tail goes frizzy for a moment when she straightens up from sowing, and it is a little stiff.
- Dark slits on the crown, and a grainy shadow from the tail on her neck and shoulder.
- At night, by a lamp, indoors and on every quality level the hair was looked at in off-screen pictures only (31 December). @DunderGG hasn't judged it there yet.

The hair file is `Art/Export/Farmer/Groom_Farmer_Hair.abc`. The tests' scripts and measurements are on @DunderGG's laptop, in `Saved/AgentWork/farmer-character/ready-farmer-round3d/` (start with `REPORT.md`), which Git ignores.

## 6. Body, clothes and pose

The reshaped body runs in Unreal on the mannequin's bones (proven, 31 December).

- **Measure the sheet's outline and build to the numbers**: chest, waist, hip, shoe height and foot arch, from the front and the side. Judging by eye gave flat shoes.
- **Then look at the form between the numbers.** The farmer's chest matched the sheet's width and depth and was still a cone. Following the whole outline of the sheet's side view fixed it.
- **Lay her over the sheet at exactly the same scale** before saying that something matches or doesn't. One comparison drew her torso up to 11 % too large, and a chest within about 1 cm of the right height was reported as 3 cm too low.
- **Look at the side view without hair, too.** The ponytail hid a curve: her upper back stood about 2.5 cm further back than the small of her back.
- **Join head and body into one surface**, with shared points at the neck, and smooth how the bones pull there. Two meshes that only touch show a line, however good the colours are.
- **Skin it to the mannequin's bones**, so the idle, the walk and the tool swings play without conversion. At most four bones per point is the plan ([character creation](CharacterCreationDesign.md#3-art)). The current farmer uses up to eight.
- **Make the ready-made mesh finer, then round it.** Its corners show on arms, legs and back. Split the long edges and smooth, but let cloth move only in or out, or its ribs bend.
- **Look for marks of what the original wore.** The farmer's wrist kept a watch mark, and her shoulders kept strap marks.
- **Clothes are their own layer**, with the skin under them pulled in, hidden or removed. Their open edges go on inward until they are just under the skin, or light shows through at the armpit. At a sleeve or neckline the trim and the skin beside it must follow the bones in exactly the same way, or gaps and small waves show along the edge as soon as she moves.
- **Look at the pose, too.** The template's idle leans 5.5 degrees forward with one foot 31 cm ahead, which looked like a bad back. An upright idle on the same bones fixed it. Check the walk and the tool swings starting from it.
- **Fill the unused parts of every picture** with the nearest used colour. From afar Unreal blends neighbours, and skin colour showed on the seams of the shorts.
- Unreal reads only the **first** vertex colour layer of an FBX, and normal maps in **DirectX** form.

## 7. Judging it fairly

Much of the "wrong face" in the early rounds was bad light. Set this up once and never change it between versions:

- an empty, unsaved map with a dark grey backdrop, one large soft light from the front and real shadows
- **fixed exposure**, or the picture changes with the hair colour
- camera 150 cm away with a 20 degree lens, at eye height, on the finest version
- front, three-quarter and side, as on the sheet, then once more **from the game camera**
- throw away the first pictures, and wait 15 to 25 seconds. Skin, shaders and hair load late, and a single early frame of hair is speckled

Put the result **beside the concept at the same head size**. Change one thing at a time. Measure colours in both pictures instead of guessing. Then look close up at the hairline, temples, crown, neck and feet, because agents missed faults there again and again.

From the game camera the head is only about 64 pixels tall on a 1080p screen (an estimate). There the hair's shape, its colour and the outline are nearly everything, and the face hardly shows. Stop polishing the face when only the close-up gets better.

## 8. Working in order

[HumanCharacterSteps.md](HumanCharacterSteps.md) has each step in full, with the check that ends it. In short:

1. **Sheet**, checked as in section 3.
2. **Head only**, bald, fitted and painted. Beside the sheet, in fair light. **Show @DunderGG.** An agent's approval isn't enough here: the first head passed its art review and was rejected at a glance.
3. **Hair on that head**, close up at the temples and the crown. Show again.
4. **Body and clothes**, to measurements.
5. **Into Unreal** early and rough: the import, the skeleton, the walk, the game's light by day and by night, and the frame time. A MetaHuman brings its own materials and simpler versions for distance. **This route brings none.** The farmer has plain ones of her own, which hold up by day. Still missing are skin that lets a little light in (subsurface scattering), eyes with depth and those simpler versions *(untested)*. GNM's plain texture layout puts skin, eyes, teeth and tongue on top of each other. Use its layout with separate tiles, or move them apart.
6. **Face shapes**, the cheap hair and the simpler versions for distance.
7. **Art review** and licensing records, then the import for real.

What cost the most time was the way of working:

- **One agent runs Unreal at a time.** Two at once crashed the first fitting.
- **Don't carry prompts between agents by hand.** Each one started from half the story and repeated settled mistakes. Keep one brief and one folder.
- **Every version is a new copy.** Never overwrite the one being compared with.
- **Every script writes a small result file**, with the step it reached and the error. Unreal's window program returns before the work is finished, so wait for the process itself and read that file.
- **Set the number of rounds beforehand.** If two rounds don't get closer, change the route and not the settings.

## 9. Outside help

Checked on 2026-12-30. The linked pages were read. Rows without a link were seen only in articles or search results, so check them first. We have run only GNM. Licences change, so read them again before use, and anything that enters the repository needs a yes from @DunderGG and its rows in the [licensing records](../LicensingRecords.md). Paid tools and services are left out, by @DunderGG's decision.

### Try these, in this order

| Tool | Licence | What it would solve | First test |
|---|---|---|---|
| 1. **GNM's face shapes** ([Google](https://huggingface.co/google/gnm-v4)) | Apache 2.0 | Blinking and talking without sculpting | Put a blink and an open mouth on the finished farmer, in Unreal |
| 2. **[AnyHair](https://github.com/baitouwuya/any-hair)** | Apache 2.0 | Turns a simple modelled hair shape into strands for Unreal, and into strips with their textures (beta). Blender 5.3 add-on, also run by command. Another project reports using its strands on a MetaHuman | Model a plain ponytail shape. Compare its strands with ours, then try its strips as the cheap version |
| 3. **[GNM Body](https://github.com/google/GNM/blob/main/gnm/shape/README_BODY.md)**, a preview | Apache 2.0 | Head, body and hands as one surface of 37,105 points with the same face, so no seam at the neck. It has its own 64 joints, so our animations need converting | Fit the farmer's head on it, and compare the neck and shoulders with the current body |
| 4. **GNM's [OpenXR Mapper](https://github.com/google/GNM/blob/main/gnm/prediction/README.md)** | Apache 2.0 | Turns a video of a face into the same 68 shapes, so a phone clip could drive a talk scene | Only once the shapes work, and a scene needs acting |
| 5. **[Anny](https://github.com/naver/anny)** | Apache 2.0, with CC0 data | A body from a few settings: age, height, weight and build. It is built on MakeHuman, whose face we rejected, so for bodies only. **Trap:** it can download parts that are for non-commercial use only. Stay with its default `anny` shape and never use the `smplx` ones or its `[smpl]` install option | One older person's body with a GNM head. Only when the story needs one |

### If a MetaHuman is wanted again

| Tool | Licence | Notes |
|---|---|---|
| **[MetaHuman Maker](https://github.com/TREE-Ind/MetahumanMaker)** | MIT for its own code | Blender 5.2 and Unreal 5.8, made to be used by agents too. Fits a photo with up to four views, repairs skin, moves hair across. An early preview: its own page says that likeness and hair need more work after the fit, and that eyelids are experimental. The optional AI skin models have separate terms, so leave them out |
| **[photo-to-playable-metahuman](https://github.com/c2h5oh0802/photo-to-playable-metahuman)** | MIT | Scripts from a head model to a MetaHuman walking in a test level, in about 13 minutes. Made for Blender 4.3, and we use 5.3. Our own fitting script follows its method. Its author tested two heads. The guide makes the head on a website, but a bald GNM head should do instead *(untested)* |
| **MetaHuman in Unreal 5.9** | Epic's | Reported in one article to let scripts drive its face animation tools. Read Epic's notes when the project moves to 5.9 |

### Not now

| Tool | Why |
|---|---|
| **[Hunyuan3D](https://huggingface.co/tencent/Hunyuan3D-2/blob/main/LICENSE)** (pictures to 3D) | Its licence doesn't cover the EU, the United Kingdom or South Korea. **Don't use it**: the game is meant to be worked on and sold there too |
| **[TRELLIS.2](https://github.com/microsoft/TRELLIS.2)** (pictures to 3D) | MIT, but it needs a graphics card with 24 GB of memory. It also makes one solid lump, not a face that can move |
| **Epic's hair card generator** | Comes with Unreal and is marked experimental. Try it only if AnyHair's strips fail |
| **Sisir** (free hair tool) | Closed source, and [articles](https://www.cgchannel.com/2026/07/sisir-is-a-promising-new-free-standalone-hair-grooming-tool/) contradict each other about commercial use |

### People

Our reviews' weak point is judgement, not tools: agents approved a head that @DunderGG rejected at a glance. Character artists on public forums give free critiques, and one honest answer on the hairline can save a week. When the farmer's next version stands in Unreal, post the concept and the model side by side and ask one precise question. Read the forum's rules on AI-made pictures first, and say how it was made. Posting is @DunderGG's to do.

## 10. What is still open

- **Her hair's cost** on the measuring PC and on a handheld, see section 5. Her body cost nothing extra on the laptop; fewer triangles wait until another machine shows a need.
- **Licences for the next person.** @DunderGG said yes on 31 December 2026 to the farmer's head from GNM (Apache 2.0) and her body from Microsoft's [Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox) (MIT) in the public repository. Her records are in: [LICENSING.md](../../LICENSING.md), [CREDITS.md](../../CREDITS.md), the [licensing records](../LicensingRecords.md) and both licence texts in `Art/Export/Farmer/`. It is an exception for her and these two sources: [CONTRIBUTING.md](../../CONTRIBUTING.md) accepts those licences for code and doesn't name them for art, so another person or source needs a yes of its own.
- **The steps as a whole.** Nobody has made a second person with [HumanCharacterSteps.md](HumanCharacterSteps.md) from start to finish.
- **Hair on low settings and on a handheld**, and a looser swing, see section 5.
- **An older face and darker skin, and anyone's body but one.** Everything here comes from one young woman, apart from the shape of one man's head (31 December), who has no body or hair. Painting the skin from pictures also has to work with the skin colours of [character creation](CharacterCreationDesign.md).

Add a dated line for each answer, and correct the sections above when one proves them wrong.
