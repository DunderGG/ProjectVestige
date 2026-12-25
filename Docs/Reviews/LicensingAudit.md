# Licensing audit

**Reviewed:** 2026-10-26  
**Scope:** A critical review of the project's licensing documents and stated goals: accept code and creative contributions, allow the maintainer to sell ready-built copies, and prevent a closed-source fork from redistributing the covered game code. This is a document and policy audit, not legal advice or a legal opinion on enforceability.

## Finding status

✅ Done · ⚠️ Partial · 🔴 Open · ⏸️ Deferred

Update this table when a finding changes status. The review below preserves the original findings and dated updates.

| Finding | Status | Follow-up |
| --- | --- | --- |
| [LIC-09 · The Unreal/platform permission's scope and source obligations need specialist validation](#lic-09--the-unrealplatform-permissions-scope-and-source-obligations-need-specialist-validation) | 🔴 Open | An AI read the public sources on 2026-12-24 in place of a specialist. [Its findings and the open questions](../../LICENSING.md#what-we-checked-and-what-we-dont-know) replace the lawyer's check. This includes the permission checks under [LIC-03](#lic-03--the-additional-gpl-section-7-permission-is-not-included-in-the-gpl-license-file) and [LIC-10](#lic-10--gpl-versioning-and-the-gpl-30-or-later-claim-need-consistency-checks). |
| [LIC-03 · The additional GPL section 7 permission is not included in the GPL license file](#lic-03--the-additional-gpl-section-7-permission-is-not-included-in-the-gpl-license-file) | ⚠️ Partial | The separate permission file is in place. The remaining scope check is part of [LIC-09](#lic-09--the-unrealplatform-permissions-scope-and-source-obligations-need-specialist-validation). |
| [LIC-10 · GPL versioning and the “GPL-3.0-or-later” claim need consistency checks](#lic-10--gpl-versioning-and-the-gpl-30-or-later-claim-need-consistency-checks) | ⚠️ Partial | The repository wording is consistent. The remaining GPL version check is part of [LIC-09](#lic-09--the-unrealplatform-permissions-scope-and-source-obligations-need-specialist-validation). |
| [LIC-01 · CC BY-NC-SA directly restricts public commercial use of the game assets](#lic-01--cc-by-nc-sa-directly-restricts-public-commercial-use-of-the-game-assets) | ✅ Done | Archived: [resolved finding LIC-01](ResolvedFindingsArchive.md) |
| [LIC-02 · Contributor terms may authorize the maintainer to relicense work under proprietary terms](#lic-02--contributor-terms-may-authorize-the-maintainer-to-relicense-work-under-proprietary-terms) | ✅ Done | Archived: [resolved finding LIC-02](ResolvedFindingsArchive.md) |
| [LIC-04 · “By submitting, you agree” is not a robustly specified consent process](#lic-04--by-submitting-you-agree-is-not-a-robustly-specified-consent-process) | ✅ Done | Archived: [resolved finding LIC-04](ResolvedFindingsArchive.md) |
| [LIC-05 · The contributor's public license and private grant are not clearly reconciled](#lic-05--the-contributors-public-license-and-private-grant-are-not-clearly-reconciled) | ✅ Done | Archived: [resolved finding LIC-05](ResolvedFindingsArchive.md) |
| [LIC-06 · “Open,” “open source,” “official build” and commercial redistribution are ambiguous](#lic-06--open-open-source-official-build-and-commercial-redistribution-are-ambiguous) | ✅ Done | Archived: [resolved finding LIC-06](ResolvedFindingsArchive.md) |
| [LIC-07 · Code/asset boundaries and included third-party material need a maintained inventory](#lic-07--codeasset-boundaries-and-included-third-party-material-need-a-maintained-inventory) | ✅ Done | Archived: [resolved finding LIC-07](ResolvedFindingsArchive.md) |
| [LIC-08 · “Compatible license” is not defined for incoming art and code](#lic-08--compatible-license-is-not-defined-for-incoming-art-and-code) | ✅ Done | Archived: [resolved finding LIC-08](ResolvedFindingsArchive.md) |

## Executive assessment

**Overall: 3/10.** The project has made a serious effort to identify separate code, asset and Epic-material licenses, and it recognizes that Unreal Engine needs a special GPL permission. However, the current terms do not cleanly express the stated goals. The code is GPL-licensed, which permits commercial redistribution when GPL obligations are met; the assets are CC BY-NC-SA, which restricts commercial use by the public; and the contributor terms separately give the maintainer broad rights to sublicense contributions under other terms.

As written, it is not accurate to summarize the whole project as simply “open source.” The code has a copyleft open-source license; the art and other non-code material have a noncommercial license. Nor is the policy as written a simple guarantee that nobody can ever make a closed-source version: the contributor grant gives the maintainer rights to relicense contributions, while the treatment of template material and the scope of the Unreal linking permission need careful handling.

Scores use a 1–10 scale: 1 means materially conflicting or unclear; 5 means a plausible direction with significant unresolved policy/legal details; 10 means clear, internally consistent terms reviewed for the intended distribution model.

| Area | Score | Assessment |
|---|---:|---|
| Fit with open-source contribution goals | 4/10 | Code is copyleft; art and documentation are noncommercial, so the repository as a whole is not open for all uses. |
| Permission to sell official builds | 5/10 | A separate maintainer grant is intended to authorize this, but the public asset terms and inbound rights need a clear, durable exception. |
| Protection against closed-source forks | 4/10 | GPL is the right general mechanism for distributed covered code, but the broad maintainer sublicensing grant and unclear component boundaries weaken the stated policy. |
| Contributor consent and rights chain | 3/10 | Terms rely on submission implying agreement; scope, timing and evidence of assent are underspecified. |
| License notice and delivery | 3/10 | The GPL text is present, but the claimed section 7 permission appears only in LICENSING.md, not in LICENSE itself. |
| Third-party and Epic material boundaries | 4/10 | Some exclusions are named, but the file-level inventory and compatibility process are incomplete. |
| Clarity for distributors and storefront users | 3/10 | The plain-language summary conflicts with the licenses' different permissions and does not explain source delivery obligations in enough detail. |
| Legal readiness | 2/10 | The model is complex (GPL + linking permission + CC-NC-SA + individual contributor license); it warrants specialist review before public release or store distribution. |

## Goal-by-goal assessment

### 1. Anyone can contribute code or art

**Partially supported, with material conditions.** The contribution guide welcomes code and creative work and proposes inbound license terms. But art and “everything else” are under CC BY-NC-SA, which does not grant the public general commercial-use rights. The contributor must also have authority to give both the repository license and the maintainer's additional commercial sublicense. The documents do not define a clear intake process for contributors who cannot or do not want to accept both grants.

### 2. The maintainer can sell ready-built copies

**The intention is documented; the permissions chain needs review.** LICENSING.md says only the maintainer sells official builds and CONTRIBUTING.md requests a separate commercial license from contributors. The original copyright holder can generally grant permissions beyond a public license for their own work, but the document should not rely on a reader inferring how the exception interacts with the CC BY-NC-SA grant. Third-party material, template material and any contributions whose submitters did not validly accept the terms remain separate rights questions.

### 3. A fork cannot sell a closed-source version

**GPL supports this goal for covered code distributed in a derivative work, but not a ban on commercial forks generally.** GPL-3.0 permits charging money for copies; recipients of covered code must receive the GPL freedoms and applicable source. A fork may therefore be sold, but its covered GPL code cannot simply be distributed under closed-source terms.

That distinction should be made explicit: the project can require source availability and GPL rights for covered code; it cannot use GPL to prevent all commercial forks or prevent someone from independently creating a similar game without copying protected material. The separate maintainer sublicense grant is broader than the stated “no closed-source version” goal and should be resolved deliberately.

## Findings

### LIC-01 — CC BY-NC-SA directly restricts public commercial use of the game assets

Archived as [resolved finding LIC-01](ResolvedFindingsArchive.md#lic-01-cc-by-nc-sa-directly-restricts-public-commercial-use-of-the-game-assets).
### LIC-02 — Contributor terms may authorize the maintainer to relicense work under proprietary terms

Archived as [resolved finding LIC-02](ResolvedFindingsArchive.md#lic-02-contributor-terms-may-authorize-the-maintainer-to-relicense-work-under-proprietary-terms).
### LIC-03 — The additional GPL section 7 permission is not included in the GPL license file

**Severity: High**

LICENSE contains the standard GPL text. The Unreal/platform additional permission is quoted in LICENSING.md, which says it is part of the code license terms, but the permission is not appended to LICENSE or otherwise clearly attached to each covered code distribution. The template source files also carry Epic copyright notices and are explicitly excluded from the project GPL.

**Why it matters:** A source user or downstream distributor may receive or inspect LICENSE without receiving the additional permission. The statement that the code is GPL “with” this exception is only useful if the permission is granted by the relevant copyright holders and accompanies the covered work in a way that clearly identifies what it applies to. A malformed or incomplete exception could leave the Unreal combination question unresolved.

**Recommended change:** Have counsel validate the exact exception, who can grant it, its compatibility with the relevant engine/platform terms, and its scope. Put the approved additional-permission text next to the GPL terms and add clear notices to covered source files or a consistent project-level licensing manifest. Do not assume one web page cures missing notices in downstream source archives.

### LIC-04 — “By submitting, you agree” is not a robustly specified consent process

Archived as [resolved finding LIC-04](ResolvedFindingsArchive.md#lic-04-by-submitting-you-agree-is-not-a-robustly-specified-consent-process).
### LIC-05 — The contributor's public license and private grant are not clearly reconciled

Archived as [resolved finding LIC-05](ResolvedFindingsArchive.md#lic-05-the-contributors-public-license-and-private-grant-are-not-clearly-reconciled).
### LIC-06 — “Open,” “open source,” “official build” and commercial redistribution are ambiguous

Archived as [resolved finding LIC-06](ResolvedFindingsArchive.md#lic-06-open-open-source-official-build-and-commercial-redistribution-are-ambiguous).
### LIC-07 — Code/asset boundaries and included third-party material need a maintained inventory

Archived as [resolved finding LIC-07](ResolvedFindingsArchive.md#lic-07-codeasset-boundaries-and-included-third-party-material-need-a-maintained-inventory).
### LIC-08 — “Compatible license” is not defined for incoming art and code

Archived as [resolved finding LIC-08](ResolvedFindingsArchive.md#lic-08-compatible-license-is-not-defined-for-incoming-art-and-code).
### LIC-09 — The Unreal/platform permission's scope and source obligations need specialist validation

**Severity: High**

The proposed permission covers combinations with Unreal Engine and “libraries and SDKs of a game distribution platform or console” and excludes those components from Corresponding Source. This is a custom GPL exception with a broad, important effect; the documents state that it is needed, but do not show that it has been reviewed against GPLv3 section 7, Unreal's EULA, platform/console SDK terms, or the exact source-distribution model.

**Why it matters:** The exception must be both effective for the intended combination and narrow enough not to exempt FarmSim's own code. Console and storefront SDK terms can impose redistribution or confidentiality constraints, and those obligations must not conflict with GPL obligations for the covered FarmSim code.

**Recommended change:** Obtain review from counsel experienced with GPL and Unreal distribution before publishing or selling builds. Validate each target platform separately, document which SDK files are excluded and which FarmSim source remains available, and avoid claiming that one general permission automatically handles every console/store.

### LIC-10 — GPL versioning and the “GPL-3.0-or-later” claim need consistency checks

**Severity: Medium**

LICENSING.md and the README identify code as GPL-3.0-or-later, but CONTRIBUTING.md describes it as GPL-3.0 without consistently saying “or later.” The supplied LICENSE file is the standard GPLv3 text and does not itself select the project's application version in the excerpts reviewed; the custom permission also does not clearly say how it applies if a recipient elects a later GPL version.

**Why it matters:** Users need to know which license version governs each contribution and whether the additional permission follows later versions. This becomes especially important when the exception is the reason a user believes Unreal distribution is allowed.

**Recommended change:** Use one precise designation everywhere, add an SPDX-style identifier and copyright/license notice for each project-authored code file, and specify whether the additional permission applies with GPLv3 only or with later GPL versions too. Have counsel review version interaction.

## Recommended correction order

1. Decide and document the actual policy for commercial asset use and official-build exceptions (LIC-01, LIC-05, LIC-06).
2. Resolve whether any party—including the maintainer—may distribute a closed-source version, then narrow the contributor sublicense grant accordingly (LIC-02).
3. Have the custom GPL/Unreal/platform permission reviewed and attach it correctly to the covered code (LIC-03, LIC-09, LIC-10).
4. Establish a recorded contributor acceptance process before relying on the additional commercial grant (LIC-04).
5. Build a provenance/licensing manifest and a clear incoming-material clearance policy (LIC-07, LIC-08).

## Review limits

This audit compares the checked-in license and contribution documents with the stated goals. It does not establish whether a particular contributor accepted terms, whether FarmSim has sufficient rights to any individual asset, or whether the proposed exception is legally effective. It is not a substitute for legal advice. Before opening the repository publicly, accepting external contributions, or distributing paid builds, obtain specialist review of the complete rights chain and platform-specific obligations.

## Status (2026-10-28)

Changes made in response to this audit. None of them replaces a lawyer's check. Since 2026-12-24 the questions it would have settled are listed as open in [LICENSING.md](../../LICENSING.md#what-we-checked-and-what-we-dont-know).

| Finding | Status | What changed |
|---|---|---|
| LIC-01 | Addressed | Kept CC BY-NC-SA 4.0 for assets on purpose. `LICENSING.md` now says plainly that commercial asset use is reserved to the maintainer, that forks may sell GPL code but not the assets, and no longer calls the whole repository "open". |
| LIC-02 | Addressed | @DunderGG chose the narrow grant. Contributor terms (version 2) let the maintainer use contributions in official builds and accept store terms, but official builds keep their code under the GPL, so nobody (the maintainer included) can make a closed-source version. |
| LIC-03 | Addressed, needs legal review | The additional permission is now in `LICENSE-EXCEPTION.txt` next to `LICENSE`, with a scope section. Our source files carry a copyright line and SPDX identifier pointing to it. |
| LIC-04 | Addressed | Contributions are accepted only as pull requests; issues and ideas are not contributions. The PR template has a terms checkbox naming the terms version; PRs merge only when it is ticked, and the PR is the record. |
| LIC-05 | Addressed | `LICENSING.md` and the contributor terms state the public grant and the maintainer's grant separately, including what it covers (stores, consoles, porting studios and publishers working for him) and what license applies to code and assets in an official build. |
| LIC-06 | Addressed | New summary distinguishes free code, non-commercial assets and official builds; explains that the GPL allows selling copies and that building from source is legal. |
| LIC-07 | Addressed | `Docs/LicensingRecords.md` (in `LICENSING.md` until 2026-12-25) has a path-level table (copyright holder, license, origin, whether it ships) that must be updated with new folders or third-party files; mixed-origin template files are marked. How the `Images/*-CGPT.png` images were made is still to be recorded. |
| LIC-08 | Addressed | `CONTRIBUTING.md` lists accepted and rejected licenses for code, assets and docs (no third-party GPL/LGPL code, nothing NC/ND/BY-SA), requires source and license per file in the PR and `CREDITS.md`, and treats AI-generated material as third-party. |
| LIC-09 | Open | Needs a lawyer experienced with the GPL and Unreal Engine, and a check of each store and console's terms before release there. Since 2026-12-24 an open question in `LICENSING.md`, with the point it must be settled before. |
| LIC-10 | Addressed, needs legal review | "GPL-3.0-or-later" used everywhere; the permission states it applies with later GPL versions too; SPDX identifiers added. |
