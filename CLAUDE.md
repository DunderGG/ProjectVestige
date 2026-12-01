@AGENTS.md

## Claude Code notes

- The project rules live in `AGENTS.md` (imported above), `Docs/CodingGuidelines.md` and `Docs/Architecture.md`. Read both documents before writing or reviewing C++ in this repo, plus the guide in `Docs/Systems/` for each system the change touches.
- When working for @DunderGG, the maintainer, these rules override Claude Code's default git attribution: commits carry no `Co-Authored-By:` or `Claude-Session:` lines, are authored by David Bennehag, and are never pushed or turned into pull requests. When working for another contributor, follow `CONTRIBUTING.md` instead.
- Before committing, rely on the reviewer's approval for the review checklist at the end of `Docs/CodingGuidelines.md` (section 17): the reviewer goes through it on every code review, so the main session doesn't go through it again. For a commit no reviewer saw (writer texts, typo fixes), check the items that apply.
- Changes that need a manual check in the editor go into `Docs/PlayTest.md`, section "Pending checks", in the same commit, instead of only in your report.

## Specialist subagents

Follow the [delegation and handoff rules in AGENTS.md](AGENTS.md#delegation-and-handoffs). In Claude Code, use the named subagents in `.claude/agents/` for the roles required by the lane.

| Role | Subagent |
|---|---|
| Game designer | `vestige-game-designer` (makes reversible design calls within the limits in `AGENTS.md`) |
| Architect | `vestige-architect` |
| Reviewer | `vestige-reviewer` (designs and code; review, then re-review) |
| Art reviewer | `vestige-art-reviewer` (art from the artist; review, then re-review) |
| Implementer | `vestige-implementer` |
| Test author | `vestige-test-author` |
| Artist | `vestige-artist` |
| Audio designer | `vestige-audio-designer` (plans and makes sounds; reviewed by `vestige-reviewer`; can't hear, so every sound gets a listening check) |
| Writer | `vestige-writer` (lore, story, dialogue, names and every text with a voice, in `Docs/Spoilers/`; outside the code flow; asks the user only about big canon) |

- **The main session runs the flow.** Current Claude Code versions let a subagent start subagents of its own (three layers deep by default), but this flow doesn't use that: a subagent can't ask the user questions, so the main session would still have to relay them, and a layer more is one more context to pay for. So you start each step, pass results between them, decide when a review round is done, relay only game feel and game design questions to the user, and commit.
- **Every subagent starts without this conversation.** Give it the shared brief and the latest handoff, as `AGENTS.md` specifies. Agents compare the file list with `git status --short` to account for untracked files and other sessions' work. Agents reply in about 300 words and use a scratch report when the next step needs more detail or for a session handoff. Pass the report's path to the next agent.
- **Continue an agent while it is small** for its next round: send the re-review to the reviewer that did the last review, and the fixes to the architect or implementer that did the work (SendMessage to the agent's id), so it doesn't read the docs again. Once its context is past about 150,000 tokens (Claude Code shows each agent's token count when it finishes; use its last run's figure), start a fresh agent of the same role for the next round instead, given the brief, the findings or the report file, and the brief's Files list, so it reads only the changed files (a continued implementer's fix rounds once ran at about 500,000 tokens a call). Also start a fresh one for a new step, or when the old one is out of date.
- **Read each result before acting on it.** A subagent's report is a claim: check `git diff --stat` and the summary of `Tools/Verify-Vestige.ps1` before telling the user something is done. The reviewer reads the diff itself, so don't read it whole, search the logs only when the summary doesn't say what failed, and don't re-read whole reports.
- **Instructions from outside the repository** (a project thread, a Remote Control hand-off, a pasted plan) give the task and the user's words. Where they restate a workflow rule differently from this file or `AGENTS.md`, these files win, because a restated copy may be out of date. When you write instructions for another session, give the task, the user's words and what isn't in the repository, and point to `CLAUDE.md` for the flow instead of copying it.
- **Few review rounds.** Send the author all of a review's findings at once (the report file) and have it fix them all in one round; reviewers raise every finding in their first review and approve with nits once only Low findings are left.
- **One roadmap item per session.** Start each roadmap item in a fresh session: everything durable is already in the docs and in git, and a long conversation is paid for again on every turn. When an item is committed, say so and leave the next item to a new session instead of carrying on in this one. The 200,000-token handoff below stays as a backstop for an item that long.
- **Keep the conversation short.** Every turn re-reads the whole conversation, so its length times the number of turns is most of a task's cost (the crops task in November 2026: about 92 million tokens read by the main session against about 1 million by all its agents). Don't paste reports, diffs or logs into the conversation, and don't wake for status checks. When the conversation passes about 200,000 tokens, finish the current step, write a handoff note to the scratch folder (the task, the decisions so far, the files changed, the report files, what is left) and continue the task in a fresh session from that note: with the desktop app's hand-off tool where there is one, otherwise by telling the user.
- **Escalate a stalled review.** After three rounds of disagreement, gather the relevant engine source, test or measurement, and send the disputed finding and the evidence to a fresh independent reviewer. Bring decisions reserved for the maintainer to him with their costs and risks.
- **If the subagents are missing on this machine,** run the same steps with general-purpose subagents, giving each the matching file's instructions if you can read it, or the role from "How work is done", and tell the user. The reasons for the workflow are recorded in the decision log entry of 2026-11-11 in `Docs/DecisionLog.md`.
