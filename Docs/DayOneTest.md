# Day-one test: the observer's sheet

One person who has never seen the game plays a packaged build from the title screen to their first sleep. You watch and write, and nobody helps. The result decides what Hob's tutorial teaches ([Roadmap.md, section 4.7](Roadmap.md#47-starting-and-testing-the-slice)).

Read sections 1 and 2 before the day. Print sections 3 to 5, or fill them in on a second device: section 3 while they play, section 4 right after, section 5 once they have left. Allow about an hour: 10 minutes to set up, up to 30 of play, 10 of questions and 10 to write up.

**What one tester can tell you.** They can show that a problem exists, not how common it is. Trust what they did over what they say, and don't redesign anything over one person's taste.

## 1. Before the tester arrives

**Choose the person.** Someone who plays games now and then and has never seen this one: no devlog, no screenshots, no description from you. If they have never moved a character with WASD or a gamepad, the test measures that instead of the game.

**Prepare the build.**

- [ ] Use a packaged **Development** build. A Shipping build writes no log by default, and section 5 needs the log.
- [ ] Play it yourself from New game to bed on the computer the tester will use. If something breaks, postpone.
- [ ] Then close the game and move the `Vestige\Saved` folder, inside the build's folder, somewhere else. It holds your save, your settings and your log.
- [ ] Start the game again. **Continue** must be greyed out and **New game** selected. The settings are back at their defaults too, so check that the sound and the picture are right. Leave it on this screen.

**Prepare the room.**

- [ ] Sound on, at a comfortable level.
- [ ] Keyboard and mouse in front of the tester, a connected gamepad beside them.
- [ ] No key list, no notes and no second screen showing the project.
- [ ] Your chair behind them and to one side, where you see the screen and they don't see you writing.
- [ ] If you want to record the screen, ask first. Keep the recording to yourself.

## 2. How to run it without influencing them

**Say this, and nothing more about the game:**

> "This is an early version of a game. I'm testing the game, not you, so anything that confuses you is useful to me. Play it as you would at home, with whichever controls you like. I'll be quiet and take notes, and I can't answer questions until the end. You can stop whenever you want. Start when you're ready."

Don't say that it is a farming game, that you made it, or how long a day lasts.

**While they play:**

- **Stay silent and still.** No hints, no pointing, no "good" and no sighs. Leaning forward when they get close to something is a hint too.
- **If they ask you something,** say "What would you try if I weren't here?" once. After that, "I'll answer at the end." Write the question down: it is a gap the tutorial may have to fill.
- **Let them be stuck.** It will feel rude, and it is the most useful part of the test. Don't rescue them.
- **Don't ask them to think aloud.** It changes how people play. If they talk anyway, write down their exact words.
- **Write what you see, not what you think it means.** "Pressed E on grass four times with seeds in hand", not "didn't understand planting".

**Step in only if** the game crashes or freezes, the character can't move because of a bug, or the tester wants to stop. Write down the time and what you did. After a crash, copy the `Vestige\Saved` folder before you start the game again, then let them choose for themselves. Continue goes back to the morning of day 1, so their work is gone. Keep the same sheet, mark later times "run 2", and count the 30 minutes from the first start.

**When it ends.** At the first new morning, with one exception, or after 30 minutes:

- **They slept in the bed.** Stop there.
- **They never found the bed.** The day ends by itself at 06:00, about 16 minutes after it began plus any time in talks, the bag, the menu and settings. The message says they stayed up all night. That is a result, not a failed test. Stop there.
- **The exception: they slept before noon** (the first 4 minutes) without having worked a tile. Note it, let them play on, and stop at the next morning.
- **30 minutes of play** have passed. Stop wherever they are.

Then say "Thank you, that's all I need. Can I ask you a few questions?" and go to section 4. To close the game, press Escape (Menu on a gamepad), choose **Quit to desktop**, then **Quit to desktop** again.

## 3. The sheet, while they play

**Tester:** no. ____ (no name)  **Date:** ________  **Build (commit):** ____________

**Plays games:** weekly / monthly / rarely  **Used:** keyboard and mouse / gamepad / both

**Real time at New game:** ____:____  **at the end:** ____:____

**Time** is the clock on the game's screen. One game hour is 40 real seconds, and the clock stops in talks, the bag, the menu and settings.

**Result** is one of these:

- **Y**: they did it with no trouble.
- **L**: they did it late, after being stuck.
- **N**: they had the chance and never did it.
- **–**: the chance never came, such as the 22:00 warning when they were already in bed.
- **?**: you couldn't tell. Use it freely. A look at something is not proof that they noticed it.

**Stuck** means about 30 real seconds (45 minutes on the game clock) with no progress towards anything, or the same thing tried three times without it working.

Write the time of the first Y or L. The middle column is what the game gives them today, so you know which clue they used or missed.

### Starting

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Starts a new game | New game is already selected | | | |
| Walks and turns the camera | Nothing tells them the keys | | | |
| Turns the camera to pick a tile or a thing. Do they find it by themselves, and does it ever pick the wrong one? | The yellow frame or outline moves to what they look at, if it is next to the farmer. Further away they must walk up to it. E: "Walk toward a farm tile to aim at it." F: "Walk toward something to use it.", but nothing at the field | | | |
| Goes somewhere on purpose. Where first? | Hob and the field are in view, the farmhouse at the edge | | | |

### The item in hand and the seeds

They start with the hoe in hand, then turnip seeds, a full watering can, potato seeds and cabbage seeds in slots 2 to 5.

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Uses the hoe on a field tile | The item's name and its key (E, or X on a gamepad) above the hotbar; an outline on the tile | | | |
| Changes the item in hand | A number on each slot, LB / RB on a gamepad; a glowing ring on the chosen one | | | |
| Finds the seeds: selects a seed slot | Icons and counts; the name with its days to ripen | | | |
| Plants a seed in tilled soil | On grass: "Seeds need empty tilled soil." | | | |

