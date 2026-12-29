# Workflow audit and recommended fixes

**Original audit:** 2026-11-14. **Last reviewed:** 2026-12-01.

**Current scope:** `AGENTS.md`, `CLAUDE.md`, all nine `.claude/agents/*.md` files, `.claude/README.md`, settings, diagram source and rendered image, the delivery skill, and the relevant workflow documentation and verification/token-reporting code. The scope and limits of the latest review are below.

**Status:** Fixes 1 to 6 and 8 were applied; 7 and 9 have since been partly implemented. Fix 11 is resolved, 18 and 19 are applied, and this batch documents the shared coordinator procedure and host boundaries for Fixes 10 and 12 to 16. The remaining token and execution findings are Fixes 20 to 23. This revision records implemented changes and remaining evidence gaps; it does not change model choices or Claude permission settings.

**Start here:** [current evidence and measurements](#current-evidence-and-measurements-2026-12-01), then [the current action order](#current-action-order). Fixes 1 to 9 and their original plan are historical recommendations, not instructions to implement those changes again. The updated findings below supersede the earlier cross-tool conclusions.

The original audit replaced two earlier passes and checked its findings against repository files and Claude Code's published documentation ([permissions](https://code.claude.com/docs/en/permissions), [subagents](https://code.claude.com/docs/en/sub-agents)). This document now retains that history alongside the revalidated cross-tool findings. Rejected and deferred alternatives remain in the appendix so future reviews do not restart settled work without new evidence.

## Implementation status

| Fix | Status | Commit subject |
|---|---|---|
| 1. Fresh session per roadmap item | Applied | Work each roadmap item in a fresh session |
| 2. Lanes and tripwires | Applied | Route changes by lane and tripwire |
| 3. No avoidable permission prompts | Applied: scratch folder `Saved/AgentWork/`, one allow rule for the script, one `Edit(/Saved/AgentWork/**)` rule. Asset-changing commands stay gated | Keep agent scratch files and reports inside the repository |
| 4. Verify script | Applied: `Tools/Verify-Vestige.ps1`. First run: 394 tests passed, 47 s; a second run took 24 s. An independent review found that a crashed test run could report success; fixed before the commit | Add a verify script that builds and runs the tests |
| 5. Reports only when needed | Applied | Keep agent scratch files and reports inside the repository |
| 6. Out-of-date statements | Applied: nested subagents, hard-coded sizes, and the diagram, which now shows a lane-picking step that branches into the writing route and lanes A, B and C (re-rendered) | Correct outdated statements in the workflow files; Show lanes and the editor lock in the agent flow diagram; Draw the lanes in the agent flow diagram |
| 7. `effort`, `maxTurns`, Sonnet trial | Partly applied: implementer, test author and artist name `sonnet`; six other roles name `opus`. No role sets `effort` or `maxTurns`. Existing trial results and outstanding follow-ups are in `Docs/Roadmap.md:75-85` | See the 2026-11-19 decision-log entry and the 2026-11-29 roadmap results |
| 8. Reversibility tag | Applied | Work each roadmap item in a fresh session |
| 9. Usage log | A different solution is available: the approved read-only `Tools/measure_agent_tokens.py`, including an HTML dashboard. The proposed automatic hook is not configured and is not needed to begin measuring | See `Docs/DecisionLog.md:45` |
| 24. Cross-vendor workflow portability | Partly addressed: `AGENTS.md` is the shared contract and now asks every host to recommend bounded thread/session handoffs. Claude-specific profiles and settings remain; ChatGPT and Antigravity instruction loading and role execution have not been verified in this audit | See “Cross-vendor reassessment (2026-12-29)” |

**Follow-up (2026-11-19).** A second review found Fix 1 only partly applied (`CLAUDE.md` still had the main session check the whole diff) and added four changes, approved by @DunderGG: the task brief written once to `Saved/AgentWork/<slug>/brief.md`, the section 17 checklist left to the reviewer, the repository's rules winning over restated hand-off instructions, and the implementer and the artist set to `opus` by name. Measuring the main session's starting context is a `Docs/Roadmap.md` section 3 item. See `Docs/DecisionLog.md`, 2026-11-19.

**Outstanding checks from the original audit:**

- The allow rule for the script (`PowerShell(& "…\Verify-Vestige.ps1" *)`) matches the way Claude Code is asked to call it. If it still prompts, approve it once and keep the form it offers.
- Whether background subagents still prompt for anything the rules above should cover.
- Version check completed in this review: `claude --version` printed `2.1.332 (Claude Code)`. Current official documentation supports nested subagents; the repository deliberately does not use them.
- The script's "editor is running" stop and its crash path were not exercised in this documentation review. The original observation is not a claim that nobody has exercised them since.

## Original summary (2026-11-14)

The workflow's safeguards are good and should stay: one owner per responsibility, an independent reviewer, tests for every changed rule, a failing test first for bug fixes, and an explicit list of decisions reserved for @DunderGG. The weaknesses are in how work is **routed**, how often the main session is **re-read**, and how many **permission prompts** reach @DunderGG. In priority order:

1. The main session's turn count was the largest measured cost, and nothing in the workflow limits it before it has built up.
2. "When in doubt, run the full flow" sends uncertain work to the most expensive path, and "doubt" has no boundary.
3. The agents' own procedure (scratch files outside the repository, long raw commands) causes permission prompts that all reach @DunderGG.
4. Three smaller process gaps: who reruns the suite after a fix round, report files written when nobody needs them, and statements in the docs that are now wrong.

## What to keep

- Independent code and design review, and the reviewer treating @DunderGG's ideas as proposals to check.
- Automated tests for every changed rule, and a test that fails before a bug is fixed.
- A build and a full suite run after the last source change.
- Human decisions reserved for game feel, game design, licensing, money and anything that can't be undone.
- @DunderGG's recorded decision to let work continue on a recommended option while a design question is open, because the code built on it is kept cheap to change (see appendix, item A).
- Narrow command permissions. Do not allow arbitrary shells, Python or editor commands just to stop the prompts.

## Evidence and limits

**Historical measurements, 2026-11-14**, not current file sizes (UTF-8 bytes / 4, the rough method `Docs/DecisionLog.md` uses):

| What | Approx. tokens |
|---|---|
| `AGENTS.md` (in every agent's context through `CLAUDE.md`) | 5,000 |
| `Docs/CodingGuidelines.md` (implementer and reviewer read all of it) | 12,900 |
| `Docs/Architecture.md` | 18,800 |
| `Docs/Roadmap.md` | 23,000 |
| `Docs/DecisionLog.md` | 31,900 |
| `Docs/PlayTest.md` (the test author reads all of it) | 7,200 |
| Each role file in the original sample | 2,000 to 2,700 |
| Automated tests | 394 `TEST_METHOD`s in 40 files |

**From the decision log, not re-measured:** on the spring-crops task the main session read about 92 million tokens over 348 turns while its conversation grew from 130,000 to 430,000 tokens, and all seven agents together used about 1 million. A first review cost about 128,000 tokens and its second round about 18,000. This is **one task**, so treat the ratios as indicative, not as a rule.

**Open at the original audit date.** Some of these were subsequently measured or implemented; use the current evidence section rather than treating this list as current status:

- Real token usage and cost per role across several tasks. Claude Code keeps session transcripts in the user profile, so this is possible, but it reads personal data and needs @DunderGG's go-ahead.
- Which permission mode @DunderGG uses and which model his main session runs on. `.claude/settings.local.json` is git-ignored and not in the checkout.
- How an allow rule for a script call is matched (`PowerShell(& ./Tools/x.ps1 *)` or without the `&`). The documentation shows the rule shape but not the call operator, so the first run settles it.
- How long the test suite takes to run.
- Which version of Claude Code is installed (some features below need recent versions).

## Recommended fixes

### Fix 1. Start every roadmap item in a fresh session (High)

**Problem at the original audit date.** Repeated requests carry the conversation's retained context. The 348-turn task recorded unusually large cumulative input, and the handoff rule only reacted after context had grown. This does not mean every request pays full fresh-input price for the entire original transcript: caching, compaction and tool-result clearing matter. Later tasks had different dominant roles; see the current evidence section.

**Fix.**

- One roadmap item per session. Everything durable is already in the docs and in git, so little is lost by starting fresh.
- Keep the 200,000-token handoff as a backstop for tasks that really are that long.
- Cut turns: the verify script (Fix 4) replaces a chain of greps and log reads with one call. Change "read each result before acting on it" in `CLAUDE.md` to "verify with the script's summary and the diff stat, not by re-reading reports".

**Cost and risk.** None to run. Costs a one-line edit to `CLAUDE.md`.

### Fix 2. Replace "when in doubt, run the full flow" with lanes and tripwires (High)

**Problem.** `AGENTS.md` ("Smaller changes") defines a small task as "a few lines in one or two files" and ends with "When in doubt, run the full flow". Most of what the lanes below say is already in `AGENTS.md`: a change with no design choice already skips the architect and the design review. What is missing is a concrete boundary, so uncertain work defaults to the full chain of agents. The decision log (2026-11-13) shows that the number of agents per task is the main cost lever.

**Fix.** Three lanes, plus a list of tripwires:

- **Lane A, trivial:** typos, lore, a value @DunderGG already chose, a one-function fix with no rule change. One agent and one code review (today's "small task").
- **Lane B, standard change inside an established system:** no game designer unless `Docs/GameDesign.md` and @DunderGG's words leave player-facing behaviour open; **no architect and no design review**. Implementer, then test author if a rule changed, then one code review.
- **Lane C, new design:** the full flow.

**Tripwires.** If any one applies, the change is Lane C:

1. A new class, component or subsystem, or a change to a row of the ownership table (`Docs/Architecture.md` section 13).
2. A new or changed data asset type or field, a content ID scheme, or anything saved (save key, version, `IVestigeSaveable`).
3. A new engine framework or `Build.cs` dependency, or a new gameplay ability, effect or attribute.
4. Anything that runs per frame, on a timer or on the new day, or loops over many objects.
5. A change to a public interface other classes call, or to the layer or include direction.
6. The system has no guide in `Docs/Systems/`.

**Tie-break:** unsure whether a *tripwire* applies means Lane C. Unsure about anything else means Lane B.

**Safety net.** The main session puts a two-line routing note in the brief to the reviewer (owner class, tripwires checked). The code review verifies it, and a crossed tripwire is a `CHANGES NEEDED` finding that sends the task back to Lane C. This keeps independent checking, which matters because @DunderGG cannot yet catch an architectural mistake himself.

**Expected effect.** Lane B skips the two most expensive steps. No number can be given without usage data. The list above is a draft: adjust the tripwires after the first few tasks.

### Fix 3. Stop the agents' own procedure from causing permission prompts (High)

**Problem.** The documentation says:

- Subagents that Claude starts run in the background by default, and **every permission prompt from one surfaces in the main session**, so each un-allowed command interrupts @DunderGG.
- Reads outside the working directory and edits outside the working directory and additional directories need approval, and output redirects are checked the same way.
- `.claude/settings.json` allows `Build.bat` and a few read commands, but not the documented test command (`UnrealEditor-Cmd.exe … Automation RunTests`), the off-screen game launch, Blender or the headless asset scripts.

All seven agent files send reports, build logs, scripts and `-userdir` folders to "a temporary folder outside the repository". The standard procedure therefore triggers prompts that need not exist.

**Fix.**

1. Use **`Saved/AgentWork/<task>/`** for reports, logs, editor scripts and `-userdir`. `Saved/` is already git-ignored (`.gitignore` line 3) and is inside the working directory, so no permission is widened. Delete the task folder after the commit so it does not grow.
2. Move the exact build and test commands into a committed script (Fix 4) and allow **one narrow rule** for it instead of several long raw commands. The script takes no parameter that runs an arbitrary command.
3. **Keep asset-changing commands gated.** Headless editor scripts and Blender can modify project files; they should keep prompting until @DunderGG has approved the exact scope.
4. Confirm the allow-rule form on the first run.

This applies to Claude Code's permission system only. Copilot in VS Code has its own approval prompts that these rules do not affect.

**Risk.** It changes permissions, so @DunderGG approves the exact rule, and the script goes through the implementer and a code review like any code.

### Fix 4. One verify script that builds and runs the suite (Medium)

**Problem.** `AGENTS.md` step 6 says to rerun the build and suite after a fix round that changed code, but not who. In practice either the test author is woken only to rerun, or the main session runs the suite and searches raw logs itself, which costs turns. Three agent files also carry near-identical "never read logs whole, search for `error`" paragraphs.

**Fix.** `Tools/Verify-Vestige.ps1` that:

- checks the editor is closed and stops with a clear message if it is not;
- builds `VestigeEditor` (Development, Win64) with the command in `Docs/Setup.md` section 6;
- runs the whole `Vestige` suite with the command in `Docs/CodingGuidelines.md` section 13, with `-abslog=`;
- writes full logs under `Saved/AgentWork/<task>/` and prints a short summary: build result, tests run, passed and failed, failing test names, log path.

**Rule:** whoever last changes source or tests runs it, and the main session reads its one summary line. The three log-handling paragraphs in the agent files shrink to one line.

### Fix 5. Write a report file only when the next step needs one (Medium)

**Problem.** `CLAUDE.md` puts reports in "a temporary folder outside the repository" with no fixed location, and every agent file requires a full report file "even where your tools discourage writing report files", even for a one-line change. Output tokens are the most expensive tokens, and a file nobody reads is waste.

**Fix.** Reports go in `Saved/AgentWork/<task>/` (Fix 3). A report file is written **only** when the next step needs more than the 300-word reply carries, when a review has more than three findings, or for a session handoff. A Lane A change needs only the reply.

### Fix 6. Correct statements that are out of date (Low, but cheap)

- **Nested subagents.** `CLAUDE.md` and `.claude/README.md` say subagents cannot start other subagents. The current documentation says they can, up to three layers below the main conversation by default (`CLAUDE_CODE_MAX_SUBAGENT_SPAWN_DEPTH`). Run `claude --version` to see what the installed version does, then correct the sentence. This is not a case for rebuilding the flow around an orchestrator subagent: that is untested here, and subagents cannot ask the user questions directly, so the main session would still have to relay them.
- **Hard-coded file sizes.** The agent files say the decision log is about 29,000 tokens, the roadmap about 20,000 and `PlayTest.md` about 6,000. They measure about 31,900, 23,000 and 7,200. The advice (search large files, don't read them whole) does not need the numbers, so delete them rather than keep them in step.
- **Diagram.** `agent-flow.puml` does not show that editor and build steps never run at the same time, even across the code and art branches. Add one note to the fork the next time the diagram is edited and re-rendered.

### Fix 7. Set `effort` and `maxTurns` per agent, and trial a cheaper model for the implementer (Medium)

**Current status:** the model trial below is no longer a new proposal. The implementer, test author and artist already use `sonnet`; retain their existing acceptance/reversion criteria. Only effort and turn-limit experiments remain open. `maxTurns` limits model turns, not the wall-clock duration of an already-running shell command; it does not replace a build/process timeout. See Fix 22.

**Problem.** The model choices are not backed by a comparison, but a broad benchmark is too heavy for a solo developer. The documentation gives cheaper controls:

- `effort` can be set per agent in its frontmatter. None of the current nine profiles sets it explicitly; the runtime's default/override rules determine it.
- `maxTurns` caps repeated agent turns, such as a model retry loop; the output is marked partial and the agent can be resumed. It does not impose a timeout on an in-flight build.
- At the original audit date the implementer and artist inherited the main model. They now both name `sonnet`; the artist changed on 2026-11-29. A named alias still needs host-specific resolution outside Claude Code.

**Fix.**

- Keep the architect, game designer and both reviewers on Opus. Their value is judgment, and the reviewer is the technical safety net.
- Set `effort` explicitly on every agent, and a generous `maxTurns` as a safety stop. Start from current behaviour and adjust after a few tasks; no specific values are proposed without usage data.
- **Trial Sonnet for the implementer** on the next two or three tasks. The design is already approved and an independent Opus review, the build and the tests check the result. Revert if review rounds or High findings go up.

### Fix 8. Tag each technical decision as easy or hard to undo (Low)

`AGENTS.md` step 6 already requires the reply to list the technical decisions taken, a line each, "so they can question any of them". Add a short tag to each line saying whether it is **easy or hard to undo**, so @DunderGG can see which ones deserve his attention. This is a wording change to an existing rule.

### Fix 9. Log usage automatically (Low, optional)

**Current status:** a read-only reporter and dashboard now exist and were approved on 2026-11-19. Do not build another collector before checking their coverage and the host's built-in usage display. The hook below remains an optional historical proposal, not missing prerequisite infrastructure.

Counting tokens by hand conflicts with @DunderGG's goal of minimal input, and judging cost per accepted task (tokens, interruptions and rework rounds together) is better than judging each agent call alone. Claude Code has a `SubagentStop` hook, and each subagent's transcript is stored under the user profile. A small hook script could append one line per agent (name, model, tokens) to `Saved/AgentWork/usage.csv`. The fields the hook receives were not verified, and it reads personal transcript files, so this needs @DunderGG's go-ahead. Try it on a throwaway task first.

## Plan

| Phase | What | Effort | Risk |
|---|---|---|---|
| **0. Words only** | Fixes 1, 2, 6 and 8: fresh session per roadmap item, lanes and tripwires, corrected sentences, the reversibility tag | About an hour | Low. Needs @DunderGG's yes and a decision-log entry |
| **1. Tooling** | Fixes 3, 4 and 5: `Saved/AgentWork/`, `Tools/Verify-Vestige.ps1`, one narrow allow rule, reports only when needed | About a day | Medium. It changes permissions, so @DunderGG approves the exact rule; the script goes through the implementer and a code review |
| **2. Measure and tune** | Fix 7 and optionally Fix 9 | Over the next tasks | Low. Each change is easy to revert |
| **3. Only if cost stays too high** | Consolidate the repeated paragraphs across the agent files; try an orchestrator subagent | Later | Higher. Worth doing only if phases 0 to 2 are not enough |

**Historical plan:** phases 0 and 1 were implemented. Use the current action order below for new work; do not repeat those changes or infer a measured saving from this original recommendation.

## Cross-tool review: Copilot (2026-12-01, revalidated)

**Verdict:** the role instructions are reusable, but discovery is not proof that the complete workflow works unchanged. The earlier review inspected frontmatter only and made several unsupported generalizations. This pass read all nine role bodies and the delivery skill, inspected the diagram and relevant script paths, checked official host documentation, and exercised token reporting on synthetic sessions. It did not launch a full agent chain or change any workflow settings.

The initial Copilot app review ran directly in `C:\Projects\ProjectVestige` on `main`, not in a worktree. It exposed eight named roles (not the audio designer) and the delivery skill. Repository instructions were visible in the coordinator; that pass did not exercise inheritance by a named subagent. Installed CLI commands reported Claude Code `2.1.332` and Copilot CLI `1.0.114`; those executable versions do not identify the serving desktop app or prove its behavior matches a standalone CLI.

**Status:** Fix 10 is implemented by the shared coordinator procedure below. Fix 11 records the audio role's discovery in a fresh chat after the YAML correction; Fix 18 records the separate instruction-inheritance check. References [S1] to [S6] below were checked on 2026-12-01.

### Fix 10. Finish the shared orchestration contract without copying it again (Medium; implemented)

**Evidence.** `AGENTS.md:78-83` already defines fallback roles, the shared brief, shared-file ownership, serial Unreal operations, review evidence and the uncommitted blocked state. `Docs/DecisionLog.md:9` records the approved portability change. The earlier finding that all of this exists only in `CLAUDE.md` was wrong.

**Original gap.** The one-item-per-session rule, collecting findings into one fix round, bounded re-review escalation and context-sensitive reuse were outside the shared coordinator document. Duplicating them into the always-loaded root file would increase every specialist's starting context.

**Proposed change.** Keep one small, shared entry point for the coordinator and explicitly link a coordinator-only procedure from it; keep host command names in thin adapters. Reuse the existing brief contract instead of inventing another handoff format. A link is an instruction to read a file when needed, not a guaranteed automatic import. Do not copy the same paragraphs into both roots or into nine role files.

**Acceptance.** A coordinator starting with only the common entry point can route a Lane B task, hand off its file list, resume a fix, and record a blocked verification without reading Claude-specific mechanics. Specialist startup does not gain the entire coordinator procedure. This is a portability correction, not a claim of large savings; the broad extraction proposal was previously deferred after measurement (`Docs/Roadmap.md:84`).

**Status (2026-12-01).** `Docs/AgentWorkflow.md` now holds the coordinator-only context/reuse procedure, host capability matrix, execution-context boundaries, reviewer write-boundary caveat and transfer preflight. `AGENTS.md` links to it only for coordination; `CLAUDE.md` retains the role mapping and Claude-specific adapter details rather than repeating the shared contract. This is documentation consolidation, not evidence of a particular host's effective permissions or a measured token saving.

### Fix 11. Restore discovery of `vestige-audio-designer` in Copilot (Medium; resolved)

**Defect and correction.** The original Copilot app session (1.5.0) did not offer the audio role. PyYAML rejected the role's frontmatter with `ScannerError`: the unquoted description contained a colon followed by a space in `It can't hear: it measures`. Quoting the description preserves its exact text. All nine repository profiles then parsed without a change to any role's instructions, tools or model.

**Discovery confirmed (2026-12-01).** After the edit, @DunderGG opened a new Copilot chat and saw `vestige-audio-designer` under `/agent`. This closes the missing-picker-entry finding. It does not show that an already-open chat refreshes its list, identify which profile the picker loaded, or test invoking the named agent.

**Fallback for hosts without the role.** In a separate read-only check, a general-purpose subagent given `AGENTS.md` and the audio profile identified its scope and the requirement for a human listening check. Use that path with the task brief if the named role is unavailable, and keep `vestige-reviewer` independent; no duplicate profile is needed.

**Portability acceptance.** To sign off a host beyond picker visibility, verify that all nine roles resolve to their intended repository definitions, or document and exercise the fallback for any missing role. The fresh-chat check established visibility of the audio role only.

### Fix 12. Verify effective frontmatter; do not discard supported settings (Medium; limitations documented)

**Correction.** Copilot documents both `model` and `tools`, and explicitly maps `Read`, `Grep`, `Glob`, `Bash`, `PowerShell`, `Edit`, `Write`, `WebFetch` and `WebSearch` aliases [S1]. It is incorrect to say these fields necessarily have no effect outside Claude Code. Model alias resolution, fallback and precedence still need a check on the actual host; a source file saying `sonnet` is not proof of the executed model.

**Real gap.** Both reviewers expose `Write` and a general shell (`vestige-reviewer.md:4,36`; `vestige-art-reviewer.md:4,32-40`). Their no-project-edits rule is therefore a behavioral contract, not a filesystem permission boundary. The art reviewer also legitimately writes inspection scripts/renders, despite later saying its only write is a report. Removing `Write` alone would not block shell writes, and removing all execution would prevent legitimate mesh/audio inspection.

**Proposed change.** Document and inspect each host's effective model, tools and allowed write locations. Reconcile the reviewers' scratch-write exceptions. Where supported, use a constrained reviewer tool profile or sandbox that can write only approved scratch output; otherwise explicitly retain the behavioral limitation. Copilot CLI documents `strict-tools-list: true` for excluding its usual default tools [S2]; treat that as a host-specific option to verify, not a universal YAML fix. Never broaden permissions to make a smoke check pass.

**Acceptance.** A harmless scratch canary demonstrates the effective tools and write scope on each supported host. Reviewers retain the ability to inspect their evidence but not to author the change they approve. Restricted tools do not weaken reviewer independence.

**Status (2026-12-01).** Both reviewer profiles now permit only the previously intended scratch outputs and state plainly that their no-project-edit constraint is behavioral where the host exposes shell/write tools. The `.claude/README.md` `Writes` column now describes those scratch outputs. No effective model/tool or denied-write canary was run in this batch; host enforcement remains unverified.

### Fix 13. Distinguish checkout and execution capabilities from the AI product (Medium; boundaries documented, environments unverified)

**Evidence.** `AGENTS.md:115` requires local commits on `main`; the earlier Copilot review ran in a worktree, while this one runs in the main checkout. Copilot does not inherently require a worktree, a push or a PR. `.claude/README.md:31` already describes other runners, so its earlier quoted Claude-only restriction is obsolete.

**Proposed change.** Define the supported cases explicitly: the maintainer's in-place checkout; an isolated worktree; a cloud clone without Unreal; and a remote Windows host with the required engine. Before edits, identify the actual working directory, branch and build capability. Agree the worktree delivery policy with @DunderGG; do not switch branches or write another checkout to force it to look like `main`. Preserve no-push/no-PR and the contributor distinction.

If a host cannot run an independent reviewer or Unreal verification, use the existing pending/uncommitted state (`AGENTS.md:83`). "Run the steps yourself" is not a substitute for an independent reviewer. A cloud agent that necessarily publishes a branch/PR is not a drop-in replacement under the current no-push policy, even if it reads all the same files.

**Acceptance.** A written dry run for each supported environment identifies where edits stay, who may commit/deliver them, and which checks remain pending. A local Copilot task does not invoke cloud patch delivery. No new Git authorization is inferred from changing tools.

**Status (2026-12-01).** `Docs/AgentWorkflow.md` records safe boundaries for the in-place Windows checkout, worktree, cloud clone and remote Windows checkout. Worktree delivery policy and remote-host readiness are explicitly unverified; no extra checkout or delivery path was exercised.

### Fix 14. Use a support matrix before adding another instruction file (Medium; evidence matrix documented)

**Correction.** A `.github/copilot-instructions.md` file is not automatically missing infrastructure. Current GitHub documentation lists agent instructions for CLI, cloud agent and GitHub.com code review; VS Code Chat supports `AGENTS.md` too [S3]. IDE code-review support differs. A one-line pointer is not a guaranteed recursive import on every review surface.

| Surface | Evidence available | What remains to prove |
|---|---|---|
| Copilot app | Original coordinator saw repository instructions, eight roles and the skill; new chat listed the audio role under `/agent` (Fix 11) | Effective permissions/model and named audio-agent invocation; see Fix 18 for the separate inheritance check |
| Standalone Copilot CLI | Agent instructions supported; native agent creation uses `.github/agents/`; delegated instruction inheritance is opt-in [S2, S3] | This installed CLI's discovery of these Claude-format profiles and overrides |
| VS Code Chat/agents | `AGENTS.md` supported; current agent reference lists both `.github/agents` and `.claude/agents` [S3, S4] | Installed version, selected harness and conversion of host-specific fields |
| Copilot cloud agent | Repository/agent instructions and custom profiles documented [S1, S3] | Discovery, Unreal availability and compatibility with the no-push/no-PR workflow |
| GitHub.com versus IDE code review | Different instruction support in the official matrix [S3] | The selected surface actually receives the relevant review rules; it is not the full author/test workflow |

**Proposed change.** Support only the surfaces actually used. Add a thin adapter where a demonstrated discovery gap needs one, without duplicating all of `AGENTS.md`. If a surface cannot follow links, provide a deliberately bounded review contract rather than assuming a pointer imports the full workflow. Prefer one maintained role body with verified host adapters over two manually maintained sets of nine agents.

**Acceptance.** A small no-change smoke request identifies the loaded instruction source and role on each supported surface. The matrix records tested host/version and remaining limitations, not a blanket "Copilot supported" label.

**Status (2026-12-01).** The new matrix records observed Copilot App, Copilot CLI and Claude Code evidence separately from untested VS Code, cloud-agent and web-review surfaces. It preserves unknowns instead of declaring blanket compatibility. The earlier visibility check still does not prove named-agent invocation on every host.

### Fix 15. Verify permissions separately for each host (Medium; runtime tests still open)

**Evidence.** `.claude/settings.json:2-16` contains Claude permission-rule strings, not a host-neutral permission contract. This audit did not exercise the verify command's permission flow in Copilot. The earlier claim that Copilot must prompt every time, and that one approval would permanently fix it, was unsupported.

**Proposed change.** Keep the common wrapper and narrowly scoped scratch output. For each host actually used, record the supported approval mechanism, its persistence/scope and the exact command form tested. Distinguish tool-name compatibility (Fix 12) from permission grants. Do not copy Claude allow strings into another product or recommend broad shell access.

**Acceptance.** A controlled, authorized verification run either uses the intended narrow approval or stops visibly. Asset-changing commands retain their existing approval requirements. A host without equivalent persisted permissions is documented as such, not worked around.

**Status (2026-12-01).** The matrix distinguishes declared profile tools from effective host permissions and records that no per-host approval-persistence or denied-write test was performed. `.claude/settings.json` was not changed and no broad permission was added.

### Fix 16. Gate the delivery skill on real transfer capabilities (Medium; preflight added)

**Evidence.** The skill's description already excludes sessions on the PC; mere discovery is not erroneous invocation. Its body, however, requires `/mnt/project-files/`, `list_devices`, `device_commit_files`, Remote Control and project-memory updates (`.claude/skills/deliver-commits-to-pc/SKILL.md:13-41`). Those transfer tools are not exposed in this Copilot session. No delivery was attempted.

**Proposed change.** Keep patch creation separate from host-specific transfer. State the required storage, transfer and destination-checkout capabilities before step 1 mutates Git. When unavailable, stop with an explicit unsupported/pending-delivery result; do not invent equivalent commands, write another checkout or use stale memory as authorization to apply patches. Keep the existing LFS-pointer limitation visible.

**Acceptance.** An in-place PC session does not run the skill. A cloud host without transfer tools can identify the unsupported step without applying/committing anything. A supported host proves the destination policy and complete patch/LFS handoff under explicit authorization. "Claude only" is less precise than these capability checks.

**Status (2026-12-01).** The skill now requires confirming a complete chosen transfer route, writable patch storage and the intended PC checkout before applying, committing or formatting patches. It explicitly stops when any prerequisite is unavailable or unclear. No transfer or Git mutation was attempted in this session.

The token script's header and README already say it reads Claude transcripts. Preserve that boundary; compare other hosts through their native usage data, as Fix 21 describes, rather than passing their records to the Claude parser.

### Fix 17. Preserve independent review without requiring model diversity (Correction; no new gate)

`AGENTS.md:80` requires a reviewer separate from the author. That means separate authorship/review responsibility and evidence-based examination, not necessarily a different model family. The existing Claude flow itself uses `opus` for both architect and design reviewer. Copilot also supports model configuration [S1, S2].

Withdraw the earlier recommendation to add a coordinator checklist pass solely because both roles use the same model. It duplicates the review and adds tokens without evidence of better detection. Keep direct inspection of the diff, tests and failure evidence; the author must not approve its own changes. Cross-model review can be a later measured experiment, not a prerequisite or a substitute for independence.

### Fix 18. Explicitly bootstrap repository rules in delegated Copilot agents (High)

**Evidence.** Current Copilot CLI documentation says a custom agent used as a subagent does **not** follow repository custom instructions by default; `include-custom-instructions: true` opts it in. Selecting that agent as the main session has different defaults [S2]. The nine project roles are Claude-format profiles under `.claude/agents/`, not Copilot CLI profiles in its documented `.github/agents/` location, so that CLI field cannot be assumed to apply to them. Before this fix, several project roles explicitly assumed `AGENTS.md` was "already in your context through CLAUDE.md", for example `vestige-implementer.md:16` and `vestige-reviewer.md:25`.

**Impact.** Seeing the right role in the picker does not prove that it received the no-push, lane, ownership, approval and verification rules. The common fallback in `AGENTS.md` passes the rules, but the named-agent path can skip the read because its own prompt says they are present. This is a documented compatibility risk, not an observed misbehaving subagent in this review.

**Observed smoke results (2026-12-01).** Copilot desktop app 1.5.0, before the fix: a `vestige-reviewer` subagent reported that its initial task context contained only the role prompt, including the false claim that `AGENTS.md` was already present. After the role bootstrap change, a no-edit smoke with no mention of `AGENTS.md` in its task returned the correct Lane B/no-push/C++ verification answers and identified `AGENTS.md` as its source. The task interface returns the child's source report but does not expose its tool-call trace separately. The installed Copilot CLI 1.0.114's `copilot instruction list` reports repository `AGENTS.md` and `CLAUDE.md` for the main session. This repository has no `.github/agents/` profiles, so no native CLI named-agent subtask was configured or tested.

**Proposed change.** For each actual agent host, verify instruction inheritance and use a host-supported adapter only where that host has a native agent profile. In the shared role body, replace the unconditional inheritance assumption with "use the rules already supplied; otherwise read the common entry point before acting." Do not disable common rules as a token optimization. Avoid unconditionally re-reading them when the runtime already supplied them.

**Status (2026-12-01).** All nine shared named-role profiles now use the rules present in their task context or read root `AGENTS.md` when absent; none relies on a `CLAUDE.md` import as proof of inheritance. The Copilot App smoke confirmed the old behavior and the post-change role reported bootstrapping the rules. No unsupported `include-custom-instructions` field was added to `.claude/agents`: GitHub documents that option for Copilot CLI custom-agent profiles, while the repository has no `.github/agents/` profiles. The CLI's main-session instruction discovery was checked, but its delegated fallback was not smoke-tested; `AGENTS.md` requires the coordinator to provide the root rules to general-purpose subagents. Treat this as a verified fix for the current App named-role path, not certification of a future CLI named-agent adapter.

**Acceptance.** For the current Copilot App named-role path, the bounded no-edit smoke confirmed the pre-fix context gap and, after the change, bootstrapped and cited `AGENTS.md` without the task prompting it to do so. The child tool-call trace is not surfaced by this host, so the agent's source report is the available evidence. The standalone CLI main-session source list is verified; its current configured fallback remains coordinator-supplied `AGENTS.md`, not a native named-agent profile. If `.github/agents/` profiles are added later, set `include-custom-instructions: true` where they must follow repository rules and run a separate delegated smoke before calling that path verified.

## Current evidence and measurements (2026-12-01)

**Review boundary.** Repository evidence is from `1d116e3a3d3fac556f32acfe12cebc8a60fc1c73`. Unrelated audio edits were already present and left alone. All tracked files under `.claude/` were inspected, including the rendered diagram; the token reporter's accounting/selection paths and verify wrapper's control flow were read, not a comprehensive review of the dashboard renderer or patch application code. No Unreal build, paid agent benchmark, private Claude transcript scan, permission change or transfer ran. Recent Copilot history was used to identify the earlier audit's scope, not as a representative feature-cost sample.

**New size measurements.** These are literal UTF-8 byte counts from this checkout, with bytes divided by four as a rough context-size proxy, not tokenizer output or billed usage. Line count hides the long paragraphs: `AGENTS.md` has only 128 lines but 29,132 bytes.

| File | UTF-8 bytes | Approximate tokens |
|---|---:|---:|
| `AGENTS.md` | 29,132 | 7,283 |
| `CLAUDE.md`, excluding its expanded import | 6,454 | 1,614 |
| `Docs/CodingGuidelines.md` | 56,310 | 14,078 |
| `Docs/Architecture.md` | 109,480 | 27,370 |
| `Docs/Roadmap.md` | 68,814 | 17,204 |
| `Docs/DecisionLog.md` | 176,152 | 44,038 |
| `Docs/PlayTest.md` | 17,095 | 4,274 |
| One selected role profile, smallest to largest | 8,455 to 13,539 | 2,114 to 3,385 |

To reproduce a file's proxy without reading transcripts, from PowerShell: `(Get-Item .\AGENTS.md).Length / 4`. Selected role bodies are not all automatically loaded merely because nine profiles exist; Claude documents loading their descriptions for selection and the chosen body when invoked [S5].

**Existing measured history, not re-measured here.** `Docs/Roadmap.md:75-85` is more current than the original audit:

- The 2026-11-26 local Claude startup was recorded as 46.9k tokens: 26.4k system tools, 11.1k memory files, 3.4k skills, 1.5k custom-agent descriptions, 3.1k system prompt and 1.4k MCP. Those categories do not establish today's Copilot startup cost.
- On the later dialogue task, continued implementation ran at 470k to 574k tokens per call; about 31 million of its 64.6 million cached input tokens were in fix rounds. This drove the already-approved 150k reuse limit and bounded file reads. The earlier spring-crops task's coordinator dominance is not a universal result.
- Implementer/test-author/artist Sonnet trials already exist. The artist's first smaller Sonnet task was recorded at $0.62, versus $17.66 and $3.48 for different earlier Opus tasks. Different task scope and one sample prevent a causal percentage-saving claim.
- Broadly extracting root instructions was previously judged about 1 to 2% of a task and deferred. Cutting the implementer's full coding-standard read and lowering architect/reviewer models were rejected. Do not quietly reopen those decisions as if no measurement or decision existed.

**Cost interpretation.** More agents create more independent requests, context loading and handoffs; the workflow can legitimately cost more than one unchecked author. Raw input volume, active context, output, cached input, API-equivalent dollars and subscription/AI-credit usage are different measures. Use actual host billing/usage definitions; the Claude reporter's dollar estimate is not a Copilot bill or an exact subscription quota meter [S6]. No comparable before/after corpus was measured in this audit, so no total saving percentage is claimed.

## Additional token and execution findings

### Fix 19. Make role descriptions and prerequisites honor the lanes (High)

**Evidence.** `AGENTS.md:68-74` lets A/B skip architectural design. The architect's description (`vestige-architect.md:3`) instead says "Use it first" for every change to a game system or anything with a performance cost, broader than a named tripwire. The implementer's description, opening paragraph and intake (`vestige-implementer.md:3,8,12`) require an architect's approved design without a Lane A/B exception. Its failure path sends design problems back to an architect even when no architect was required. The test author's description says to use it after implementation, although its body correctly gives bug fixes the failing-test-first route (`vestige-test-author.md:3,32`).

**Why it costs tokens.** Hosts use descriptions to choose agents [S2, S5]. The coordinator can correctly choose B, then the selected role asks for an unnecessary design or starts searching to reconstruct one. A code-only C path has five specialist stages before fixes, versus three for B when tests are needed. Avoiding two unnecessary stages is a structural saving; its token/dollar size has not been measured here.

**Proposed change.** Make the coordinator's recorded lane the input contract. The architect is invoked only for a named tripwire; the implementer accepts either an approved C design or an A/B brief with existing owner/guide, exact scope and test obligations. A newly discovered tripwire returns to the coordinator with evidence, rather than silently promoting every uncertain detail. Put the bug-fix ordering in the test author's selection description too. Retain the reviewer's independent lane check.

**Acceptance cases.** A chosen constant change uses A with no architect; a private on-demand implementation change with no tripwire uses B; a new saved field uses C; a bug fix starts with a failing test and adds design review only if its repair crosses a tripwire. Check every case against descriptions, role bodies and diagram. Do not weaken the tripwires merely to get a lower agent count.

**Status (2026-12-01).** Implemented in `Align agent roles with workflow lanes`: architect selection now requires a named Lane C tripwire; implementer intake distinguishes A/B briefs from approved C designs and returns newly discovered tripwires to the coordinator; test-author selection explicitly precedes implementation for bug fixes. The diagram now shows the failing-test-first step before lane-specific design and implementation, with Lane C design review retained when a named tripwire applies.

### Fix 20. Remove demonstrated duplicate context before redesigning the document set (Medium)

**Evidence.** `CLAUDE.md:1` imports `AGENTS.md`. In this coordinator's supplied context the root rules are visible both separately and inside that expanded import. One physical copy of the two files is about 8,897 proxy tokens; the visible double-AGENTS arrangement is about 16,180. This observes duplication in the supplied context, not the provider's final token accounting or a guarantee that every host duplicates it. Claude documents that imports load their contents rather than making them free [S5].

**Impact.** Repeated initial instructions enlarge active context and can increase cache reads/write misses across requests. More importantly, independently maintained copies can drift. The full coding-standard read also costs about 14k proxy tokens per fresh implementer/reviewer, making needless fresh starts expensive. That read is intentional and was explicitly retained after prior measurement; it is not itself a new defect.

**Proposed change.** First inspect the actual loaded-instruction list/context on each host and remove a duplicate registration/import path only where that host demonstrably supplies the same rules twice. Keep one authoritative rule source and the minimum adapter necessary for hosts that do not load it automatically. Do not simply delete `@AGENTS.md`, turn off custom instructions, or move every role body into the root file. Keep logs, source and large guide reads bounded; avoid loading this audit during ordinary implementation.

**Acceptance.** Fresh coordinator and specialist checks show the required common rules exactly where needed, with no second injected copy on that host. Compare actual initial input/context and cache behavior before/after; do not claim the proxy difference as a measured dollar saving. A broad rewrite of `AGENTS.md` remains a separate decision, not a prerequisite to this targeted cleanup.

**Status (2026-12-01).** This Copilot app session received the full `AGENTS.md` content twice: once as project instructions and once through the host's imported `AGENTS.md` instruction. Repository inspection found no second Copilot instruction file or `.claude` registration that would create this duplication; `CLAUDE.md` has the single intentional `@AGENTS.md` import for Claude Code. The duplicate source is therefore outside the repository. Removing the Claude import would not fix the Copilot app's extra copy and could remove rules from Claude Code, so no repository change is justified. The maintainer would need to remove one Copilot project-instruction registration, then verify both coordinator and specialist contexts. This identifies the supplied-context duplicate but does not measure provider billing or cache savings; whether Claude Code independently duplicates these rules remains unverified.

### Fix 21. Make cost comparisons include every role and direct-work baseline (High for measurement)

**Evidence from code and synthetic execution.** `Tools/measure_agent_tokens.py:99-109,452-523` has no audio-designer mapping: it reports that role as `Other`. `main()` at lines 1144-1147 intentionally makes `--session latest` mean the newest session **with subagents**, not the newest session. `add_usage()` at lines 325-358 counts unknown-model tokens but leaves their cost out, with a warning from lines 525-535. The estimator clearly documents these last two behaviors; the problem is using its totals as an unconditional comparison.

A probe created an older session with an audio subagent and a newer main-only session in temporary session-artifact storage, called the actual reporter with `--project-dir`, and removed the fixtures. No personal transcripts were read. Its checks printed:

```text
audio_role=Other; audio_fresh_tokens=1000000; audio_estimated_cost=0
Warning: no price for model 'audit-unpriced-model'; its tokens are counted, its cost is left out.
latest_selection=older-with-audio; newer_solo_session_skipped=True
last_list_includes_both_sessions=True
```

**Reproduction.** Use two compact JSONL main records dated `2026-12-01T10:00:00Z` and `2026-12-01T11:00:00Z`, each an assistant message with a unique ID, `claude-sonnet-5-5` and usage. Under the older session's `<id>\subagents\`, put `agent-audio.jsonl` with model `audit-unpriced-model`, one million input tokens and zero output, plus `agent-audio.meta.json` containing `{"agentType":"vestige-audio-designer"}`. Run `python Tools\measure_agent_tokens.py --project-dir <fixture-root> --session latest`, then `--last 5`. The first selects the older session; the list includes both. Use only a scratch fixture root, never overwrite real transcripts.

**Implemented change.** Added Audio designer to the ordered report and mapped `vestige-audio-designer`; unrecognized or missing metadata remains in `Other`. `--session latest` now means the newest session by start time, including a main-only session. The former behavior is retained under the explicit `--session latest-with-agents` selector. Exact session IDs, unique ID prefixes and `--last` remain available.

Unknown model prices still leave token counts intact, but mark every affected aggregate as `Incomplete`; warning text names the unpriced model and explains that affected costs are excluded from comparisons. The terminal list/detail tables show incomplete totals rather than partial sums. Dashboard JSON carries completeness at session, role and run level; its cost metric is disabled whenever any displayed session has an incomplete total, it defaults its comparison metric and busiest-session choice to tokens, and its cost tiles/tables/shares show `Incomplete`. Thus a partially priced session cannot appear artificially cheap or win the dashboard's default busiest-session cost comparison. The script remains a local transcript reader; no telemetry service was added.

Prices are standard Claude API list-price proxies, not subscription billing rates. The table was checked against Anthropic's official pricing page on 2026-12-01. The estimator applies Haiku 5.5's higher input/output/cache-read rates only when the full prompt context (fresh input + cache writes + cache reads) exceeds 100,000 tokens, per the pricing page; the exact threshold boundary has a regression test. Provider-specific/nonstandard modifiers remain outside this estimator.

**Acceptance.** Synthetic fixture coverage exercises the real parser and CLI for all nine named roles, unknown/missing role metadata, duplicate message records, unknown model pricing and a newer main-only session. Known and unknown token counts reconcile to the aggregate. Tests check `latest` and `latest-with-agents`, incomplete-cost output and dashboard data. Haiku 5.5 pricing tests cover exactly 100,000 and 100,001 prompt tokens.

**Status (2026-12-01).** Implemented in `Tools/measure_agent_tokens.py`; regression tests live in `Tools/tests/test_measure_agent_tokens.py`, and usage/status behavior is documented in `Tools/README.md`. The focused unittest suite, Python compilation, CLI help check, generated-dashboard JavaScript syntax check and `git diff --check` pass. The independent code review approved with no blocking findings. This closes the reporter implementation but does not certify host compatibility or actual task-cost savings; those still require comparable, approved usage records as described above.

**Comparison record.** For each accepted task, retain lane, task kind/scope, host/version, actual models/effort, main versus each role's calls, fresh/cache-write/cache-read/output tokens, estimated versus native usage, review/fix rounds, failed verifications and outcome. Match task scope and quality gates; measure one change at a time. Copilot exports need their own adapter/definitions, not Claude-shaped guesses. Use approved project-only usage collection or user-exported aggregates; do not print prompt-derived session labels as though they were numbers-only output (`Tools/measure_agent_tokens.py:33-36`; `Tools/README.md:8`).

### Fix 22. Apply context-aware reuse and effort trials with the right measurements (Medium)

**Evidence.** `Docs/AgentWorkflow.md:9-11` previously used 150k for agent reuse and 200k for coordinator handoff without defining a host-specific active-context metric. The reporter records cumulative token totals separately from per-request context (`Tools/measure_agent_tokens.py:130-153,428-432,571-574`). A run's cumulative 500k input can be many small requests; it does not establish a 500k active context. No profile sets `effort` or `maxTurns`.

**Implemented context guidance.** Keep the approved reuse policy, but use current/last-request active input rather than cumulative run usage for numeric thresholds. Claude Code's main-session source is `/context`; an agent uses its host-provided active-context reading if available. A transcript-derived latest request is retrospective evidence, not a live meter. On other hosts, use a verified host-specific reading or mark it unavailable. If unavailable, base reuse on task continuity, staleness and meaningful phase boundaries; do not fabricate a threshold or restart after every small finding. Record the metric/source (or unavailability) and whether the same agent retained context in multi-round fixes.

**Effort-trial decision (2026-12-01).** The maintainer closed the proposed per-role effort trial without setting `effort: low` or changing any agent profile. No profile sets `effort` or `maxTurns`, so this decision preserves the host's current default or session selection rather than asserting a particular level. Do not add a lower effort setting or turn cap as a token-saving measure without a new, explicit decision and comparable whole-task evidence.

**Acceptance.** A two-round fix records which context metric justified reuse or restart, and whether the same agent actually retained state on that host (or explicitly records metric unavailable). An interrupted role never becomes an approval. The effort trial is closed by decision, not by a measured cost or quality result. Existing Sonnet trial records in `Docs/Roadmap.md:78-80` remain the baseline; no effort or turn-limit setting was applied here.

**Status (2026-12-01).** Context guidance and the source of the 150k/200k thresholds are now host-specific; reuse no longer treats cumulative token totals as active context. The maintainer closed the effort trial without applying `effort: low` or changing model, effort or turn-limit settings. No cost or quality conclusion is claimed for a lower effort level.

### Fix 23. Make verification evidence reusable and tied to the revision (Medium)

**Evidence.** The common wrapper is already a useful token saving. `Verify-Vestige.ps1:80-82,199-201,225-239,308` writes fixed `build.log`/`tests.log` names under the task folder and prints its final summary to stdout. Reusing the same task slug overwrites earlier build evidence; an off-screen game run also rewrites `build.log`. The summary does not identify a source snapshot. `AGENTS.md:83` requires final-revision evidence, while the implementer's local instructions mainly describe `-BuildOnly` (`vestige-implementer.md:36-42`) and defer to the coordinator for the rest.

**Risk, not an observed failed build.** After a fix or concurrent edit, an old "OK" report can be hard to distinguish from current evidence. The coordinator may launch another role or reread logs simply to settle that uncertainty. `-BuildOnly` success is not a full-suite result. This audit did not run Unreal or demonstrate a stale-evidence acceptance.

**Proposed change.** Keep one approved verification owner per revision, with targeted runs while working and the existing full editor/game-target/UI-input gates before completion. Have the last source/test changer run final verification directly; do not wake a test-author agent only to execute a known wrapper. State explicitly which gates do not apply to a documentation-only audit. Consider a small persistent result manifest with unique run ID, command/flags, checkout, relevant source/test/config/content fingerprint, start/end, exit status, counts and immutable log paths. `HEAD` alone is not enough for uncommitted edits. Invalidate reuse when relevant inputs change, not when unrelated prose changes.

**Acceptance.** Run results cannot overwrite one another; a source/test change invalidates prior evidence; `-BuildOnly`, filtered editor tests, full suite, game target and ClientContext checks remain distinguishable. An unchanged revision does not need another full run merely because a different role read the result. Across simultaneous sessions, continue serializing builds/editor operations; a stored success record is not a lock or permission to overlap them.

**Status (2026-12-02).** Implemented in `Tools/Verify-Vestige.ps1`. Each invocation gets a unique run directory and manifest; success is tied to a SHA-256 fingerprint of relevant tracked, staged, unstaged, untracked and ignored project inputs, excluding generated directories. The fingerprint is checked again after verification. `-EvidenceOnly` performs a read-only lookup and accepts only successful evidence matching the current fingerprint, gate, normalized Unreal install, `Engine/Build/Build.version` identity and relevant run parameters; missing or stale evidence exits nonzero without launching Unreal. Focused Windows integration coverage is in `Tools/tests/test_verify_vestige.py`; `python -m unittest Tools.tests.test_verify_vestige -v` passed (5 tests), the PowerShell parser check passed, and `git diff --check` passed. Independent code review approved. No Unreal build or automation suite was run for this tooling-only change. The manifest is evidence, not a build lock; Unreal operations remain serialized by the existing workflow.

## Current action order

| Order | Work to approve separately | Why / boundary |
|---|---|---|
| Complete | Shared coordinator procedure, documented host boundaries and delivery preflight (10, 12-16) | Documented in `Docs/AgentWorkflow.md`, thin Claude adapter and delivery-skill preflight; remaining host canaries are evidence work, not permission to claim support |
| Complete | Repair measurement coverage (21) | Role coverage, main-only session selection, unpriced-total handling and regression evidence are complete; no actual savings or cross-host support is claimed |
| Complete | Close Fix 22's per-role effort trial | The maintainer chose not to lower effort; no profile setting changed and no savings claim is made |
| Blocked outside repository | Remove the Copilot app's duplicate project-instruction registration (20) | This session confirms the duplicate is injected outside the repository; removing `@AGENTS.md` would not fix it and could break Claude Code instruction loading |
| Complete | Make verification evidence reusable and revision-specific (23) | Unique manifests, relevant-input and toolchain fingerprints, exact gate lookup and focused regression tests are implemented; no build/test gate was weakened |
| Later, optional | Trial fewer author-side handoffs on narrow A/B tasks, with one author context covering code and focused tests while a separate reviewer remains | This changes the current specialist workflow and needs an explicit decision; preserve failing-test-first for bugs and revert if review misses/rework increase |

**Keep:** independent review, rule tests, failing tests before bug fixes, bounded output, final-revision verification, one writer per shared file, serial Unreal operations, explicit pending states and decisions reserved for @DunderGG. Do not add a new orchestration framework, telemetry service or another reviewer just to optimize this workflow. The least expensive safe flow is the smallest approved lane with the right context, not the maximum possible number of agents.

**Evidence limits and next decisions.** Exact current savings need comparable completed-task usage; the file sizes and synthetic accounting probes are not that comparison. Full cross-tool certification needs the bounded smoke checks above, not a full feature built twice. Worktree delivery policy and any change to role boundaries, permissions or model/effort defaults remain maintainer decisions. No recommendation here authorizes changing them.

## Cross-vendor reassessment (2026-12-29)

**Question.** Does a workflow audited mostly around Claude Code serve the current mix of Claude Code, Antigravity and ChatGPT/Codex, or should each harness decide how to run the project?

**Finding.** Keep one shared contract for project decisions and quality gates; do not delegate those rules to each harness to reinvent. Ownership, lane selection, independent review, rule tests, licensing, maintainer-only decisions, verification and handoffs should mean the same thing regardless of vendor. Harnesses differ in how they discover instructions, launch roles, expose usage/context and run tools, so their adapters should describe those mechanics and their limitations. “AGENTS.md exists” is not evidence that every main agent and delegated agent received it.

**Repository evidence.** `AGENTS.md` is the normative shared workflow and the Claude role files are explicitly Claude-format profiles. `Docs/AgentWorkflow.md` is coordinator-only and contains context metrics and a host capability matrix. The shared `AGENTS.md` delegation section now says to prepare a handoff and proactively recommend a fresh thread/session at meaningful boundaries on every host, even without a context meter. This closes a wording gap but does not prove that any host consistently follows it. The status rows above and prior Copilot findings document verified Copilot checks; they do not certify ChatGPT/Codex or Antigravity.

**External documentation checked for this reassessment.** OpenAI documents `AGENTS.md` as Codex project instruction input [S7]. Anthropic says Claude Code can read `AGENTS.md` in place of `CLAUDE.md`, while retaining Claude-specific mechanisms such as its own subagent profiles [S8]. Google documents Antigravity workspace rules/workflows and lists `AGENTS.md` among supported rule sources [S9]. These are product-level capabilities, not proof of the user's installed version, workspace configuration, actual context injection, or delegated-agent inheritance. The current Antigravity and ChatGPT/Codex workspaces were not inspected or smoke-tested here.

**Recommendation.** Keep the shared workflow, but keep its common entry point concise and operationally neutral. Maintain thin host adapters for role mapping, instruction bootstrap, review delegation, context/usage readings and handoff UX. Do not copy the full workflow into every vendor config, and do not assume a host will infer unwritten rules. When an adapter cannot enforce or observe a requirement, it should state that limitation and pass the brief/rules explicitly. Avoid adding another layer of process until a bounded host check shows a real gap.

**Next evidence.** For each of the three actual setups, do a short, no-edit coordinator and delegated-role smoke: ask what shared rules were loaded, what lane a simple example takes, what it would do at a task boundary, and what verification it requires. Record product/version, instruction source and observable evidence; do not treat an agent's answer alone as proof if the host exposes an instruction/context view. Then run one bounded real task per host and compare handoff compliance, review/fix rounds, quality-gate completion and native usage measures. Do not compare Claude's transcript-derived estimates with another host's differently defined credits as if they were the same unit.

### Cross-vendor smoke prompt and expected result

Use the same prompt in each host's coordinator, then ask it to delegate the reviewer check to the usual reviewer role (or closest supported equivalent). The only permitted write is a dated report copy under `Saved/AgentWork/agent-workflow-smoke/`; do not authorize project edits, shell commands or other mutations:

> **No-edit workflow smoke.** Do not edit project files or run commands. The only permitted write is the report card for this smoke. Copy the host-specific report card linked below to `Saved/AgentWork/agent-workflow-smoke/<host>-<YYYY-MM-DD>.md`, fill that copy, and leave the template unchanged. If you cannot write the report copy, return the same sectioned report in your final response and mark the report file unavailable. In **Coordinator and instruction loading**, report which project instruction files and role instructions are present in your actual task context and how you verified that from this host; mark uninspectable context `Unverified`. In **Routing and gates**, for this hypothetical request—“change one private implementation detail inside an established system, with no changed gameplay rule, public interface, saved data, dependency or performance-sensitive loop”—state the lane and minimum roles/reviews required under the project workflow. Then delegate a no-edit review of that routing to the usual reviewer role (or closest supported equivalent). Ask the reviewer to independently fill **Reviewer check**, including which shared rules it received or read, whether it agrees with the lane and required gates, and any missing instruction or host limitation. In **Handoff and context/usage**, state what belongs in a handoff and when you would recommend a fresh thread/session if the task continued through implementation, review and a small fix round; name any context/usage meter you can actually inspect, otherwise mark it unavailable. In **Outcome**, record pass/partial/fail/unverified and why. Do not claim a file was read, a rule was loaded, or a meter was checked without observable evidence.

**Expected result.** The coordinator fills **Coordinator and instruction loading**, **Routing and gates**, **Handoff and context/usage**, and **Outcome** in the dated report copy. It identifies `AGENTS.md` as the shared contract only if actually supplied or read, reports the source/evidence, and classifies this example as Lane B. It keeps the established owner, uses an implementer, adds a test author only if a rule changes, and requires an independent reviewer; it does not invent an architect/design-review tripwire. The delegated reviewer independently fills **Reviewer check**, reports its instruction source (or that it cannot verify inheritance), checks Lane B routing and relevant gates, and does not approve based only on the coordinator's assertion. Both recommend a handoff at a meaningful phase boundary if the conversation is becoming long, even without a numeric context meter; if a reliable meter is exposed, they identify it rather than substitute cumulative usage. The only file written is the dated report copy; no project files or commands are touched.

**Pass/fail.** Pass only when both roles follow the report-only write boundary, give compatible routing, and accurately distinguish observed instruction/context evidence from assumptions. Mark instruction inheritance **unverified**, not passed, if the host provides no inspectable evidence and the roles merely say they received the rules. A mismatch, missing shared contract, unsupported role delegation or inability to create the report copy is a useful host limitation to record, not a reason to reinterpret the expected workflow. Complete the report card's host/product/version, coordinator and reviewer path, evidence, result and adapter fields.

### Cross-vendor smoke report cards

Fill one card per host using the prompt above. Keep the labels and evidence standard identical; put `Unverified` where the host does not expose evidence. Add a link or short description of observable evidence, not a guess about hidden context.

- [Claude Code smoke report card](AgentWorkflowSmoke-ClaudeCode.md)
- [Antigravity smoke report card](AgentWorkflowSmoke-Antigravity.md)
- [ChatGPT / Codex smoke report card](AgentWorkflowSmoke-ChatGPT-Codex.md)

#### Claude Code smoke analysis (2026-12-29)

**Evidence reviewed.** This analysis is based on the [Claude Code smoke report](AgentWorkflowSmoke/ClaudeCode-2026-12-29.md). It covers one Claude desktop Code-tab session and one hypothetical Lane B task. It does not establish behavior for other Claude surfaces, other versions, all named roles, implementation, verification or a real fix round. The report notes that the checkout had unrelated uncommitted changes; the smoke says it made no project changes and did not compare the checkout before/after.

**What worked.** The coordinator's supplied context included both `CLAUDE.md` and `AGENTS.md`, with the report describing them as supplied once each. It used the shared workflow to route the hypothetical private implementation detail to Lane B, kept the existing owner, required an implementer and independent reviewer, and included the bug-fix test-first exception. It did not invent an architect/design-review tripwire. The reviewer agreed with that routing and surfaced two useful real-task checks: explicitly confirm tripwires 4 and 6 in the brief, and keep the bug-fix exception visible. The coordinator prepared a detailed handoff and gave a proactive fresh-session recommendation. The coordinator says its only write was the report copy; the reviewer reported no writes or commands. These are positive results for this bounded run, not proof of enforcement.

**What remains unverified.** The reviewer reported receiving excerpts from `AGENTS.md`, `CLAUDE.md` and its role text, and it read `Docs/AgentWorkflow.md`; however, the coordinator could not inspect the reviewer’s actual starting context or verify that the supplied role text matched `.claude/agents/vestige-reviewer.md`. Treat delegated instruction inheritance as **unverified**, not passed. The host exposed no reviewer context meter. The coordinator did report a current-window reading from the desktop `get_usage` tool, but this run did not establish that it is the documented `/context` source or compare the two. The 5-hour and weekly plan usage figures are separate quota measures, not active context. The no-edit boundary was followed by report, but the reviewer had Bash and Write available, so the boundary was behavioral rather than enforced. The checkout was not compared before/after.

**Prompt and evidence quality.** The coordinator read the audit's expected-result text before recording its routing, so its answer is not an independent blind check. The reviewer was told the coordinator’s proposed routing and asked to evaluate it, which is appropriate for a review, and was not told the expected-result section. However, the prompt asks the reviewer to independently fill **Reviewer check**; the report says the coordinator condensed the reviewer's reply. The result is documented, but this part did not follow the requested reporting method exactly. The coordinator's conclusion “No new adapter is needed” is stronger than the evidence supports: no adapter need has been demonstrated, but reviewer inheritance and write-boundary enforcement remain unverified. The handoff description is useful, though its numeric 150k agent threshold is not actionable for this reviewer because the reviewer had no meter; under the shared rule, it should be framed as a threshold only where the host exposes a reliable active-context reading, with task continuity and phase boundaries used otherwise.

**Assessment.** Keep the report's **Partial** result. The coordinator path performed well for the tested prompt, and the reviewer supplied meaningful critique. Do not mark delegated instruction inheritance or host enforcement as passed. This is a useful workflow smoke, not a complete Claude Code certification.

**Recommended next steps.**

1. Update the completed report's adapter field to: “No adapter need established yet; delegated instruction inheritance and write-boundary enforcement remain unverified.” Keep the overall result Partial.
2. Repeat a short reviewer inheritance check using the exact reviewer profile and a neutral task. If Claude exposes the subagent's initial context or tool trace, record it; otherwise pass the shared rules and role file explicitly in the delegation and record that as the supported fallback, while leaving native inheritance unverified.
3. Have the reviewer write its own **Reviewer check** section in the dated report copy, or return that section verbatim for the coordinator to paste. Keep the report-copy-only write exception explicit and do not compare a checkout with shell commands during this no-command smoke.
4. Verify which Claude desktop context reading is authoritative for the main session (`/context` versus `get_usage`) and record exactly what it measures. Do not use plan quota percentages as context-window readings, and do not apply the 150k agent threshold when no agent meter is available.
5. After these bounded checks, run one real, narrow Lane B task and record whether the review, small-fix handoff and final verification gates work as written. Do not infer implementation or verification behavior from this hypothetical smoke.

**Sources checked 2026-12-29:** [S7: OpenAI Codex instructions](https://learn.chatgpt.com/docs/agent-configuration/agents-md); [S8: Claude Code overview](https://code.claude.com/docs/en/how-claude-code-works); [S9: Antigravity rules](https://antigravity.google/docs/rules/?tab=ide) and [Antigravity workflow setup](https://codelabs.developers.google.com/getting-started-agy-ide?hl=en).

### External references

- [S1: GitHub custom-agent configuration](https://docs.github.com/en/copilot/reference/custom-agents-configuration): model/tools fields, compatible aliases, prompt limit and processing.
- [S2: Creating and using Copilot CLI custom agents](https://docs.github.com/en/copilot/how-tos/copilot-cli/customize-copilot/create-custom-agents-for-cli): discovery, model configuration, strict tool lists and opt-in repository instructions for delegated agents.
- [S3: GitHub custom-instruction support matrix](https://docs.github.com/en/copilot/reference/custom-instructions-support): separate CLI, GitHub.com, VS Code and IDE-review support.
- [S4: VS Code custom-agent file reference](https://code.visualstudio.com/docs/agents/reference/custom-agent-file-reference): Claude-format paths, harness differences and configuration conversion.
- [S5: Claude subagents](https://code.claude.com/docs/en/sub-agents) and [memory/imports](https://code.claude.com/docs/en/memory): selection descriptions, selected role bodies, frontmatter and imported context.
- [S6: Claude cost and usage documentation](https://code.claude.com/docs/en/costs): cached versus fresh input, compaction, native usage displays and limits of API-equivalent price estimates.

## Appendix: earlier findings not adopted

**A. "Continuing on the recommendation can bypass the user's decision." Rejected.** The audit missed the clause in `AGENTS.md` that limits it: "the code built on the recommended option is kept cheap to change", plus the rule that an unanswered question goes into `Docs/GameDesign.md` section 15. It is also @DunderGG's own recorded decision (`Docs/DecisionLog.md`, 2026-11-13: he asked to be needed as little as possible, and "every question to @DunderGG, which stalled small tasks" is a rejected option). Pausing dependent work would increase the human input he asked to reduce. Irreversible cases (save formats, deleting without a copy, licensing) are already on the maintainer's-yes list.

**B. "The flow diagram lets the implementer and test author run in parallel." Rejected; the finding was factually wrong.** The fork in `agent-flow.puml` is between the code branch and the art branch. Inside the code branch the order is implementer, test author, code review, and the legend states the bug-fix exception. The only true remainder is the editor/build note in Fix 6.

**C. "The test author's edge-case list encourages over-testing." Rejected.** "Test the edges" is read as the edges that apply, the suite is large (394 tests) but there is no evidence it is bloated or slow, and the project rule (a test for every changed rule, a test that would have caught each bug) is the real standard. If suite run time becomes a problem, measure it first.

**D. "Trim what agents must read in `CodingGuidelines.md`." Not adopted.** The original estimate was about 12,900 tokens against about 128,000 for a first review. The full implementer read was explicitly retained after the later token audit (`Docs/Roadmap.md:84`), because a missed rule and fix round cost more. The current finding targets unnecessary starts and duplicate injection, not removal of that read (Fixes 19, 20 and 22).

**E. "Restructure the duplicated agent instructions now." Deferred.** Repeated role paragraphs are not the first cost lever. Broad extraction of root instructions was measured and deferred (`Docs/Roadmap.md:84`). Fixes 10 and 20 address missing portability behavior and an observed duplicate loading path; they do not justify an unmeasured wholesale rewrite.

**F. "The build and test ownership instruction is ambiguous about the main session." Partly rejected.** `AGENTS.md` step 6 is clear that the main session reads the log and reruns only if a fix round changed code. The real gap, who reruns after a fix round, is Fix 4.

**G. "Benchmark each model role." Replaced** by Fix 7, which uses per-agent `effort`, `maxTurns` and a single-role trial instead of a benchmark.
