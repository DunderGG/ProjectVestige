# Dialogue implementation notes

> **Spoilers.** Implementation-level branching notes moved out of the voice-ready dialogue drafts so scene files read as conversations rather than flowcharts.

## R-02 — Records on the survivor's terms

- **Stop branches:** Either stop choice (`Stop before talking` or `Stop for now`) ends the scene immediately with no follow-up question, no note taken and no automatic re-prompt.
- **No-record branch:** Creates no transcript, summary, recording or implied record; ends cleanly when the survivor finishes speaking without entering review, storage or sharing choices.
- **Transcript branch:** Creates exactly one handwritten page. The survivor may approve it verbatim, request a single revision pass read back aloud, or destroy it. If the player chooses to keep editing, repeat the read-back until the survivor approves or destroys the page. Never copy or share the page to the Archive without a separate later opt-in naming the exact text and audience.

## T-03 — The farm as a limited stop

- **Independent answers:** Each party's first answer stands unless the player chooses to negotiate specific terms (safety or privacy). The sleeper's yes never commits Hob, Wellspring or the nomad.
- **What drives Wellspring's assembly vote:** The assembly approves the limited public stop when Wellspring already trusts its own safety routine (e.g., the shared pump log from `E-01` is active) and the proposed terms exclude private destinations and named contact lists. If those conditions are not met—or if the player asks the town to carry unstated route risks—the assembly declines with a plain reason.
- **If any party declines:** The stop stays inactive, no supplies are committed and no route-stop marker is raised. The nomad's friendship arc continues along the **fence-line slate** fallback described in [Nomad.md](../Characters/Nomad.md).
