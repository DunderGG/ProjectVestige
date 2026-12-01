# Shared agent coordinator procedure

This is a coordinator-only reference for multi-role work, host selection and delivery. Read it when coordinating such a task; do not add it to every specialist's brief. `AGENTS.md` remains the normative project workflow and safety contract.

## Keep coordination efficient

- Work one roadmap item per session. A multi-role item uses one `Saved/AgentWork/<slug>/brief.md`; pass only that brief, the relevant role file and the latest handoff to each agent.
- Assign one writer to each shared file. Run independent preparation in parallel, but serialize Unreal builds, commandlets and editor operations.
- Collect a review's findings together and send them to the author in one fix round. Reuse the same author for a small fix round and the same reviewer for re-review. Start a fresh agent when the role or task changes, the old context is stale, or its current/latest-request active context approaches about 150,000 tokens. Never use cumulative run tokens or cache totals as a substitute for active context.
- After three rounds of disagreement, stop repeating the same positions: give the evidence and disputed point to a fresh independent reviewer. Bring decisions reserved for @DunderGG to him.
- Keep handoffs and replies short. Do not poll agents for routine status. When the main conversation's active context approaches about 200,000 tokens, finish the current step and write a handoff in the task's scratch folder before continuing in a fresh session.
- Avoid redundant verification runs. The last source/test changer owns the required final verification in `AGENTS.md`; do not launch another role just to repeat a known wrapper. A new source or test change invalidates prior verification. Documentation-only changes do not need an Unreal build.
- Use only a host-reported current context-window reading or latest-request active input for a numeric threshold. In Claude Code, `/context` is the main-session source; for an agent, use a per-agent active-context reading if the host exposes one. A transcript-derived latest request is retrospective evidence, not a live meter. Other hosts may expose different metrics or none. If the required reading is unavailable, say so and decide reuse from task continuity, context staleness and meaningful phase boundaries; do not invent a token count or restart after every small fix.
- For a multi-round fix, record the context metric and its source, or that it was unavailable, and whether the same agent instance retained its context. Unavailable metrics do not block a safe continuation of a bounded fix, but must not be reported as evidence that a numeric threshold was met.

These are context and coordination controls, not permission to skip independent review, rule tests, final verification, or any of the explicit commit gates in `AGENTS.md`.

## AI product and role capability matrix

The profile's `model` and `tools` fields are declarations, not evidence that a host selected that model or enforces the listed write boundary. A host's own permission controls are authoritative. Unknown means unverified, not supported by inference.

| Surface | Evidence from this project | What is not established |
|---|---|---|
| Claude Code on the maintainer's Windows PC | Established project runner. `CLAUDE.md` imports `AGENTS.md`; named role profiles and `.claude/settings.json` are Claude-specific. | This audit did not capture each role's effective model, tools or write restrictions, or run a permission canary through Claude Code. Role prohibitions on project edits remain behavioral unless the host enforces them. |
| Copilot App on the local checkout | On the tested 1.5.0 session, a fresh chat listed `vestige-audio-designer` under `/agent` after the YAML correction. The Fix 18 reviewer smoke reported bootstrapping `AGENTS.md`. A reviewer report write succeeded in the designated `Saved/AgentWork/` scratch folder. | Picker visibility does not prove which file supplied the role or that the role can be invoked. Effective model, permission persistence and denied-write boundaries were not exposed or tested. The scratch canary proves only that one approved scratch write worked. |
| Copilot CLI | On the installed 1.0.114 version, `copilot instruction list` showed the repository's `AGENTS.md` and `CLAUDE.md` for the main session. | The repository has no `.github/agents/` profiles; no native named-role delegation was tested. Main-session instruction discovery is not full workflow support. |
| VS Code/other IDE agents, Copilot cloud agent, GitHub web review, other remote runners | No end-to-end workflow smoke was completed for these surfaces. | Do not claim support or add host configuration until a surface is selected and its discovery, rules, permissions, review and delivery are tested. |

### Review write boundary

`vestige-reviewer` and `vestige-art-reviewer` expose shell/write tools in their profile metadata. Their no-project-edits rule is therefore a behavioral constraint, not a sandbox guarantee. The code reviewer may write only an optional report under `Saved/AgentWork/<slug>/`. The art reviewer may write inspection scripts, renders and an optional report only under that scratch path; it must not change project art or source. Neither may edit the change it reviews.

If a host cannot give a reviewer the scoped diff, the coordinator supplies the exact diff. Reviewing current file contents alone is not review of the patch. Keep the reviewer independent from the author; model diversity is not a substitute for that separation.

`.claude/settings.json` configures Claude Code only. Do not copy its permission strings into another product or grant broad shell/write access to make a smoke pass. When the host's effective permissions or approval persistence are not inspectable, record that limitation and stop visibly at a denied required operation.

## Execution and delivery contexts

| Context | Safe operating boundary |
|---|---|
| In-place Windows checkout | This is the observed workflow: work in the session-selected checkout and branch. Follow the local commit/no-push/no-PR rules in `AGENTS.md`. Build C++ only with the required UE 5.8 installation and the editor closed. |
| Isolated worktree | Not the default and no automatic delivery policy is established. Do not create one, copy changes to `main`, merge or commit from it unless the user explicitly selects that workflow and its delivery target. Preserve pending/uncommitted state when the destination is unclear. |
| Cloud clone | Unreal is unavailable, so C++ verification cannot be completed there. Do not push or open a PR. Use the cloud-to-PC transfer skill only after its full preflight succeeds; otherwise stop before Git mutation and report the missing capability. |
| Remote Windows checkout | Not yet verified for this project. Before work, confirm the exact checkout and branch, UE 5.8/build availability, reviewer access and user-approved delivery path. Do not write to another checkout merely to emulate `main`. |

## Cloud-to-PC transfer preflight

The transfer skill is for a cloud clone, not a session already on the PC. Before any Git mutation, confirm the intended delivery route and every capability it needs: readable project memory for pending patches, writable `/mnt/project-files/`, and either the online-PC path (`list_devices`, `device_commit_files` and Remote Control) or the offline path (attachment and project-memory update). Confirm the destination checkout and branch. If any required capability is missing or unclear, stop before applying, committing or formatting patches. Do not invent a substitute tool or transfer path.
