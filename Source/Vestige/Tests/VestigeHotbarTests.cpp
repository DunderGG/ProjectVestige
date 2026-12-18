// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Widget.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Content/VestigeToolData.h"
#include "Content/VestigeToolFragment.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "Engine/UserInterfaceSettings.h"
#include "Engine/World.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestSeatedFarmer.h"
#include "Tests/VestigeWidgetLayout.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeItemSlotWidget.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeHotbarTests
{
	const TCHAR* const HotbarWidgetPath = TEXT("/Game/Vestige/UI/WBP_Hotbar.WBP_Hotbar_C");
	const TCHAR* const PotatoIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_Potato.T_Icon_Potato");
	/** "Cabbage Seeds (10 days to ripen)" and a third more: the longest label the tab has to hold. */
	const FString LongLabel(TEXT("Extra Large Cabbage Seeds (10 days to ripen)"));
	const TCHAR* const MissingIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_NoSuchIcon.T_Icon_NoSuchIcon");

	/** The hotbar row and the item-in-hand label above it, following an inventory with no player in the world. */
	TEST_CLASS(Hotbar, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeContentCatalog* Catalog = nullptr;
		UVestigeHotbarWidget* Row = nullptr;
		/** Keeps the built widget alive: Slate releasing it destroys the row, which then stops following. */
		TSharedPtr<SWidget> SlateWidget;
		APlayerController* SeatedController = nullptr;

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

		/**
		 * Replaces Row with one owned by a player controller that possesses the game's farmer Blueprint, with the game's player
		 * state and its inventory, so the row asks a real farmer for its keys and the use rule. Returns the inventory.
		 */
		UVestigeInventoryComponent& SeatAFarmer(AVestigePlayerCharacter*& OutFarmer)
		{
			const VestigeTestSeatedFarmer::FSeat Seat = VestigeTestSeatedFarmer::Seat(Spawner);
			SeatedController = Seat.Controller;
			OutFarmer = Seat.Farmer;

			UClass* RowClass = LoadClass<UVestigeHotbarWidget>(nullptr, HotbarWidgetPath);
			check(RowClass);
			Row = CreateWidget<UVestigeHotbarWidget>(SeatedController, RowClass);
			check(Row);
			// Building the widget runs NativeConstruct, which finds the controller's pawn and the player state's inventory.
			SlateWidget = Row->TakeWidget();
			return *Seat.Inventory;
		}

		/** Puts Item alone in the hand (slot 0) of Inventory. */
		static void PutInHand(UVestigeInventoryComponent& Inventory, FName ContentId)
		{
			Inventory.RestoreFromSaveData(MakeSave({{0, ContentId, 1}}));
		}

		/** An item in the catalogue whose tool fragment names a tool the catalogue doesn't have. */
		const UVestigeItemData& MakeItemWithMissingTool()
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(TEXT("Test.Ghost"));
			Item.SetDisplayNameForTests(FText::FromString(TEXT("Ghost")));
			UVestigeToolFragment* Fragment = NewObject<UVestigeToolFragment>(&Item);
			Fragment->SetToolIdForTests(FPrimaryAssetId(UVestigeToolData::AssetType, TEXT("Test.NoSuchTool")));
			Item.AddFragmentForTests(Fragment);
			Catalog->AddForTests(Item);
			return Item;
		}

		// ---- The assets ----

		TEST_METHOD(TheRowKnowsItsSlotWidgetClass)
		{
			ASSERT_THAT(IsNotNull(Row->GetSlotWidgetClass().Get()));
			ASSERT_THAT(IsFalse(Row->GetSlotWidgetClass()->HasAnyClassFlags(CLASS_Abstract)));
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

		TEST_METHOD(TheSelectedSlotShowsTheRingAndStaysLevel)
		{
			UVestigeInventoryComponent& Inventory = MakeInventory();
			Row->FollowInventoryForTests(&Inventory);
			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(5)));

			for (int32 Index = 0; Index < 9; ++Index)
			{
				ASSERT_THAT(IsTrue(GetSlot(Index)->IsSelectionRingShownForTests() == (Index == 5)));
				ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(GetSlot(Index)->GetRaiseForTests(), 0.f)));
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
			ASSERT_THAT(IsTrue(Row->GetLabelTextForTests().ToString().EndsWith(TEXT("(2/8)"))));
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

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(1)));

			ASSERT_THAT(IsFalse(Row->IsLabelShownForTests()));
			ASSERT_THAT(IsTrue(Row->GetLabelTextForTests().IsEmpty()));
		}

		TEST_METHOD(TheTabAboveTheFrameShowsOnlyForAHeldItem)
		{
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeInventoryComponent& Inventory = SeatAFarmer(Farmer);
			PutInHand(Inventory, TEXT("Base.Hoe"));
			const UWidget* HeldTab = Row->GetWidgetFromName(TEXT("HeldTab"));
			ASSERT_THAT(IsNotNull(HeldTab));
			ASSERT_THAT(IsTrue(HeldTab->GetVisibility() != ESlateVisibility::Collapsed));

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(1)));

			ASSERT_THAT(IsTrue(HeldTab->GetVisibility() == ESlateVisibility::Collapsed));
			ASSERT_THAT(IsFalse(Row->IsLabelShownForTests()));
			ASSERT_THAT(IsFalse(Row->IsUseKeyShownForTests()));
		}

		TEST_METHOD(TheUseKeyStandsBesideAnItemWithItsOwnUse)
		{
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeInventoryComponent& Inventory = SeatAFarmer(Farmer);
			const UVestigeItemData& Crop = MakeItem(TEXT("Crop"), 10);
			const UVestigeItemData& Ghost = MakeItemWithMissingTool();

			// A tool, seeds and a placeable have a use.
			for (const FName Held : {FName(TEXT("Base.Hoe")), FName(TEXT("Base.TurnipSeeds")), FName(TEXT("Base.Sprinkler"))})
			{
				PutInHand(Inventory, Held);
				ASSERT_THAT(IsTrue(Row->IsUseKeyShownForTests(), *Held.ToString()));
				ASSERT_THAT(AreEqual(Row->GetUseKeyTextForTests().ToString(), FString(TEXT("E")), *Held.ToString()));
			}

			// A harvested crop and a tool fragment naming a missing tool have none, as the use press would do nothing with them.
			for (const UVestigeItemData* Held : {&Crop, &Ghost})
			{
				PutInHand(Inventory, Held->GetContentId());
				ASSERT_THAT(IsTrue(Row->IsLabelShownForTests(), *Held->GetContentId().ToString()));
				ASSERT_THAT(IsFalse(Row->IsUseKeyShownForTests(), *Held->GetContentId().ToString()));
			}

			// An empty hand has no tab at all.
			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(1)));
			ASSERT_THAT(IsFalse(Row->IsLabelShownForTests()));
			ASSERT_THAT(IsFalse(Row->IsUseKeyShownForTests()));
		}

		TEST_METHOD(TheUseKeyFollowsTheDevice)
		{
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeInventoryComponent& Inventory = SeatAFarmer(Farmer);
			PutInHand(Inventory, TEXT("Base.Hoe"));

			Row->SetDeviceForTests(EVestigeHintDevice::Gamepad);

			const FText PadKey = Farmer->GetActionKey(VestigeGameplayTags::Input_UseTool, EVestigeHintDevice::Gamepad);
			ASSERT_THAT(IsFalse(PadKey.IsEmpty()));
			ASSERT_THAT(IsTrue(Row->IsUseKeyShownForTests()));
			ASSERT_THAT(AreEqual(Row->GetUseKeyTextForTests().ToString(), PadKey.ToString()));
		}

		TEST_METHOD(TheBagTabNamesTheDevicesKey)
		{
			AVestigePlayerCharacter* Farmer = nullptr;
			SeatAFarmer(Farmer);

			ASSERT_THAT(IsTrue(Row->IsBagTabShownForTests()));
			ASSERT_THAT(AreEqual(Row->GetBagKeyTextForTests().ToString(), FString(TEXT("Tab"))));

			Row->SetDeviceForTests(EVestigeHintDevice::Gamepad);

			ASSERT_THAT(IsTrue(Row->IsBagTabShownForTests()));
			ASSERT_THAT(AreEqual(Row->GetBagKeyTextForTests().ToString(), FString(TEXT("Y"))));
		}

		TEST_METHOD(WithoutAFarmerNoKeyShows)
		{
			Row->FollowInventoryForTests(&MakeInventory());

			ASSERT_THAT(IsFalse(Row->IsBagTabShownForTests()));
			ASSERT_THAT(IsFalse(Row->IsUseKeyShownForTests()));
		}

		/**
		 * Lays the tray out in the HUD with a held item whose label is Label, in a window of PixelSize at UIScalePercent, and
		 * checks that the label takes at most two lines and the tabs stay apart.
		 */
		void CheckALongLabelWraps(const FString& Label, const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			AVestigePlayerCharacter* Farmer = nullptr;
			UVestigeInventoryComponent& Inventory = SeatAFarmer(Farmer);
			// The tray is laid out where the game puts it, in the HUD, whose slot gives it its width.
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(SeatedController, HudClass);
			ASSERT_THAT(IsNotNull(Hud));
			const UVestigeItemData& Short = MakeItem(TEXT("Hoe"), 1);
			const UVestigeItemData& Long = MakeItem(*Label, 1);
			Inventory.RestoreFromSaveData(MakeSave({{0, Short.GetContentId(), 1}, {1, Long.GetContentId(), 1}}));

			const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
			ASSERT_THAT(IsTrue(DpiScale > 0.f));
			const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
			const UUserWidget* Tray = Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("Hotbar")));
			ASSERT_THAT(IsNotNull(Tray));
			const UWidget* Text = Tray->GetWidgetFromName(TEXT("ItemInHandText"));
			const UWidget* HeldTab = Tray->GetWidgetFromName(TEXT("HeldTab"));
			const UWidget* BagTab = Tray->GetWidgetFromName(TEXT("BagTab"));
			ASSERT_THAT(IsTrue(Text && HeldTab && BagTab));

			// One window for both labels, as in the game: a wrapped text remembers the width it last had, so going from a short label
			// to a long one must not leave it wrapping at the short one's width. A line is as tall as the label of a short name.
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Hud->TakeWidget());
			Window->Resize(WindowSize);
			Hud->UpdateCardLayoutForTests(WindowSize, UIScalePercent);
			const TMap<const UWidget*, FSlateRect> ShortRects = VestigeWidgetLayout::ArrangeAgain(Window, {Text});
			const FSlateRect* ShortRect = ShortRects.Find(Text);
			ASSERT_THAT(IsNotNull(ShortRect));
			const float LineHeight = ShortRect->Bottom - ShortRect->Top;
			ASSERT_THAT(IsTrue(LineHeight > 0.f));

			ASSERT_THAT(IsTrue(Inventory.SelectHotbarSlot(1)));
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeAgain(Window, {Text, HeldTab, BagTab});
			const FSlateRect* TextRect = Rects.Find(Text);
			const FSlateRect* HeldRect = Rects.Find(HeldTab);
			const FSlateRect* BagRect = Rects.Find(BagTab);
			ASSERT_THAT(IsTrue(TextRect && HeldRect && BagRect));
			const float TextHeight = TextRect->Bottom - TextRect->Top;
			ASSERT_THAT(IsTrue(TextHeight <= LineHeight * 2.f + 1.f,
				*FString::Printf(TEXT("the label takes %.1f for a line of %.1f"), TextHeight, LineHeight)));

			// The held tab ends before the bag tab begins.
			ASSERT_THAT(IsTrue(HeldRect->Right <= BagRect->Left + 0.5f, TEXT("the held tab reaches the bag tab")));
			ASSERT_THAT(IsTrue(HeldRect->Left >= -0.5f && BagRect->Right <= WindowSize.X + 0.5f));
		}

		TEST_METHOD(ALongHeldLabelWrapsAndNeverReachesTheBagTabAt1280x800)
		{
			CheckALongLabelWraps(LongLabel, FIntPoint(1280, 800), 100);
		}

		TEST_METHOD(ALongHeldLabelWrapsAndNeverReachesTheBagTabAt150PercentOn1280x800)
		{
			CheckALongLabelWraps(LongLabel, FIntPoint(1280, 800), 150);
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
