# Characters

Everyone who has a concept picture so far, drawn at the same scale, and where each of them stands. This page is an overview. Each character's own document is the source for who they are.

<p align="center"><img src="LineUp.jpg" alt="Ten figures at the same scale in two rows. Robots: Hob, Gage, Cleo and the Greeter. Humans: the sleeper's two builds, Alice, Reed and two versions of the nomad." width="100%"></p>

The heights of Hob, Cleo, the sleeper and the Greeter come from their documents. The ones marked as a guess aren't written down anywhere: they were picked for this picture and decide nothing.

## Where each one stands

| Character | Who | Concept picture | So far | First release |
|---|---|---|---|---|
| **[Hob](Hob.md)** | Hearthwell home robot, the farm's caretaker | [Hob](../../../Images/ConceptArt/Hob-CGPT.png) | **In the game**: model, dialogue and first voice lines | Yes |
| **[The sleeper](../Lore.md#the-sleeper)**, feminine build | The player character | [Feminine build](../../../Images/ConceptArt/Characters/SleeperF-Codex.png) | **Model made**, approved for now on 31 December 2026; see [The farmer](../../Roadmap.md#the-farmer) in the roadmap | Yes |
| **[The sleeper](../Lore.md#the-sleeper)**, masculine build | The player character | [Masculine build](../../../Images/ConceptArt/Characters/SleeperM-Codex.png) | Concept picture | Yes |
| **[Gage](Engineer.md)** | Ironside engineer of the Iron Creed | [Engineer](../../../Images/ConceptArt/Engineer-CGPT.png) | Concept picture, to be redrawn before modelling | Yes |
| **[Cleo](Archivist.md)** | Civitas archivist of the Index | [Sheet](../../../Images/ConceptArt/Characters/Cleo-Codex.png), [turnaround](../../../Images/ConceptArt/Characters/Cleo-Turnaround-Codex.png) | Look approved on 2 January 2027, ready to model | Yes |
| **[The nomad](Nomad.md)** | Human trader born after the war | [Version 1](../../../Images/ConceptArt/NomadF-CGPT.png), [version 2](../../../Images/ConceptArt/NomadM-CGPT.png) | Two concept pictures, one still to be chosen | Yes |
| **[Sal](ClinicRobot.md)** | Civitas clinic robot | None | Document only | Yes |
| **[The Administrator](Administrator.md)** | Civitas town manager | None | Document only | Yes |
| **[Alice](Alice.md)** | Human from before the war, from a second pod | [Alice](../../../Images/ConceptArt/Alice-GMN.jpg) | Concept picture | Later |
| **[Reed](Reed.md)** | Human living quietly among robots | [Reed](../../../Images/ConceptArt/Reed-GMN.jpg) | Concept picture | Later |
| **[Margaret](Sibling.md)**, the sibling | The sleeper's little sister, now old; a voice on the radio | None, and none needed while she is only a voice | Document and first draft scenes | Her voice: proposed. In person: later |
| **[Morrow](AuthorityIntermediary.md)** | Human recruiter for the Continuance Authority | None | Document only | Later |
| **[The Greeter](Greeter.md)** | Hearthwell show model | [Dressed](../../../Images/ConceptArt/Characters/Greeter-Codex.png), [body only](../../../Images/ConceptArt/Characters/Greeter-Codex-Base.png) | Concept picture | Later |

"First release" follows the provisional [first-release story cut](../StoryTimeline.md#proposed-first-release-story-cut-l-57). Characters without a document of their own, such as the living exhibit and the mail carrier, are in [Lore.md, section 10](../Lore.md#10-characters).

## What the line-up shows

- **Hob and Gage look like one family.** Their outlines differ, but both have the same chipped cream plates, dark round joints, belt pouches and hanging cloth. Their makers should set them apart ([character model design, section 2](../../Design/CharacterModelDesign.md#2-telling-the-characters-apart)). Redraw Gage's sheet before anyone models him. Cleo had the same problem until her new sheet: polished steel, no antennas, no bags and no cloth.
- **Alice and Reed are drawn in another style**, with dark outlines like a comic. They also share a pose, a similar jacket and a shoulder bag. Bring their sheets in line with the sleeper's before modelling them.

The new looks that keep them apart, with a prompt for each picture, are in [CharacterLooks.md](../Art/CharacterLooks.md).

## Adding a character

Add the character's sheet to the list in [`make_character_lineup.py`](../../../Tools/make_character_lineup.py), run the script as its header says, and add a row to the table above. The picture is put together from the concept sheets, so don't paint or edit it by hand. The masks in `LineUp/` tell the script which pixels of a sheet belong to the figure.
