# Roadmap suggestions

Ideas for the roadmap that aren't approved yet. They don't change [Roadmap.md](Roadmap.md), the scope or the design; each is weighed when the milestone it belongs to is planned.

An item keeps its number and heading when it is taken up, since other documents link to it. The summary says where each one stands. Last reviewed on 2026-12-24.

## Summary

| Item | Suggestion | Where it stands |
|---|---|---|
| 1 | Onboarding before automation | Taken up |
| 2 | An earlier outside play-test | Taken up |
| 3 | Town objectives and a journal | In the milestone 3 plan |
| 4 | One town loop before energy | Is the milestone 3 plan |
| 5 | A calendar shared by residents and events | In the milestone 3 plan |
| 6 | World map and travel | Partly in the roadmap; fast travel open |
| 7 | One gathering loop | Planned right after milestone 3 |
| 8 | Storage and one processing step | Planned right after milestone 3 |
| 9 | A collection and its display | Open: after gathering exists |
| 10 | One complete festival first | In the milestone 3 plan |
| 11 | One cooking or meal loop | Open: when survival needs are built |
| 12 | Animals later | Open: after the first release |
| 13 | Don't assume fast travel | Open: after the walk to the town is play-tested |
| 14 | Achievements | Open: after save compatibility is on |
| 15 | What to defer or cut | A standing list |
| 16 | The game's hook in the slice | Decided |
| 17 | The feel of the core actions | Done |
| 18 | In or out on common features | Has a recommended answer for each; due before milestone 3 is planned |
| 19 | Handheld and languages | Decided |
| 20 | A free demo of the slice | Open: decide after the slice play-test |
| 21 | One small mod that proves modding works | Open: early in milestone 3 |
| 22 | Keep the day when the player quits | Open: before a demo or a release |
| 23 | Throw away or store what the bag can't hold | Open: with the second season's crops at the latest |
| 24 | A radio in the farmhouse | Open: with the town or the forecast |
| 25 | Helpers that offer to plan the day | Open: after the slice play-test |
| 26 | A few real choices in each skill | Open: designed with the tech tree |
| 27 | Characters who remember what the player did | Small first version in the milestone 3 plan |
| 28 | Friendships that don't run dry | Open: before the second resident |
| 29 | Saving seeds and raising new varieties | Open: after the second season's crops |

---

## 1. Reorder vertical-slice onboarding ahead of automation

**Taken up on 2026-11-26.** The hotbar, the bag, Hob's dialogue and trust, and the HUD came before or with the sprinkler. The tutorial is what is left ([roadmap 4.4](Roadmap.md#44-the-caretaker-robot)).

---

## 2. Run the first external slice playtest earlier

