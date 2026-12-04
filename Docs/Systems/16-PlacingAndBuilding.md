# 16. Placing objects and building

One of the [system guides](../Systems.md). Read [How to use this document](../Systems.md#how-to-use-this-document) first.

**Status:** one-tile farm-grid placement for the vertical slice. The sprinkler uses this placement path and the [dawn watering rules](24-Water.md#sprinklers-at-dawn).

**References:** Epic's [Asset Management](https://dev.epicgames.com/documentation/unreal-engine/asset-management-in-unreal-engine) guide and the installed UE 5.8 `Engine/World.h` and `AssetManager.cpp`. Lyra's quick bar reads an item fragment for its equipment. Vestige uses its existing instanced item fragments and keeps the placed state with the field.

**Rules**

- Placeable items use `UFarmPlaceableFragment` on `UVestigeItemData` ([section 8](08-Inventory.md)). The fragment supplies a soft mesh in the `Visuals` bundle and an optional coverage radius. Placeables that opt into dawn watering use the same radius for preview and operation. The content catalogue preloads the mesh. The base sprinkler item also supplies an inventory icon rendered from its prop geometry through the existing item icon pipeline. All placement reads already-loaded assets.
- Select the object in the hotbar and aim at the neighbouring tile. A fresh press of the existing use action offers one placement. Switching to a placeable releases held farming and restores walking speed. `UFarmPlacementComponent` follows the current inventory and targeting, verifies the held slot, and coordinates the request. `AVestigePlayerCharacter` sends the press to the appropriate component. See [input](05-Input.md).
- `UFarmField` holds a sparse map of placements keyed by tile coordinate. An unoccupied grass or empty tilled tile accepts one object and keeps its soil, water and contamination. A crop, including a withered crop, or another object blocks placement. An occupied tile blocks tilling, planting and watering. Check blocking world geometry at confirmation using the placed object's blocking profile and the mesh's simple collision bounds. A thin tolerance at the soil plane lets the supporting ground touch the object. The simple body must fit within the tile's horizontal bounds. A successful placement consumes one item from the captured slot.
- During confirmation, record occupancy before the inventory notifies its listeners. Announce placement after consumption succeeds. If consumption fails, erase the provisional entry. View listeners can then use the field and inventory together.
- `UFarmTargetHighlightComponent` shows one collisionless ghost and the footprint on the target tile, with an outline clipped to the field for items with coverage. It follows selection, target and eligibility events. An occupied target has a distinct blocked footprint. The visible ghost marks field eligibility. A transient blocker such as the farmer can still prevent confirmation. The preview hides with no target or placeable selected.
- The grid's `UFarmPlacedObjectsComponent` projects the records into collision-enabled static meshes at the grid's tile transforms. It follows placement and bulk placement-change events. On map entry it draws the existing field's records and on map exit its components and bindings end with the grid.
- The `Base.Fields` save owner stores item IDs and coordinates in the field's tagged placement array. An older record without the array has an empty array and keeps the same record version. Restore crops before placements and validate that the placeable mesh has usable simple collision. Skip and report invalid coordinates, duplicates, crops occupying the tile and content without a usable placeable definition. Developer resize keeps placements within the new bounds. The field owns the data across travel and a new game clears it. See [saving](01-Saving.md).

**Pitfalls**

- Creating previews in response to movement every frame. Reuse one ghost and its materials. Refresh bounded footprint geometry when the target changes and run world collision checks on confirmation.
- Saving the map's mesh component or actor identity. Resolve the stable item ID from the catalogue. Save the item definition after setting the fragment's mesh so the catalogue sees the bundle entry on first editor or packaged launch.
- Using the currently selected slot in an inventory callback. Validate the captured item and slot before removal and complete the field state before any inventory listener runs.
