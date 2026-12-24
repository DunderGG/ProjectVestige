# 20. Maps, loading screens and the main menu

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first.

**Status:** title screen and farm, no loading screen. Decided 2026-11-04: separate maps opened with `OpenLevel`, with the clock and the farm data in game-instance subsystems (built) ([Architecture.md, section 2](../Architecture.md#2-unreals-gameplay-framework-where-things-go)). Per-map HUD presentation data in `UVestigeZoneData` is built ([section 2](02-Content.md); [section 6](06-UserInterface.md)).

**References:** Epic's "Level Streaming", "World Partition", "Level Instances" and "Data Layers" pages, and the MoviePlayer loading screen; Lyra's CommonLoadingScreen plugin (a loading screen shown during map loads and while systems report they're not ready) and its front-end map.

**Rules:**

- The farm, the town and the wasteland are separate maps opened with `OpenLevel` (decision log, 2026-11-04), not streamed sublevels or World Partition. What must go on while its map is closed lives in a game-instance subsystem; a level only shows it.
- Each playable map has one `UVestigeZoneData` content asset whose soft map reference names that map. That reference is the only link between the two: the HUD finds the zone from the map it runs in (`UVestigeZoneData::FindForMap`, [section 2](02-Content.md)), so a new map needs a zone asset and no HUD Blueprint of its own. Only one zone may name a map; data validation refuses a second. A map without a zone, such as a menu, has no compass, vignette or idle texts. The asset contains no runtime state. Its static destination roster may later be filtered by the travel/world-map owner using runtime availability, but this guide does not assign that state to the map or the HUD.
- The game starts in `/Game/Maps/L_Title`. Keep the editor startup map and direct gameplay tests on `L_Farm`. Set the title map's World Settings override to `BP_TitleGameMode` so it uses the engine controller and player state, no farmer and a separate `BP_TitleHUD`. Suppress automatic pawn restart in the title mode. The global default `BP_GameMode` hard-references the gameplay Blueprints. Keep the destination farm map soft and available to cook.
- `AVestigeTitleGameMode` holds the game-instance clock for its lifetime in play and releases its own reason at teardown. Use Lyra's separate front end and menu layer (`LyraFrontendStateComponent.cpp`). One local screen needs neither an Experience nor a sign-in flow.
- **The title's picture is its own widget,** `WBP_TitleScene` (`UVestigeTitleSceneWidget`), which `AVestigeTitleHUD` adds behind the layout, so it stays in view while Settings covers the menu. It takes no input and no focus. Everything on it sits in one canvas in the painting's pixels, so it scales and crops together. A missing scene leaves a working menu.
- **The title map's world is not drawn.** The picture covers it, so while the title is shown `AVestigeTitleHUD` sets the viewport client's `bDisableWorldRendering`, and clears it in `EndPlay`, before the farm loads. The engine still clears the viewport every frame, so a missing scene shows black, not old frames. Drawing the empty world cost about 14 ms of GPU time a frame at 1920x1080 (15.04 ms drawn, 0.68 ms skipped, same session). A title that needs a 3D view must stop doing this.
- Entering the farm may wait up to 0.25 s for the [title music](14-Audio.md#title-music) to fade. The wait is a timer, never an audio callback, and the save checks run again after it.
- **Its moving parts are UI materials** driven by the material's own time: no tick, timer or animation, and no dependence on the game clock. Each has a scalar `Motion`, 0 at rest and by default. The widget sets it on every image with a material, from [reduced motion](17-Settings.md), before the first paint. A new moving part needs a material with `Motion` and a place in the canvas, not C++.
- When added, a loading screen covers map changes and stays up until the systems that load content at start (the save; the content catalogue loads before the first map, [section 2](02-Content.md)) report ready, as Lyra's loading screen waits on its "loading processors".
- Continue restores the save in the destination farm before actors begin play. New game requests a fresh farm and day-one checkpoint. Subsequent map travel keeps the in-memory state ([section 1](01-Saving.md), [Architecture.md, section 6](../Architecture.md#6-saving)).

**Pitfalls:**

- A map that hard-references every other map's content through a game mode or a Blueprint.
- Adding a widget behind another with a z-order of -1. Slate reads -1 as "on top". Number the widgets from 0.
