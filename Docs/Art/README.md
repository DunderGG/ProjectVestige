# Art production and handoff

The [art roadmap](../ArtRoadmap.md) tracks one deliverable per ID. The [game roadmap](../Roadmap.md) owns implementation. A picture can guide a mesh, become a texture, or illustrate a post. State which before starting. Check both lists and the [archive](../ArtRoadmapArchive.md) for existing work.

## Working together

1. Read [art direction](../Design/ArtDirection.md), the linked subject brief and the relevant game design and system guides. Inspect the actual reference images. Check current work in Git and coordinate a single editor for shared files. Give a new row the next unused ART number across both lists.
2. **Planned** means dependencies remain. Mark **Ready** once the intended use, references, constraints, output and review test are clear. A current screenshot can be captured as part of production.
3. **In progress** records the owner and date beside the status. Codex makes the pictures: concept art, character and model sheets, and paintings. Claude Code makes the Blender models, materials and Unreal import from them (@DunderGG, 2027-01-02). Only one of them works on a model at a time. Both use the artist role. Start with one study at gameplay scale. Use the independent art reviewer and the [project workflow](../AgentWorkflow.md). Keep experiments in the task's scratch folder.
4. **Awaiting approval** means the reviewed candidate is ready for @DunderGG to judge visually. Show one or two screenshots from the game's normal camera alongside its reference, and for a big piece also the rough shape before the details ([who judges the look](../AgentWorkflow.md#the-flow)). Record requested revisions in the brief and return to production. **Approved** records @DunderGG's choice, date and revision. Approval applies only to that use.
5. **Ready for implementation** means another checkout can use the handoff below. Claude Code coordinates the build through the appropriate roles. Check the actual files and revision before use. If a brief is missing something, record the gap and work on independent tasks. Never infer approval from a filename.
6. **Integrated** means the consumer verified the result and @DunderGG said the in-game pictures look right. For a concept, compare the built object with the sheet at play distance. For a texture, check the import, references and in-game appearance. For standalone work, record its accepted use. Move the row to the [art archive](../ArtRoadmapArchive.md) with evidence. The game task closes separately under its usual checks. The game archive script handles only its own roadmap.

## Files and records

Keep current paths intact. Create subfolders with their first files. Group new references under `Images/ConceptArt/` by Characters, Environments, Architecture, Equipment, Brands or Interface. Use `Images/Promotional/` for publicity and `Images/Screenshots/` for captures. Keep game sources under `Art/` with the owning set (HUD, Title, Packaging, Illustrations or Interface). Imported game assets belong under `Content/Vestige/`. Use Git LFS for binaries. Never hand off a scratch-only path.

Follow [licensing](../../LICENSING.md#ai-generated-images) and [contribution rules](../../CONTRIBUTING.md). Keep original sources, tool suffix and provenance, [credits](../../CREDITS.md), [path records](../LicensingRecords.md) and applicable store disclosure. Check new tools or changed terms with @DunderGG first. Keep sensitive briefs, previews and approval notes in [spoiler documentation](../Spoilers/Art/README.md). The writer owns copy and canon.

## Brief and handoff template

Append a separate record to the subject page for each ID as it progresses. Use relative links and leave unknowns explicitly pending.

- **ID and purpose** — destination, implementation link, dependency and owner.
- **Inputs** — reference links, camera or dimensions, fixed decisions and room to vary.
- **Deliverables** — views or layers, file formats, size, transparency, intended crop and review test.
- **Revision history** — date, version, feedback, changes, artist, independent verdict and maintainer approval.
- **Handoff** — source and export links, tool and rights records, essential details, safe simplifications, build order and target asset or script.
- **Verification** — consumer, commit, evidence and remaining checks. Link back to the game task.