**Taken up on 2026-11-26** as the day-one test before the slice play-test ([roadmap 4.7](Roadmap.md#47-starting-and-testing-the-slice), [DayOneTest.md](DayOneTest.md)).

---

## 3. Add a town objective and journal system

**In the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24.** The detail below is for its design.

**Priority:** High; design before Milestone 3 town restoration begins.

**Roadmap relation:** [The robot town](Roadmap.md#the-robot-town),
[Town restoration](Roadmap.md#the-robot-town), and
[Progression](Roadmap.md#progression).

### Why it is needed

The first release should make town restoration a clear long loop. The current design names facilities
to repair and specific items to donate, but it does not specify how the player sees which objective
is active, what is required, or what has already been delivered.

Without a shared objective model, town restoration could become a collection of one-off
interactions, screens or dialogue clauses. That would be difficult to save, translate, test and
extend.

### Recommended minimum system

A small objective model should support:

- A stable objective ID
- A title and short description
- A source character or facility
- Required items or actions
- Current and target quantities
- Prerequisite objectives
- Completion state
- A reward or unlocked feature
- A visible active objective
- A completed-objective record

No special objective type should be added for every character or facility. The common model should
cover donations, requests and restoration work. Character dialogue and the world can present it,
but they should not own the objective rules.

### Player-facing behavior

The player should be able to answer three questions without guessing:

1. What should I do next?
2. What do I need to collect or deliver?
3. What will change when I finish?

The screen should not become a contract to complete every objective at once. At least the first
version should be deliberately narrow, with one highlighted objective and a short list of
facility progress.

### Relationship to the economy

Donation items must be tracked separately from normal sales. A delivered item should remain
delivered and should not be counted twice. The same item being needed for restoration and being
valuable for currency is a meaningful choice; the objective UI should show that choice only while
it is relevant.

### Acceptance criteria

- A required item updates immediately after pickup or delivery.
- Loading a save restores objective and delivered-item counts.
- Unknown or removed content does not corrupt old saves.
- The UI remains usable with a full inventory and with more than one pending objective.
- One data change can add a town objective without changing objective code.

---

## 4. Reorder Milestone 3 around a complete town loop

**This is the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24.** The detail below is for its design.

**Priority:** High; recommended before the first post-slice milestone is expanded.

**Roadmap relation:** [Milestone 3](Roadmap.md#5-milestone-3-and-later),
[Seasons and weather](Roadmap.md#seasons-and-weather),
[Energy and the land](Roadmap.md#energy-and-the-land),
and [The robot town](Roadmap.md#the-robot-town).

### Missing proof

The vertical slice proves farming, limited water and one relationship. It does not prove that the
player wants to spend a year restoring a town. Milestone 3 should therefore prove the town and
relationship loop before it proves complex energy and land-health simulations.

### Recommended Milestone 3 sequence

1. Separate farm and town maps, with loading and one travel method.
2. One memorable resident with a schedule and backstory.
3. Gifts, one request and one personal event.
4. A town objective for a complete facility repair.
5. Shops and the first proper store.
6. One season with a festival and changing stock.
7. Calendar and resident availability.
8. Energy and land-health simulations after the town loop has been measured.

This is a proof milestone, not the first full implementation of every future resident. The goal is
to validate the loop with one resident and one facility before creating a large cast.

### Why energy and land health should wait

Energy and land health are valuable late systems, but they can add substantial save state, world
state and tuning work. Starting with them would allow the project to spend work on a system before
the player has been shown a reason to care about town restoration.

A balanced post-slice result should answer:

- Is travel pleasant or tiring?
- Is one resident interaction worth seeking out?
- Does the town visibly improve after a donation or repair?
- Is the player choosing what to do between farming and town work?
- Does one festival change the player's plans?

Those answers should drive the quantity and cost of later systems.

### Acceptance criteria

- The player can travel between the farm and town and understand where they are.
- A player can repair one town facility using a clear objective.
- The repair changes the town and unlocks a visible benefit.
- The player can meet a resident and notice one schedule, gift or event response.
- The one complete loop can be tested independently of the wasteland.

---

## 5. Add a resident calendar and availability system

**In the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24,** for one resident and one festival. The detail below is for its design.

**Priority:** High for Milestone 3.

**Roadmap relation:** [Townsfolk](Roadmap.md#the-robot-town),
[Seasons and weather](Roadmap.md#seasons-and-weather),
and [Relationships](GameDesign.md#relationships).

### Missing structure

The design already calls for resident schedules, likes and dislikes, and personal events. The roadmap
does not describe shared calendar data or player-facing availability.

### Recommended model

Create data for:

- A character's scheduled location by time and day
- Weekly, seasonal and one-off schedule overrides
- Gift likes and dislikes
- Birthdays or maintenance days
- Festivals and other town events
- Personal-event prerequisites
- Relationship-state restrictions

Data for a special day should share the calendar model rather than being embedded in one
character, map or dialogue object.

### Player-facing behavior

The interface needs to answer:

- Is this character available now?
- What time or day will they usually appear?
- Is today's event or festival changing the normal schedule?
- Is a gift particularly welcome?
- Can the player see why an event is not available?

A full town map with resident locations may be enough for a first implementation. A formal
calendar UI can follow once enough residents and events make memory and guessing expensive.

### Avoid overbuilding

Do not add:

- One schedule type for each character
- Hidden weather-dependent schedules before weather exists
- A separate relationship rank system for every character
- Romantic schedule effects before romance is implemented

Those are easier to add once a shared schedule model is proven.

### Acceptance criteria

- A character follows the same schedule after a save/load.
- A schedule can change for a season or event.
- A player can find a character or determine that they should come back later.
- Gift and event behavior is driven by data.
- A missing content asset produces a clear unknown-content result rather than a schedule crash.

---

## 6. Add a world map, landmarks and first-release travel

**Partly in the roadmap since 2026-12-05:** the map screen ([Combat and the wasteland](Roadmap.md#combat-and-the-wasteland)). Travel between the farm and the town is in the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop). Fast travel stays undecided.

**Priority:** Medium; during the first town/wasteland map work.

**Roadmap relation:** [Separate maps](Roadmap.md#the-robot-town),
[World and exploration](GameDesign.md#10-world-and-exploration),
and [Later still](Roadmap.md#later-still).

### Missing feature

The roadmap describes separate maps but does not define player-facing navigation, landmarks or a
way to plan travel. This becomes important once the game has several destinations and different
daily schedules.

### Recommended minimum

Implement a map that shows:

- The current map
- The player's current position
- Town, farm and unlocked destination entrances
- Landmarks and fixed facilities
- The route or loading target for a destination
- Whether a destination is currently available

The first map can be one static map for the current zone plus a simple world overview. It does not
need to reveal unexplored wasteland areas automatically.

### Fast travel decision

Fast travel should not be added by assumption. It should be decided after playtests show whether
walking:

- Teaches the player useful geography
- Feels pleasantly short
- Costs enough time to become a meaningful choice
- Is tedious with a regular daily schedule

If fast travel exists, it should be a named, limited or unlocked mechanic, not a global teleport
control with no relationship to stamina or game time.

### Acceptance criteria

- A player can identify the next destination from the map.
- Loading destinations and map markers use the same data.
- The current marker remains accurate after loading a save.
- Unknown or locked zones are distinguishable from discovered zones.
- Map navigation works on keyboard and gamepad.

---

## 7. Add one first-release gathering loop

**Planned right after the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24.** The detail below is for its design.

**Priority:** Medium; after the first wasteland or town design is stable.

**Roadmap relation:** [Scavenging](Roadmap.md#combat-and-the-wasteland),
[Building and crafting](Roadmap.md#building-and-crafting),
and [World and exploration](GameDesign.md#10-world-and-exploration).

### Missing feature

The first release has several systems that need materials but no complete early gathering loop.
The roadmap includes scavenging and wasteland zones, but scavenging is not described as a coherent
activity with sources, quantities and repeated value.

### Recommendation

Start with a small foraging or scavenging loop. For example, the farm and closest wasteland could
produce one set of renewable resources and a smaller set of rare materials.

Use one gathering loop for several purposes:

- Crafting stations
- Town donations
- Tech-tree unlocks
- Resident requests
- House or farm decoration
- Occasional selling

Do not start with fishing and mining in the same milestone unless they are already central to the
world and have distinct player decisions.

### What it needs

- Named resources as data assets
- Clear source types
- Repeatable and rare sources
- A daily or event-controlled respawn rule
- Inventory capacity
- A relationship to stamina or tool use
- One set of crafting uses
- A map or weather rule only if the content needs it

### Why it is useful

A gathering loop gives the player a reason to leave the farm and visit other maps even before combat
or advanced survival is built. It also makes town restoration and crafting depend on exploration
instead of currency alone.

### Acceptance criteria

- The player can collect and identify at least three useful material types.
- Each material has at least one concrete use.
- The gathering source refreshes according to a documented rule.
- Resources work with saves and the existing inventory model.
- Unknown content from old saves or mods is skipped safely.

---

## 8. Add shared storage and a small processing loop

**Planned right after the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24.** The detail below is for its design.

**Priority:** Medium; before the first crafting or machine expansion.

**Roadmap relation:** [Building and crafting](Roadmap.md#building-and-crafting),
[Economy](GameDesign.md#economy),
and [Inventory](Systems.md).

### Missing feature

The roadmap has storage and crafting as separate ideas, but it does not define whether crops, tools
and materials share inventory, remain in machines or need specific player-owned storage.

### Recommended first implementation

Implement:

- A few shared storage containers
- One stationary processing station
- One recipe or conversion that uses a crop and one gathered material
- A result that has more long-term value than the raw input
- A clear placed-object and prompt model

Examples of the kind of loop to prove, not committed designs, include:

- Preserving a harvested crop
- Turning contaminated material into a handled resource
- Refilling or repairing a machine
- Producing a fuel or soil item

The exact recipe should depend on the world and survival design. The technical target is a data-
driven station and recipe, not a one-off hard-coded workstation.

### Design guardrails

Processing must do more than double the currency of an item. It should create one of:

- A town donation
- A crafting ingredient
- A survival benefit
- A machine or automation resource
- A relationship or story reward

Without a differentiated use, processing becomes a second inventory menu for selling.

### Acceptance criteria

- Items can enter and leave storage without loss.
- A recipe can be removed or replaced by data.
- The station reports missing ingredients clearly.
- Processing time and completion are saved or deliberately reconstructed.
- The player can identify what a station is doing.

---

## 9. Add a first collection or museum-style reward

**Priority:** Medium, later than town and gathering.

**Roadmap relation:** [Town restoration](Roadmap.md#the-robot-town),
[Story](Roadmap.md#story),
and [World and exploration](GameDesign.md#10-world-and-exploration).

### Why it may fit

Cozy life-sims commonly give exploration, fishing and collection systems a permanent reward beyond
selling. It can provide a reason to remember rare finds, protect the world from repeated combat,
and make the town feel culturally valuable.

The Project Vestige identity could support this with a pre-war archive, a robot clinic exhibit or
a town record instead of a generic museum.

### Recommended minimum

Start with one collection category that has:

- 6 to 12 entries
- Two or three levels of completion
- A clear player-facing record
- A facility or character that rewards completion
- A reward that does not replace progression tracks

Possible collections should be chosen only after content exists. Records, found text, rare crops,
pre-war tools and location discoveries are candidates. A fish codex or animal list may come later.

### Guardrails

Collection completion must not be required to buy core tools, repair essential systems or advance
the main town. It can unlock lore, decoration, a shop item or a local feature, but it should remain
optional.

### Acceptance criteria

- Discovering an item registers it once.
- The collection survives saves and does not duplicate entries.
- Unknown content is listed or ignored safely.
- One completion reward is visible and useful.
- The collection does not conflict with relationship rewards or core progression.

---

## 10. Implement one complete festival before expanding seasons

**In the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) since 2026-12-24.** The recap this item mentions is part of the slice now ([roadmap 4.7](Roadmap.md#47-starting-and-testing-the-slice)).

**Priority:** Medium; first Milestone 3 season.

**Roadmap relation:** [Seasons and weather](Roadmap.md#seasons-and-weather),
[Townsfolk](Roadmap.md#the-robot-town),
and [Seasonal loop](GameDesign.md#seasonal-loop-28-days).

### Missing milestone

The current roadmap includes one festival per season, but a first implementation could become a
collection of season-specific events rather than a reusable calendar, dialogue and schedule system.

### Recommendation

Build one complete festival with:

- A schedule and location
- Festival-specific dialogue
- An activity or minigame
- Resident attendance
- Rewards and relationship effects
- A clear change to normal shop and resident schedules
- One or two automated outcomes

Only after that festival works should the project add one festival to every season.

### The vertical-slice relationship

A full season must already have an end-state. The first season could use a simple recap or final
town message before a major festival system exists. The roadmap's end-of-season recap remains useful,
but it should not block the slice unless the external playtest shows the season-ending moment is
flat.

### Acceptance criteria

- The festival activates on the correct in-game date.
- Loading in or staying up late does not replay or skip it incorrectly.
- Normal schedules are overridden for the event.
- Event dialogue and actions use data.
- The complete event can be tested independently of the season crop loop.

---

## 11. Add one meaningful cooking or meal loop

**Priority:** Medium; only after eating and hunger have a real design.

**Roadmap relation:** [Survival needs](Roadmap.md#survival-needs),
[Farming](GameDesign.md#6-farming),
and [Needs](GameDesign.md#7-survival-needs).

### Missing feature

Eating crops is noted as part of survival needs, but the roadmap does not describe cooking or
conversion. A completed survival system could make crops more valuable than selling while giving
the player a reason to keep producing and preserve food.

### Recommendation

After crops and needs are implemented, add one cooking mechanic rather than a large recipe list:

- A cooking station
- 6 to 12 recipes
- Crops and gathered materials as ingredients
- One or more needs or stamina effects
- A way to inspect safety or contamination
- One recipe-discovery source

Cooking should support the design. It should not become the second economy or a hidden requirement
for progress.

### Safety requirement

Food that can expose the player must clearly identify that risk before consumption. Crops used to
clean soil must never be presented as edible, composted or burned. A contamination or food-safety
state belongs in item and crop data rather than in player UI alone.

### Acceptance criteria

- A recipe is data-driven and reports missing ingredients.
- Unsafe food is identified before use.
- Eating or cooking has the intended needs or stamina effect.
- The setting to turn survival needs off does not break farming or inventory.
- The meal economy can be balanced with both ordinary and poor seasons.

---

## 12. Keep animals as a later, separate milestone

**Priority:** Lower; after farming and town systems are stable.

**Roadmap relation:** [Later still](Roadmap.md#later-still),
[Building and crafting](Roadmap.md#building-and-crafting),
and [Scope and milestones](GameDesign.md#13-scope-and-milestones).

### What animals would require

Animals are a common life-sim feature, but they touch more than one system:

- Housing
- Daily care
- Feeding
- Product collection
- Breeding or rescue
- Schedules
- Animal-to-item and animal-to-save data
- Building placement
- Human and robot interaction
- Mutated variants
- Performance and world state

They should not be included as a "small feature" during the vertical slice or as a single item under
farming.

### Recommended rollout

When they become current work:

1. One animal species
2. One housing type
3. Daily care and one product
4. One sickness or environmental condition
5. Save and inventory support
6. Mutated livestock only after the normal animal loop is understood

Additional species and breeding should remain separate design questions.

### Why defer

Animal work has a high probability of expanding scope and touching save data before the core
experience is complete. It should remain a retained idea rather than a Milestone 3 feature unless
the game design is changed.

---

## 13. Do not assume fast travel is required

**Priority:** Lower; decide after maps have been playtested.

**Roadmap relation:** [Separate maps](Roadmap.md#the-robot-town),
[World and exploration](GameDesign.md#10-world-and-exploration),
and [Fast travel and saving?](GameDesign.md#15-open-questions).

### Recommendation

Fast travel is a user-experience decision, not an obvious requirement. Walking can teach landmarks
and time cost, but it can also turn the daily schedule into repeated travel.

The choice should be made after:

- Map sizes are known
- Stamina and clock costs are visible
- The town schedule is implemented
- One outside player has reported on map navigation

If fast travel is added, it should be explained by the world and should not silently remove a
planned part of the day.

---

## 14. Add achievements only after stable progression identifiers

**Priority:** Lower; no vertical-slice dependency.

**Roadmap relation:** [Progression](Roadmap.md#progression),
[Economy](GameDesign.md#economy),
and [Town restoration](GameDesign.md#9-progression).

### Missing feature

Many life-sims have achievement or collection tracking, but the project may not need an achievement
screen in the first release. Adding it early risks making every internal event an externally
visible requirement.

### Recommended scope

Wait until:

- Save identifiers are stable
- Town restoration states are complete
- Crops and items use namespaced IDs
- Relationship and automation milestones have clear state
- The main menu and settings system exist

The first achievement set can be limited to a few milestones. It should not duplicate every system
or create a second economy of rewards.

---

## 15. Defer or cut the following

These are not immediate recommendations and should not be moved onto the vertical-slice critical
path:

### Defer after Milestone 3

- Animals
- Additional camera angles
- Fishing and a full bug-catching ecosystem
- Full mod loading and a mod kit
- Co-op multiplayer
- AI voice acting
- Broad achievement infrastructure
- Multiple wasteland zones
- Full house and farm decoration
- Full combat skill progression

### Keep out of the critical path until the relevant proof

- One festival per season
- A complete collection
- A large recipe list
- A full tech tree
- Tool tiers
- Skill leveling
- Advanced survival needs
- Fast travel
- Advanced map travel

### Why they can wait

Each of these can be added after the game has a known loop and a stable data model. Bringing them
forward would test content variety before the project knows whether the core farming, town and
relationship loops are satisfying.

---

## 16. Show the game's hook in the vertical slice

**Decided on 2026-11-26.** The mutated ripe meshes are made. The finished corner became the farmhouse, the fence and the sky ([roadmap 4.6](Roadmap.md#46-interface-and-input)). The game's own player character comes after the slice ([The farmer](Roadmap.md#the-farmer)), and so does the cryo-pod opening ([Story](Roadmap.md#story)).

---

## 17. Make the core farming actions feel good

**Taken up on 2026-11-26** as the feel pass, done on 2026-12-11 with sounds, a payout moment and the ripe-crop glow ([archive](RoadmapArchive.md#46-interface-and-input)). Camera shake and rumble wait for a play-test to ask for them ([roadmap, section 6](Roadmap.md#look-and-interface-polish)).

---

## 18. Decide in or out on common genre features

**Due before milestone 3 is planned** ([milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop)). The character creator has a proposal and a roadmap item since ([CharacterCreationDesign.md](Design/CharacterCreationDesign.md)).

**Priority:** Medium; decide before Milestone 3 is planned, and build only what is chosen, when its
milestone comes.

**Roadmap relation:** [Building and crafting](Roadmap.md#building-and-crafting),
[Later still](Roadmap.md#later-still),
[Farming](GameDesign.md#6-farming)
and [Open questions](GameDesign.md#15-open-questions).

### Missing decisions

Players of the genre expect several features that the design doesn't mention, or mentions only in
passing. Each needs an explicit in, later or out, so that a gap is a choice rather than an
oversight. [Item 15](#15-defer-or-cut-the-following) defers building some of them; this item asks
only for the decisions.

The last column is a recommendation for the first release, made on 2026-12-24 after a look at what players of farming, life-sim and story-led role-playing games praise and miss. The planning of milestone 3 starts from it. "In" means small and only as described. If the first release becomes the farm and the town only ([GameDesign.md, section 15](GameDesign.md#15-open-questions)), the companion moves to the wasteland update. If time runs short, cut the pet first, then the clothes, then the extra room.

| Feature | Where it stands | Recommended |
|---|---|---|
| Character creator | Proposed for after the slice ([The farmer](Roadmap.md#the-farmer), [CharacterCreationDesign.md](Design/CharacterCreationDesign.md)) | **In**, as planned |
| Clothes to change into | Left out of the character creator's first version | **In**, a few outfits found or bought, looks only. Clothes with bonuses make players wear what they don't like |
| A pet | Open in [GameDesign.md, section 15](GameDesign.md#15-open-questions) | **In**, as recommended there: a small robot critter that stays on the farm and gives nothing but its company |
| Farmhouse interior and upgrades | One small room is built; the [HomeFarm plan](Levels/HomeFarm/README.md) keeps land for more | **In**: furniture to place and one extra room. A home that becomes the player's own is a long-term goal few other systems give |
| A mailbox | Not planned | **In**, with milestone 3: the way requests, invitations and letters reach the farm, filled by the mail carrier once they are in town. It makes a request board unnecessary |
| A time-pace setting | Not planned | **In**, soon after the slice play-test: a longer day as a setting. It fits *Your pace* and changes a clock rule, so it needs tests |
| A companion in the field | In [GameDesign.md, section 8](GameDesign.md#robots); in the roadmap since 2026-12-24 ([Combat and the wasteland](Roadmap.md#combat-and-the-wasteland)) | **In**, together with the wasteland, one companion at a time |
| Playing on after the story | Not written down | **In**: the farm goes on, and the town keeps its seasons and festivals. Settle it with the story's size, so no ending closes the game |
| Fertilizer | In [GameDesign.md, section 6](GameDesign.md#tiles), with no roadmap item | **In**, with land health, as a way to care for the soil |
| Crop quality grades | Nowhere | **Later.** Grades split every crop into several stacks in the bag, and new varieties ([item 29](#29-save-seeds-and-raise-new-crop-varieties)) add more depth for less clutter |
| Fishing | Open in [GameDesign.md, section 15](GameDesign.md#15-open-questions) | **Later**, as recommended there: a whole loop of its own, in a world with poisoned water |
| A vehicle | Nowhere | **Later**, a restored pre-war one, if walking turns out to be tedious. It would answer the fast travel question ([item 13](#13-do-not-assume-fast-travel-is-required)) |
| Photo mode | Not planned | **Later.** Unreal has no built-in one; it needs a free camera, a hidden HUD and a paused world |
| Children | Nowhere | **Out.** They would need their own growth, care and story, in a world where a human child would be the biggest event there is |

### Recommendation

Confirm or change the table's last column when milestone 3 is planned. Then record each decision in
GameDesign.md with its reason, and give each feature that is in a roadmap item in its milestone. The
pet and fishing questions are prepared in
[GameDesign.md, section 15](GameDesign.md#15-open-questions) with options and a recommendation.

### Acceptance criteria

- Each feature in the table has an in, later or out in GameDesign.md, with a reason.
- Each feature that is in has a roadmap item in the milestone that will build it.

---

## 19. Make hard-to-undo choices early

**Decided on 2026-11-26** ([GameDesign.md, section 14](GameDesign.md#14-decision-log)): the game is made ready for handheld PCs and measured on one later, and it is in English only, built so it can be translated.

---

## 20. Give away the finished slice as a free demo

**When:** decide after the slice play-test and its fixes. Needs Unreal Engine 5.9, the license that goes with a build, [item 22](#22-keep-the-day-when-the-player-quits), and save compatibility or a clear note that a demo's save won't carry over ([Before a public release](Roadmap.md#6-before-a-public-release)).

**Why:** two or three testers show where a player gets stuck. They can't show whether strangers want the game. A season is complete in itself, and the devlog already gives it a place to be found. It also makes the project ship once at a small size, with packaging, licenses, notices and crash reports, long before that is all needed for the first release.

**Against it:** every public build has to be supported, and a first impression is made once. So only if testers finish the season wanting another. Anything that needs a store account or money is @DunderGG's yes.

**Good enough when:** a stranger can download it, play the season and send a comment without help from us.

---

## 21. Prove modding with one small mod

**When:** early in milestone 3, before the content types multiply.

**Why:** the design promises that a mod adds content the way the base game does ([Architecture.md, section 12](Architecture.md#12-designing-for-mods)), and every system pays for that with IDs, soft references and extension points. Nobody has tried it from the outside. One crop with its seed, made as a content-only plugin with a namespace of its own, would show what is missing while it is cheap to change.

**What to do:** the crop, its seed and its shop offer, without touching a base file or C++. Load it, buy it, grow it, sell it, save, remove the mod and load the save again. Keep it as a test. A mod kit, a load order and loading mods from a folder stay in [Later still](Roadmap.md#later-still).

**Good enough when:** the test passes, and each place where the base game had to change is a roadmap item.

---

## 22. Keep the day when the player quits

**When:** before a demo or a release. The slice's pause menu only warns that today isn't saved yet ([roadmap 4.7](Roadmap.md#47-starting-and-testing-the-slice)).

**Why:** a day lasts up to 16 minutes and the game saves only on sleeping. On a handheld PC, which is a target, people stop at any moment. Losing a day to a closed lid isn't *Your pace*.

**Options:** (a) one suspend save written on quitting, opened once by Continue and then deleted; (b) saving at any time, which needs every system to restore the middle of a day; (c) leave it and warn. *Recommended:* (a) for quitting, after the save design ([Systems/01-Saving.md](Systems/01-Saving.md)) lists what the middle of a day adds: the clock, stamina, the player's place, the bin's contents and what has been said today.

**Good enough when:** quitting at 14:00 and continuing gives back the same field, bag, stamina and time.

---

## 23. Throw away or store what the bag can't hold

**When:** with the second season's crops at the latest, since each season adds seeds and crops. Storage ([item 8](#8-add-shared-storage-and-a-small-processing-loop)) may answer it.

**Why:** the bag can move items but not get rid of them. Leftover seeds of a past season can't be planted, so they hold a slot until spring comes round again.

**Options:** (a) a storage chest; (b) the shipping bin takes seeds back for a small price; (c) a discard action with a confirmation. *Recommended:* (a), with (b) if chests come late. Throwing seeds away fits badly with a world where they are scarce.

**Good enough when:** a player with a full bag can always make room without losing something they wanted.

---

## 24. A radio in the farmhouse

**When:** with the town, or with weather's forecast ([Seasons and weather](Roadmap.md#seasons-and-weather)).

**Why:** the forecast, the town's notices and the next festival need one place the player checks each morning. A radio suits the world better than a menu, uses the voices and the brands that already exist, and can carry a good part of the humour of robots stuck in their routines at little cost: it is text, sound and one prop.

**Keep it small:** one short item a day, picked by what matters today, with subtitles, and never the only source of something the player needs. The writer writes it, and its larger story use belongs in `Docs/Spoilers/`.

**Good enough when:** players switch it on without being told to, and it says something useful at least every other day.

---

## 25. Let helpers offer to plan the day

**When:** design it after the slice play-test, before robot farmhands and the tech tree are designed.

**Why:** automation is a goal in itself (*Old hands, new machines*), and it usually takes work off the player's hands. Hob already asks once whether they may water a few tiles in the mornings, and a no costs nothing ([GameDesign.md, section 8](GameDesign.md#relationships)). The same could grow from doing chores to suggesting choices: which crop to plant, what to sell, what to do today. That turns automation into something the player talks with, not only builds, and it needs no new technology, only the offers.

**What it needs:** each offer is a plain yes or no, easy to take back, and says what the helper will do. The helper's choices are good, not perfect, and are its own: it may favour what it was built for. The game never tells the player whether accepting is right or wrong, and *Your pace* holds either way.

**Risk:** a player who accepts everything has nothing left to do. The play-test question is whether they still feel the farm is theirs.

**Good enough when:** some testers say yes and others say no, and both can explain why.

---

## 26. Give each skill a few real choices

**When:** design it together with the tech tree ([Progression](Roadmap.md#progression)), after the town loop. The choice between the options is open in [GameDesign.md, section 15](GameDesign.md#15-open-questions).

**Why:** the design has four skills that level up by doing, each level giving a small bonus ([GameDesign.md, section 9](GameDesign.md#9-progression)). A few percent more is something a player rarely feels, and reviews of games like this one often call trees full of such steps filler. The upgrades they praise change how the game is played. A second big tree isn't the answer either: the tech tree already is one, and two trees would compete for the same rewards.

**The split:** the tech tree is about what the farm can do. Skills are about how this farmer works.

**Keep it small:** four skills, and at two points in each the player picks one of two ways of working. That is eight choices in a whole game, each one easy to put into words. Scavenging and combat come with the wasteland, so a release with only the farm and the town has four. Examples to show the kind of choice, not decided content:

| Skill | One way | The other way |
|---|---|---|
| Farming | See before planting how a crop will do in this soil | Now and then get a seed back from a harvest |
| Engineering | Mend a broken machine on the spot with scrap | Fit one extra part to a machine |
| Scavenging | Break finds down where they lie, so the bag lasts longer | Hostile robots notice the player later |
| Combat | Hold ground: a hit doesn't interrupt the player | Hostile robots back off sooner once they are losing |

**Rules:**

- No choice opens or closes a story, a repair or a friendship, as decided on 2026-10-28.
- A choice can be changed at home, overnight and for free (*Your pace*). Nobody should need a guide before picking.
- No skill for talking or charm. Trust already grows from what the player does, and a number would turn friends into a lock to pick.
- Work done by machines and helpers has to count for something, or the farming skill stops growing just when automation succeeds.
- Each choice is data, so a mod can add one.
- Whether the player's maximum stamina grows, and from what, is decided together with the skills. Players of the genre expect it, and nothing in the design says it yet.

**Settle first:** section 9 says skills are never a gate, and a few lines later that tech tree nodes need engineering levels. Both can't hold. *Recommended:* drop the levels from the nodes' price and keep materials and coins.

**Good enough when:** two testers pick differently, and both can say why without mentioning a number.

---

## 27. Let characters remember what the player did

**When:** from the first town resident on ([milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop)), while the first town dialogue is written.

**Why:** in a story-led game, growth is mostly how others come to see you. Most robots start out wary of the player, so a change in how they speak is a reward no bonus can match. It is also the cheapest growth feature here: the dialogue already has conditions, outcomes, and saved flags and milestones ([Systems/11-Dialogue.md](Systems/11-Dialogue.md)), so what is missing is mostly the deeds worth marking and the lines that use them.

**What to do:** mark a small number of named deeds with those flags and milestones, one or two dozen in the first release: a promise kept, a repair paid for in a poor season, advice taken or turned down. A character mentions a deed once or twice, and now and then it opens a reply that another player wouldn't have had.

**Rules:**

- No good or evil meter and no number on screen.
- A choice that will be remembered makes clear what the player is agreeing to. A refusal gets a different conversation, not a punishment.
- Characters know only what they saw or could have heard.
- The deeds are saved, so their names need the same care as content IDs.

**Risk:** each branch costs writing and testing. Prefer one changed line to a separate scene, and settle the story's size first ([LoreAudit.md](Spoilers/LoreAudit.md) L-57).

**Good enough when:** a tester can say what a resident thinks of them, and what they did to earn it.

---

## 28. Friendships that don't run dry

**When:** plan it before the second resident is written, and before any romance.

**Why:** two common complaints about life sims are that people repeat themselves and that a relationship stops at the wedding. The design covers how trust, dating and marriage begin ([GameDesign.md, section 8](GameDesign.md#relationships)) and says little about what comes after.

**What to do:**

- Give each resident a line budget before writing: enough everyday lines that none repeats within a week, with some for each season and each repaired facility.
- Let residents talk about each other, and be seen together now and then. A town where everyone knows only the player feels like a row of shops.
- After a commitment, keep going: a small shared moment each season, an opinion on the farm, a disagreement that can be talked through.
- When there isn't time for all of it, cut a character instead of thinning out every one. Three romances that continue are worth more than six that stop.

**Good enough when:** after a full season a tester still stops to talk to a resident they already know well.

---

## 29. Save seeds and raise new crop varieties

**When:** after the second season's crops, before the crop list grows towards the first release's sixteen.

**Why:** several farming games let the player cross plants, and here it does more than add content. It gives contaminated soil a second use besides the chance mutation, it turns the open question of what mutated crops are good for ([GameDesign.md, section 15](GameDesign.md#15-open-questions)) into something the player finds out by trying, and it serves *Bring the land back* directly.

**Keep it small:** the player can choose to let a ripe plant go to seed instead of harvesting it, never by forgetting it, so saved seed costs a harvest and the shop still matters. Two different crops side by side in contaminated soil can give a cross. Four to six crosses, each made by hand as an ordinary crop, so saves, prices and mods work as they do now. No random stats on seeds. The crosses count towards the first release's crop limit ([GameDesign.md, section 13](GameDesign.md#first-release)), or come after it.

**Rules:** never pure luck. The plants show that something is happening, and a cross is certain after a few tries. A cross that isn't safe to eat says so, like every crop. Found crosses are natural entries for the first collection ([item 9](#9-add-a-first-collection-or-museum-style-reward)).

**Good enough when:** testers plan a corner of the field for trying things out, and tell each other what they found.

---

## Suggested sequence

The order after the slice is in the [milestone 3 plan](Roadmap.md#milestone-3-plan-one-town-loop) and in [GameDesign.md, section 13](GameDesign.md#later). The idea behind it: prove each loop once, small, before adding systems that multiply content or saved state.
