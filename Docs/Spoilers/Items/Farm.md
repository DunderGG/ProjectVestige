# Farm items: crop, seed and tool texts

> **Spoilers.** None: the player can read all of these on the first day.

Descriptions for the nine everyday farm items, written by the writer on 2026-12-13. The cleaning crop and the mutated crops are in [Contamination.md](Contamination.md).

**What these texts are for:** the player should learn what the thing in hand is good for, and smile once.

- **Status: Ready.** Each text goes into the item's `Description`, as asset text; `EditorScripts/SetUpItemDescriptions.py` reads them from this table, so run it after changing one. The names are already in the game and don't change.
- **Length:** at most about 150 characters and two sentences, with no numbers, so a tuning change stays a data change.
- **No new lore**, so there is no decision log entry. No brand is named here: the maker names stay working names; [Brands.md](../Brands.md#hearthwell-mechanical-working-name) records that Hearthwell Mechanical made the farm's sprinkler (2026-12-18).

| Content ID | Asset | Field | Text | Source |
|---|---|---|---|---|
| `VestigeItem:Base.Turnip` | `DA_Item_Turnip` | Description | Round, peppery and quick to grow. Nobody's favourite, but always among the first to turn up. | New |
| `VestigeItem:Base.Potato` | `DA_Item_Potato` | Description | Never comes up alone. Still wearing some of the field, and none the worse for it. | New |
| `VestigeItem:Base.Cabbage` | `DA_Item_Cabbage` | Description | Heavy, tightly wrapped and worth the wait. It squeaks when you cut it, which is how you know it's fresh. | The squeak is from the Bloom Cabbage, [Contamination.md](Contamination.md#the-mutated-crops) |
| `VestigeItem:Base.TurnipSeeds` | `DA_Item_TurnipSeeds` | Description | Plant in tilled soil in spring and keep them watered. Turnips ripen quickly, and a quick crop is good for the spirits. | Second half is Hob's line, [Hob-Trust.md](../Dialogue/Hob-Trust.md#dispensers) |
| `VestigeItem:Base.PotatoSeeds` | `DA_Item_PotatoSeeds` | Description | Plant in tilled soil in spring and keep them watered. Slower than turnips, but each plant gives more than one potato. | New |
| `VestigeItem:Base.CabbageSeeds` | `DA_Item_CabbageSeeds` | Description | Plant early in spring and keep them watered. A cabbage won't be hurried, but it pays well for your patience. | New |
| `VestigeItem:Base.Hoe` | `DA_Item_Hoe` | Description | Turns grass into soil you can plant in. No motor, no manual, and nothing to recharge but the person holding it. | New |
| `VestigeItem:Base.WateringCan` | `DA_Item_WateringCan` | Description | Fill it at the well and water the soil one patch at a time. It carries clean water or dirty, never both, and the soil can tell which. | New |
| `VestigeItem:Base.Sprinkler` | `DA_Item_Sprinkler` | Description | Waters the soil all around it each morning, with water from the well. It needs no power and has never once slept in. | New |

- **If a rule changes,** these lines change with it: spring planting (the seeds), several potatoes per plant, one kind of water in the can, and the sprinkler's free running on the well's water.
- **For translators:** "turn up" (Turnip) plays on the vegetable's name and on arriving; keep the meaning "among the first to arrive" if the pun doesn't carry. "Slept in" (Sprinkler) means got up late.
