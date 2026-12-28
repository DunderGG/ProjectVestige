# 26. Buying and shops

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first.

**Status:** the stock and the buying rule were built 2026-11-22; the dispenser that steps through its shop was designed and built 2026-12-24, for [RoadmapArchive.md, 4.5](../RoadmapArchive.md#45-automation-and-selling), from [GameDesign.md, section 9](../GameDesign.md#economy) ("Buying at the farm shop"). Money is the wallet's ([section 25](25-Selling.md)); this guide adds spending to it. Stepping is the interaction system's ([section 7](07-Interaction.md)), its keys the input guide's ([section 5](05-Input.md)) and the card the UI guide's ([section 6](06-UserInterface.md)).

**References:**

- Epic's "Data Assets" and "Asset Management" pages: a `UPrimaryDataAsset` type listed in `PrimaryAssetTypesToScan` is found by its primary asset ID and cooked by its cook rule; ours are found through `UVestigeContentCatalog` ([section 2](02-Content.md)).
- Epic's "Gameplay Framework" pages (`APlayerState`): the purse and the bag are on the player state ([section 8](08-Inventory.md), [section 25](25-Selling.md)).
- Lyra (`Source/LyraGame`) has no shop or currency. What we take is its separation of definition and use, as the inventory took it: a definition asset with no runtime state (the shop's stock), and an actor that is only the place the player uses it, as the bin and the well are ([section 7](07-Interaction.md), [section 24](24-Water.md)). Its `ULyraQuickBarComponent` steps a list with a wrapping index, as the dispenser does.
- It uses only engine API the project already uses (`UPrimaryDataAsset`, `FPrimaryAssetId` with `AllowedTypes`, `UBoxComponent`, `FText::Format`). Checked in the 5.8 source: `UStaticMeshComponent::SetStaticMesh` refuses a new mesh on a component whose mobility is Static once play has begun, and `UStaticMesh::GetBoundingBox` gives the mesh's own bounds.

**What we take and what we skip:**

- **Take:** the stock as data (a shop asset listing offers, each an item ID and a price), so a new seed joins a shop without code; the buying rule as one function every shop uses; the dispenser as an interactable of the bin's family.
- **Skip:** a shop subsystem or any saved shop state (the stock is unlimited and the prices fixed, [GameDesign.md, section 9](../GameDesign.md#economy)); a shop screen and amounts ([roadmap 4.6](../Roadmap.md#46-interface-and-input)); stock limits, restocking, seasonal stock, sales and haggling; Blueprint exposure until a Blueprint caller exists; replication.

**How the parts fit:**

| Part | Kind and layer | Owns |
| --- | --- | --- |
| `UVestigeShopData` + `FVestigeShopOffer` | Primary data asset `VestigeShop` (`DA_Shop_<Name>` in `Content/Vestige/Shops`), `Content/` | A shop's stock: its offers in order, each an item ID and the price of one, and finding the offer for an item |
| `VestigeShop::Buy` + `EVestigeBuyResult` | Free function and enum, `Inventory/VestigeShop.h` | The buying rule: the bag first, then the purse, all or nothing, spend and add |
| `UVestigeWalletComponent` | Component, `Inventory/` | The purse: `SpendMoney` and `FindForPawn` serve the shop |
| `AFarmShopDispenser` | Actor (`BP_ShopDispenser_Seeds` and `BP_ShopDispenser_Machines`, one of each in `L_Farm`'s service yard), `Farming/` | Being a dispenser of one shop: which of the shop's offers it shows, stepping through them, the item in its window, offering "Buy Turnip Seeds (10)", buying through `Buy` and telling the player how it went, and what the target card says about the offer |
| `UVestigeInventoryComponent` | Component, `Inventory/` | The bag: `CanAddItem` and `AddItem` are what the rule calls |

**Rules for the stock:**

- **One asset per shop, one shop per cabinet:** `UVestigeShopData`, a `UVestigeContentData` subclass of primary asset type `VestigeShop`, scanned in `Config/DefaultGame.ini` from `/Game/Vestige/Shops` with `CookRule=AlwaysCook` and `bHasBlueprintClasses=False`, so the content catalogue loads it with the other content and `Find<UVestigeShopData>(Id)` never loads. The farm has two: `DA_Shop_Farm`, `Base.FarmShop`, the seeds; and `DA_Shop_FarmMachines`, `Base.FarmMachineShop`, the machines.
- **An offer** is `FVestigeShopOffer`: `ItemId` (`FPrimaryAssetId`, `meta = (AllowedTypes = "VestigeItem")`) and `Price` (`int32`, coins for one, `ClampMin = 1`). `Offers` is a private `TArray<FVestigeShopOffer>` (`EditDefaultsOnly`) with `GetOffers()` and `FindOffer(const FPrimaryAssetId& ItemId)`, which returns a pointer to the offer or nullptr. The order of the list is the order a later shop screen shows.
- **The offers**, all of type `VestigeItem` ([GameDesign.md, section 9](../GameDesign.md#economy)): `DA_Shop_Farm` has `Base.TurnipSeeds` 10, `Base.PotatoSeeds` 20, `Base.CabbageSeeds` 40 and `Base.CleanupCropSeeds` 15, the turnip first because a dispenser starts on its shop's first offer; `DA_Shop_FarmMachines` has `Base.Sprinkler` 500. Prices belong to each shop ([section 8](08-Inventory.md)), independently of the item's `SellPrice`.
- **Data validation** (`IsDataValid`, `WITH_EDITOR`): every offer's `ItemId` passes `UVestigeContentData::FindContentReferenceError(ItemId, UVestigeItemData::AssetType)` (set, an item, known to the Asset Manager; the fragments' check, not a second one), its `Price` is at least 1, and no item is offered twice.
- **Changing what is sold is a data change:** a new seed is one more offer in `DA_Shop_Farm`, a new machine one more in `DA_Shop_FarmMachines`; the cabinet steps through it with no Blueprint, map or code change. A pack of 5 would be a `Count` on the offer (the rule already takes a count).

**Rules for buying** (`Inventory/VestigeShop.h`, `namespace VestigeShop`):

- `EVestigeBuyResult Buy(UVestigeInventoryComponent& Inventory, UVestigeWalletComponent& Wallet, const FVestigeShopOffer& Offer, int32 Count)`, with `enum class EVestigeBuyResult : uint8 { Bought, InvalidOffer, NoRoom, NotEnoughMoney }`. It is the one place a purchase happens, for a dispenser now and a shop screen or a town shop later.
- **The checks, the first that applies:** `Count < 1` or `Price < 1` is `InvalidOffer`; `!Inventory.CanAddItem(ItemId, Count)` is `NoRoom` (also for an ID that names no item, which the inventory logs; a dispenser never gets there, since it resolved its item); a cost (`int64` `Price * Count`, never clamped) above `Wallet.GetMoney()` is `NotEnoughMoney`; past that check the cost is at most the purse, so it fits `int32`. Clamping the cost would sell an order above `MaxMoney` for `MaxMoney`. The bag comes before the purse ([GameDesign.md, section 9](../GameDesign.md#economy)). A refusal changes nothing.
- **Then spend, then add:** `Wallet.SpendMoney(static_cast<int32>(Cost))`, then `Inventory.AddItem(ItemId, Count, EVestigeAddReport::CallerSays, bOutStartedBagStack)`: `Buy` takes a last `bool* bOutStartedBagStack = nullptr` and passes it on, so the inventory says nothing of its own and the dispenser's one message says where the seeds went ([section 8](08-Inventory.md)). Both were checked, so neither fails in a single-threaded game; if the add still fails, the cost is given back with `AddMoney`, an `Error` is logged and the result is `NoRoom`, so the player never pays for nothing. There is no credit or debt.
- **Instant and free:** no stamina, no clock time, no world needed (the function takes the components), so tests call it directly.
- **Logging:** `LogVestigeInventory`, the context object the inventory: a purchase at `Log` (item, count, cost, purse after), a refusal at `Verbose`.

**Rules for spending** (added to `UVestigeWalletComponent`, [section 25](25-Selling.md)):

- `bool SpendMoney(int32 Amount)`: returns false and changes nothing for 0 or less or more than `GetMoney()`; otherwise subtracts, logs at `Verbose` and broadcasts `OnMoneyChanged`.
- `static UVestigeWalletComponent* FindForPawn(const AActor* Pawn)`, as `UVestigeInventoryComponent::FindForPawn`: the wallet on the pawn's player state, or nullptr.
- Neither is `BlueprintCallable` yet: the dispenser is C++. A Blueprint mod's shop gets them with the first such caller ([Architecture.md, section 12](../Architecture.md#12-designing-for-mods)).

**Rules for the dispenser:**

- **`AFarmShopDispenser`** (`Farming/FarmShopDispenser.h`, `UCLASS(Blueprintable)`, as `AFarmShippingBin`): a `Root` scene component; `DispenserMesh`, the cabinet (a static mesh component with its default blocking collision and no mesh in C++); `DisplayItem`, the item in the window, and `WindowLight`, the lamp that lights it (both below); and `InteractionVolume`, a box with the `VestigeInteractable` profile, overlap events off and `SetCanEverAffectNavigation(false)`. No tick.
- **One dispenser, one shop.** One private `EditDefaultsOnly` property names it: `ShopId` (`FPrimaryAssetId`, `AllowedTypes = "VestigeShop"`). A dispenser sells everything its shop offers, in the shop's order. `BP_ShopDispenser_Seeds` and `BP_ShopDispenser_Machines` (`Content/Vestige/Blueprints`, both children of the C++ class) each set `ShopId` and their brand's cabinet mesh. No content ID is in C++. Public getters: `GetShopId()` and `GetItemId()` (the item on offer now, invalid when it sells nothing).
- **Resolving, once, at `BeginPlay`:** the content catalogue's shop, and a copy of each of its offers whose item the catalogue has. An offer with an unknown item is left out with a `Warning` (`LogFarm`, naming the shop and the item) and the rest are sold. With no shop or no offer left, one `Warning` says it sells nothing, and it offers nothing all game. The data doesn't change while the game runs, so nothing is resolved again.
- **Showing an offer** (`ShowOffer(Index)`, private) happens at `BeginPlay` for the first offer and then only on a step. It sets the item (`UPROPERTY(Transient) TObjectPtr<const UVestigeItemData>`; the catalogue keeps it loaded), the prompt (`LOCTEXT "Buy {Item} ({Price})"` with the item's display name and `FText::AsNumber(Price)`: "Buy Turnip Seeds (10)"), the card's detail line and the window. The scan, five times a second, builds no text.
- **Stepping** (`Step(Interactor, Direction)`, [section 7](07-Interaction.md)): with two or more offers it shows the next (1) or the previous (-1), wrapping at both ends; with fewer it does nothing. It costs nothing and reports nothing: the window, the card and the prompt change.
- **What it remembers:** the offer's index, on the actor, for as long as the map is loaded. It isn't saved, and a farm opened from the title starts on the first offer again.
- **The option.** `GetInteractionOptions(Interactor)` adds one option when there is an offer and the interactor has both an inventory and a wallet (`FindForPawn` on each): `Text` the prompt, `Action` "Buy" (`BuyAction`, a static `FName`), `ItemId` the item on offer, and `StepText` `LOCTEXT "Change"` with two or more offers, else empty, so a cabinet with one offer shows no step hint. It is offered whatever the purse and the bag hold, so a press tells the player why it can't buy.
- **The target card** (`GetTargetCardInfo`): the name is the item's display name, so the card is titled "Turnip Seeds" or "Sprinkler" and no cabinet needs a name of its own. The details are the growing line for a seed, else empty.
- **The growing line** says when a seed grows and how long it takes ([GameDesign.md, section 9](../GameDesign.md#economy)): "Grows in spring. 10 days to ripen.", "Grows in spring and summer. ...", "Grows in spring, summer and autumn. ..." or "Grows all year. ...". `static FText FormatGrowingLine(const UFarmCropData& Crop, const FVestigeCalendar& Calendar)` builds it: the calendar's seasons that `Crop.GrowsIn` accepts, in calendar order, by `NameInSentence`; "all year" when that is every season; then the days with a plural form. For a crop whose `GetMinPlantingContamination` is above clean it starts with "Only in contaminated soil.". The crop is `UFarmSeedFragment::FindCropOf`'s and the calendar the clock's, as for planting. It states the seed's facts and never judges today's date. The selling price is never on the card.
- **The window.** `DisplayItem` is a static mesh component attached to `DispenserMesh`: mobility Movable (a Static one refuses a new mesh during play), no collision, no overlap events, no navigation effect, no shadow. `ShowOffer` gives it the item's mesh: for a seed its crop's ripe mesh (`GetGrowthLook(GetDaysToMature())`), for a placeable its placed mesh (`UFarmPlaceableFragment::GetLoadedMesh()`), else none, and the window is empty. Both are in the `Visuals` bundle the catalogue loads at the start, so a step never loads. The mesh keeps its own materials; the ripe glow stays off, since it is the field's per-instance data.
- **The window's light.** `WindowLight` is a small warm spot light (`USpotLightComponent`, 4000 K, intensity 4.5) attached to `DispenserMesh`, made in C++ so every dispenser Blueprint has it, a mod's too. It sits just inside the window's top front edge, at (36, 0, 113) cm, and points back and down at the item's middle. **Inverse Exposure Blend** is 1: the renderer divides the light by the camera's exposure, so one fixed intensity looks the same at noon and at night, with no link to the clock. **Inverse Squared Falloff** is off, with a falloff exponent of 2: the physical falloff bleached the sprinkler's blue top, 20 cm from the lamp, while the back wall stayed dark. No shadows, no bounce light (Low has none, so the levels would differ), no specular shine on the pale back wall, and it fades out between 20 and 30 m from the camera (10 and 15 m at Low and Medium, where the engine's `r.LightMaxDrawDistanceScale` is 0.5). It is shadowless because it ends before it reaches anything outside: the radius of 70 cm stops 43 cm above the ground and inside the cabinet's back, and the 45 degree half-cone is at most 50 cm to each side, short of a neighbour on a 1 m pitch. A change to the cabinet's shape, the pitch, the radius or the cone re-checks that ([section 29](29-Lighting.md#shadows)).
- **Fitting the item**, as `Art/Blender/make_shop_dispenser.py` states for both cabinets, in cm relative to the cabinet's mesh: the item's origin at (17, 0, 71.5), scaled uniformly to the largest that fits a box 44 deep (X), 58 wide (Y) and 29 high (Z), and at most 1.25. The item is measured from its origin: depth and width are twice its furthest reach in X and Y, height its reach above the origin, so a root below the origin sinks into the base. `static float GetDisplayScale(const FBox& ItemBounds)` is that rule, on `UStaticMesh::GetBoundingBox()`. The numbers are constants beside the interaction box's; a cabinet of another shape needs them as properties first.
- **Buying** (`Interact` with the `Buy` action; any other action does nothing): find the inventory and the wallet, then `VestigeShop::Buy(*Inventory, *Wallet, Offer, 1)` for the offer shown, one per press ([GameDesign.md, section 9](../GameDesign.md#economy)), and report: `Bought` → `Vestige.Feedback.Shop.Bought` with `Item` (the display name), `Count` and `Price` (the cost), or `Vestige.Feedback.Shop.BoughtIntoBag` with the same values when the buy started a stack outside the hotbar, one message per press either way; `NoRoom` → `Vestige.Feedback.Inventory.Full` (the harvest's "No room in your bag."); `NotEnoughMoney` → `Vestige.Feedback.Shop.NotEnoughMoney` with `Price` (the cost); `InvalidOffer` reports nothing (data validation refuses such an offer). The interact ability ends at once and doesn't repeat while F is held.
- **Sized for its mesh:** a 0.9 by 0.9 m cabinet, 1.5 m high, pivot on the floor at its centre, its front (the window and the slot) towards the mesh's +X, as the bin's gear plate. The box's half extents are 55 (X, front to back), 45 (Y, side to side) and 75 cm, at 75 cm up. Against the front the farmer's capsule (42 cm) keeps his centre 87 cm from the cabinet's centre and the box reaches 55, so the facing ray never starts inside it ([section 7](07-Interaction.md)); 45 to the sides is the cabinet's own width, so on a 1 m pitch the boxes of neighbours don't overlap: facing a dispenser picks it, never its neighbour, and a farmer centred on the 10 cm gap between two faces neither and gets no prompt until he steps in front of one (better than a wrong pick). Not usable at a corner, as the bin. A change to the hull (the artist's `UCX_<Mesh>_00`) re-checks these numbers.
- **Placement** in `L_Farm`'s service yard, continuing the line of the well (Y 360) and the bin (Y 600), all at X 1880, Z 0, yaw 180 so their fronts face the field: the seed dispenser at Y 900 and the machine dispenser beside it at Y 1000. That leaves 2.1 m between the bin and the first cabinet.

**Feedback** ([section 15](15-EffectsAndFeedback.md), three native tags, each a row in `DA_FeedbackResponses`; texts from [GameDesign.md, section 9](../GameDesign.md#economy)):

| Tag | Reported by | Values | Text |
| --- | --- | --- | --- |
| `Vestige.Feedback.Shop.Bought` | the dispenser | `Item`, `Count`, `Price` | Bought: {Item} ×{Count} for {Price}. |
| `Vestige.Feedback.Shop.BoughtIntoBag` | the dispenser, when the buy started a stack outside the hotbar | `Item`, `Count`, `Price` | Bought: {Item} ×{Count} for {Price}. Added to your bag. |
| `Vestige.Feedback.Shop.NotEnoughMoney` | the dispenser | `Price` | Not enough coins. This costs {Price}. |
| `Vestige.Feedback.Inventory.Full` (existing) | the harvest, and now the dispenser | | No room in your bag. |

Both successful purchase rows use `S_Shop_Purchase` as a soft 2D feedback cue; the insufficient-funds row uses `S_Shop_InsufficientFunds`; full-bag refusals remain silent ([section 14](14-Audio.md)). These assignments are in `DA_FeedbackResponses`.

The short-purse response uses the same localization key and purchase audio for all offers.

**The meshes.** `SM_ShopDispenser_SureSprout` (seeds) and `SM_ShopDispenser_Hearthwell` (machines), one cabinet shape in two brands' colours, each with one full-size box hull and an empty display window, are built by `Art/Blender/make_shop_dispenser.py` and imported by `EditorScripts/ImportProp.py`, at scale 1 and location 0. The C++ stays meshless; no `ConstructorHelpers`.

**Editor steps** (headless, the editor closed, [section 23](23-EditorScripting.md)). `EditorScripts/SetUpSeedShop.py` is idempotent, logs each fact and is the one place the shops' content is stated:

1. **`DA_Shop_Farm` and `DA_Shop_FarmMachines`** in `Content/Vestige/Shops`: ContentId, display name ("Farm Shop", "Farm Machine Shop"; set from the script, so not yet gathered for localization, and no screen shows them) and the offers above, in that order. It takes the sprinkler out of `DA_Shop_Farm` and keeps offers it doesn't know.
2. **Feedback rows** in `DA_FeedbackResponses`: the Shop rows and their texts. `Shop.Bought` and `Shop.BoughtIntoBag` play `S_Shop_Purchase`; `Shop.NotEnoughMoney` plays `S_Shop_InsufficientFunds`; the full-bag row stays silent.
3. **The step keys** ([section 5](05-Input.md)): `IA_StepNext` and `IA_StepPrevious`, their keys in `IMC_Farming` and their entries in `DA_InputConfig_Player`.
4. **`BP_ShopDispenser_Seeds` and `BP_ShopDispenser_Machines`:** `ShopId` and the brand's mesh. It fails when a mesh isn't imported.
5. **`L_Farm`:** exactly one of each at the places above: any other dispenser and any second one of either is removed, and one that was moved is put back.

**Saving.** Nothing: a purchase changes the purse (`Base.Wallet`) and the bag (`Base.Inventory`), both saved already. The shops have no state, and which offer a dispenser shows isn't saved. No save names a shop, a dispenser or its Blueprint.

**Layers.** `UVestigeShopData` is in `Content/` (a definition). `VestigeShop::Buy` is in `Inventory/`, beside the two components it joins, and may include `Content/`. The dispenser is in `Farming/` with the bin and the well, and includes `Inventory/`, `Content/`, `Interaction/`, `Time/` (the clock's calendar, for the growing line) and `Core/`.

**Performance.** No tick or timer. `BeginPlay` is one catalogue find per offer and one shown offer. A step is two or three catalogue finds, two formatted texts and one mesh change, on a press. The options cost two component lookups five times a second while the farmer is near a dispenser, and no text. A purchase is two checks, an integer and an add, on a press; the HUD rebuilds the money and bag lines on their events.

**Mods.** A mod's shop is a `DA_Shop_` asset of its own; its dispenser a Blueprint child of `AFarmShopDispenser` naming that shop and a cabinet mesh. A seed or a placeable from a mod shows in the window and on the card with no code. A mod can't yet add an offer to `Base.FarmShop` (the list is one asset), nor place a dispenser on our farm without editing the map; both wait for placing buildings ([section 16](16-PlacingAndBuilding.md)) and the mod loader ([Architecture.md, section 12](../Architecture.md#12-designing-for-mods)).

**Rejected:**

- A `BuyPrice` on `UVestigeItemData`: one price for every shop, and [section 8](08-Inventory.md) gives prices to the shop.
- The price and item on each placed dispenser only: prices scattered in a map, no list a shop screen can read, not content the Asset Manager finds.
- A shop subsystem: it would own no state (unlimited stock, nothing saved); one comes with stock limits or restocking.
- The buying rule in the wallet (it knows no items) or in the dispenser (a shop screen would copy it).
- Add, then spend: equivalent, but undoing it removes items, which can't say which stack they came from; giving coins back is exact.
- One shop for both cabinets, with a filter on the dispenser (a fragment class or an item list): the filter is a second place that decides what a cabinet sells, and a machine that isn't placeable, or a seed that is, would fall between the two.
- A kind or category on each offer: a new field for a split two assets already make.
- A dispenser per item: each new crop would need a cabinet, a Blueprint and a place in the map ([GameDesign.md, section 14](../GameDesign.md#14-decision-log), 2026-12-23).
- A shop screen now: more than four seeds need; it comes when one machine offers more than about eight ([GameDesign.md, section 9](../GameDesign.md#economy)).
- Remembering the offer in a subsystem or the save: a second owner, or a save field, for a choice two presses restore.
- Every offer's mesh as its own component, hidden until shown: components for each offer, and a mod's long list would pay for all of them.
- A display socket on the cabinet's mesh: the FBX files have none, and both cabinets share one shape.
- A starting offer index on the Blueprint: reordering the list would change it silently. The first offer is the start.

**Tests** (`Source/Vestige/Tests/`):

- `Vestige.Wallet.*`: `SpendingTakesTheAmountAndBroadcasts`, `SpendingMoreThanThePurseChangesNothing`, `ASpendOfZeroOrLessChangesNothing`, `SpendingTheWholePurseLeavesZero`, `FindForPawnFindsThePlayerStatesWallet`.
- `Vestige.Shop.*` (`Buy` on a test inventory and wallet with test items in the catalogue): `BuyingAddsTheItemAndTakesThePrice`, `ABuyCostsPriceTimesCount`, `ACostAboveThePurseLimitIsNotEnoughMoney` (price `MaxMoney`, count 2, a full purse), `AFullBagBuysNothingAndCostsNothing`, `AShortPurseBuysNothing`, `TheBagIsCheckedBeforeThePurse` (full bag and short purse is `NoRoom`), `BuyingWithExactlyThePriceLeavesZero`, `ACountOrPriceBelowOneIsInvalid`, `BuyingIntoAPartStackMergesIt`.
- `Vestige.Shop.*` with the dispenser (a test shop in the catalogue and the Blueprint farmer): `TheDispenserStartsOnItsShopsFirstOffer`, `SteppingShowsTheNextAndPreviousOfferAndWraps`, `AStepChangesThePromptTheCardAndTheWindow`, `ABuyAfterAStepBuysTheOfferShown`, `ADispenserWithOneOfferHasNoStep`, `AnOfferWithAnUnknownItemIsLeftOutAndWarns`, `ADispenserWithNothingToSellOffersNothingAndWarns`, `ANewOfferInTheShopJoinsTheDispenser`, `TheDisplayScaleIsTheLargestThatFitsAndAtMostTheMaximum`, `AnItemWithoutAMeshLeavesTheWindowEmpty`, `TheDispenserOffersBuyWithTheItemAndPrice`, `TheDispenserOffersNothingWithoutABagOrAWallet`, `BuyingIntoTheHotbarReportsTheItemCountAndPrice`, `AShortPurseReportsThePrice`, `AFullBagReportsNoRoom`, `AnotherActionAtTheDispenserDoesNothing`, `AFarmerFacingADispenserFocusesItNotItsNeighbour` (neighbours on a 1 m pitch; a farmer centred on a gap focuses neither).
- `Vestige.Shop.TheGrowingLine...`: `NamesOneSeason`, `NamesSeveralSeasonsInCalendarOrder`, `SaysAllYearForEverySeason`, `CountsOneDay`, `StartsWithTheContaminatedSoilACropNeeds`.
- `Vestige.Content.*` checks the two shops' ordered offers and positive prices, each dispenser Blueprint's shop and cabinet mesh, that every offer of both shops has a mesh for the window (`EveryOfferOfTheFarmsShopsShowsInTheWindow`), that the window's shadowless light stays off the ground and the neighbour (`TheDispensersWindowLightStaysOffTheGroundAndTheNeighbour`), that the two cabinets' cards have different titles, and duplicate offer validation. `Vestige.Level.TheFarmHasOneSeedDispenserAndOneMachineDispenser` checks the map.
- `Vestige.Smoke`, in the off-screen game: R and the D-pad step the dispenser the farmer faces, and do nothing while the bag is open.
- `Vestige.Item.ABasicCropSellsForAtLeastTwiceItsSeedPrice` checks the actual crop yield, harvest price and seed price for the three basic crops.
- `Vestige.Shop.ABuyIntoTheBagSaysItInOneMessage` uses a full hotbar and checks that the dispenser reports only `BoughtIntoBag`.
- `Vestige.UI.EveryFeedbackTagHasAResponse` lists the three tags with their values.
- `Vestige.Architecture.IncludeDirection` for the layers.

**Manual checks** (for `Docs/PlayTest.md`; the rest is automated or seen in off-screen screenshots):

- The item in the window reads at the game camera by day and at night, also while the farmer stands at the machine.
- Finding a seed with R and Q, and with the D-pad, feels natural, and the hint under the prompt is noticed without help.
- One seed per press for a usual replant of 2 to 10 seeds isn't tedious (hold to repeat is the fallback; [GameDesign.md, section 9](../GameDesign.md#economy)).

**Pitfalls:**

- Spending before checking the bag: a full bag would take the coins.
- Clamping the cost before comparing it with the purse: a big order would sell for `MaxMoney`.
- A Static `DisplayItem`: `SetStaticMesh` is refused once play has begun, and the window never changes.
- Finding the cabinet with `FindComponentByClass<UStaticMeshComponent>()`: the actor has two; find `DispenserMesh` by name.
- Building the prompt or the growing line in `GetInteractionOptions`: the scan asks five times a second.
- A content ID in C++ for the shop: it goes on the Blueprint.
- Treating a missing offer as price 0 (free): a missing offer sells nothing.
- Adding a machine to `DA_Shop_Farm`: one wrong step from a 10-coin seed to a 500-coin machine is what the two shops prevent.
- Renaming `Base.FarmShop` or the `VestigeShop` type: Blueprints name them by ID (nothing is saved with them, so no save breaks).