### Dry soil and water

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Waters a planted tile | Pale, cracked soil and a limp, dull crop; watering turns the soil dark and closes the cracks; the card at the lower right says "Dry · no growth tonight" | | | |
| Waters the rest of what they planted | The same, tile by tile | | | |
| Refills the empty can. **Well or spring?** | "Your can is empty. Fill it at a water source."; at the well, the card says "Clean water. Refills overnight."; at the spring, the prompt says it contaminates soil, and the card says "Dirty spring" and "Its water contaminates soil." | | | |

**Planted tiles still dry at bedtime:** none / some / most / all

### Contaminated soil

Seen from the farmhouse, the field's two nearest columns are clean, the next four lightly contaminated and the two farthest heavily contaminated.

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Reacts to the contaminated soil: stops, says something, or moves to other tiles | Magenta cracks in the ground; the card says "Light contamination" or "Heavy contamination"; a watered crop in light soil says "Slowed by contamination · 1 more watered night" | | | |
| Tries to plant in heavy soil | "This soil is too contaminated for these seeds to grow." | | | |
| After that message, plants somewhere else | The same message; the other columns have fewer cracks or none | | | |

**First tile they worked:** clean / light / heavy  **Most of their planting:** clean / light / heavy

### Hob

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Notices Hob: walks up, or turns to look and stays on Hob | Hob stands by the farmhouse door and doesn't call out by day | | | |
| Talks to Hob | On walking up to Hob: a yellow outline, and "F Talk to Hob" above Hob (B on a gamepad) | | | |
| Reads to the end of the first talk | The text, then three replies | | | |
| Goes back to Hob when unsure what to do | The first talk ends with where to find Hob, and mentions the well and the field; the second talk is one short line | | | |

### Going to bed

| Watch for | What the game shows | Result | Time | What they did |
|---|---|---|---|---|
| Enters the farmhouse | An open doorway and a warm light inside | | | |
| Finds the bed | On walking up to it: a yellow outline, and "F Sleep" above it (B on a gamepad) | | | |
| Reacts to the late warning at 22:00 | "It's getting late. Going to bed after midnight leaves you exhausted tomorrow." | | | |
| Sleeps, on purpose | No question first: one press ends the day | | | |

**The day ended:** in bed at ____:____ / stayed up all night / stopped at 30 minutes / the tester stopped / crash

**An earlier sleep before noon:** no / yes, at ____:____

### Other things they tried

Tick what they used, and write the time: well ____  spring ____  seed dispenser ____  shipping bin ____  bag ____  settings ____

**Read the tips** on the lower-right card (they show when nothing is in front of the farmer): yes / no / ? Which ones did they act on? ____________________

### Where they got stuck

Note every time they are stuck (defined above), and their exact words if they speak.

| Time | Where they were | What they were trying to do | What they tried | How it ended (alone / gave up / still stuck) |
|---|---|---|---|---|
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |

**Questions they asked you, word for word:**

&nbsp;

## 4. Right after they stop

Ask in this order, before you explain anything. Write their words. Don't correct them, and don't name a thing they haven't named themselves (question 7 is the one exception). If they fall silent, wait.

1. "Tell me what you did, from the start."
2. "What did you think you were supposed to be doing?"
3. "Was there a moment when you didn't know what to do? What did you try?"
4. "What did you notice around you?"
5. "Was there anything you saw but didn't understand?"
6. "If you played on, what would you do the next day?"
7. Only if they haven't mentioned it: "What did you make of the ground in the field?" Mark the answer **prompted**, because the question points at it.

Their answers explain the sheet; they don't change it. If the sheet says they never watered and they say they did, the sheet stands. Now you can answer their questions.

## 5. When they have left

- [ ] **Save the log first.** Copy the whole `Vestige\Saved` folder from the build's folder before starting the game again. The log is `Logs\Vestige.log` in it. After a crash and a restart, the first run is in an older file beside it.
   - It gives the time of each message and each line Hob said (by an internal name, not the text), each purchase and the first planting.
   - It does not record successful tilling, watering or later planting, or anything they only looked at.
   - Its times are UTC, an hour behind Swedish winter time.
- [ ] **Fill in the gaps** in the sheet while you remember.
- [ ] **Sort what you saw** with the table below.
- [ ] **Hand over** the sheet, the log and your sorting to the thread that writes the tutorial. Bugs become roadmap items.
- [ ] **Keep it out of Git.** The repository is public. Put filled-in sheets, recordings and logs in `Saved/DayOneTest/` in the project folder, which Git ignores.

| What the sheet shows | What it means for the tutorial |
|---|---|
| **Y** | Leave it out for now, and check it again in the slice play-test. |
| **L**, and a clue on the screen was missed | Make the clue clearer first. Add a line from Hob only if that can't be enough. |
| **L**, and there was no clue | The tutorial or a key hint should give one, at the moment they got stuck. |
| **N** on moving, the hoe, changing the item in hand, the seeds, planting, watering, the farmhouse or the bed | The tutorial teaches it. Start with the first **N**: the rows after it may be **–** only because of it. |
| **N** on dry or contaminated soil | Make the clue in the soil or on the card clearer, and have the tutorial point at it once. |
| **N** on noticing or talking to Hob | Fix this first. A tutorial spoken by Hob can't reach a player who never meets Hob. |
| **N** on anything else (refilling the can, the 22:00 warning, going back to Hob) | Leave it for later days. |
| **–** or **?** | Don't build anything on it. Watch for it in the slice play-test. |

**The three things that cost this tester the most time:**

1.
2.
3.
