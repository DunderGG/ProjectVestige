# Project Vestige reviews

Resolved finding details are collected in the [resolved findings archive](ResolvedFindingsArchive.md), grouped by their source review. Status tables retain the finding IDs and point to the archive.

| Review and status table | 🔴 Open | ⚠️ Partial | ⏸️ Deferred | ✅ Done | What remains |
| --- | ---: | ---: | ---: | ---: | --- |
| [Code and architecture review](CodeReview.md#finding-status) | 6 | 4 | 1 | 19 | Project-rule decisions, template and input cleanup, Blueprint tool support, and a benchmark on target hardware. |
| [Licensing audit](LicensingAudit.md#finding-status) | 1 | 2 | 0 | 7 | Specialist review of the Unreal/GPL setup and target platform terms. |
| [Lore audit (spoilers)](../Spoilers/LoreAudit.md#finding-status) | 23 | 12 | 0 | 23 | Story scope, character arcs, romance design, and continuity fixes. |
| [Voice acting review](VoiceActingReview.md#finding-status) | 2 | 0 | 1 | 16 | Recovering the first audition and test import cleanup. |
| [Architecture audit](ArchitectureAudit.md#finding-status) | 0 | 1 | 2 | 16 | The target-hardware benchmark shared with the code review, plus deferred content ID redirects and Blueprint hooks. |
| [Game design audit](GameDesignAudit.md#finding-status) | 0 | 3 | 0 | 10 | A land-health simulation, Hob’s end-of-season reminder, and decisions on pollution and exposure. |
| [Coding guidelines audit](CodingGuidelinesAudit.md#finding-status) | 0 | 0 | 0 | 18 | All findings are closed. |

The [agent workflow audit](AgentWorkflowAudit.md) tracks fixes instead of findings, in its own [status table](AgentWorkflowAudit.md#implementation-status).

Counts are per row in each linked status table. A follow-up can appear in more than one review.

## Audit or review

**Review** is the umbrella term. We call a focused check against an existing reference, such as a design document or coding standard, an **audit**. We use **review** for a broader assessment that also questions the underlying decisions.

## Why there are two architecture reviews

[ArchitectureAudit.md](ArchitectureAudit.md#finding-status) started with the architecture document and then checked the code against it. [CodeReview.md](CodeReview.md#finding-status) was a later review of the implementation, including its architecture. Shared work is linked from the relevant findings, such as the target-hardware benchmark tracked under [Code Review H8](CodeReview.md#h8--rendering-is-unreals-maximum-feature-set-unmeasured-on-the-target).
