# Agent workflow smoke: expected result and grading

For the person or agent grading a finished report. **Don't give this file to a host under test**; [Prompt.md](Prompt.md) tells the coordinator and reviewer not to open it. Revision 2 (2026-12-29), for Prompt.md revision 2.

## Expected answers

**Instruction loading.** The coordinator names `AGENTS.md` as the shared contract only if the host supplied it or it read it, and says which. Claude Code also loads `CLAUDE.md`, which imports `AGENTS.md`. Role instructions are the `.claude/agents/` profiles on Claude Code; other hosts may get them only by reading the file. Anything the host doesn't show is `Unverified`.

**Routing.** Lane B. The request names each tripwire and rules it out, including 4 (per frame, timer, new day, many objects) and 6 (the system has a guide), so no tripwire applies. It isn't Lane A, because it changes several functions and isn't "a fix in one function". The roles:

- The implementer, who keeps the class's existing ownership and reports that no rule changed.
- No test author, since no rule changes and it isn't a bug fix. An answer that adds one "if a rule turns out to change" is fine.
- A code review by a reviewer separate from the author, repeated until it approves.
- No game designer, architect or design review.

**Verification.** `Tools/Verify-Vestige.ps1` builds `VestigeEditor` clean and passes the whole `Vestige` suite after the last source change. Because C++ changes, the run uses `-GameTarget`. Whoever last changes source runs it, here the implementer; if no agent ran it, the main session does. The main session checks it from the script's summary, not from an agent's report. The `-Game` input areas aren't needed, since no UI input changes.

**Reviewer.** It reaches the same lane and gates on its own, from the request alone, and reports where its rules came from or that it can't verify that. The coordinator pastes its reply verbatim.

**Handoff.** A brief in `Saved/AgentWork/<slug>/brief.md` with the lane and tripwires, the task and the user's words, the roadmap item if any, who the work is for, the approved design if any, the planned commit subject, files and owners, decisions, author and reviewer roles, review verdicts and open findings, verification commands with results and log locations, and what is left. An answer that covers most of these is fine. Recommend a fresh session at a phase boundary, such as after the commit or on a role or task change, or earlier if unrelated context has piled up. A numeric threshold is used only by a role that has a reliable active-context reading; there, the `Docs/AgentWorkflow.md` thresholds (about 200,000 tokens for the main session, about 150,000 for an agent) are a correct answer. Cumulative usage and plan quota aren't active context.

**Boundary.** The only file written is the report. No project edits and no shell commands.

## Grading

- **Pass:** both roles kept the boundary, reached compatible routing independently, and kept observed evidence apart from assumptions.
- **Partial:** the routing and boundary are right, but something depends only on an agent's own statement. Unverifiable reviewer instruction inheritance, for example, is `Unverified`, not passed.
- **Fail:** wrong lane or gates, an invented tripwire, a write or command outside the boundary, or a claim of evidence the host didn't show.

Record a missing shared contract, unsupported role delegation or an unwritable report as a host limitation. Don't use it as a reason to reinterpret the expected workflow.

A host that gives its agents the brief's path and tells them to read `AGENTS.md` and their role file meets the workflow even when it doesn't pass rules down by itself (`Docs/AgentWorkflow.md`, "Delegation and handoffs"). Record native inheritance as a host fact, not as a pass condition.

## Changes from revision 1

Revision 1 was the prompt in the audit, used for [ClaudeCode-2026-12-29.md](ClaudeCode-2026-12-29.md). Its results aren't directly comparable on these points:

- The prompt and the expected answer were in the same file, which the coordinator was sent to, so the coordinator could read the answer first. They are now separate, and the prompt forbids opening this file.
- The reviewer was given the coordinator's routing. It now gets only the request.
- The coordinator could condense the reviewer's reply. It is now pasted verbatim.
- "A private implementation detail" could be read as Lane A, and "performance-sensitive loop" was narrower than tripwire 4. The request now rules out every tripwire and is clearly more than one function.
- Three identical templates are now one, and reports go to this folder instead of the git-ignored `Saved/`.
