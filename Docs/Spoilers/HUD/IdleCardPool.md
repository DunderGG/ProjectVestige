# HUD idle card pool

> **Spoiler-free.** Player-facing text for the lower-right HUD idle card.

**Status: Gameplay tips Ready; level notes Ready (hold for backdrop).** The home-farm pool contains 20 spoiler-free level notes and 20 gameplay tips. Each row is a complete, independently localizable message. Show one only when there is no target. The card wraps to three lines; verify translated fit in the assembled HUD. Level notes `L01`–`L20` describe planned horizon landmarks that are not yet built in `L_Farm`; hold them back from the live pool until the backdrop shows them.

## Level notes

| ID | Text | Fact reference |
|---|---|---|
| L01 | A mountain range rises beyond the northern edge of the valley. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L02 | On clear days, a pale dam wall appears in a mountain valley. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L03 | The old power line runs past the farm; several towers have fallen. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L04 | A red light still blinks from the broadcast tower after dark. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L05 | East along the farm road, the town's water tower rises above the trees. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L06 | East along the farm road, a few streetlamps come on in the town at dusk. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L07 | A low solar field catches the sunlight southeast of the farm. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L08 | The southern plain reaches toward a distant, broken skyline. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L09 | Ruined farmsteads sit to the northeast and southwest. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L10 | The town lies east along the farm road. | [Region: The lie of the land](../Region.md#the-lie-of-the-land) |
| L11 | After rain, distant ridges often show through the thinning haze. | [Region: What the haze hides](../Region.md#what-the-haze-hides) |
| L12 | On the clearest days, the southern skyline briefly comes into view past the plain. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L13 | The northern range wears snow in winter and bare rock in summer. | [Region: Places](../Region.md#places) |
| L14 | The dam sits in a valley in the northern range. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L15 | A line of old power pylons crosses the ground northeast of the farm. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L16 | Some of the pylon towers lean; others have fallen. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L17 | The water tower and station stack mark the town beyond the trees. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L18 | The solar field lies beside the farm road's first bend. | [Region: Places](../Region.md#places) |
| L19 | On the clearest days, a ruined city breaks the southern horizon. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |
| L20 | Bare, dusty ground stretches beyond the field to the northeast. | [Region: Seen from the farm](../Region.md#seen-from-the-farm) |

## Gameplay tips

| ID | Text | Mechanics reference |
|---|---|---|
| G01 | Walk toward a tile, or stand still and look at one, to move the frame where your tool will work. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G02 | One water step covers tonight. A second can carry a crop through tomorrow night. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G03 | A crop needs water at the end of the day to grow. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G04 | Dry crops pause; they do not die from missed watering. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G05 | Seeds show days to ripe; check the season's days left before planting late. | [GameDesign: Crops](../../GameDesign.md#crops) |
| G06 | Unripe crops that do not fit the next season wither when it begins. | [GameDesign: Seasonal loop](../../GameDesign.md#seasonal-loop-28-days) |
| G07 | Tool actions use stamina. At zero, they still work but take twice as long. | [GameDesign: Time, days and seasons](../../GameDesign.md#5-time-days-and-seasons) |
| G08 | The sprinkler waters its eight neighboring tiles at dawn. | [GameDesign: Buildings and machines](../../GameDesign.md#buildings-and-machines) |
| G09 | The well's water store refills each morning; unused water does not carry over. | [GameDesign: Water](../../GameDesign.md#water) |
| G10 | When the watering can runs dry, refill it at the well. | [GameDesign: Water](../../GameDesign.md#water) |
| G11 | A soaked tile needs no more water. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G12 | Grass takes no water. Save your watering for soil and crops. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G13 | You can water tilled soil before planting; the water stays on the tile. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G14 | A ripe crop needs no more water. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G15 | Crops in the shipping bin sell overnight. | [GameDesign: Buildings and machines](../../GameDesign.md#buildings-and-machines) |
| G16 | Seeds can only be planted in a season they list. | [GameDesign: Seeds and the end of the season](../../GameDesign.md#crops) |
| G17 | You cannot target the tile you stand on; step aside and look back at it. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G18 | A second watering press adds another step to the same tile. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G19 | While you stand still, turning the camera picks another tile next to you. | [GameDesign: Tiles](../../GameDesign.md#tiles) |
| G20 | Harvesting leaves the tile's water in place. | [GameDesign: Tiles](../../GameDesign.md#tiles) |

## Integration notes

- Use each ID as a stable localization key in the zone's text data. Store each complete sentence as an `FText` with its own key. Do not construct sentences from fragments.
- Start with a gameplay tip and alternate tips and level notes every 45 seconds of active idle time. Use the other type if one pool is empty.
- Suspend rotation while a target, dialogue, menu or pause is active. Resume the current entry for a fresh interval.
- The level notes paraphrase the spoiler-free table in Region.md. No working place names or story revelations appear here.
- Check wrapping and translated length in the assembled HUD before shipping.
