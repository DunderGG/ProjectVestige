# Target card texts

> **Spoiler-free.** The player can read these on the first day.

Names and card lines from the writer for things on the farm, and for Hob. The other names on the card ("Bed", "Well", "Shipping bin") were written with the code; "Hob" is the display name in the character data.

**What these texts are for:** the player should know what a thing does, or who someone is, before using it or talking.

**Status: Ready**, every line.

| Thing | Field | Text | Length | When it shows |
|---|---|---|---|---|
| Dirty water source | Name | Dirty spring | 12 | Always, whatever the can holds |
| Dirty water source | Details | Its water contaminates soil. | 28 | Always, whatever the can holds |
| Well | Details | Clean water. Refills overnight. | 31 | Always, whatever the can holds, a dry well included |
| Shipping bin | Details | Buys your crops. Pays in the morning. | 37 | Only while the bin is empty; otherwise "Pays {Payout} in the morning." stays |
| Hob (`VestigeCharacter:Base.Hob`) | Details | Looks after the house and the farm. | 35 | Always, before and after the first talk |

- **Continuity:** "dirty" and "contaminates" are the words the prompt and messages already use ([GameDesign: Water](../../GameDesign.md#water)). What contaminated the spring stays open, so the card doesn't touch it.
- **Well:** "Refills overnight" is what the dry well's message says too. The amount left stays in the prompt.
- **Shipping bin:** the empty line leads into the full one, which names the sum. Only crops sell in the slice; change the line when other goods do.
- **Hob:** says no more than Hob does at the first meeting ([H-01](../Dialogue/Hob-Everyday.md#h-01---first-meeting-slice)), and stays true through the slice. It leaves out the order and the years, and uses no pronoun for Hob, since that question is open ([Hob's sheet](../Characters/Hob.md#open-decisions)).
- **For translators:** a spring of water, not the season. "Dirty" means contaminated, as in "dirty water". The bin and Hob lines have no subject on purpose; the name above is the subject. If your language needs one for Hob, repeat the name instead of choosing a gender.
