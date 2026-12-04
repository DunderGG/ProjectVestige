// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/ActorTestSpawner.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "CQTest.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Inventory/VestigeInventory.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeInventoryTests
{
	TEST_CLASS(Inventory, "Vestige")
	{
		FActorTestSpawner Spawner;
		TArray<FVestigeFeedbackReport> Reports;

		/** The content catalogue lives in the game instance. */
		BEFORE_EACH() { Spawner.InitializeGameSubsystems(); }

		/** An item asset with this ContentId and stack size. */
		const UVestigeItemData& MakeItem(FName ContentId, int32 StackSize)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(ContentId);
			Item.SetMaxStackSizeForTests(StackSize);
			return Item;
		}

		/** An inventory component with SlotCount slots, with these items added to the content catalogue. */
		UVestigeInventoryComponent& MakeComponent(int32 SlotCount, TConstArrayView<const UVestigeItemData*> Items)
		{
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			for (const UVestigeItemData* Item : Items)
			{
				Catalog->AddForTests(*Item);
			}
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeInventoryComponent* Component = NewObject<UVestigeInventoryComponent>(&Owner);
			Component->ResetForTests(SlotCount);
			return *Component;
		}

		static FVestigeInventorySaveData MakeSave(TArray<FVestigeInventorySlotSaveData> Slots)
		{
			FVestigeInventorySaveData Data;
			Data.Slots = MoveTemp(Slots);
			return Data;
		}

		TEST_METHOD(AddingTopsUpStacksBeforeFillingEmptySlots)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			FVestigeInventory Bag;
			Bag.Reset(3);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 4)));
			ASSERT_THAT(IsTrue(Bag.Add(Stone, 1)));

			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 9)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Count == 10));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[1].Item == &Stone));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[2].Item == &Seeds));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[2].Count == 3));
			ASSERT_THAT(IsTrue(Bag.GetCount(Seeds) == 13));
		}

		TEST_METHOD(ItemsThatDontStackTakeASlotEach)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			FVestigeInventory Bag;
			Bag.Reset(3);

			ASSERT_THAT(IsTrue(Bag.Add(Can, 2)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Count == 1));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[1].Count == 1));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[2].IsEmpty()));
		}

		TEST_METHOD(AnAddThatDoesntFitChangesNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(2);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 15)));

			ASSERT_THAT(IsFalse(Bag.CanAdd(Seeds, 6)));
			ASSERT_THAT(IsFalse(Bag.Add(Seeds, 6)));
			ASSERT_THAT(IsTrue(Bag.GetCount(Seeds) == 15));
			ASSERT_THAT(IsTrue(Bag.GetRoomFor(Seeds) == 5));
		}

		TEST_METHOD(RemovingTakesFromTheLastStacksFirst)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(3);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 14)));

			ASSERT_THAT(IsTrue(Bag.Remove(Seeds, 6)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Count == 8));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[1].IsEmpty()));
			ASSERT_THAT(IsTrue(Bag.GetCount(Seeds) == 8));
		}

		TEST_METHOD(RemovingMoreThanThereIsChangesNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(2);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 3)));

			ASSERT_THAT(IsFalse(Bag.Remove(Seeds, 4)));
			ASSERT_THAT(IsTrue(Bag.GetCount(Seeds) == 3));
		}

		TEST_METHOD(CountsBelowOneAreRefused)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(2);

			ASSERT_THAT(IsFalse(Bag.Add(Seeds, 0)));
			ASSERT_THAT(IsFalse(Bag.Add(Seeds, -3)));
			ASSERT_THAT(IsFalse(Bag.Remove(Seeds, 0)));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].IsEmpty()));
		}

		TEST_METHOD(AnUnknownItemIdIsRefused)
		{
			UVestigeInventoryComponent& Component = MakeComponent(4, {});
			const FPrimaryAssetId Unknown(UVestigeItemData::AssetType, TEXT("SomeMod.Pumpkin"));

			ASSERT_THAT(IsFalse(Component.CanAddItem(Unknown, 1)));
			ASSERT_THAT(IsFalse(Component.AddItem(Unknown, 1)));
			ASSERT_THAT(IsTrue(Component.GetItemCount(Unknown) == 0));
		}

		TEST_METHOD(InventoriesShareTheCatalogue)
		{
			const FPrimaryAssetId TurnipId(UVestigeItemData::AssetType, TEXT("Base.Turnip"));
			const UVestigeItemData* Turnip = UVestigeContentCatalog::Get(&Spawner.GetWorld())->Find<UVestigeItemData>(TurnipId);
			ASSERT_THAT(IsNotNull(Turnip));
			UVestigeInventoryComponent& Bag = MakeComponent(4, {});
			UVestigeInventoryComponent& Chest = MakeComponent(4, {});

			ASSERT_THAT(IsTrue(Bag.AddItem(TurnipId, 1)));
			ASSERT_THAT(IsTrue(Chest.AddItem(TurnipId, 1)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Item == Turnip));
			ASSERT_THAT(IsTrue(Chest.GetSlots()[0].Item == Turnip));
		}

		TEST_METHOD(WithoutACatalogueNoItemIsKnown)
		{
			// A world without a game instance (an editor preview) has no catalogue.
			FActorTestSpawner WorldWithoutAGame;
			AActor& Owner = WorldWithoutAGame.SpawnActor<AActor>();
			UVestigeInventoryComponent* Component = NewObject<UVestigeInventoryComponent>(&Owner);
			Component->ResetForTests(4);
			const FPrimaryAssetId TurnipId(UVestigeItemData::AssetType, TEXT("Base.Turnip"));

			ASSERT_THAT(IsNull(UVestigeContentCatalog::Get(&WorldWithoutAGame.GetWorld())));
			ASSERT_THAT(IsFalse(Component->AddItem(TurnipId, 1)));
			ASSERT_THAT(IsTrue(Component->GetItemCount(TurnipId) == 0));
		}

		TEST_METHOD(EveryChangeIsBroadcast)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			int32 Broadcasts = 0;
			Component.OnInventoryChanged.AddLambda(
				[&Broadcasts]()
				{
					++Broadcasts;
				});

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 3)));
			ASSERT_THAT(IsTrue(Component.RemoveItem(Seeds.GetPrimaryAssetId(), 1)));
			ASSERT_THAT(IsFalse(Component.RemoveItem(Seeds.GetPrimaryAssetId(), 9)));
			Component.RestoreFromSaveData(FVestigeInventorySaveData());

			ASSERT_THAT(IsTrue(Broadcasts == 3));
		}

		TEST_METHOD(StacksRoundTripInTheirSlots)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			UVestigeInventoryComponent& Saved = MakeComponent(4, {&Seeds, &Stone});
			Saved.RestoreFromSaveData(MakeSave({{3, TEXT("Base.Seeds"), 7}, {1, TEXT("Base.Stone"), 2}}));
			UVestigeInventoryComponent& Restored = MakeComponent(4, {&Seeds, &Stone});

			const int32 Skipped = Restored.RestoreFromSaveData(Saved.GetSaveData());

			ASSERT_THAT(IsTrue(Skipped == 0));
			ASSERT_THAT(IsTrue(Restored.GetSlots()[0].IsEmpty()));
			ASSERT_THAT(IsTrue(Restored.GetSlots()[1].Item == &Stone));
			ASSERT_THAT(IsTrue(Restored.GetSlots()[1].Count == 2));
			ASSERT_THAT(IsTrue(Restored.GetSlots()[3].Item == &Seeds));
			ASSERT_THAT(IsTrue(Restored.GetSlots()[3].Count == 7));
		}

		TEST_METHOD(UnknownSavedItemsAreSkipped)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});

			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({{0, TEXT("SomeMod.Pumpkin"), 3}, {1, TEXT("Base.Seeds"), 2}}));

			ASSERT_THAT(IsTrue(Skipped == 1));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].IsEmpty()));
			ASSERT_THAT(IsTrue(Component.GetItemCount(Seeds.GetPrimaryAssetId()) == 2));
		}

		TEST_METHOD(AStackAboveTheStackSizeSpillsIntoFreeSlots)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(3, {&Seeds, &Stone});

			// Slot 1 is saved with a stone, so the spilled seeds must skip it.
			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({{0, TEXT("Base.Seeds"), 15}, {1, TEXT("Base.Stone"), 1}}));

			ASSERT_THAT(IsTrue(Skipped == 0));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 10));
			ASSERT_THAT(IsTrue(Component.GetSlots()[1].Item == &Stone));
			ASSERT_THAT(IsTrue(Component.GetSlots()[2].Item == &Seeds));
			ASSERT_THAT(IsTrue(Component.GetSlots()[2].Count == 5));
		}

		TEST_METHOD(ABadSavedSlotGoesInAsANormalAdd)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(2, {&Seeds});

			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({{7, TEXT("Base.Seeds"), 4}}));

			ASSERT_THAT(IsTrue(Skipped == 0));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 4));
		}

		TEST_METHOD(SavedItemsWithNoRoomLeftAreSkipped)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(1, {&Seeds});

			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({{0, TEXT("Base.Seeds"), 12}}));

			ASSERT_THAT(IsTrue(Skipped == 1));
			ASSERT_THAT(IsTrue(Component.GetItemCount(Seeds.GetPrimaryAssetId()) == 10));
		}

		TEST_METHOD(TheFirstHotbarSlotIsInHandAtTheStart)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Hoe});
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == nullptr));

			ASSERT_THAT(IsTrue(Component.AddItem(Hoe.GetPrimaryAssetId(), 1)));

			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == &Hoe));
		}

		TEST_METHOD(SelectingAHotbarSlotPutsItsItemInHand)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Can = MakeItem(TEXT("Base.WateringCan"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Hoe, &Can});
			Component.RestoreFromSaveData(MakeSave({{0, Hoe.GetContentId(), 1}, {1, Can.GetContentId(), 1}}));

			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(1)));

			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 1));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == &Can));
		}

		TEST_METHOD(SteppingTheHotbarWrapsAround)
		{
			UVestigeInventoryComponent& Component = MakeComponent(12, {});
			const int32 LastSlot = Component.GetHotbarSlotCount() - 1;
			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(LastSlot)));

			// Empty slots count: every slot here is empty.
			ASSERT_THAT(IsTrue(Component.StepHotbarSlot(1)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));

			ASSERT_THAT(IsTrue(Component.StepHotbarSlot(-1)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == LastSlot));

			// Only the direction counts, never the size: one step either way.
			ASSERT_THAT(IsTrue(Component.StepHotbarSlot(-5)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == LastSlot - 1));
			ASSERT_THAT(IsFalse(Component.StepHotbarSlot(0)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == LastSlot - 1));
		}

		TEST_METHOD(SteppingWithoutAHotbarDoesNothing)
		{
			UVestigeInventoryComponent& Component = MakeComponent(0, {});
			ASSERT_THAT(IsTrue(Component.GetHotbarSlotCount() == 0));

			ASSERT_THAT(IsFalse(Component.StepHotbarSlot(1)));
			ASSERT_THAT(IsFalse(Component.StepHotbarSlot(-1)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == INDEX_NONE));
		}

		TEST_METHOD(SteppingTheHotbarPutsTheNextItemInHand)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Can = MakeItem(TEXT("Base.WateringCan"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Hoe, &Can});
			Component.RestoreFromSaveData(MakeSave({{0, Hoe.GetContentId(), 1}, {1, Can.GetContentId(), 1}}));
			int32 Changes = 0;
			Component.OnItemInHandChanged.AddLambda(
				[&Changes]()
				{
					++Changes;
				});

			ASSERT_THAT(IsTrue(Component.StepHotbarSlot(1)));

			ASSERT_THAT(IsTrue(Changes == 1));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == &Can));
		}

		TEST_METHOD(ASlotOutsideTheHotbarIsRefused)
		{
			UVestigeInventoryComponent& Component = MakeComponent(12, {});
			ASSERT_THAT(IsTrue(Component.GetHotbarSlotCount() == 9));

			ASSERT_THAT(IsFalse(Component.SelectHotbarSlot(9)));
			ASSERT_THAT(IsFalse(Component.SelectHotbarSlot(-1)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));
		}

		TEST_METHOD(TheHotbarIsNeverLargerThanTheInventory)
		{
			UVestigeInventoryComponent& Component = MakeComponent(4, {});

			ASSERT_THAT(IsTrue(Component.GetHotbarSlotCount() == 4));
			ASSERT_THAT(IsFalse(Component.SelectHotbarSlot(4)));
			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(3)));
		}

		TEST_METHOD(TheHandChangesWhenItsSlotEmptiesOrFillsButNotWhenItsCountDoes)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			int32 Changes = 0;
			Component.OnItemInHandChanged.AddLambda(
				[&Changes]()
				{
					++Changes;
				});

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 3)));
			ASSERT_THAT(IsTrue(Changes == 1));
			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 2)));
			ASSERT_THAT(IsTrue(Component.RemoveItemFromSlot(0, 1)));
			ASSERT_THAT(IsTrue(Changes == 1));
			ASSERT_THAT(IsTrue(Component.RemoveItemFromSlot(0, 4)));
			ASSERT_THAT(IsTrue(Changes == 2));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == nullptr));
			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(1)));
			ASSERT_THAT(IsTrue(Changes == 3));
			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(1)));
			ASSERT_THAT(IsTrue(Changes == 3));
		}

		TEST_METHOD(AHandlerThatSelectsAnotherSlotLeavesEveryListenerOnTheLatestHand)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds, &Hoe});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 1}, {1, Hoe.GetContentId(), 1}}));

			// One listener reads the hand each time it is called; the other picks the hoe when the hand empties.
			int32 Calls = 0;
			const UVestigeItemData* SeenInHand = &Seeds;
			Component.OnItemInHandChanged.AddLambda(
				[&Component, &Calls, &SeenInHand]()
				{
					++Calls;
					SeenInHand = Component.GetItemInHand();
				});
			Component.OnItemInHandChanged.AddLambda(
				[&Component]()
				{
					if (!Component.GetItemInHand())
					{
						Component.SelectHotbarSlot(1);
					}
				});

			ASSERT_THAT(IsTrue(Component.RemoveItemFromSlot(0, 1)));

			ASSERT_THAT(IsTrue(Component.GetItemInHand() == &Hoe));
			ASSERT_THAT(IsTrue(SeenInHand == &Hoe));
			ASSERT_THAT(IsTrue(Calls == 2));
		}

		TEST_METHOD(RemovingFromASlotTakesOnlyFromThatSlot)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 3}, {2, Seeds.GetContentId(), 3}}));

			ASSERT_THAT(IsTrue(Component.RemoveItemFromSlot(0, 2)));
			ASSERT_THAT(IsFalse(Component.RemoveItemFromSlot(0, 5)));
			ASSERT_THAT(IsFalse(Component.RemoveItemFromSlot(1, 1)));
			ASSERT_THAT(IsFalse(Component.RemoveItemFromSlot(0, 0)));
			ASSERT_THAT(IsFalse(Component.RemoveItemFromSlot(9, 1)));

			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 1));
			ASSERT_THAT(IsTrue(Component.GetSlots()[2].Count == 3));
		}

		TEST_METHOD(TheSelectedSlotIsSaved)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Hoe});
			ASSERT_THAT(IsTrue(Component.SelectHotbarSlot(2)));
			FVestigeInventorySaveData Data = Component.GetSaveData();
			ASSERT_THAT(IsTrue(Data.SelectedHotbarSlot == 2));

			UVestigeInventoryComponent& Loaded = MakeComponent(12, {&Hoe});
			Loaded.RestoreFromSaveData(Data);
			ASSERT_THAT(IsTrue(Loaded.GetSelectedHotbarSlot() == 2));

			// A slot outside the hotbar puts the first in hand.
			Data.SelectedHotbarSlot = 20;
			Loaded.RestoreFromSaveData(Data);
			ASSERT_THAT(IsTrue(Loaded.GetSelectedHotbarSlot() == 0));
		}

		static FGameplayTag StatTag() { return FGameplayTag::RequestGameplayTag(TEXT("Vestige.ItemStat.Water.Clean")); }

		TEST_METHOD(ASlotStatIsSetReadAndBroadcast)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			ASSERT_THAT(IsTrue(Component.AddItem(Can.GetPrimaryAssetId(), 1)));
			ASSERT_THAT(IsFalse(Component.FindSlotStat(0, StatTag()).IsSet()));
			int32 Broadcasts = 0;
			int32 HandBroadcasts = 0;
			Component.OnInventoryChanged.AddLambda([&Broadcasts]() { ++Broadcasts; });
			Component.OnItemInHandChanged.AddLambda([&HandBroadcasts]() { ++HandBroadcasts; });

			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 5)));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(0, StatTag()) == 5));
			ASSERT_THAT(IsTrue(Broadcasts == 1));
			ASSERT_THAT(IsTrue(HandBroadcasts == 0));

			// The same value again changes and tells nothing; a new one replaces it.
			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 5)));
			ASSERT_THAT(IsTrue(Broadcasts == 1));
			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 0)));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(0, StatTag()) == 0));
			ASSERT_THAT(IsTrue(Broadcasts == 2));
		}

		TEST_METHOD(ASlotStatIsRefusedForAnEmptySlotAStackAndAnInvalidTag)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can, &Seeds});
			ASSERT_THAT(IsTrue(Component.AddItem(Can.GetPrimaryAssetId(), 1)));
			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 3)));

			ASSERT_THAT(IsFalse(Component.SetSlotStat(3, StatTag(), 1)));
			ASSERT_THAT(IsFalse(Component.SetSlotStat(9, StatTag(), 1)));
			ASSERT_THAT(IsFalse(Component.SetSlotStat(1, StatTag(), 1)));
			ASSERT_THAT(IsFalse(Component.SetSlotStat(0, FGameplayTag(), 1)));
			ASSERT_THAT(IsFalse(Component.FindSlotStat(0, StatTag()).IsSet()));
		}

		TEST_METHOD(AStatBatchWithAnInvalidTagChangesNothing)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			ASSERT_THAT(IsTrue(Component.AddItem(Can.GetPrimaryAssetId(), 1)));
			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 5)));
			int32 Broadcasts = 0;
			const FDelegateHandle InventoryEvent = Component.OnInventoryChanged.AddLambda(
				[&]()
				{
					++Broadcasts;
				});
			const FVestigeItemStat Changes[] = {{StatTag(), 2}, {FGameplayTag(), 1}};
			const bool bChanged = Component.SetSlotStats(0, Changes);
			Component.OnInventoryChanged.Remove(InventoryEvent);

			ASSERT_THAT(IsFalse(bChanged));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(0, StatTag()) == 5));
			ASSERT_THAT(IsTrue(Broadcasts == 0));
		}

		TEST_METHOD(ASlotsStatsLeaveWithItsItem)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			ASSERT_THAT(IsTrue(Component.AddItem(Can.GetPrimaryAssetId(), 1)));
			Component.SetSlotStat(0, StatTag(), 2);

			ASSERT_THAT(IsTrue(Component.RemoveItemFromSlot(0, 1)));
			ASSERT_THAT(IsTrue(Component.AddItem(Can.GetPrimaryAssetId(), 1)));

			ASSERT_THAT(IsFalse(Component.FindSlotStat(0, StatTag()).IsSet()));
		}

		TEST_METHOD(SlotStatsRoundTripInTheirSlots)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Saved = MakeComponent(4, {&Can});
			Saved.RestoreFromSaveData(MakeSave({{2, TEXT("Base.Can"), 1}}));
			Saved.SetSlotStat(2, StatTag(), 0);
			UVestigeInventoryComponent& Restored = MakeComponent(4, {&Can});

			const int32 Skipped = Restored.RestoreFromSaveData(Saved.GetSaveData());

			ASSERT_THAT(IsTrue(Skipped == 0));
			ASSERT_THAT(IsTrue(Restored.FindSlotStat(2, StatTag()) == 0));
		}

		TEST_METHOD(TheStatsOfAStackOutOfItsSlotAreLeftOut)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			FVestigeInventorySlotSaveData Slot{9, TEXT("Base.Can"), 1};
			Slot.Stats.Add({TEXT("Vestige.ItemStat.Water.Clean"), 2});

			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({Slot}));

			// The can goes in as a normal add, and its water isn't carried over, so it reads as a new one.
			ASSERT_THAT(IsTrue(Skipped == 1));
			ASSERT_THAT(IsTrue(Component.GetItemCount(Can.GetPrimaryAssetId()) == 1));
			ASSERT_THAT(IsFalse(Component.FindSlotStat(0, StatTag()).IsSet()));
		}

		TEST_METHOD(ASavedStatWithAnUnknownTagIsLeftOutAndCounted)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			FVestigeInventorySlotSaveData Slot{1, TEXT("Base.Can"), 1};
			Slot.Stats.Add({TEXT("SomeMod.ItemStat.Rust"), 3});
			Slot.Stats.Add({TEXT("Vestige.ItemStat.Water.Clean"), 4});

			const int32 Skipped = Component.RestoreFromSaveData(MakeSave({Slot}));

			ASSERT_THAT(IsTrue(Skipped == 1));
			ASSERT_THAT(IsTrue(Component.GetSlots()[1].Item == &Can));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(1, StatTag()) == 4));
			ASSERT_THAT(IsTrue(Component.GetSlots()[1].Stats.Num() == 1));
		}

		/** Catches a missing editor step: the game mode must name a player state whose inventory starts with the tools and seeds. */
		TEST_METHOD(ThePlayerStartsWithToolsAndSeedsOfEachSpringCrop)
		{
			UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_GameMode.BP_GameMode_C"));
			ASSERT_THAT(IsNotNull(GameModeClass));
			const TSubclassOf<APlayerState> PlayerStateClass = GameModeClass->GetDefaultObject<AGameModeBase>()->PlayerStateClass;
			ASSERT_THAT(IsNotNull(PlayerStateClass.Get()));

			APlayerState& PlayerState = Spawner.SpawnActor<APlayerState>(FActorSpawnParameters(), PlayerStateClass);
			PlayerState.DispatchBeginPlay();
			const UVestigeInventoryComponent* Component = PlayerState.FindComponentByClass<UVestigeInventoryComponent>();

			ASSERT_THAT(IsNotNull(Component));
			const TArray<FVestigeInventorySlot>& Slots = Component->GetSlots();
			// The counts are tuning in the data and may change without a build, so only the items, their order and a count above 0 are checked.
			const TCHAR* const Expected[] = {TEXT("Base.Hoe"), TEXT("Base.TurnipSeeds"), TEXT("Base.WateringCan"), TEXT("Base.PotatoSeeds"),
				TEXT("Base.CabbageSeeds")};
			ASSERT_THAT(IsTrue(Slots.Num() >= static_cast<int32>(UE_ARRAY_COUNT(Expected))));
			for (int32 Slot = 0; Slot < static_cast<int32>(UE_ARRAY_COUNT(Expected)); ++Slot)
			{
				ASSERT_THAT(IsTrue(Slots[Slot].Item && Slots[Slot].Item->GetContentId() == Expected[Slot], *FString::FromInt(Slot)));
				ASSERT_THAT(IsTrue(Slots[Slot].Count > 0, *FString::FromInt(Slot)));
			}
			ASSERT_THAT(IsTrue(Component->GetSelectedHotbarSlot() == 0));
		}

		// ---- Moving stacks ----

		TEST_METHOD(AStackMovesToAnEmptySlot)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(4);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 7)));

			ASSERT_THAT(IsTrue(Bag.MoveStack(0, 3)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].IsEmpty()));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[3].Item == &Seeds));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[3].Count == 7));
		}

		TEST_METHOD(TwoDifferentItemsSwap)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			FVestigeInventory Bag;
			Bag.Reset(3);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 4)));
			ASSERT_THAT(IsTrue(Bag.Add(Stone, 2)));

			ASSERT_THAT(IsTrue(Bag.MoveStack(0, 1)));

			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Item == &Stone));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[0].Count == 2));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[1].Item == &Seeds));
			ASSERT_THAT(IsTrue(Bag.GetSlots()[1].Count == 4));
		}

		TEST_METHOD(TheSameItemTopsUpAndTheRestStaysWhereItWas)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 8}, {1, Seeds.GetContentId(), 5}}));

			ASSERT_THAT(IsTrue(Component.MoveStack(0, 1)));

			ASSERT_THAT(IsTrue(Component.GetSlots()[1].Count == 10));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 3));
			ASSERT_THAT(IsTrue(Component.GetItemCount(Seeds.GetPrimaryAssetId()) == 13));
		}

		TEST_METHOD(ATopUpThatFitsEmptiesTheSourceSlot)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 3}, {2, Seeds.GetContentId(), 4}}));

			ASSERT_THAT(IsTrue(Component.MoveStack(0, 2)));

			ASSERT_THAT(IsTrue(Component.GetSlots()[0].IsEmpty()));
			ASSERT_THAT(IsTrue(Component.GetSlots()[2].Count == 7));
		}

		TEST_METHOD(AFullStackOfTheSameItemSwapsInsteadOfDoingNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 10}, {1, Seeds.GetContentId(), 6}}));

			ASSERT_THAT(IsTrue(Component.MoveStack(1, 0)));

			// The target is full, so the two stacks traded places.
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 6));
			ASSERT_THAT(IsTrue(Component.GetSlots()[1].Count == 10));
		}

		TEST_METHOD(AMovedCanKeepsItsWater)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			Component.RestoreFromSaveData(MakeSave({{0, Can.GetContentId(), 1}}));
			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 5)));

			ASSERT_THAT(IsTrue(Component.MoveStack(0, 3)));

			ASSERT_THAT(IsFalse(Component.FindSlotStat(0, StatTag()).IsSet()));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(3, StatTag()) == 5));
		}

		TEST_METHOD(TwoSwappedCansKeepTheirOwnWater)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Base.Can"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Can});
			Component.RestoreFromSaveData(MakeSave({{0, Can.GetContentId(), 1}, {1, Can.GetContentId(), 1}}));
			ASSERT_THAT(IsTrue(Component.SetSlotStat(0, StatTag(), 5)));
			ASSERT_THAT(IsTrue(Component.SetSlotStat(1, StatTag(), 2)));

			ASSERT_THAT(IsTrue(Component.MoveStack(0, 1)));

			ASSERT_THAT(IsTrue(Component.FindSlotStat(0, StatTag()) == 2));
			ASSERT_THAT(IsTrue(Component.FindSlotStat(1, StatTag()) == 5));
		}

		TEST_METHOD(ARefusedMoveChangesAndSaysNothing)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(4, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 3}}));
			int32 Broadcasts = 0;
			Component.OnInventoryChanged.AddLambda([&Broadcasts]() { ++Broadcasts; });

			ASSERT_THAT(IsFalse(Component.MoveStack(0, 0)));
			ASSERT_THAT(IsFalse(Component.MoveStack(1, 2)));
			ASSERT_THAT(IsFalse(Component.MoveStack(0, 4)));
			ASSERT_THAT(IsFalse(Component.MoveStack(-1, 0)));
			ASSERT_THAT(IsFalse(Component.MoveStack(0, -1)));

			ASSERT_THAT(IsTrue(Broadcasts == 0));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 3));
		}

		TEST_METHOD(AMoveBroadcastsTheChangeOnce)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{0, Seeds.GetContentId(), 3}}));
			int32 Broadcasts = 0;
			int32 HandBroadcasts = 0;
			Component.OnInventoryChanged.AddLambda([&Broadcasts]() { ++Broadcasts; });
			Component.OnItemInHandChanged.AddLambda([&HandBroadcasts]() { ++HandBroadcasts; });

			// The stack leaves the selected slot, so the hand changes too, once.
			ASSERT_THAT(IsTrue(Component.MoveStack(0, 5)));

			ASSERT_THAT(IsTrue(Broadcasts == 1));
			ASSERT_THAT(IsTrue(HandBroadcasts == 1));
		}

		TEST_METHOD(AMoveThatLeavesTheHandAloneDoesNotTellTheHand)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Seeds});
			Component.RestoreFromSaveData(MakeSave({{3, Seeds.GetContentId(), 3}}));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));
			int32 Broadcasts = 0;
			int32 HandBroadcasts = 0;
			Component.OnInventoryChanged.AddLambda([&Broadcasts]() { ++Broadcasts; });
			Component.OnItemInHandChanged.AddLambda([&HandBroadcasts]() { ++HandBroadcasts; });

			ASSERT_THAT(IsTrue(Component.MoveStack(3, 10)));

			ASSERT_THAT(IsTrue(Broadcasts == 1));
			ASSERT_THAT(IsTrue(HandBroadcasts == 0));
		}

		TEST_METHOD(AStackMovedIntoTheSelectedSlotIsInHandAndTheSelectionStays)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(12, {&Hoe});
			Component.RestoreFromSaveData(MakeSave({{10, Hoe.GetContentId(), 1}}));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == nullptr));
			int32 HandBroadcasts = 0;
			Component.OnItemInHandChanged.AddLambda([&HandBroadcasts]() { ++HandBroadcasts; });

			ASSERT_THAT(IsTrue(Component.MoveStack(10, 0)));

			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == &Hoe));
			ASSERT_THAT(IsTrue(HandBroadcasts == 1));

			// And out again: the hand is empty, the selection still on slot 0.
			ASSERT_THAT(IsTrue(Component.MoveStack(0, 11)));
			ASSERT_THAT(IsTrue(Component.GetSelectedHotbarSlot() == 0));
			ASSERT_THAT(IsTrue(Component.GetItemInHand() == nullptr));
			ASSERT_THAT(IsTrue(HandBroadcasts == 2));
		}

		// ---- Where an add put its stacks ----

		TEST_METHOD(AnAddListsTheSlotsOfItsNewStacksButNotItsTopUps)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			FVestigeInventory Bag;
			Bag.Reset(5);
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 4)));
			ASSERT_THAT(IsTrue(Bag.Add(Stone, 1)));

			// 6 fill slot 0, 14 start slots 2 and 3.
			TArray<int32> NewSlots;
			ASSERT_THAT(IsTrue(Bag.Add(Seeds, 20, &NewSlots)));

			ASSERT_THAT(IsTrue(NewSlots.Num() == 2));
			ASSERT_THAT(IsTrue(NewSlots[0] == 2));
			ASSERT_THAT(IsTrue(NewSlots[1] == 3));
		}

		TEST_METHOD(ARefusedAddListsNoSlots)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			FVestigeInventory Bag;
			Bag.Reset(1);

			TArray<int32> NewSlots;
			ASSERT_THAT(IsFalse(Bag.Add(Seeds, 11, &NewSlots)));

			ASSERT_THAT(IsTrue(NewSlots.IsEmpty()));
		}

		// ---- The bag's size and old saves ----

		TEST_METHOD(ThePlayersBagHasThreeRowsOfTheHotbar)
		{
			UClass* PlayerStateClass = LoadClass<APlayerState>(nullptr, TEXT("/Game/Vestige/Blueprints/BP_PlayerState.BP_PlayerState_C"));
			ASSERT_THAT(IsNotNull(PlayerStateClass));
			APlayerState& PlayerState = Spawner.SpawnActor<APlayerState>(FActorSpawnParameters(), PlayerStateClass);
			PlayerState.DispatchBeginPlay();
			const UVestigeInventoryComponent* Component = PlayerState.FindComponentByClass<UVestigeInventoryComponent>();
			ASSERT_THAT(IsNotNull(Component));

			ASSERT_THAT(IsTrue(Component->GetHotbarSlotCount() == 9));
			ASSERT_THAT(IsTrue(Component->GetSlots().Num() == 27));
		}

		TEST_METHOD(ASaveOfTheOld24SlotBagLoadsUnchanged)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			const UVestigeItemData& Stone = MakeItem(TEXT("Base.Stone"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Seeds, &Stone});

			const int32 Skipped = Component.RestoreFromSaveData(
				MakeSave({{0, Seeds.GetContentId(), 7}, {12, Stone.GetContentId(), 2}, {23, Seeds.GetContentId(), 10}}));

			ASSERT_THAT(IsTrue(Skipped == 0));
			ASSERT_THAT(IsTrue(Component.GetSlots()[0].Count == 7));
			ASSERT_THAT(IsTrue(Component.GetSlots()[12].Item == &Stone));
			ASSERT_THAT(IsTrue(Component.GetSlots()[23].Count == 10));
			ASSERT_THAT(IsTrue(Component.GetSlots()[24].IsEmpty()));
			ASSERT_THAT(IsTrue(Component.GetSlots()[26].IsEmpty()));
		}

		// ---- "Added to your bag" ----

		/** Starts listening to the feedback this world's inventory reports, into Reports. */
		void ListenToFeedback()
		{
			UVestigeFeedbackSubsystem* Feedback = Spawner.GetWorld().GetSubsystem<UVestigeFeedbackSubsystem>();
			check(Feedback);
			Feedback->OnFeedback.AddLambda([this](const FVestigeFeedbackReport& Report) { Reports.Add(Report); });
		}

		/** Fills the whole hotbar with Filler, which must not stack. */
		void FillTheHotbar(UVestigeInventoryComponent& Component, const UVestigeItemData& Filler)
		{
			TArray<FVestigeInventorySlotSaveData> Slots;
			for (int32 Slot = 0; Slot < Component.GetHotbarSlotCount(); ++Slot)
			{
				Slots.Add({Slot, Filler.GetContentId(), 1});
			}
			Component.RestoreFromSaveData(MakeSave(MoveTemp(Slots)));
		}

		static int32 GetIntArgument(const FVestigeFeedbackReport& Report, const TCHAR* Name)
		{
			const FFormatArgumentValue* Value = Report.Arguments.Find(Name);
			return Value ? static_cast<int32>(Value->GetIntValue()) : INDEX_NONE;
		}

		TEST_METHOD(AnAddIntoTheHotbarSaysNothing)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe});
			ListenToFeedback();
			bool bStartedBagStack = true;

			ASSERT_THAT(IsTrue(Component.AddItem(Hoe.GetPrimaryAssetId(), 1, EVestigeAddReport::SayWhereItWent, &bStartedBagStack)));

			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
			ASSERT_THAT(IsFalse(bStartedBagStack));
		}

		TEST_METHOD(AnAddThatStartsABagStackSaysWhereItWent)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe, &Seeds});
			FillTheHotbar(Component, Hoe);
			ListenToFeedback();

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 4)));

			ASSERT_THAT(IsTrue(Reports.Num() == 1));
			ASSERT_THAT(IsTrue(Reports[0].Tag == VestigeGameplayTags::Feedback_Inventory_AddedToBag));
			ASSERT_THAT(IsTrue(GetIntArgument(Reports[0], TEXT("Count")) == 4));
			const FFormatArgumentValue* Item = Reports[0].Arguments.Find(TEXT("Item"));
			ASSERT_THAT(IsNotNull(Item));
			ASSERT_THAT(IsTrue(Item->GetTextValue().EqualTo(Seeds.GetDisplayName())));
		}

		TEST_METHOD(AnAddThatOnlyTopsUpAStackSaysNothing)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe, &Seeds});
			FillTheHotbar(Component, Hoe);
			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 4)));
			ListenToFeedback();

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 5)));

			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
		}

		TEST_METHOD(AnAddAcrossTheHotbarAndTheBagCountsOnlyWhatWentToTheBag)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe, &Seeds});
			// The last hotbar slot is the only free one there.
			TArray<FVestigeInventorySlotSaveData> Slots;
			for (int32 Slot = 0; Slot < Component.GetHotbarSlotCount() - 1; ++Slot)
			{
				Slots.Add({Slot, Hoe.GetContentId(), 1});
			}
			Component.RestoreFromSaveData(MakeSave(MoveTemp(Slots)));
			ListenToFeedback();

			// 10 fill hotbar slot 8, the other 5 start a stack in slot 9.
			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 15)));

			ASSERT_THAT(IsTrue(Reports.Num() == 1));
			ASSERT_THAT(IsTrue(GetIntArgument(Reports[0], TEXT("Count")) == 5));
		}

		TEST_METHOD(TheReportComesAfterTheChangeIsBroadcast)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe, &Seeds});
			FillTheHotbar(Component, Hoe);
			ListenToFeedback();
			int32 ReportsWhenBroadcast = INDEX_NONE;
			Component.OnInventoryChanged.AddLambda([this, &ReportsWhenBroadcast]() { ReportsWhenBroadcast = Reports.Num(); });

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 2)));

			ASSERT_THAT(IsTrue(ReportsWhenBroadcast == 0));
			ASSERT_THAT(IsTrue(Reports.Num() == 1));
		}

		TEST_METHOD(ACallerThatSaysTheAddHearsWhereItWent)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			const UVestigeItemData& Seeds = MakeItem(TEXT("Base.Seeds"), 10);
			UVestigeInventoryComponent& Component = MakeComponent(27, {&Hoe, &Seeds});
			FillTheHotbar(Component, Hoe);
			ListenToFeedback();
			bool bStartedBagStack = false;

			ASSERT_THAT(IsTrue(Component.AddItem(Seeds.GetPrimaryAssetId(), 2, EVestigeAddReport::CallerSays, &bStartedBagStack)));

			// The inventory says nothing itself, and the flag is set whatever the mode.
			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
			ASSERT_THAT(IsTrue(bStartedBagStack));
		}

		TEST_METHOD(ARefusedAddSaysNothingAndStartsNoStack)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Base.Hoe"), 1);
			UVestigeInventoryComponent& Component = MakeComponent(9, {&Hoe});
			FillTheHotbar(Component, Hoe);
			ListenToFeedback();
			bool bStartedBagStack = true;

			ASSERT_THAT(IsFalse(Component.AddItem(Hoe.GetPrimaryAssetId(), 1, EVestigeAddReport::SayWhereItWent, &bStartedBagStack)));

			ASSERT_THAT(IsTrue(Reports.IsEmpty()));
			ASSERT_THAT(IsFalse(bStartedBagStack));
		}
	};
}

#endif
