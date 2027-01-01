@AGENTS.md

## Claude Code notes

- Before building from art, match the task to its [ART row](Docs/ArtRoadmap.md), [art direction](Docs/Design/ArtDirection.md) and subject brief. Use the approved revision marked Ready for implementation. Record missing references for Codex in the brief. After review and verification, add evidence and archive the row under the [handoff procedure](Docs/Art/README.md). Close implementation work separately.

- The project rules live in `AGENTS.md` (imported above), `Docs/CodingGuidelines.md` and `Docs/Architecture.md`. Read both documents before writing or reviewing C++ in this repo, plus the guide in `Docs/Systems/` for each system the change touches.
- When working for @DunderGG, the maintainer, these rules override Claude Code's default git attribution: commits carry no `Co-Authored-By:` or `Claude-Session:` lines, are authored by David Bennehag, and are never pushed or turned into pull requests. When working for another contributor, follow `CONTRIBUTING.md` instead.
- Before committing, rely on the reviewer's approval for the review checklist at the end of `Docs/CodingGuidelines.md` (section 17): the reviewer goes through it on every code review, so the main session doesn't go through it again. For a commit no reviewer saw (writer texts, typo fixes), check the items that apply.
- Changes that need a manual check in the editor go into `Docs/PlayTest.md`, section "Pending checks", in the same commit, instead of only in your report.

## Specialist subagents

Follow the [delegation and handoff rules](Docs/AgentWorkflow.md#delegation-and-handoffs). In Claude Code, use the named subagents in `.claude/agents/` for the roles required by the lane.

| Role | Subagent |
|---|---|
| Game designer | `vestige-game-designer` (makes reversible design calls within the limits in [`Docs/AgentWorkflow.md`](Docs/AgentWorkflow.md#deciding-and-asking)) |
| Architect | `vestige-architect` |
| Reviewer | `vestige-reviewer` (designs and code; review, then re-review) |
| Art reviewer | `vestige-art-reviewer` (art from the artist; review, then re-review) |
| Implementer | `vestige-implementer` |
| Test author | `vestige-test-author` |
| Artist | `vestige-artist` |
| Audio designer | `vestige-audio-designer` (plans and makes sounds; reviewed by `vestige-reviewer`; can't hear, so every sound gets a listening check) |
| Writer | `vestige-writer` (lore, story, dialogue, names and every text with a voice, in `Docs/Spoilers/`; outside the code flow; asks the user only about big canon) |

- **The main session runs the flow.** Read [`Docs/AgentWorkflow.md`](Docs/AgentWorkflow.md) before starting a change to code or content: it has the flow, the lanes and the tripwires; use Claude Code's role mapping above and its `SendMessage` action for same-task agent reuse.
- **Briefs and handoffs.** Follow the shared brief and handoff requirements, and the Claude Code-specific context-reuse procedure, in [`Docs/AgentWorkflow.md`](Docs/AgentWorkflow.md#delegation-and-handoffs).
- **Handoffs and verification.** Apply the shared evidence and instruction-source rules in `Docs/AgentWorkflow.md`; keep handoffs concise and pass links or paths to existing reports instead of duplicating them.
- **Review rounds and session scope.** Follow the shared review-round policy in `Docs/AgentWorkflow.md`; keep roadmap items in separate sessions when possible, and use a concise scratch handoff if a task outgrows its session.
- **Keep the conversation short.** Every turn re-reads the whole conversation, so its length times the number of turns is most of a task's cost (the crops task in November 2026: about 92 million tokens read by the main session against about 1 million by all its agents). Don't paste reports, diffs or logs into the conversation, and don't wake for status checks. Use Claude Code's `/context` to check the main conversation's active context; around 200,000 tokens, finish the current step, write a handoff note to the scratch folder (the task, the decisions so far, the files changed, the report files, what is left) and continue in a fresh session from that note: with the desktop app's hand-off tool where there is one, otherwise by telling the user. Do not infer this threshold from cumulative input/cache totals. If `/context` is unavailable, hand off at a meaningful phase boundary when the context is stale rather than guessing.
- **Review and escalation.** Follow the shared review and escalation policy, and the shared fallback-role requirements, in `Docs/AgentWorkflow.md`.
- The workflow diagram and the Claude-transcript token measurement command are documented in [`.claude/README.md`](.claude/README.md). Claude Code settings stay in `.claude/settings.json` and `.claude/settings.local.json`; they do not configure other hosts.
