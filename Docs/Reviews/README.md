# Project Vestige reviews

Resolved finding details are collected in the [resolved findings archive](ResolvedFindingsArchive.md), grouped by their source review. Status tables retain the finding IDs and point to the archive.

| Review and status table | 🔴 Open | ⚠️ Partial | ⏸️ Deferred | ✅ Done | What remains |
| --- | ---: | ---: | ---: | ---: | --- |
| [Code and architecture review](CodeReview.md#finding-status) | 0 | 2 | 1 | 27 | Blueprint tool support, a benchmark on target hardware, and writing saves in the background once they grow. |
| [Licensing audit](LicensingAudit.md#finding-status) | 1 | 2 | 0 | 7 | The [open licensing questions](../../LICENSING.md#what-we-checked-and-what-we-dont-know) that replaced the lawyer's check. |
| [Lore audit (spoilers)](../Spoilers/LoreAudit.md#finding-status) | 3 | 8 | 0 | 47 | Decisions on the world's history and cast, character arcs, the pacing of the story, romance rules, and how much story the first release holds. |
| [Voice acting review](VoiceActingReview.md#finding-status) | 2 | 0 | 1 | 16 | Recovering the first audition, a test import cleanup, and the release checks for AI voices. |
| [Architecture audit](ArchitectureAudit.md#finding-status) | 0 | 1 | 2 | 16 | The target-hardware benchmark shared with the code review, plus deferred content ID redirects and Blueprint hooks. |
| [Game design audit](GameDesignAudit.md#finding-status) | 0 | 2 | 0 | 11 | A land-health simulation and decisions on pollution and exposure. |
| [Coding guidelines audit](CodingGuidelinesAudit.md#finding-status) | 0 | 0 | 0 | 18 | All findings are closed. |

<!-- Written by Tools/update_review_counts.py: start -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="ReviewFindings-Dark.svg">
  <img src="ReviewFindings-Light.svg" width="760" alt="142 of 167 findings done, 25 left. The table above has the numbers per review.">
</picture>
<!-- Written by Tools/update_review_counts.py: end -->

"Left" in the chart is everything that isn't done: open, partial and deferred. The counts and the chart are written by a script. After changing a status in a review, run `python Tools/update_review_counts.py`; [the docs check](../../Tools/README.md) fails until you do. "What remains" is written by hand, so update it when a review's remaining work changes.

Counts are per row in each linked status table. A follow-up can appear in more than one review.

The [agent workflow audit](AgentWorkflowAudit.md) tracks fixes instead of findings, in its own [status table](AgentWorkflowAudit.md#implementation-status).

## Audit or review

**Review** is the umbrella term. We call a focused check against an existing reference, such as a design document or coding standard, an **audit**. We use **review** for a broader assessment that also questions the underlying decisions.

## Why there are two architecture reviews

[ArchitectureAudit.md](ArchitectureAudit.md#finding-status) started with the architecture document and then checked the code against it. [CodeReview.md](CodeReview.md#finding-status) was a later review of the implementation, including its architecture. Shared work is linked from the relevant findings, such as the target-hardware benchmark tracked under [Code Review H8](CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target).
