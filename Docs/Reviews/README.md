# Project Vestige reviews

Resolved finding details are collected in the [resolved findings archive](ResolvedFindingsArchive.md), grouped by their source review. Status tables retain the finding IDs and point to the archive.

| Review and status table | 🔴 Open | ⚠️ Partial | ⏸️ Deferred | ✅ Done | Last reviewed | What remains |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| [First-day player review](FirstDayReview.md#finding-status) | 2 | 0 | 2 | 5 | 2026-12-25 | The sunrise in the west and two small HUD faults. The five fixes that the day-one test waited for are done. |
| [Code and architecture review](CodeReview.md#finding-status) | 0 | 2 | 1 | 27 | 2026-11-04 | Blueprint tool support, a benchmark on target hardware, and writing saves in the background once they grow. |
| [Licensing audit](LicensingAudit.md#finding-status) | 1 | 2 | 0 | 7 | 2026-10-26 | The [open licensing questions](../../LICENSING.md#what-we-checked-and-what-we-dont-know) that replaced the lawyer's check. |
| [Lore audit (spoilers)](../Spoilers/LoreAudit.md#finding-status) | 9 | 6 | 0 | 52 | 2026-12-27 | Live-slice text and devlog leaks, cross-doc sync from Dec 2026 decisions, Hob slice-vs-opening drift, Cleo/script logic bugs, and first-release Wellspring/Archive cast gaps. |
| [Voice acting review](VoiceActingReview.md#finding-status) | 2 | 0 | 1 | 16 | 2026-12-02 | Recovering the first audition, a test import cleanup, and the release checks for AI voices. |
| [Architecture audit](ArchitectureAudit.md#finding-status) | 0 | 1 | 2 | 16 | 2026-10-29 | The target-hardware benchmark shared with the code review, plus deferred content ID redirects and Blueprint hooks. |
| [Game design audit](GameDesignAudit.md#finding-status) | 0 | 2 | 0 | 11 | 2026-10-26 | A land-health simulation and decisions on pollution and exposure. |
| [Coding guidelines audit](CodingGuidelinesAudit.md#finding-status) | 0 | 0 | 0 | 18 | 2026-10-29 | All findings are closed. |

<!-- Written by Tools/update_review_counts.py: start -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="ReviewFindings-Dark.svg">
  <img src="ReviewFindings-Light.svg" width="760" alt="152 of 185 findings done, 33 left. The table above has the numbers per review.">
</picture>
<!-- Written by Tools/update_review_counts.py: end -->

"Left" in the chart is everything that isn't done: open, partial and deferred. The counts and the chart are written by a script. After changing a status in a review, run `python Tools/update_review_counts.py`; [the docs check](../../Tools/README.md) fails until you do. "Last reviewed" is the day someone last went looking for new findings, not the day one was closed. It and "What remains" are written by hand.

Counts are per row in each linked status table. A follow-up can appear in more than one review.

The [agent workflow audit](AgentWorkflowAudit.md) tracks fixes instead of findings, in its own [status table](AgentWorkflowAudit.md#implementation-status).

## Which reviews come next

Planned on 2026-12-25. The first two are items in the [roadmap](../Roadmap.md#47-starting-and-testing-the-slice).

1. **The first-day player review**, before the day-one test. Done on 2026-12-25: [FirstDayReview.md](FirstDayReview.md).
2. **The code and architecture review again**, after the move to Unreal Engine 5.9. The game's code without its tests went from about 7,800 lines on 2026-11-04 to about 35,500. It also covers the architecture and coding guidelines audits, so those two aren't repeated on their own.
3. **The game design audit again**, after the slice play-test. It is one of the two oldest and the document has changed a lot, but what players did says more than a second reading.

The licensing audit gets its second look [with the move to 5.9](../Roadmap.md#47-starting-and-testing-the-slice). The lore audit ran again on 2026-12-27 after its history, cast and romance decisions landed.

## Audit or review

**Review** is the umbrella term. We call a focused check against an existing reference, such as a design document or coding standard, an **audit**. We use **review** for a broader assessment that also questions the underlying decisions.

## Why there are two architecture reviews

[ArchitectureAudit.md](ArchitectureAudit.md#finding-status) started with the architecture document and then checked the code against it. [CodeReview.md](CodeReview.md#finding-status) was a later review of the implementation, including its architecture. Shared work is linked from the relevant findings, such as the target-hardware benchmark tracked under [Code Review H8](CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target).
