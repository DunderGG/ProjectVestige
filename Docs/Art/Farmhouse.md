# Farmhouse

Use the [home farm plan](../Levels/HomeFarm/README.md) and [material and kit decisions](../Roadmap.md#46-interface-and-input). Measure the blockout first. Retain the footprint, threshold, window and doorway locations. Use the approved [farm view](HomeFarm.md) for context.

## ART-002 · Exterior

Paint one daylight three-quarter view and a matched night inset testing the proposed warm lamp. Keep siding, corrugated roof and trim distinct at game distance. Compare doorway visibility with the same unlit capture. The lamp remains a proposal.

## ART-003 · Interior

Once the shell is settled, show the entrance looking towards the bed and the reverse view. Mark usable floor and camera clearance. Compare worn boards and linoleum on a small inset. Keep the bed accessible. Treat extra furnishings as dressing proposals.

## ART-004 · Kit

After exterior and interior review, deliver aligned front and side elevations, rear openings and a parts sheet on a 50 cm grid. Separate wall, doorway, window, corner, floor and roof. Mark measured dimensions separately from estimates. Reconstruct one corner and a doorway from the sheet before handing off to Blender. Use the roadmap's scan sources for surfaces.

Use the [handoff record](README.md#brief-and-handoff-template) for each revision.

### ART-004 r2 · South-window plaster

@DunderGG approved the matched gameplay comparison on 2026-12-31 and asked Codex to apply it to `/Game/Maps/L_Farm`. Five south-window panels use `MI_House_InsideQuiet` as a component material override. It keeps the kit's tint and packed ARM map, softens the scan's colour contrast and halves its normal detail. The plaster on the kit meshes remains their shared default.

The branching crack to the right of the window is a separate `DecalActor` on `HomeFarm.Wall.South.2`, labelled `ART-004 South-window plaster crack`. Its material uses the approved mask at 0.43 strength and projects 8 cm deep. Hide or remove that actor in the editor to remove the local crack. Matched noon captures from the live map confirmed it reads from the 90° gameplay camera at 9.81 m and disappears when switched off.
