<!-- SPDX-License-Identifier: CC-BY-NC-SA-4.0 -->
# Test strategy

Approved by @DunderGG on 2026-12-11.

[CodingGuidelines.md, section 13](CodingGuidelines.md#13-testing) says how to write a CQTest test. This file says **which tests to write, at which level, and when to delete one**. It exists because the suite grew to about 1,400 tests for about 29,000 lines of game code (35,000 lines of tests), and most of that growth came from three habits: one test method per small case, the same rule tested again at every level above it, and tests that pin tuning numbers and asset settings.

## 1. What a test is for

A test earns its place when it fails for a reason someone cares about: a game rule broke, a save no longer loads, content that players or modders add is wrong, or a past bug came back. A test that only fails when someone deliberately changes a number, a mesh or a layout is a second copy of that value, not a test. The run time doesn't decide it (the whole editor suite runs in about 30 seconds); the cost is in agents writing, reading and updating tests on every change.

## 2. The levels

Test each rule **once, at the lowest level that owns it**. A higher level tests only the wiring: that the path from that level reaches the rule, once per path, not every case again.

| Level | What it covers | Example owner | Cases |
|---|---|---|---|
| Rule (pure) | A rule with no world: tile transitions, calendar maths, crop fit, inventory stacking, price checks | `FFarmTileState`, `FVestigeCalendar`, `FarmTileLooks` | Every case and edge of the rule |
| System | One actor, component or subsystem in a test world: events, timers, save part, new day | `UFarmField`, clock, wallet, conversation component | Its own events and state, and one case per rule it calls |
| Integration | Several systems through the player's path: a tool press reaching the field, a sale paying the wallet | `UFarmingComponent`, game mode | One test per path and per refusal reason the player sees; no rule cases |
| Content | The shipped data: every asset passes validation, IDs are unique, every seed names a crop | catalogue, data assets | One sweep over all content, not one test per asset |
| Contract | Code against binary assets and config: custom-data indices and material parameters the code sets, material usage flags, sound class parents, primary asset types scanned for the cook, project config, architecture and Blueprint extension points | materials, Niagara systems, sound classes, `DefaultEngine.ini` | Each contract once, as one sweep over every asset of that kind where possible. A code reviewer can't see a `.uasset` diff and some of these fail only in the cooked game, so these stay automated |
| Smoke | The game loop end to end in an off-screen game (`Vestige.Smoke`) | the whole game | One step per player-facing feature; it replaces manual checks of the rules, not the tests below it. Feel and looks stay in `Docs/PlayTest.md` |
| Game input | Keys through Slate and Common UI (`ClientContext` areas) | menus, bag | Only what needs a real viewport |

Example: "an unripe crop withers" is tested in full on the tile (rule level). *When* withering is triggered (season change, not on a new game, restore or day jump) is the field subsystem's rule and is tested there in full. The game mode tests that the morning message reports it; the smoke test plays it once. Today 44 tests in 12 files touch withering; they cover about eight separate rules, and some of them repeat the tile rule at the field level.

## 3. What to test

- **Game rules**, at the rule level, every case that changes the outcome.
- **Saved data**: round trip, a save from before the change, unknown content skipped. One test per owner for each, not per field.
- **Data validation rules** (what makes an asset invalid), as one table-driven test per asset type: each row a broken asset and the error it gives.
- **Content sweeps**: one test per content type that runs validation over everything the catalogue finds. Players and modders hit these, so they stay.
- **Design invariants**, written as relations where possible: "a crop sells for at least twice its seed", each scalability level at or below the next.
- **Pinned values**, decided by this list:
  - a value copied from C++ into a test: delete the test (it only repeats the code);
  - a value held only in a binary asset (a Blueprint default, a map position) that the maintainer approved in `Docs/GameDesign.md`: keep it, as a row in one "shipped values" table per asset, with the GameDesign section in the row's message, so a tuning pass edits one row. Such tests also catch a script or a Blueprint quietly overriding a C++ default;
  - a value saved data depends on (the calendar's days per season): keep it, under the save rules;
  - anything else: test the relation it must keep, or nothing.
- **Every fixed bug**: a test that would have caught it, at the lowest level that can show it. Note the bug in the test's name or one comment line.
- **Visuals only as data**: the pure mapping from state to look (`FarmTileLooks`) is a rule and gets tests. That the field passes it to its instances is tested once per channel. That the material reads what the code writes is a contract (section 2), tested once per asset kind.

## 4. What not to test

- **Literal counts and numbers copied from code** ("Hob has three passing lines" when the test also checks their priorities: keep the priorities, drop the count). See "Pinned values" above for which values stay.
- **Engine behaviour**: that a widget with `Visibility = HitTestInvisible` ignores the mouse, that `GConfig` returns what an ini file sets, that a delegate broadcasts. Test our decision once (one test that every HUD widget is hit-test invisible), not Unreal. Project config tests are contracts (section 2) and stay.
- **Implementation details inside our C++**: the order of internal calls, private helper results, how many times a function runs. The exception is a performance rule from `Docs/Architecture.md` section 10 (no dynamic material per tile change), tested once.
- **The same plumbing per screen**: menu input, clock hold, focus and mouse rules shared by every screen get one test that finds every screen class itself (through their shared base class) and runs each one's own code, so a new screen is covered without editing the test.
- **Every reason a press can fail at every level**: refusal reasons are a rule-level table; the integration level tests that a refusal reaches the player once.

## 5. Shape and naming

- Keep `Vestige.<Area>.<Behavior>` and one behaviour per method, but **one behaviour may have many cases**: put cases in a table inside one method when only the input and the expected result change (invalid assets, pure rule inputs, key bindings per device). CQTest traps for tables:
  - `BEFORE_EACH` runs once per method, so every row shares the fixture's world, inventory and stamina. Use a table only when each row builds its own fresh object; for rows that need a world, keep separate methods or reset the state in a per-row helper.
  - `ASSERT_THAT` returns at the first failure and hides later bad rows. Give each row's name as the assert message (`IsTrue(X, *Row.Name)`), and use a non-returning assert where CQTest offers one.
  - Assert first that the table's valid baseline is valid, or every "is invalid" row passes when the baseline itself breaks.
- A test reads in under a screen. Shared setup goes in the fixture or a helper in `Tests/`.
- New feature budget: a feature lands with its rule tests, one system test per event it adds, the section 3 save tests for each save part it adds, one validation table per new asset type, one contract sweep per new asset kind, one integration test per player path, at most one smoke step, and a regression test per bug fixed. The reviewer questions anything above that.

## 6. When a test is deleted

Delete or merge a test when:

1. its rule is fully tested at a lower level and the test adds no new path;
2. it pins a tuning value, a layout number or an asset setting with no rule behind it;
3. it tests engine behaviour or an implementation detail (section 4);
4. it is one of several tests that differ only in input data (merge into a table);
5. the rule it tests is gone.

Pruning under cases 1 to 4 goes in its own commit. A test whose rule is removed or changed is updated or removed in the commit that changes the rule, and that commit body says so.

Never delete a test because it fails. Before removing a test under cases 1 to 4, check where it came from on the full history (`git log -S"<MethodName>" --format="%h %s" -- Source/Vestige/Tests`); if the commit that added it fixed a bug, or its comment names one, the commit body names the lower-level test that now catches that bug, or the test stays. The reviewer checks each removal against this list, and the commit body gives the case number per removed test.

## 7. Keeping it this way

- The test author applies sections 2 to 5 when writing; the reviewer checks them in every code review ([CodingGuidelines.md, section 17](CodingGuidelines.md#17-review-checklist): each new test is at the lowest level that owns its rule, and pins no value copied from code).
- `Tools/Verify-Vestige.ps1` already prints the count; the summary in each feature's report gives tests added and removed, so growth is visible.
- Once per milestone, the test author lists the ten slowest tests and the areas whose tests grew most, and proposes merges under section 6.
