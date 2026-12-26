# First-day player review

The first day as a new player meets it, from the title screen to the second morning, reviewed on 2026-12-25 for @DunderGG on commit `16125df`. It comes before the [day-one test](../DayOneTest.md), because a tester can only see the game for the first time once. Nothing in the game was changed. This file is spoiler-free.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below keeps the original findings.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [P-01 · A second press at the bed skips a whole day](#p-01--a-second-press-at-the-bed-skips-a-whole-day) | ✅ Done | The bed offers no Sleep for 3 seconds after waking. The fade comes after the test ([roadmap 4.7](../Roadmap.md#47-starting-and-testing-the-slice)). |
| [P-02 · Nothing says that the farmer aims by walking](#p-02--nothing-says-that-the-farmer-aims-by-walking) | ✅ Done | The messages and the first tip say to walk, and F answers. Since 2026-12-26 the view aims too while he stands still. |
| [P-03 · The spring offers a key that only refuses, and has no name](#p-03--the-spring-offers-a-key-that-only-refuses-and-has-no-name) | ✅ Done | The spring has a name and a line on its card, and no key while the can holds clean water. |
| [P-04 · Every message is gone after 3 seconds](#p-04--every-message-is-gone-after-3-seconds) | ✅ Done | A message stays 3 to 8 seconds, by its length. |
| [P-05 · The observer's sheet describes the old prompt](#p-05--the-observers-sheet-describes-the-old-prompt) | ✅ Done | The sheet names the new clues and has a row for aiming with the camera. |
| [P-06 · Nothing tells the basic keys or a first goal](#p-06--nothing-tells-the-basic-keys-or-a-first-goal) | ⏸️ Deferred | Hob's tutorial ([roadmap 4.4](../Roadmap.md#44-the-caretaker-robot)). The day-one test is there to measure this. |
| [P-07 · The sun rises in the west](#p-07--the-sun-rises-in-the-west) | 🔴 Open | After the test, before the beauty pass. |
| [P-08 · Text is small for a handheld](#p-08--text-is-small-for-a-handheld) | ⏸️ Deferred | The accessibility options ([roadmap, section 6](../Roadmap.md#6-before-a-public-release)). |
| [P-09 · Two small faults on the HUD](#p-09--two-small-faults-on-the-hud) | 🔴 Open | When the HUD is next touched ([roadmap 4.6](../Roadmap.md#46-interface-and-input)). |

## Summary

**Verdict: nearly ready for the tester. Fix P-01 to P-05 first.** All five are small. Every step of the day worked when tried, though not yet in one unbroken run, and every use of the item in hand that was tried got an answer on the screen.

**Would a new player learn to aim?** Probably, by walking, because the new outline and prompt appear when the farmer walks up to something. They don't help a player who stands still and turns the camera, as @DunderGG did: nothing is marked, F does nothing, and E answers with words that sound as if they were already doing it right. One short tap forward solves it, but nothing says so. So change the words, keep the rule, and let the tester show whether that is enough. If it isn't, the next step is to let the camera turn the aim while the farmer stands still.

| Severity | Count | Meaning |
|---|---|---|
| High | 1 | Likely to spoil the test or lose the player something |
| Medium | 6 | Confuses a new player, or makes what the tester does hard to read |
| Low | 2 | Worth fixing when it is next touched |

## How the review was done

The game ran off-screen in the editor's build at 1280x800 and High, with a Python script walking the farmer and pressing the game's input actions. Each step was judged from screenshots and from the texts on the HUD. Sizes and contrast were measured in those pictures. Microsoft's Xbox Accessibility Guidelines for [text](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101), [contrast](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102) and [cues](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103) were the reference. The scripts and pictures are in `Saved/AgentWork/first-day-review/` on the PC it ran on.

**What it can't tell:**

- Whether the day holds together in one go. Each part was played in a run of its own, some started with the farmer placed near the thing, and the clock was skipped forward to the evening.
- Whether the day is fun, or what a real person notices. The reviewer knew the design, so "a new player would" is a judgment.
- How it sounds. The runs were silent.
- How a real gamepad feels. The hints were checked in pictures, the buttons only through automated tests.
- Hob's talk beyond the first line was read, not played: the script couldn't press the talk's keys.
- A packaged build was not tried. The [observer's sheet](../DayOneTest.md#1-before-the-tester-arrives) already asks for a run from New game to bed on it.

## The day, step by step

| Step | Does the player know what to do? | Does the game answer? |
|---|---|---|
| Title | Yes. New game is selected, and Continue is dark with "No saved farm yet." | Yes. The farm was in view about 2 seconds after the press |
| First look | Partly. Hob, the lit doorway and the field are in view, but no key for walking or looking ([P-06](#p-06--nothing-tells-the-basic-keys-or-a-first-goal)) | E answers, F doesn't ([P-02](#p-02--nothing-says-that-the-farmer-aims-by-walking)) |
| Tilling, planting, watering | Yes, once a tile is framed. The card and the refusals say what is wrong | Yes, every press tried |
| Contaminated soil | Yes. Cracks in the ground, words on the card, and a clear refusal in heavy soil | Yes |
| Hob, well, bin, dispensers | Yes, on walking up: outline, key and what it does | Yes |
| Spring | No ([P-03](#p-03--the-spring-offers-a-key-that-only-refuses-and-has-no-name)) | Partly. The refusal is clear, the card says nothing useful |
| Evening | Only for 3 seconds ([P-04](#p-04--every-message-is-gone-after-3-seconds)). The lit doorway is easy to find in the dark | Yes |
| Bed | Yes | Too readily ([P-01](#p-01--a-second-press-at-the-bed-skips-a-whole-day)) |

## High

### P-01 · A second press at the bed skips a whole day

**What happens.** F at the bed starts the next morning at once, in the same spot, with the same "F Sleep" in front of the player. There is no fade. A message says "You slept. Spring, day 2 begins. 26 days left.", the clock shows 06:00 and the room is lighter. Two presses about a third of a second apart went from day 1 to day 3.

**Why it matters.** The farmer and the bed look just as before, so a player who doesn't read the message, or who presses twice out of habit, loses a day. That day has no watering in it, and both save slots are then from after the first sleep. The test stops at the first new morning, so a second press would blur its last row rather than ruin it, but it is the only finding that costs the player something.

**Also:** [GameDesign.md, section 12](../GameDesign.md#what-f-would-use) says the prompt hides "from the press that sleeps until the morning is in view again" and names a sleep fade. Neither is built, and no roadmap item asked for the fade until this review.

**Recommendation.** Before the test, let the bed ignore F for a few seconds after waking, and hide its prompt for as long. A test should press twice and expect one day. After the test, build the fade the design describes, with input held until the morning shows. That is a larger change and probably needs a design of its own.

## Medium

### P-02 · Nothing says that the farmer aims by walking

Tools and F act where the farmer last walked, in one of eight directions, not where the camera looks. @DunderGG tried to aim with the camera on 2026-12-25.

**What works.** Walking up to a thing marks it. The bed was marked from all seven starting points tried, and Hob, the well, the spring, the bin and the seed dispenser when walked up to. The prompt is easy to read and stands where the player looks.

**What doesn't.** Stand still and turn the camera:

| Tried | Result |
|---|---|
| Next to Hob, farmer facing away, camera on Hob, F | No outline, no prompt, no message |
| At the field's edge after walking along it, camera on the field, E | "Stand facing a farm tile." The player is looking straight at one |
| Then one short tap forward | Hob outlined; at the field the tile framed. E then tills it |

So the way out is one tap, and walking forward is probably what most players try next (a guess, which the test can check). But the message, and the first tip ("Face a neighboring tile to target it; the outline shows where your tool will work."), use "face", which a player with a mouse reads as "look at".

**Recommendation, before the test:**

1. Say it with walking, for example "Walk toward a farm tile to aim at it." in the message, and the same idea in the first tip.
2. Answer F when nothing is marked, for example "Nothing to use here. Walk up to something first."
3. Keep the aiming rule, and add a row to the observer's sheet ([P-05](#p-05--the-observers-sheet-describes-the-old-prompt)).

Changing the rule now would replace something that works while walking because of one player, who tried it before the outline existed. The tester is the better evidence.

### P-03 · The spring offers a key that only refuses, and has no name

The player starts with a full can of clean water. At the spring the prompt then reads "F Can holds clean water: use it first": a key in front of something it won't do. The card says "Target details unavailable." Its bright pink water stands out from across the yard, so a curious player may go there early. Pressing F does answer, with "Use up your clean water first. Dirty water would spoil it.", but that the water contaminates the soil shows only once the can is empty.

The prompt's words are a recorded decision ([GameDesign.md, section 6](../GameDesign.md#water), 2026-12-05), made so that the reason shows before the press. That reason still holds. What has changed is that the words now stand beside a key at the thing itself.

**Recommendation.** Give the spring a name on the card, which is the writer's to choose, with a line that its water contaminates soil. Keep the words of the prompt and drop the key while the can holds clean water. That amends the decision of 2026-12-05, so the game designer records it.

### P-04 · Every message is gone after 3 seconds

All messages last 3 seconds, fades included, whatever their length (`MessageSeconds` in the HUD settings). The 22:00 warning has 12 words, comes once while the player is busy, and leaves nothing behind. A tester who misses it tells us only that it was short.

**Recommendation.** Longer for longer texts, for example 2 seconds plus 0.3 per word, or simply 5 seconds for all. Messages that stay longer also meet the talk box and each other more often, which [roadmap 4.6](../Roadmap.md#46-interface-and-input) already lists, so check those cases with it.

### P-05 · The observer's sheet describes the old prompt

[DayOneTest.md](../DayOneTest.md#3-the-sheet-while-they-play) says "Talk to Hob" and "Sleep" stand on the card. Since `5979011` they stand at the thing, and since `e8ea8fc` the thing has an outline. Its row about the spring is right, because it is about an empty can. The observer writes down which clue was used, so the sheet has to name the right one.

**Recommendation.** Correct those two clues, and add a row: "Turns the camera at something and presses E or F with nothing marked. How long until they walk toward it?"

### P-06 · Nothing tells the basic keys or a first goal

The HUD shows E, Tab, the slot numbers and, at a thing, F. It never shows walking, looking, jumping or that Escape opens the settings, and the settings have no list of keys. The first talk with Hob mentions the well and the field but asks for nothing.

**Recommendation.** Leave it. The sheet already watches for this, and the answer decides what the tutorial teaches.

### P-07 · The sun rises in the west

At 06:20 shadows point east on the compass, so the sun stands in the west. The [plan for the land around the farm](../Levels/HomeFarm/Backdrop.md) has it rise in the east and cross the south. By the code the noon sun stands in the north instead. The compass was turned on 2026-12-17 (`e471daa`) and the sun's placed direction doesn't match it. The farmhouse, west of the field, therefore shades the whole field until about 06:50 and half of it at 07:00, which is when a new player first sees it.

**Recommendation.** Turn the sun's placed direction by half a turn, as that plan says, which puts both right, with a check of the light and a test. The cues still read in the shade, so it needn't hold up the tester.

## Low

### P-08 · Text is small for a handheld

The guidelines ask for 18 px on a PC at 1080p, which is about 13 px at 800 lines. The texts measured are at or near that. For a small screen they ask for far more: 18 px at 100 dots per inch, so about 39 px on a 7-inch 1280x800 screen, if a handheld PC counts as one. Even 150%, the largest interface scale, doesn't reach that, and they also ask for scaling to 200%. This is a decision for the handheld work, not for the test, which is on a PC.

### P-09 · Two small faults on the HUD

- **The seed's name fills its tab.** "Turnip Seeds (3 days to ripen)" wraps to two lines at 1280x800 and the first line touches the tab's top edge. Nothing is cut.
- **The blue water line is just under the contrast asked for:** 4.4 to 1 on the cream card, where 4.5 is the minimum. A slightly darker blue is enough.

## Checked and fine

- **Contrast** of the other texts, against 4.5 to 1: the stamina line 8.0, messages 12.4, the talk box 9.4 in the brightest place tried, the contamination line 5.0, the selected settings row 4.8. The dark Continue button has 3.4, where 3 is enough for a choice that isn't available.
- **Colour is never the only cue** in what the first day shows. Contamination has cracks and words, water has words, the selected slot has a ring, and the unavailable Continue says why.
- **Gamepad hints** change on every prompt seen: X, B, Y, LB and RB, and the D-pad at the dispenser. The automated tests check that every function has a gamepad button, and drive the title, the talk, the bag and the settings with it.
- **At night** Hob's eyes, the lit doorway and the tile cues can still be made out.
- **The grey farmer and the plain farmhouse** are a surprise after the painted title. Both have roadmap items, so note what the tester says and move on.
