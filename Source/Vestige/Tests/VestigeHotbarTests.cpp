// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "UI/VestigeBagWidget.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeItemSlotWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHotbarTests
{
	const TCHAR* const HotbarWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hotbar.WBP_Hotbar_C");
	const TCHAR* const BagWidgetPath = TEXT("/Game/Vestige/UI/WBP_Bag.WBP_Bag_C");
	const TCHAR* const SlotWidgetPath = TEXT("/Game/Vestige/UI/WBP_ItemSlot.WBP_ItemSlot_C");
	const TCHAR* const BagSlotPath = TEXT("/Game/Vestige/UI/WBP_BagSlot.WBP_BagSlot_C");
	const TCHAR* const PotatoIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_Potato.T_Icon_Potato");
	const TCHAR* const MissingIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_NoSuchIcon.T_Icon_NoSuchIcon");

	/** The hotbar row and the item-in-hand label above it, following an inventory with no player in the world. */
	TEST_CLASS(Hotbar, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UVestigeHotbarWidget* Row = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			UClass* RowClass = LoadClass<UVestigeHotbarWidget>(nullptr, HotbarWidgetPath);
			ASSERT_THAT(IsNotNull(RowClass));
			Row = CreateWidget<UVestigeHotbarWidget>(&Spawner.GetWorld(), RowClass);
			ASSERT_THAT(IsNotNull(Row));
		}

		/** An item in the catalogue, named Name, with a stack size and the icon at IconPath (or none). */
		const UVestigeItemData& MakeItem(const TCHAR* Name, int32 StackSize, const TCHAR* IconPath = nullptr)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(*FString::Printf(TEXT("Test.%s"), Name));
			Item.SetDisplayNameForTests(FText::FromString(Name));
			Item.SetMaxStackSizeForTests(StackSize);
			if (IconPath)
			{
				Item.SetIconForTests(TSoftObjectPtr<UTexture2D>(FSoftObjectPath(IconPath)));
			}
			Catalog->AddForTests(Item);
			return Item;
		}

		/** An inventory of its own with SlotCount slots. */
		UVestigeInventoryComponent& MakeInventory(int32 SlotCount = 27)
		{
			AActor& Owner = Spawner.SpawnActor<AActor>();
			UVestigeInventoryComponent* Inventory = NewObject<UVestigeInventoryComponent>(&Owner);
			Inventory->ResetForTests(SlotCount);
			return *Inventory;
		}

		static FVestigeInventorySaveData MakeSave(TArray<FVestigeInventorySlotSaveData> Slots)
		{
			FVestigeInventorySaveData Data;
			Data.Slots = MoveTemp(Slots);
			return Data;
		}

		UVestigeItemSlotWidget* GetSlot(int32 Index) const
		{
			const TArray<TObjectPtr<UVestigeItemSlotWidget>>& Slots = Row->GetSlotWidgets();
			return Slots.IsValidIndex(Index) ? Slots[Index].Get() : nullptr;
		}

		// ---- The assets ----

		TEST_METHOD(TheRowKnowsItsSlotWidgetClass)
		{
			ASSERT_THAT(IsNotNull(Row->GetSlotWidgetClass().Get()));
			ASSERT_THAT(IsFalse(Row->GetSlotWidgetClass()->HasAnyClassFlags(CLASS_Abstract)));
		}

		TEST_METHOD(TheNewWidgetsDoNotTick)
		{
			// Event driven: the row, the bag and the slots never tick (Docs/CodingGuidelines.md, section 12).
			for (const TCHAR* Path : {HotbarWidgetPath, BagWidgetPath, SlotWidgetPath, BagSlotPath})
			{
				const UWidgetBlueprintGeneratedClass* WidgetClass = Cast<UWidgetBlueprintGeneratedClass>(LoadClass<UUserWidget>(nullptr, Path));
				ASSERT_THAT(IsNotNull(WidgetClass, Path));
				ASSERT_THAT(IsFalse(WidgetClass->ClassRequiresNativeTick(), Path));
			}
		}

		TEST_METHOD(TheRowAndTheBagTextsReadAt1280x800)
		{
			// The smallest text at 1280x800 is 12 px, so every text block is at least size 13.
			for (const TCHAR* Path : {HotbarWidgetPath, BagWidgetPath})
			{
				UClass* WidgetClass = LoadClass<UUserWidget>(nullptr, Path);
				ASSERT_THAT(IsNotNull(WidgetClass, Path));
				const UUserWidget* Widget = CreateWidget<UUserWidget>(&Spawner.GetWorld(), WidgetClass);
				ASSERT_THAT(IsNotNull(Widget, Path));
				ASSERT_THAT(IsNotNull(Widget->WidgetTree, Path));
				FString TooSmall;
				Widget->WidgetTree->ForEachWidget(
					[&TooSmall](UWidget* Child)
					{
						const UTextBlock* Text = Cast<UTextBlock>(Child);
						if (Text && Text->GetFont().Size < 13.f)
						{
							TooSmall += Text->GetName() + TEXT(" ");
						}
					});
				ASSERT_THAT(IsTrue(TooSmall.IsEmpty(), *TooSmall));
			}
		}

		// ---- The row ----

		TEST_METHOD(TheRowDoesNotTakeTheMouse)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);

			ASSERT_THAT(IsTrue(Row->GetVisibility() == ESlateVisibility::HitTestInvisible));
			for (const UVestigeItemSlotWidget* SlotWidget : Row->GetSlotWidgets())
			{
				ASSERT_THAT(IsTrue(SlotWidget->GetVisibility() == ESlateVisibility::HitTestInvisible));
			}
		}

		TEST_METHOD(TheRowShowsEveryHotbarSlot)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();

			Row->FollowInventoryForTests(&Inventory);

			ASSERT_THAT(IsTrue(Row->GetSlotWidgets().Num() == 9));
			for (int32 Index = 0; Index < 9; ++Index)
			{
				ASSERT_THAT(IsNotNull(GetSlot(Index)));
				ASSERT_THAT(IsTrue(GetSlot(Index)->GetVisibility() != ESlateVisibility::Collapsed));
			}
		}

		TEST_METHOD(AnInventoryWithAShorterHotbarCollapsesTheRest)
		{
			Row->FollowInventoryForTests(&MakeInventory());

			Row->FollowInventoryForTests(&MakeInventory(4));

			ASSERT_THAT(IsTrue(Row->GetSlotWidgets().Num() == 9));
			ASSERT_THAT(IsTrue(GetSlot(3)->GetVisibility() != ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(GetSlot(4)->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsTrue(GetSlot(8)->GetVisibility() == ESlateVisibility::Collapsed));
		}

		TEST_METHOD(WithoutAnInventoryTheRowShowsNoSlot)
		{
			Row->FollowInventoryForTests(nullptr);

			ASSERT_THAT(IsTrue(Row->GetSlotWidgets().IsEmpty()));
			ASSERT_THAT(IsFalse(Row->IsLabelShownForTests()));
		}

		TEST_METHOD(TheSelectedSlotIsMarked)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);
			ASSERT_THAT(IsTrue(GetSlot(0)->IsSelected()));

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(5)));

			for (int32 Index = 0; Index < 9; ++Index)
			{
				ASSERT_THAT(IsTrue(GetSlot(Index)->IsSelected() == (Index == 5)));
			}
		}

		TEST_METHOD(TheRowFollowsTheInventory)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Seeds"), 10);
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);
			ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::None));

			ASSERT_THAT(IsTrue(Inventory.AddItem(Seeds.GetPrimaryAssetId(), 7)));

			ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::Name));
			ASSERT_THAT(AreEqual(GetSlot(0)->GetNameTextForTests().ToString(), FString(TEXT("Seeds"))));
			ASSERT_THAT(AreEqual(GetSlot(0)->GetCountTextForTests().ToString(), FString(TEXT("7"))));

			ASSERT_THAT(IsTrue(Inventory.RemoveItem(Seeds.GetPrimaryAssetId(), 7)));
			ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::None));
		}

		TEST_METHOD(TheRowStopsFollowingWhenTheInventoryChanges)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Seeds"), 10);
			UVestigeInventoryComponent& First = MakeInventory();
			UVestigeInventoryComponent& Second = MakeInventory();
			Row->FollowInventoryForTests(&First);
			Row->FollowInventoryForTests(&Second);

			// Nothing the first one does reaches the row any more.
			ASSERT_THAT(IsTrue(First.AddItem(Seeds.GetPrimaryAssetId(), 2)));

			ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::None));
		}

		TEST_METHOD(TheCanShowsItsWaterInTheRow)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);
			ASSERT_THAT(IsTrue(Inventory.AddItem(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.WateringCan")), 1)));
			ASSERT_THAT(IsTrue(GetSlot(0)->IsWaterBarShownForTests()));

			ASSERT_THAT(IsTrue(Inventory.SetSlotStat(0, VestigeGameplayTags::ItemStat_Water_Clean, 2)));

			ASSERT_THAT(IsTrue(GetSlot(0)->IsWaterBarShownForTests()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(GetSlot(0)->GetWaterPercentForTests(), 2.f / 8.f)));
		}

		// ---- The label ----

		TEST_METHOD(TheLabelShowsTheItemInHand)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Hoe"), 1);
			const UVestigeItemData& Stone = MakeItem(TEXT("Stone"), 1);
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Inventory.RestoreFromSaveData(MakeSave({{0, Hoe.GetContentId(), 1}, {3, Stone.GetContentId(), 1}}));
			Row->FollowInventoryForTests(&Inventory);

			ASSERT_THAT(IsTrue(Row->IsLabelShownForTests()));
			ASSERT_THAT(AreEqual(Row->GetLabelTextForTests().ToString(), FString(TEXT("Hoe"))));

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(3)));

			ASSERT_THAT(AreEqual(Row->GetLabelTextForTests().ToString(), FString(TEXT("Stone"))));
		}

		TEST_METHOD(AnEmptyHandHasNoLabel)
		{
			const UVestigeItemData& Hoe = MakeItem(TEXT("Hoe"), 1);
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Inventory.RestoreFromSaveData(MakeSave({{0, Hoe.GetContentId(), 1}}));
			Row->FollowInventoryForTests(&Inventory);
			ASSERT_THAT(IsTrue(Row->IsLabelShownForTests()));

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(1)));

			ASSERT_THAT(IsFalse(Row->IsLabelShownForTests()));
			ASSERT_THAT(IsTrue(Row->GetLabelTextForTests().IsEmpty()));
		}

		TEST_METHOD(TheLabelFollowsTheCansWater)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();
			ASSERT_THAT(IsTrue(Inventory.AddItem(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.WateringCan")), 1)));
			Row->FollowInventoryForTests(&Inventory);

			ASSERT_THAT(IsTrue(Inventory.SetSlotStat(0, VestigeGameplayTags::ItemStat_Water_Clean, 3)));

			ASSERT_THAT(IsTrue(Row->GetLabelTextForTests().ToString().EndsWith(TEXT("(3/8)"))));
		}

		// ---- The icons ----

		TEST_METHOD(TheRowKeepsTheIconsOfItsItems)
		{
			const UVestigeItemData& Potato = MakeItem(TEXT("Potato"), 10, PotatoIconPath);
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Inventory.RestoreFromSaveData(MakeSave({{0, Potato.GetContentId(), 2}}));

			Row->FollowInventoryForTests(&Inventory);

			ASSERT_THAT(IsTrue(Row->AreIconsLoadingForTests()));
			TestCommandBuilder
				.Until(
					[this]()
					{
						return !Row->AreIconsLoadingForTests();
					})
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::Icon));
						ASSERT_THAT(IsTrue(GetSlot(0)->IsIconShownForTests()));
					});
		}

		TEST_METHOD(ANewItemShowsItsFrameWhileItsIconLoads)
		{
			// A path with nothing at it is never in memory, so the slot waits for the load and then shows the name.
			const UVestigeItemData& Lost = MakeItem(TEXT("Lost"), 10, MissingIconPath);
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);
			TestRunner->AddExpectedMessagePlain(TEXT("Test.Lost"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

			ASSERT_THAT(IsTrue(Inventory.AddItem(Lost.GetPrimaryAssetId(), 1)));

			// The slot is set up after the load was asked for, so it never flashes the name first.
			ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::FrameOnly));
			TestCommandBuilder
				.Until(
					[this]()
					{
						return !Row->AreIconsLoadingForTests();
					})
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(GetSlot(0)->GetIconLookForTests() == EVestigeSlotIconLook::Name));
					});
		}
	};
}

#endif
