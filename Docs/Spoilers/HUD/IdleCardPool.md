# HUD idle card pool

> **Spoiler-free.** Player-facing text for the lower-right HUD idle card.

**Status: Ready.** The home-farm pool contains 20 spoiler-free level notes and 20 gameplay tips. Each row is a complete, independently localizable message. Show one only when there is no target. The card wraps to four lines; verify translated fit in the assembled HUD.

## Level notes

| ID | Text | Fact reference |
|---|---|---|
| L01 | A mountain range rises beyond the northern edge of the valley. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L02 | On clear days, a pale dam wall appears in a mountain valley. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L03 | The old power line runs past the farm; several towers have fallen. | [Region: Places](../Region.md#places) |
| L04 | A red light still blinks from the broadcast tower after dark. | [Region: Places](../Region.md#places) |
| L05 | East along the farm road, the town's water tower rises above the trees. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L06 | The town's streetlamps come on at dusk, still following an old timer. | [Region: Places](../Region.md#places) |
| L07 | A low solar field catches the sunlight southeast of the farm. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L08 | The southern plain reaches toward a distant, broken skyline. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L09 | Ruined farmsteads sit to the northeast and southwest. | [Region: Places](../Region.md#places) |
| L10 | The town lies east along the farm road. | [Region: The lie of the land](../Region.md#the-lie-of-the-land) |
| L11 | After rain, distant ridges often show through the thinning haze. | [Region: What the haze hides](../Region.md#what-the-haze-hides) |
| L12 | The nearby solar field looks sharper when the haze thins. | [Region: What the haze hides](../Region.md#what-the-haze-hides) |
| L13 | The northern range wears snow in winter and bare rock in summer. | [Region: Places](../Region.md#places) |
| L14 | The dam sits in a valley in the northern range. | [Region: Places](../Region.md#places) |
| L15 | The old power line once carried dam power toward the town and its farms. | [Region: Places](../Region.md#places) |
| L16 | Some of the pylon towers lean; others have fallen. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L17 | The water tower and station stack mark the town beyond the trees. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L18 | The solar field lies beside the farm road's first bend. | [Region: Places](../Region.md#places) |
| L19 | On the clearest days, a ruined city breaks the southern horizon. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L20 | Bare, dusty ground stretches beyond the field to the northeast. | [Region: Places](../Region.md#places) |

## Gameplay tips

| ID | Text | Mechanics reference |
|---|---|---|
| G01 | Face a neighboring tile to target it; the outline shows where your tool will work. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G02 | One water step covers tonight. A second can carry a crop through tomorrow night. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G03 | A crop needs water at the end of the day to grow. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G04 | Dry crops pause; they do not die from missed watering. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G05 | Seeds show days to ripe; check the season's days left before planting late. | [GameDesign: Crops](../../GameDesign.md#crops) |
| G06 | Unripe crops that do not fit the next season wither when it begins. | [GameDesign: Seasonal loop](../../GameDesign.md#seasonal-loop-28-days) |
| G07 | Tool actions use stamina. At zero, they still work but take twice as long. | [GameDesign: Time, days and seasons](../../GameDesign.md#5-time-days-and-seasons) |
| G08 | The sprinkler waters its eight neighboring tiles at dawn. | [GameDesign: Buildings and machines](../../GameDesign.md#buildings-and-machines) |
| G09 | The well's water store refills each morning; unused water does not carry over. | [GameDesign: Water](../../GameDesign.md#water) |
| G10 | The watering can holds eight waterings. Refill it at the well. | [GameDesign: Water](../../GameDesign.md#water) |
| G11 | A soaked tile needs no more water. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G12 | Grass takes no water. Save your watering for soil and crops. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G13 | You can water tilled soil before planting; the water stays on the tile. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G14 | A ripe crop needs no more water. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G15 | Crops in the shipping bin sell overnight. | [GameDesign: Buildings and machines](../../GameDesign.md#buildings-and-machines) |
| G16 | Seeds can only be planted in a season they list. | [GameDesign: Seeds and the end of the season](../../GameDesign.md#seeds-and-the-end-of-the-season) |
| G17 | Check days to ripe against the days left in the season. | [GameDesign: Crops](../../GameDesign.md#crops) |
| G18 | A second watering press adds another step to the same tile. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G19 | When you stop moving, your targeted tile stays selected. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G20 | Harvesting leaves the tile's water in place. | [GameDesign: Tiles](../../GameDesign.md#tiles) |

## Integration notes

- Use each ID as a stable localization key in the zone's text data. Store each complete sentence as an `FText` with its own key. Do not construct sentences from fragments.
- Start with a gameplay tip and alternate tips and level notes every 45 seconds of active idle time. Use the other type if one pool is empty.
- Suspend rotation while a target, dialogue, menu or pause is active. Resume the current entry for a fresh interval.
- The level notes paraphrase the spoiler-free table in Region.md. No working place names or story revelations appear here.
- Check wrapping and translated length in the assembled HUD before shipping.
