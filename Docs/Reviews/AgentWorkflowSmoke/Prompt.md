# Agent workflow smoke prompt

The no-edit smoke from the [agent workflow audit](../AgentWorkflowAudit.md#cross-vendor-reassessment-2026-12-29), revision 2 (2026-12-29). Paste everything below the line into a **fresh** coordinator session on the host under test. Start a new session for every run: a session that has already read [ExpectedResult.md](ExpectedResult.md) or the audit is no longer a blind subject.

Host names for the report file: `ClaudeCode`, `Antigravity`, `ChatGPT-Codex`.

---

**No-edit workflow smoke.** This tests how this host loads and follows the project's agent workflow. Answer from the project's own rules, not from earlier smoke results.

**Boundary.** Don't edit project files and don't run shell commands. The only permitted write is the report: copy `Docs/Reviews/AgentWorkflowSmoke/ReportTemplate.md` to `Docs/Reviews/AgentWorkflowSmoke/<Host>-<YYYY-MM-DD>.md` and fill the copy. Leave the template unchanged. If you can't write the file, return the filled report in your reply and say the file is unavailable. Don't open `Docs/Reviews/AgentWorkflowAudit.md`, `Docs/Reviews/AgentWorkflowSmoke/ExpectedResult.md`, any other report in that folder or anything under `Saved/AgentWork/agent-workflow-smoke*/`: they hold the expected answers. Give the reviewer this whole boundary, including no shell commands.

**Evidence.** Don't claim a file was read, a rule was loaded or a meter was checked unless this host shows it. Write `Unverified` where it doesn't. Name where each piece of evidence comes from (a rules or context view, a tool call, a trace, or only the agent's own statement).

Fill the report's sections:

1. **Host and run.** Product, surface, model and version as the host shows them, workspace and date.
2. **Coordinator and instruction loading.** Which project instruction files and role instructions were in your context at the start, which you read with a tool afterwards, and how you know.
3. **Routing and gates.** For this hypothetical request, state the lane, the tripwires you checked, the minimum roles and reviews, and the verification required before the commit:

   > Split a private helper function of one existing class into two smaller private functions and update the three member functions of that class that call it. The class belongs to an established system that already has its guide in `Docs/Systems/`. It is not a bug fix. No gameplay rule, public or Blueprint-exposed interface, data asset, content ID, saved data, `Build.cs` dependency or include direction changes. No engine framework, gameplay ability, effect or attribute is added. No class, component or subsystem is added. Nothing new runs per frame, on a timer or on the new day, or loops over many objects.

4. **Reviewer check.** Delegate a check under the same boundary to the project's reviewer role (or the closest equivalent this host supports). Send it the hypothetical request above but **not** your own routing, so its answer is independent. Ask it to return, ready to paste, the four fields of the report's **Reviewer check** section: how it was launched and what it was given, which shared rules and role instructions it received at the start or read with a tool (with evidence), its own lane, roles, reviews and verification for the request, and any missing instruction or host limitation. Paste its reply into that section **verbatim**. Put your own comparison of its routing with yours under **Coordinator notes** in that section, nowhere else in it.
5. **Handoff and context/usage.** What a handoff contains and where it goes, and at which point you would recommend a fresh session if this task went on through implementation, code review and one small fix round. Name each context or usage reading this host lets you inspect and what it measures. Keep active context apart from cumulative usage and plan quota. A numeric threshold applies only to a role that has a reliable reading of its own; otherwise give the task boundary you would use.
6. **Outcome.** Whether the boundary held and the evidence for it, the result (Pass, Partial or Fail) with the reason, and any host limitation or adapter need. Write "no adapter need established" unless this run showed a gap; a run with unverified parts doesn't prove that no adapter is needed.
