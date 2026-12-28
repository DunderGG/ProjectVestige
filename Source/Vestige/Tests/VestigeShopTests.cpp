// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/ActorTestSpawner.h"
#include "Components/StaticMeshComponent.h"
#include "Content/FarmCropData.h"
#include "Content/FarmSeedFragment.h"
#include "Content/VestigeCalendar.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeShopData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "CQTest.h"
#include "Engine/StaticMesh.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmShopDispenser.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/VestigeInteractionComponent.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Inventory/VestigeShop.h"
#include "Inventory/VestigeWalletComponent.h"
#include "Player/VestigePlayerCharacter.h"
#include "Player/VestigePlayerState.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeFeedbackResponses.h"
#include "UI/VestigeHUD.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeShopTests
{
	const TCHAR* const PlayerStatePath = TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C");
	const TCHAR* const FarmerPath = TEXT("/Game/Vestige/Blueprints/BP_PlayerCharacter.BP_PlayerCharacter_C");
	const TCHAR* const GameModePath = TEXT("/Game/Vestige/Blueprints/BP_GameMode.BP_GameMode_C");

	/** The buying rule (VestigeShop::Buy), the dispenser that steps through its shop and sells through it, and its card's texts. */
	TEST_CLASS(Shop, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		AVestigePlayerState* PlayerState = nullptr;
		AVestigePlayerCharacter* Farmer = nullptr;
		UVestigeWalletComponent* Wallet = nullptr;
		UVestigeInventoryComponent* Inventory = nullptr;
		TArray<FVestigeFeedbackReport> Reports;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));

			UVestigeFeedbackSubsystem* Feedback = Spawner.GetWorld().GetSubsystem<UVestigeFeedbackSubsystem>();
			ASSERT_THAT(IsNotNull(Feedback));
			Feedback->OnFeedback.AddLambda(
				[this](const FVestigeFeedbackReport& Report)
				{
					Reports.Add(Report);
				});
		}

		// ---- Setting up the rule ----

		/** A test item in the catalogue. */
		const UVestigeItemData& MakeItem(FName ContentId, int32 StackSize = 99)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(ContentId);
			Item.SetMaxStackSizeForTests(StackSize);
			Catalog->AddForTests(Item);
			return Item;
		}

		static FVestigeShopOffer MakeOffer(const UVestigeItemData& Item, int32 Price)
		{
			FVestigeShopOffer Offer;
			Offer.ItemId = Item.GetPrimaryAssetId();
			Offer.Price = Price;
			return Offer;
		}

		/** A bag of its own with Slots slots, not the player's. */
		UVestigeInventoryComponent& MakeBag(int32 Slots = 4)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeInventoryComponent* Bag = NewObject<UVestigeInventoryComponent>(&Owner);
			Bag->ResetForTests(Slots);
			return *Bag;
		}

		/** A wallet of its own holding Money, not the player's. */
		UVestigeWalletComponent& MakeWallet(int32 Money)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeWalletComponent& Purse = *NewObject<UVestigeWalletComponent>(&Owner);
			if (Money > 0)
			{
				verify(Purse.AddMoney(Money));
			}
			return Purse;
		}

		/** A bag of one slot already full of something else that doesn't stack. */
		UVestigeInventoryComponent& MakeFullBag()
		{
			UVestigeInventoryComponent& Bag = MakeBag(1);
			verify(Bag.AddItem(MakeItem(TEXT("Test.Keepsake"), 1).GetPrimaryAssetId(), 1));
			return Bag;
		}

		/** Counts the wallet's OnMoneyChanged broadcasts into Broadcasts. */
		static void CountBroadcasts(UVestigeWalletComponent& Purse, int32& Broadcasts)
		{
			Purse.OnMoneyChanged.AddLambda(
				[&Broadcasts](const FVestigeMoneyChange&)
				{
					++Broadcasts;
				});
		}

		// ---- The rule ----

		TEST_METHOD(BuyingAddsTheItemAndTakesThePrice)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(100);
			int32 Broadcasts = 0;
			CountBroadcasts(Purse, Broadcasts);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1) == EVestigeBuyResult::Bought));

			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 1));
			ASSERT_THAT(AreEqual(Purse.GetMoney(), 90));
			ASSERT_THAT(AreEqual(Broadcasts, 1));
		}

		TEST_METHOD(ABuyCostsPriceTimesCount)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(100);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 20), 3) == EVestigeBuyResult::Bought));

			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 3));
			ASSERT_THAT(AreEqual(Purse.GetMoney(), 40));
		}

		TEST_METHOD(ACostAboveThePurseLimitIsNotEnoughMoney)
		{
			// Twice the limit doesn't fit an int32 clamped or not; clamped, a full purse would pay for it.
			const UVestigeItemData& Gem = MakeItem(TEXT("Test.Gem"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(VestigeWallet::MaxMoney);

			ASSERT_THAT(
				IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Gem, VestigeWallet::MaxMoney), 2) == EVestigeBuyResult::NotEnoughMoney));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), VestigeWallet::MaxMoney));
			ASSERT_THAT(AreEqual(Bag.GetItemCount(Gem.GetPrimaryAssetId()), 0));
		}

		TEST_METHOD(AFullBagBuysNothingAndCostsNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeFullBag();
			UVestigeWalletComponent& Purse = MakeWallet(100);
			int32 Broadcasts = 0;
			CountBroadcasts(Purse, Broadcasts);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1) == EVestigeBuyResult::NoRoom));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), 100));
			ASSERT_THAT(AreEqual(Broadcasts, 0));
			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 0));
		}

		TEST_METHOD(AShortPurseBuysNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(9);
			int32 Broadcasts = 0;
			CountBroadcasts(Purse, Broadcasts);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1) == EVestigeBuyResult::NotEnoughMoney));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), 9));
			ASSERT_THAT(AreEqual(Broadcasts, 0));
			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 0));
		}

		TEST_METHOD(TheBagIsCheckedBeforeThePurse)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeFullBag();
			UVestigeWalletComponent& Purse = MakeWallet(0);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1) == EVestigeBuyResult::NoRoom));
		}

		TEST_METHOD(BuyingWithExactlyThePriceLeavesZero)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(40);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 40), 1) == EVestigeBuyResult::Bought));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), 0));
			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 1));
		}

		TEST_METHOD(ACountOrPriceBelowOneIsInvalid)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(100);
			int32 Broadcasts = 0;
			CountBroadcasts(Purse, Broadcasts);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 0) == EVestigeBuyResult::InvalidOffer));
			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), -2) == EVestigeBuyResult::InvalidOffer));
			// A missing price is never "free".
			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 0), 1) == EVestigeBuyResult::InvalidOffer));
			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, -5), 1) == EVestigeBuyResult::InvalidOffer));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), 100));
			ASSERT_THAT(AreEqual(Broadcasts, 0));
			ASSERT_THAT(AreEqual(Bag.GetItemCount(Seeds.GetPrimaryAssetId()), 0));
		}

		TEST_METHOD(BuyingIntoAPartStackMergesIt)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"), 10);
			UVestigeInventoryComponent& Bag = MakeBag();
			ASSERT_THAT(IsTrue(Bag.AddItem(Seeds.GetPrimaryAssetId(), 3)));
			UVestigeWalletComponent& Purse = MakeWallet(100);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 2) == EVestigeBuyResult::Bought));

			const TArray<FVestigeInventorySlot>& Slots = Bag.GetSlots();
			ASSERT_THAT(IsTrue(Slots[0].Item == &Seeds));
			ASSERT_THAT(AreEqual(Slots[0].Count, 5));
			ASSERT_THAT(AreEqual(Slots[1].Count, 0));
		}

		TEST_METHOD(AnItemThatDoesNotExistIsNoRoomAndCostsNothing)
		{
			UVestigeInventoryComponent& Bag = MakeBag();
			UVestigeWalletComponent& Purse = MakeWallet(100);
			FVestigeShopOffer Offer;
			Offer.ItemId = FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Gone.Seeds"));
			Offer.Price = 10;
			TestRunner->AddExpectedMessagePlain(TEXT("No item has the ID"), ELogVerbosity::Warning);

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, Offer, 1) == EVestigeBuyResult::NoRoom));

			ASSERT_THAT(AreEqual(Purse.GetMoney(), 100));
		}

		TEST_METHOD(ABuyThatStartsABagStackTellsItsCallerAndSaysNothingItself)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			const UVestigeItemData& Keepsake = MakeItem(TEXT("Test.Keepsake"), 1);
			UVestigeInventoryComponent& Bag = MakeBag(12);
			FVestigeInventorySaveData Full;
			for (int32 Slot = 0; Slot < Bag.GetHotbarSlotCount(); ++Slot)
			{
				Full.Slots.Add({Slot, Keepsake.GetContentId(), 1});
			}
			verify(Bag.RestoreFromSaveData(Full) == 0);
			UVestigeWalletComponent& Purse = MakeWallet(100);
			bool bStartedBagStack = false;

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1, &bStartedBagStack) == EVestigeBuyResult::Bought));

			// The dispenser says the buy in one message of its own, so the inventory's "added to your bag" stays quiet.
			ASSERT_THAT(IsTrue(bStartedBagStack));
			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
		}

		TEST_METHOD(ABuyIntoTheHotbarDoesNotStartABagStack)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Test.Seeds"));
			UVestigeInventoryComponent& Bag = MakeBag(12);
			UVestigeWalletComponent& Purse = MakeWallet(100);
			bool bStartedBagStack = true;

			ASSERT_THAT(IsTrue(VestigeShop::Buy(Bag, Purse, MakeOffer(Seeds, 10), 1, &bStartedBagStack) == EVestigeBuyResult::Bought));

			ASSERT_THAT(IsFalse(bStartedBagStack));
		}

		// ---- The dispenser ----

		/** A BP_PlayerState in play with a controller that has it, and the Blueprint farmer it possesses. */
		void SetUpPlayer()
		{
			UClass* PlayerStateClass = LoadClass<AVestigePlayerState>(nullptr, PlayerStatePath);
			check(PlayerStateClass);
			PlayerState = &Spawner.SpawnActor<AVestigePlayerState>(FActorSpawnParameters(), PlayerStateClass);
			PlayerState->DispatchBeginPlay();
			Wallet = PlayerState->GetWallet();
			Inventory = PlayerState->GetInventory();
			check(Wallet);
			check(Inventory);

			APlayerController& Controller = Spawner.SpawnActor<APlayerController>();
			Controller.PlayerState = PlayerState;
			// The farmer's facing comes from the farm grid, so the grid is in play before he is.
			Spawner.SpawnActor<AFarmGrid>().DispatchBeginPlay();
			UClass* FarmerClass = LoadClass<AVestigePlayerCharacter>(nullptr, FarmerPath);
			check(FarmerClass);
			Farmer = &Spawner.SpawnActor<AVestigePlayerCharacter>(FActorSpawnParameters(), FarmerClass);
			Farmer->DispatchBeginPlay();
			Controller.Possess(Farmer);
			Farmer->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}

		static FPrimaryAssetId FarmShopId() { return FPrimaryAssetId(UVestigeShopData::AssetType, TEXT("Base.FarmShop")); }
		static FPrimaryAssetId MachineShopId() { return FPrimaryAssetId(UVestigeShopData::AssetType, TEXT("Base.FarmMachineShop")); }
		static FPrimaryAssetId ItemId(const TCHAR* ContentId) { return FPrimaryAssetId(UVestigeItemData::AssetType, ContentId); }

		int32 GetShopPrice(const FPrimaryAssetId& OfferedItem, const FPrimaryAssetId& ShopOfItem = FarmShopId()) const
		{
			const UVestigeShopData* ShopData = Catalog->Find<UVestigeShopData>(ShopOfItem);
			const FVestigeShopOffer* Offer = ShopData ? ShopData->FindOffer(OfferedItem) : nullptr;
			if (!Offer || Offer->Price < 1)
			{
				TestRunner->AddError(FString::Printf(TEXT("Missing or invalid shop price for %s"), *OfferedItem.ToString()));
				return 1;
			}
			return Offer->Price;
		}

		/** A test item in the catalogue with a name the prompt and the card can show. */
		const UVestigeItemData& MakeNamedItem(FName ContentId, const TCHAR* Name)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(ContentId);
			Item.SetDisplayNameForTests(FText::FromString(Name));
			Catalog->AddForTests(Item);
			return Item;
		}

		/** A test shop in the catalogue with these offers, in this order. */
		FPrimaryAssetId MakeShop(FName ContentId, const TArray<FVestigeShopOffer>& Offers)
		{
			UVestigeShopData& Shop = Spawner.SpawnObject<UVestigeShopData>();
			Shop.SetContentIdForTests(ContentId);
			for (const FVestigeShopOffer& Offer : Offers)
			{
				Shop.AddOfferForTests(Offer);
			}
			Catalog->AddForTests(Shop);
			return Shop.GetPrimaryAssetId();
		}

		/** A shop of three test items: Alpha for 3, Beta for 5 and Gamma for 7. */
		FPrimaryAssetId MakeThreeOfferShop()
		{
			return MakeShop(TEXT("Test.Shop"),
				{MakeOffer(MakeNamedItem(TEXT("Test.Alpha"), TEXT("Alpha")), 3),
					MakeOffer(MakeNamedItem(TEXT("Test.Beta"), TEXT("Beta")), 5),
					MakeOffer(MakeNamedItem(TEXT("Test.Gamma"), TEXT("Gamma")), 7)});
		}

		/** A dispenser of the C++ class selling ShopOfDispenser, in play at Location facing -X, as in L_Farm. */
		AFarmShopDispenser& PlaceDispenser(
			const FPrimaryAssetId& ShopOfDispenser = FarmShopId(), const FVector& Location = FVector(1880.f, 900.f, 0.f))
		{
			AFarmShopDispenser& Dispenser = Spawner.SpawnActor<AFarmShopDispenser>();
			Dispenser.SetShopForTests(ShopOfDispenser);
			Dispenser.SetActorLocationAndRotation(Location, FRotator(0.f, 180.f, 0.f));
			Dispenser.DispatchBeginPlay();
			return Dispenser;
		}

		/** The component that shows the item in the cabinet's window. */
		static const UStaticMeshComponent* FindWindow(const AFarmShopDispenser& Dispenser)
		{
			TInlineComponentArray<UStaticMeshComponent*> Meshes(&Dispenser);
			for (const UStaticMeshComponent* Mesh : Meshes)
			{
				if (Mesh->GetFName() == TEXT("DisplayItem"))
				{
					return Mesh;
				}
			}
			return nullptr;
		}

		static void Step(AFarmShopDispenser& Dispenser, int32 Direction)
		{
			IVestigeInteractable::Execute_Step(&Dispenser, nullptr, Direction);
		}

		/** The prompt of the dispenser's one option, or "" when it offers nothing. */
		FString Prompt(AFarmShopDispenser& Dispenser) const
		{
			const TArray<FVestigeInteractionOption> Options = GetOptions(Dispenser, Farmer);
			return Options.Num() == 1 ? Options[0].Text.ToString() : FString();
		}

		static FString CardName(AFarmShopDispenser& Dispenser)
		{
			FText Name;
			FText Details;
			IVestigeInteractable::Execute_GetTargetCardInfo(&Dispenser, nullptr, FVestigeInteractionOption(), Name, Details);
			return Name.ToString();
		}

		static FString CardDetails(AFarmShopDispenser& Dispenser)
		{
			FText Name;
			FText Details;
			IVestigeInteractable::Execute_GetTargetCardInfo(&Dispenser, nullptr, FVestigeInteractionOption(), Name, Details);
			return Details.ToString();
		}

		/** The crop the seed item plants, from the catalogue. */
		const UFarmCropData* CropOfSeed(const TCHAR* SeedId) const
		{
			return UFarmSeedFragment::FindCropOf(Catalog->Find<UVestigeItemData>(ItemId(SeedId)), Catalog);
		}

		static TArray<FVestigeInteractionOption> GetOptions(AFarmShopDispenser& Dispenser, AActor* Interactor)
		{
			TArray<FVestigeInteractionOption> Options;
			IVestigeInteractable::Execute_GetInteractionOptions(&Dispenser, Interactor, Options);
			return Options;
		}

		void Press(AFarmShopDispenser& Dispenser, FName Action = AFarmShopDispenser::BuyAction)
		{
			FVestigeInteractionOption Option;
			Option.Action = Action;
			IVestigeInteractable::Execute_Interact(&Dispenser, Farmer, Option);
		}

		/** Restores the player's bag to exactly these slots, as loading a save does. */
		void SetBag(TArray<FVestigeInventorySlotSaveData> Slots)
		{
			FVestigeInventorySaveData Bag;
			Bag.Slots = MoveTemp(Slots);
			verify(Inventory->RestoreFromSaveData(Bag) == 0);
		}

		/** Fills every hotbar slot of the player's bag with a hoe, so a buy starts its stack in the bag rows. */
		void FillTheHotbar()
		{
			TArray<FVestigeInventorySlotSaveData> Slots;
			for (int32 Slot = 0; Slot < Inventory->GetHotbarSlotCount(); ++Slot)
			{
				Slots.Add({Slot, TEXT("Base.Hoe"), 1});
			}
			SetBag(MoveTemp(Slots));
		}

		/** Fills every slot of the player's bag with a hoe, which doesn't stack. */
		void FillBag()
		{
			TArray<FVestigeInventorySlotSaveData> Slots;
			for (int32 Slot = 0; Slot < Inventory->GetSlots().Num(); ++Slot)
			{
				Slots.Add({Slot, TEXT("Base.Hoe"), 1});
			}
			SetBag(MoveTemp(Slots));
		}

		/** Empties the player's purse and puts Money in it. */
		void SetMoney(int32 Money)
		{
			if (Wallet->GetMoney() > 0)
			{
				verify(Wallet->SpendMoney(Wallet->GetMoney()));
			}
			if (Money > 0)
			{
				verify(Wallet->AddMoney(Money));
			}
		}

		static int32 GetIntArgument(const FVestigeFeedbackReport& Report, const TCHAR* Name)
		{
			const FFormatArgumentValue* Value = Report.Arguments.Find(Name);
			return Value ? static_cast<int32>(Value->GetIntValue()) : INDEX_NONE;
		}

		TEST_METHOD(TheDispenserOffersBuyWithTheItemAndPrice)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			const int32 Price = GetShopPrice(ItemId(TEXT("Base.TurnipSeeds")));
			// Offered whatever the purse holds, so a press can say why nothing is bought.
			SetMoney(0);

			const TArray<FVestigeInteractionOption> Options = GetOptions(Dispenser, Farmer);

			ASSERT_THAT(AreEqual(Options.Num(), 1));
			ASSERT_THAT(IsTrue(Options[0].Action == AFarmShopDispenser::BuyAction));
			ASSERT_THAT(IsFalse(Options[0].bHasLocation));
			ASSERT_THAT(
				AreEqual(Options[0].Text.ToString(), FString::Printf(TEXT("Buy Turnip Seeds (%s)"), *FText::AsNumber(Price).ToString())));
			// The card shows the item on offer and the hint under the prompt says what stepping does.
			ASSERT_THAT(IsTrue(Options[0].ItemId == ItemId(TEXT("Base.TurnipSeeds"))));
			ASSERT_THAT(AreEqual(Options[0].StepText.ToString(), FString(TEXT("Change"))));
		}

		TEST_METHOD(TheDispenserOffersNothingWithoutABagOrAWallet)
		{
			AFarmShopDispenser& Dispenser = PlaceDispenser();

			ASSERT_THAT(IsTrue(GetOptions(Dispenser, &Spawner.SpawnActor<AActor>()).IsEmpty()));
			ASSERT_THAT(IsTrue(GetOptions(Dispenser, nullptr).IsEmpty()));
			// A pawn with no player state has neither.
			ASSERT_THAT(IsTrue(GetOptions(Dispenser, &Spawner.SpawnActor<APawn>()).IsEmpty()));
		}

		TEST_METHOD(TheDispenserStartsOnItsShopsFirstOffer)
		{
			SetUpPlayer();

			AFarmShopDispenser& Dispenser = PlaceDispenser(MakeThreeOfferShop());

			ASSERT_THAT(IsTrue(Dispenser.GetItemId() == ItemId(TEXT("Test.Alpha"))));
			ASSERT_THAT(AreEqual(Prompt(Dispenser), FString(TEXT("Buy Alpha (3)"))));
			ASSERT_THAT(AreEqual(CardName(Dispenser), FString(TEXT("Alpha"))));
		}

		TEST_METHOD(SteppingShowsTheNextAndPreviousOfferAndWraps)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser(MakeThreeOfferShop());
			const int32 Money = Wallet->GetMoney();

			// Forwards past the last offer to the first, then backwards past the first to the last.
			const TPair<int32, const TCHAR*> Steps[] = {{1, TEXT("Buy Beta (5)")}, {1, TEXT("Buy Gamma (7)")}, {1, TEXT("Buy Alpha (3)")},
				{-1, TEXT("Buy Gamma (7)")}, {-1, TEXT("Buy Beta (5)")}, {-1, TEXT("Buy Alpha (3)")}};
			for (const TPair<int32, const TCHAR*>& Entry : Steps)
			{
				Step(Dispenser, Entry.Key);
				ASSERT_THAT(AreEqual(Prompt(Dispenser), FString(Entry.Value)));
			}

			// Stepping costs nothing and says nothing.
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), Money));
			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
		}

		TEST_METHOD(AStepChangesThePromptTheCardAndTheWindow)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			const UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			const UFarmCropData* Turnip = CropOfSeed(TEXT("Base.TurnipSeeds"));
			const UFarmCropData* Potato = CropOfSeed(TEXT("Base.PotatoSeeds"));
			const UStaticMeshComponent* Window = FindWindow(Dispenser);
			ASSERT_THAT(IsTrue(Clock && Turnip && Potato && Window));
			UStaticMesh* RipeTurnip = Turnip->GetGrowthLook(Turnip->GetDaysToMature()).Mesh;
			UStaticMesh* RipePotato = Potato->GetGrowthLook(Potato->GetDaysToMature()).Mesh;
			ASSERT_THAT(IsTrue(RipeTurnip && RipePotato && RipeTurnip != RipePotato));
			ASSERT_THAT(IsTrue(Window->GetStaticMesh() == RipeTurnip));

			Step(Dispenser, 1);

			const int32 Price = GetShopPrice(ItemId(TEXT("Base.PotatoSeeds")));
			ASSERT_THAT(AreEqual(Prompt(Dispenser), FString::Printf(TEXT("Buy Potato Seeds (%s)"), *FText::AsNumber(Price).ToString())));
			ASSERT_THAT(IsTrue(GetOptions(Dispenser, Farmer)[0].ItemId == ItemId(TEXT("Base.PotatoSeeds"))));
			ASSERT_THAT(AreEqual(CardName(Dispenser), FString(TEXT("Potato Seeds"))));
			ASSERT_THAT(AreEqual(CardDetails(Dispenser), AFarmShopDispenser::FormatGrowingLine(*Potato, Clock->GetCalendar()).ToString()));
			ASSERT_THAT(IsTrue(CardDetails(Dispenser).StartsWith(TEXT("Grows "))));
			// The window: the ripe crop, standing on the window's floor at the scale that fits it, with nothing to bump into.
			ASSERT_THAT(IsTrue(Window->GetStaticMesh() == RipePotato));
			ASSERT_THAT(IsNear(Window->GetRelativeScale3D().X,
				static_cast<double>(AFarmShopDispenser::GetDisplayScale(RipePotato->GetBoundingBox())), 0.001));
			ASSERT_THAT(IsTrue(Window->GetRelativeLocation().Equals(FVector(17.0, 0.0, 71.5))));
			ASSERT_THAT(IsTrue(Window->GetCollisionEnabled() == ECollisionEnabled::NoCollision));
		}

		TEST_METHOD(ABuyAfterAStepBuysTheOfferShown)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			SetBag({});
			const FPrimaryAssetId Cabbage = ItemId(TEXT("Base.CabbageSeeds"));
			const int32 Price = GetShopPrice(Cabbage);
			SetMoney(Price);

			Step(Dispenser, 1);
			Step(Dispenser, 1);
			Press(Dispenser);

			ASSERT_THAT(AreEqual(Inventory->GetItemCount(Cabbage), 1));
			ASSERT_THAT(AreEqual(Inventory->GetItemCount(ItemId(TEXT("Base.TurnipSeeds"))), 0));
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), 0));
		}

		TEST_METHOD(ADispenserWithOneOfferHasNoStep)
		{
			SetUpPlayer();
			const UVestigeItemData& Only = MakeNamedItem(TEXT("Test.Only"), TEXT("Only"));
			AFarmShopDispenser& Dispenser = PlaceDispenser(MakeShop(TEXT("Test.Shop"), {MakeOffer(Only, 4)}));

			Step(Dispenser, 1);
			Step(Dispenser, -1);

			const TArray<FVestigeInteractionOption> Options = GetOptions(Dispenser, Farmer);
			ASSERT_THAT(AreEqual(Options.Num(), 1));
			ASSERT_THAT(IsTrue(Options[0].StepText.IsEmpty()));
			ASSERT_THAT(AreEqual(Options[0].Text.ToString(), FString(TEXT("Buy Only (4)"))));
		}

		TEST_METHOD(AnOfferWithAnUnknownItemIsLeftOutAndWarns)
		{
			SetUpPlayer();
			TestRunner->AddExpectedMessagePlain(TEXT("offers the unknown item"), ELogVerbosity::Warning);
			FVestigeShopOffer Gone;
			Gone.ItemId = ItemId(TEXT("Gone.Seeds"));
			Gone.Price = 1;
			AFarmShopDispenser& Dispenser = PlaceDispenser(MakeShop(TEXT("Test.Shop"),
				{Gone, MakeOffer(MakeNamedItem(TEXT("Test.Beta"), TEXT("Beta")), 5),
					MakeOffer(MakeNamedItem(TEXT("Test.Gamma"), TEXT("Gamma")), 7)}));

			for (const TCHAR* Expected : {TEXT("Buy Beta (5)"), TEXT("Buy Gamma (7)"), TEXT("Buy Beta (5)")})
			{
				ASSERT_THAT(AreEqual(Prompt(Dispenser), FString(Expected)));
				Step(Dispenser, 1);
			}
		}

		TEST_METHOD(ADispenserWithNothingToSellOffersNothingAndWarns)
		{
			SetUpPlayer();
			TestRunner->AddExpectedMessagePlain(
				TEXT("so the dispenser sells nothing"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
			TestRunner->AddExpectedMessagePlain(TEXT("offers the unknown item"), ELogVerbosity::Warning);
			FVestigeShopOffer Gone;
			Gone.ItemId = ItemId(TEXT("Gone.Seeds"));
			Gone.Price = 1;

			// The shop doesn't exist; it offers nothing; all it offers is unknown.
			AFarmShopDispenser& NoShop = PlaceDispenser(FPrimaryAssetId(UVestigeShopData::AssetType, TEXT("Gone.Shop")));
			AFarmShopDispenser& Empty = PlaceDispenser(MakeShop(TEXT("Test.Empty"), {}));
			AFarmShopDispenser& AllGone = PlaceDispenser(MakeShop(TEXT("Test.AllGone"), {Gone}));
			const int32 Before = Wallet->GetMoney();

			for (AFarmShopDispenser* Dispenser : {&NoShop, &Empty, &AllGone})
			{
				ASSERT_THAT(IsTrue(GetOptions(*Dispenser, Farmer).IsEmpty()));
				ASSERT_THAT(IsFalse(Dispenser->GetItemId().IsValid()));
				ASSERT_THAT(IsTrue(CardName(*Dispenser).IsEmpty()));
				// Stepping and pressing anyway do nothing, and a missing offer is never free.
				Step(*Dispenser, 1);
				Press(*Dispenser);
			}
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), Before));
			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
		}

		/** A seed added to a shop's data is sold by its dispenser with no Blueprint or map change. */
		TEST_METHOD(ANewOfferInTheShopJoinsTheDispenser)
		{
			SetUpPlayer();
			const FPrimaryAssetId ShopWithAnExtraOffer = MakeShop(TEXT("Test.Shop"),
				{MakeOffer(*Catalog->Find<UVestigeItemData>(ItemId(TEXT("Base.TurnipSeeds"))), 10),
					MakeOffer(MakeNamedItem(TEXT("Mod.Seeds"), TEXT("Moonflower Seeds")), 12)});
			AFarmShopDispenser& Dispenser = PlaceDispenser(ShopWithAnExtraOffer);

			Step(Dispenser, 1);

			ASSERT_THAT(AreEqual(Prompt(Dispenser), FString(TEXT("Buy Moonflower Seeds (12)"))));
		}

		TEST_METHOD(AnItemWithoutAMeshLeavesTheWindowEmpty)
		{
			const FPrimaryAssetId Mixed = MakeShop(TEXT("Test.Shop"),
				{MakeOffer(*Catalog->Find<UVestigeItemData>(ItemId(TEXT("Base.TurnipSeeds"))), 10),
					MakeOffer(MakeNamedItem(TEXT("Test.Plain"), TEXT("Plain")), 1)});
			AFarmShopDispenser& Dispenser = PlaceDispenser(Mixed);
			const UStaticMeshComponent* Window = FindWindow(Dispenser);
			ASSERT_THAT(IsNotNull(Window));
			const UStaticMesh* Turnip = Window->GetStaticMesh();
			ASSERT_THAT(IsNotNull(Turnip));

			Step(Dispenser, 1);

			ASSERT_THAT(IsNull(Window->GetStaticMesh().Get()));
			// And an item with no crop has no growing line.
			ASSERT_THAT(IsTrue(CardDetails(Dispenser).IsEmpty()));

			Step(Dispenser, 1);

			ASSERT_THAT(IsTrue(Window->GetStaticMesh() == Turnip));
		}

		TEST_METHOD(TheDisplayScaleIsTheLargestThatFitsAndAtMostTheMaximum)
		{
			// The window is 44 deep, 58 wide and 29 high, and the item stands on its origin in the middle of the floor.
			const auto Scale = [](const FVector& Min, const FVector& Max)
			{
				return AFarmShopDispenser::GetDisplayScale(FBox(Min, Max));
			};

			// Small: enlarged, but no further than 1.25.
			ASSERT_THAT(IsNear(Scale({-10, -10, 0}, {10, 10, 10}), 1.25f, 0.001f));
			// Each of depth, width and height can be what limits it.
			ASSERT_THAT(IsNear(Scale({-44, -10, 0}, {44, 10, 10}), 0.5f, 0.001f));
			ASSERT_THAT(IsNear(Scale({-10, -58, 0}, {10, 58, 10}), 0.5f, 0.001f));
			ASSERT_THAT(IsNear(Scale({-10, -10, 0}, {10, 10, 58}), 0.5f, 0.001f));
			// An off-centre mesh is measured by its furthest reach from the origin.
			ASSERT_THAT(IsNear(Scale({-44, -10, 0}, {10, 10, 10}), 0.5f, 0.001f));
			ASSERT_THAT(IsNear(Scale({-10, -10, 0}, {10, 58, 10}), 0.5f, 0.001f));
			// What is below the origin sinks into the base and doesn't count.
			ASSERT_THAT(IsNear(Scale({-22, -29, -100}, {22, 29, 29}), 1.f, 0.001f));
			// A mesh with no size is not divided by.
			ASSERT_THAT(IsNear(Scale({0, 0, 0}, {0, 0, 0}), 1.25f, 0.001f));
		}

		// ---- The growing line ----

		static constexpr const TCHAR* Spring = TEXT("Vestige.Season.Spring");
		static constexpr const TCHAR* Summer = TEXT("Vestige.Season.Summer");
		static constexpr const TCHAR* Autumn = TEXT("Vestige.Season.Autumn");
		static constexpr const TCHAR* Winter = TEXT("Vestige.Season.Winter");

		static FVestigeSeason MakeSeason(const TCHAR* TagName, const TCHAR* Name)
		{
			FVestigeSeason Season;
			Season.Tag = FGameplayTag::RequestGameplayTag(FName(TagName));
			Season.DisplayName = FText::FromString(Name);
			Season.NameInSentence = FText::FromString(FString(Name).ToLower());
			return Season;
		}

		/**
		 * The growing line of a crop of these seasons and days, whose seeds need soil contaminated at least MinContamination, in a
		 * calendar of four seasons named Alpha to Delta.
		 */
		FString GrowingLine(int32 Days, std::initializer_list<const TCHAR*> SeasonTags, int32 MinContamination = 0)
		{
			const FVestigeCalendar Calendar = FVestigeCalendar::MakeForTests(10,
				{MakeSeason(Spring, TEXT("Alpha")), MakeSeason(Summer, TEXT("Beta")), MakeSeason(Autumn, TEXT("Gamma")),
					MakeSeason(Winter, TEXT("Delta"))});
			UFarmCropData& Crop = Spawner.SpawnObject<UFarmCropData>();
			Crop.SetDaysToMatureForTests(Days);
			FGameplayTagContainer Listed;
			for (const TCHAR* SeasonTag : SeasonTags)
			{
				Listed.AddTag(FGameplayTag::RequestGameplayTag(FName(SeasonTag)));
			}
			Crop.SetSeasonsForTests(Listed);
			Crop.SetContaminationResponseForTests({1, 1, 1}, MinContamination, 0);
			return AFarmShopDispenser::FormatGrowingLine(Crop, Calendar).ToString();
		}

		TEST_METHOD(TheGrowingLineNamesOneSeason)
		{
			ASSERT_THAT(AreEqual(GrowingLine(10, {Spring}), FString(TEXT("Grows in alpha. 10\u00A0days to ripen."))));
		}

		TEST_METHOD(TheGrowingLineNamesSeveralSeasonsInCalendarOrder)
		{
			ASSERT_THAT(AreEqual(GrowingLine(4, {Summer, Spring}), FString(TEXT("Grows in alpha and beta. 4\u00A0days to ripen."))));
			ASSERT_THAT(AreEqual(
				GrowingLine(4, {Winter, Autumn, Spring}), FString(TEXT("Grows in alpha, gamma and delta. 4\u00A0days to ripen."))));
		}

		TEST_METHOD(TheGrowingLineSaysAllYearForEverySeason)
		{
			ASSERT_THAT(AreEqual(GrowingLine(5, {Spring, Summer, Autumn, Winter}), FString(TEXT("Grows all year. 5\u00A0days to ripen."))));
		}

		TEST_METHOD(TheGrowingLineCountsOneDay)
		{
			ASSERT_THAT(AreEqual(GrowingLine(1, {Spring}), FString(TEXT("Grows in alpha. 1\u00A0day to ripen."))));
			ASSERT_THAT(AreEqual(GrowingLine(1, {Spring, Summer, Autumn, Winter}), FString(TEXT("Grows all year. 1\u00A0day to ripen."))));
		}

		TEST_METHOD(TheGrowingLineStartsWithTheContaminatedSoilACropNeeds)
		{
			ASSERT_THAT(AreEqual(GrowingLine(5, {Spring, Summer, Autumn, Winter}, 1),
				FString(TEXT("Only in contaminated soil. Grows all year. 5\u00A0days to ripen."))));
			ASSERT_THAT(
				AreEqual(GrowingLine(10, {Spring}, 2), FString(TEXT("Only in contaminated soil. Grows in alpha. 10\u00A0days to ripen."))));
		}

		TEST_METHOD(BuyingIntoTheHotbarReportsTheItemCountAndPrice)
		{
			SetUpPlayer();
			const FPrimaryAssetId PotatoSeeds = ItemId(TEXT("Base.PotatoSeeds"));
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			Step(Dispenser, 1);
			SetBag({});
			const int32 Price = GetShopPrice(PotatoSeeds);
			SetMoney(Price);

			Press(Dispenser);

			// One per press.
			ASSERT_THAT(AreEqual(Inventory->GetItemCount(PotatoSeeds), 1));
			const UVestigeItemData* HeldItem = Inventory->GetItemInHand();
			ASSERT_THAT(IsNotNull(HeldItem));
			ASSERT_THAT(IsTrue(HeldItem->GetPrimaryAssetId() == PotatoSeeds));
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), 0));
			ASSERT_THAT(AreEqual(Reports.Num(), 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Shop_Bought));
			const FFormatArgumentValue* Item = Reports[0].Arguments.Find(TEXT("Item"));
			ASSERT_THAT(IsNotNull(Item));
			ASSERT_THAT(AreEqual(Item->GetTextValue().ToString(), FString(TEXT("Potato Seeds"))));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Count")), 1));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Price")), Price));
		}

		TEST_METHOD(AShortPurseReportsThePrice)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			Step(Dispenser, -1);
			Step(Dispenser, -1);
			SetBag({});
			const int32 Price = GetShopPrice(ItemId(TEXT("Base.CabbageSeeds")));
			SetMoney(Price - 1);

			Press(Dispenser);

			ASSERT_THAT(AreEqual(Wallet->GetMoney(), Price - 1));
			ASSERT_THAT(AreEqual(Inventory->GetItemCount(ItemId(TEXT("Base.CabbageSeeds"))), 0));
			ASSERT_THAT(AreEqual(Reports.Num(), 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Shop_NotEnoughMoney));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Price")), Price));
		}

		TEST_METHOD(TheSprinklerDispenserSellsOneForItsConfiguredPrice)
		{
			SetUpPlayer();
			UClass* DispenserClass = LoadClass<AFarmShopDispenser>(
				nullptr, TEXT("/Game/Vestige/Blueprints/BP_ShopDispenser_Machines.BP_ShopDispenser_Machines_C"));
			ASSERT_THAT(IsNotNull(DispenserClass));
			AFarmShopDispenser& Dispenser = Spawner.SpawnActor<AFarmShopDispenser>(FActorSpawnParameters(), DispenserClass);
			Dispenser.DispatchBeginPlay();
			const FPrimaryAssetId SprinklerId = ItemId(TEXT("Base.Sprinkler"));
			SetBag({});
			const int32 Price = GetShopPrice(SprinklerId, MachineShopId());
			SetMoney(Price);
			const TArray<FVestigeInteractionOption> Options = GetOptions(Dispenser, Farmer);
			ASSERT_THAT(AreEqual(Options.Num(), 1));
			ASSERT_THAT(
				AreEqual(Options[0].Text.ToString(), FString::Printf(TEXT("Buy Sprinkler (%s)"), *FText::AsNumber(Price).ToString())));
			// One thing on offer: no step hint, and the card is titled with the item, with no growing line.
			ASSERT_THAT(IsTrue(Options[0].StepText.IsEmpty()));
			ASSERT_THAT(AreEqual(CardName(Dispenser), FString(TEXT("Sprinkler"))));
			ASSERT_THAT(IsTrue(CardDetails(Dispenser).IsEmpty()));
			ASSERT_THAT(IsNotNull(FindWindow(Dispenser)->GetStaticMesh().Get()));

			Press(Dispenser);

			ASSERT_THAT(AreEqual(Inventory->GetItemCount(SprinklerId), 1));
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), 0));
			ASSERT_THAT(AreEqual(Reports.Num(), 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Shop_Bought));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Count")), 1));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Price")), Price));

			SetMoney(Price - 1);
			Press(Dispenser);

			ASSERT_THAT(AreEqual(Inventory->GetItemCount(SprinklerId), 1));
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), Price - 1));
			ASSERT_THAT(AreEqual(Reports.Num(), 2));
			ASSERT_THAT(IsTrue(Reports[1].Tag == VestigeGameplayTags::Feedback_Shop_NotEnoughMoney));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[1], TEXT("Price")), Price));
		}

		TEST_METHOD(AFullBagReportsNoRoom)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			FillBag();
			// A short purse too: the bag is what the player is told about.
			SetMoney(0);

			Press(Dispenser);

			ASSERT_THAT(AreEqual(Reports.Num(), 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Inventory_Full));
			ASSERT_THAT(AreEqual(Inventory->GetItemCount(ItemId(TEXT("Base.TurnipSeeds"))), 0));
		}

		/** The game's own responses turn the dispenser's reports into GameDesign.md's texts. */
		TEST_METHOD(TheShopMessagesReadAsDesigned)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			SetBag({});
			const int32 Price = GetShopPrice(ItemId(TEXT("Base.TurnipSeeds")));
			SetMoney(Price);
			Press(Dispenser);
			Press(Dispenser);
			FillBag();
			Press(Dispenser);
			ASSERT_THAT(AreEqual(Reports.Num(), 3));

			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudClass && HudClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const FString PriceText = FText::AsNumber(Price).ToString();
			const FString Expected[] = {FString::Printf(TEXT("Bought: Turnip Seeds \u00D71 for %s."), *PriceText),
				FString::Printf(TEXT("Not enough coins. This costs %s."), *PriceText), TEXT("No room in your bag.")};
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Reports[Index].Tag);
				ASSERT_THAT(IsNotNull(Response, Reports[Index].Tag.ToString()));
				ASSERT_THAT(AreEqual(Responses->FormatMessage(*Response, Reports[Index]).ToString(), Expected[Index]));
			}
		}

		TEST_METHOD(AnotherActionAtTheDispenserDoesNothing)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			SetBag({});
			SetMoney(100);

			Press(Dispenser, TEXT("Ship"));

			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
			ASSERT_THAT(AreEqual(Wallet->GetMoney(), 100));
			ASSERT_THAT(AreEqual(Inventory->GetItemCount(ItemId(TEXT("Base.TurnipSeeds"))), 0));
		}

		TEST_METHOD(AFarmerFacingADispenserFocusesItNotItsNeighbour)
		{
			SetUpPlayer();
			// As in L_Farm: X 1880, the seed cabinet at Y 900 and the machine one at Y 1000, fronts towards -X.
			const TArray<AFarmShopDispenser*> Row = {&PlaceDispenser(), &PlaceDispenser(MachineShopId(), FVector(1880.f, 1000.f, 0.f))};
			const UVestigeInteractionComponent& Interaction = *Farmer->FindComponentByClass<UVestigeInteractionComponent>();
			UFarmTargetingComponent& Targeting = *Farmer->FindComponentByClass<UFarmTargetingComponent>();

			auto StandInFrontAt = [this, &Targeting](float Y)
			{
				// Against the front: the cabinet's 45 cm and the capsule's 42.
				Farmer->SetActorLocation(FVector(1880.f - 87.f, Y, Farmer->GetActorLocation().Z));
				Targeting.AimAt(FVector(1.f, 0.f, 0.f));
				Farmer->FindComponentByClass<UVestigeInteractionComponent>()->Scan();
			};

			for (int32 Index = 0; Index < Row.Num(); ++Index)
			{
				const FString Where = FString::Printf(TEXT("in front of dispenser %d"), Index);
				StandInFrontAt(900.f + 100.f * Index);
				ASSERT_THAT(IsTrue(Interaction.GetFocusedActor() == Row[Index], Where));
				ASSERT_THAT(IsTrue(Interaction.GetFocusedOption().Action == AFarmShopDispenser::BuyAction, Where));
			}

			// Centred on the gap between them: neither, never the wrong one.
			StandInFrontAt(950.f);
			ASSERT_THAT(IsNull(Interaction.GetFocusedActor()));
		}

		TEST_METHOD(ABuyIntoTheBagSaysItInOneMessage)
		{
			SetUpPlayer();
			AFarmShopDispenser& Dispenser = PlaceDispenser();
			FillTheHotbar();
			const int32 Price = GetShopPrice(ItemId(TEXT("Base.TurnipSeeds")));
			SetMoney(Price);

			Press(Dispenser);

			ASSERT_THAT(AreEqual(Inventory->GetItemCount(ItemId(TEXT("Base.TurnipSeeds"))), 1));
			// One message: the buy's, which also says where the seeds went (no separate "added to your bag").
			ASSERT_THAT(AreEqual(Reports.Num(), 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Shop_BoughtIntoBag));
			ASSERT_THAT(IsNotNull(Reports[0].Arguments.Find(TEXT("Item"))));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Count")), 1));
			ASSERT_THAT(AreEqual(GetIntArgument(Reports[0], TEXT("Price")), Price));
		}
	};
}

#endif
