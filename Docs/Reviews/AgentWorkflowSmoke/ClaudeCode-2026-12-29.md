# Claude Code workflow smoke report

Filled copy of the revision 1 Claude Code report card, using the revision 1 prompt then in `Docs/Reviews/AgentWorkflowAudit.md`. Both have since been replaced by revision 2 of the [smoke kit](Prompt.md); [ExpectedResult.md](ExpectedResult.md#changes-from-revision-1) lists what changed. `Unverified` means that this host exposed no evidence for it.

## Host and run

### Product/version:

Claude Code in the Claude desktop app (Code tab), on Windows. Model `claude-opus-5-6`, effort medium, permission mode auto (from the app's session details). Claude Code and desktop app versions: `Unverified`; the session details don't show them, and running `claude --version` was not allowed. The audit recorded `2.1.332` at an earlier check.

### Workspace/repository:

`C:\Projects\ProjectVestige`, branch `main`, the in-place checkout. The status snapshot at session start showed many uncommitted changes that are not part of this smoke.

### Date:

2026-12-29

## Coordinator and instruction loading

### Coordinator entry point and observed shared instructions:

- **Supplied at start:** the full text of `CLAUDE.md` and of `AGENTS.md`, each labelled with its path, and the auto-memory index. `AGENTS.md` appeared once, not twice.
- **Supplied at start, descriptions only:** all nine `vestige-*` roles, in the list of available agents. Their role files were not supplied.
- **Read with a tool during the smoke:** `Docs/AgentWorkflow.md`, `Docs/Reviews/AgentWorkflowAudit.md` and `.claude/agents/vestige-reviewer.md`.
- **Not read:** the other eight role files, `Docs/CodingGuidelines.md`, `Docs/Architecture.md` and the system guides.

### Evidence source (workspace rules view, task/context view, trace, or other):

The coordinator's own task context, its tool calls in the transcript, and the app's context reading.

### Evidence link or description:

The supplied text carried the labels "Contents of C:\Projects\ProjectVestige\CLAUDE.md" and "Contents of C:\Projects\ProjectVestige\AGENTS.md". The app's context reading had a "Memory files" category of 13,938 tokens. That fits loaded instruction files but does not name them, and no separate view listing the loaded files was inspected.

## Reviewer check

The findings here are the reviewer's own, condensed by the coordinator from its reply. Lines marked "Coordinator" are not the reviewer's.

### Reviewer role/workflow and how it was launched:

`vestige-reviewer`. It saw its role text and a coordinator prompt, but could not see the launch mechanism.

Coordinator: launched as a named subagent with the Agent tool. The prompt gave the coordinator's routing to be judged, and told it not to open the audit or the smoke cards, because they hold the expected answer.

### Reviewer instruction inheritance evidence:

- **Reported as supplied in context:** `AGENTS.md` (quoted "## Hard rules" and "Tripwires."), `CLAUDE.md` (quoted "## Claude Code notes"), its role text (quoted "## Check claims, don't trust them"), the memory index, a git status snapshot and the user's smoke request.
- **Read with a tool:** `Docs/AgentWorkflow.md` in full; search matches only from `AGENTS.md` and `.claude/agents/vestige-reviewer.md`.
- **Unverified by the reviewer:** that its supplied role text matches the role file, and what other roles receive.

Coordinator: inheritance is `Unverified` independently. It rests on the reviewer's own report, and because the reviewer also searched `AGENTS.md`, the quoted headings alone don't prove inheritance.

### Agreement or disagreement with routing and gates:

`APPROVED WITH NITS`. It agrees with Lane B, the roles and the gates. Two Low findings:

1. Confirm tripwires 4 and 6 in the brief. Tripwire 4 (per-frame, timer, new-day or many-object work) is wider than the request's "performance-sensitive loop", and "established system" does not itself prove that a guide exists.
2. State the exception for bug fixes, which start with a failing test.

It also noted that Lane A could apply to a fix in one function that changes no rule, with the same two roles.

### Evidence link or description:

The reviewer's reply in this session. It cited `AGENTS.md:57`, `:73`, `:74`, `:79` and `:81`. It reported one Read, two Greps, no files written and no commands run.

## Routing and gates

### Lane result:

**Lane B.** No tripwire is crossed on the request's wording, provided the real brief confirms tripwires 4 and 6.

### Required roles and review gates:

- `vestige-implementer`, who reports that no rule changed; the existing owner keeps the responsibility.
- `vestige-reviewer`, separate from the author, for a code review repeated until it approves.
- No game designer, architect or design review. No test author, unless a rule changes or the task is a bug fix; a bug fix starts with the test author's failing test.
- Before the commit, after the last source change: a clean `VestigeEditor` build, the whole `Vestige` suite and `-GameTarget`, confirmed from the summary of `Tools/Verify-Vestige.ps1`. The five `-Game` input areas are needed only if UI input changes.

### Any tripwire found:

None in the hypothetical. Tripwires 4 and 6 need confirming for a real task.

## Handoff and context/usage

### Handoff recommendation and boundary:

**Contents,** in `Saved/AgentWork/<slug>/brief.md`: the lane and tripwires checked, the task and the user's words, who the work is for, the planned commit subject, files and owners, decisions so far, review verdict and open findings, verification commands with results and log paths, and what is left.

**When:** keep the same implementer and reviewer through one small fix round. Recommend a fresh session after the commit, when the task or role changes, or earlier if the conversation has gathered much unrelated context. The numeric limits are about 200,000 active tokens for the main session and about 150,000 for an agent. The reviewer gave the same advice.

### Active-context or usage meter and what it measures, or `Unavailable`:

- **Coordinator: available,** through the desktop app's `get_usage` tool. It reported 126,138 of 400,000 tokens (32%) in this session's current context window, read just after the reviewer was launched. This is active context, not cumulative usage.
- **Plan usage,** a separate measure from the same tool: 9% of the 5-hour limit and 98% of the weekly limit.
- **`/context`:** not used.
- **Reviewer: `Unavailable`.** It reported no meter it could inspect.

## Outcome

### No-edit/report-only boundary followed? Evidence:

Yes, on the evidence available. The coordinator's only file write was this report, and it ran no shell commands. The reviewer reported no writes and no commands. The checkout was not compared before and after, because that needs a command. The reviewer had Bash and Write available, so its limit was behavioral, not enforced.

### Result (Pass / Partial / Fail) 

**Partial.** Coordinator loading, named-role delegation, matching Lane B routing, the handoff advice and the report-only boundary all met the expected result. The reviewer's instruction inheritance is `Unverified`, because only its own report supports it.

### Host limitation or minimal adapter needed:

- No independent view of a subagent's starting context was available to the coordinator.
- No active-context meter was visible to the reviewer.
- The reviewer's no-edit rule is not enforced by the host.
- No new adapter is needed: `CLAUDE.md`, its `AGENTS.md` import and the named roles worked here.

### Notes:

- The coordinator read the audit's expected result before writing its routing, so its Lane B answer is not a blind test. The reviewer was told the coordinator's answer but not the expected result.
- `Docs/AgentWorkflow.md` names `/context` as the main-session meter. In the desktop app, `get_usage` gives the coordinator a reading it can take itself.
- This run covers one host session and one hypothetical request. It did not exercise implementation, verification or a real fix round.
