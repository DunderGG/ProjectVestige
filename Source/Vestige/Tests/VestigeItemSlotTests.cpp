// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ActorTestSpawner.h"
#include "Components/TextBlock.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UI/VestigeItemSlotWidget.h"
#include "UObject/StrongObjectPtr.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeItemSlotTests
{
	const TCHAR* const SlotWidgetPath = TEXT("/Game/Vestige/UI/WBP_ItemSlot.WBP_ItemSlot_C");
	const TCHAR* const TurnipIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_Turnip.T_Icon_Turnip");
	const TCHAR* const MissingIconPath = TEXT("/Game/Vestige/UI/Icons/T_Icon_NoSuchIcon.T_Icon_NoSuchIcon");

	/** One inventory slot's look: the picture area, the count, the can's water bar and the marks. */
	TEST_CLASS(ItemSlot, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeItemSlotWidget* SlotWidget = nullptr;
		TStrongObjectPtr<UTexture2D> LoadedIcon;

		BEFORE_EACH()
		{
			UClass* SlotClass = LoadClass<UVestigeItemSlotWidget>(nullptr, SlotWidgetPath);
			ASSERT_THAT(IsNotNull(SlotClass));
			SlotWidget = CreateWidget<UVestigeItemSlotWidget>(&Spawner.GetWorld(), SlotClass);
			ASSERT_THAT(IsNotNull(SlotWidget));
		}

		/** An item named Name whose icon is the asset at IconPath, or none. */
		const UVestigeItemData& MakeItem(const TCHAR* Name, const TCHAR* IconPath)
		{
			UVestigeItemData& Item = Spawner.SpawnObject<UVestigeItemData>();
			Item.SetContentIdForTests(*FString::Printf(TEXT("Test.%s"), Name));
			Item.SetDisplayNameForTests(FText::FromString(Name));
			if (IconPath)
			{
				Item.SetIconForTests(TSoftObjectPtr<UTexture2D>(FSoftObjectPath(IconPath)));
			}
			return Item;
		}

		static FVestigeItemSlotView MakeView(const UVestigeItemData* Item, int32 Count, bool bIconsLoading = false)
		{
			FVestigeItemSlotView View;
			View.Item = Item;
			View.Count = Count;
			View.bIconsLoading = bIconsLoading;
			return View;
		}

		TEST_METHOD(AnEmptySlotShowsNothing)
		{
			SlotWidget->SetupSlot(MakeView(nullptr, 0));

			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::None));
			ASSERT_THAT(IsFalse(SlotWidget->IsIconShownForTests()));
			ASSERT_THAT(IsFalse(SlotWidget->IsNameShownForTests()));
			ASSERT_THAT(IsFalse(SlotWidget->IsCountShownForTests()));
			ASSERT_THAT(IsFalse(SlotWidget->IsWaterBarShownForTests()));
		}

		TEST_METHOD(AnIconInMemoryShowsAtOnce)
		{
			LoadedIcon.Reset(LoadObject<UTexture2D>(nullptr, TurnipIconPath));
			ASSERT_THAT(IsNotNull(LoadedIcon.Get()));
			const UVestigeItemData& Turnip = MakeItem(TEXT("Turnip"), TurnipIconPath);

			// Even while the owner's load is still going: an icon loaded earlier needs no wait.
			SlotWidget->SetupSlot(MakeView(&Turnip, 1, true));

			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::Icon));
			ASSERT_THAT(IsTrue(SlotWidget->IsIconShownForTests()));
			ASSERT_THAT(IsFalse(SlotWidget->IsNameShownForTests()));
		}

		TEST_METHOD(ALoadingIconShowsTheFrameOnly)
		{
			// A path with nothing at it is never in memory, so it stays "loading" for as long as the owner says.
			const UVestigeItemData& Pending = MakeItem(TEXT("Pending"), MissingIconPath);

			SlotWidget->SetupSlot(MakeView(&Pending, 3, true));

			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::FrameOnly));
			ASSERT_THAT(IsFalse(SlotWidget->IsIconShownForTests()));
			// A slot never flashes its name while its icon loads; the count shows.
			ASSERT_THAT(IsFalse(SlotWidget->IsNameShownForTests()));
			ASSERT_THAT(IsTrue(SlotWidget->IsCountShownForTests()));
		}

		TEST_METHOD(AMissingIconShowsTheName)
		{
			const UVestigeItemData& Lost = MakeItem(TEXT("Lost"), MissingIconPath);
			const UVestigeItemData& NoIcon = MakeItem(TEXT("Plain"), nullptr);

			// The load finished without the icon, or the item has none: the name stands in.
			SlotWidget->SetupSlot(MakeView(&Lost, 1, false));
			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::Name));
			ASSERT_THAT(IsTrue(SlotWidget->IsNameShownForTests()));
			ASSERT_THAT(AreEqual(SlotWidget->GetNameTextForTests().ToString(), FString(TEXT("Lost"))));

			SlotWidget->SetupSlot(MakeView(&NoIcon, 1, true));
			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::Name));
			ASSERT_THAT(AreEqual(SlotWidget->GetNameTextForTests().ToString(), FString(TEXT("Plain"))));
			ASSERT_THAT(IsFalse(SlotWidget->IsIconShownForTests()));
		}

		TEST_METHOD(TheLoadFinishingTurnsTheFrameIntoTheNameOrTheIcon)
		{
			const UVestigeItemData& Pending = MakeItem(TEXT("Pending"), MissingIconPath);
			SlotWidget->SetupSlot(MakeView(&Pending, 1, true));
			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::FrameOnly));

			// The owner's load completed, and this icon is still not there.
			SlotWidget->RefreshIcon(false);

			ASSERT_THAT(IsTrue(SlotWidget->GetIconLookForTests() == EVestigeSlotIconLook::Name));
			ASSERT_THAT(IsTrue(SlotWidget->IsNameShownForTests()));
		}

		TEST_METHOD(TheCountShowsFromTwo)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Seeds"), nullptr);

			SlotWidget->SetupSlot(MakeView(&Seeds, 1));
			ASSERT_THAT(IsFalse(SlotWidget->IsCountShownForTests()));

			SlotWidget->SetupSlot(MakeView(&Seeds, 2));
			ASSERT_THAT(IsTrue(SlotWidget->IsCountShownForTests()));
			ASSERT_THAT(AreEqual(SlotWidget->GetCountTextForTests().ToString(), FString(TEXT("2"))));

			SlotWidget->SetupSlot(MakeView(&Seeds, 99));
			ASSERT_THAT(AreEqual(SlotWidget->GetCountTextForTests().ToString(), FString(TEXT("99"))));

			SlotWidget->SetupSlot(MakeView(&Seeds, 1));
			ASSERT_THAT(IsFalse(SlotWidget->IsCountShownForTests()));
		}

		TEST_METHOD(TheCanShowsItsWaterAsABar)
		{
			const UVestigeItemData& Can = MakeItem(TEXT("Can"), nullptr);
			FVestigeItemSlotView View = MakeView(&Can, 1);
			View.Water = 3;
			View.Capacity = 8;

			SlotWidget->SetupSlot(View);

			ASSERT_THAT(IsTrue(SlotWidget->IsWaterBarShownForTests()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetWaterPercentForTests(), 3.f / 8.f)));

			// A dry can still shows its (empty) bar.
			View.Water = 0;
			SlotWidget->SetupSlot(View);
			ASSERT_THAT(IsTrue(SlotWidget->IsWaterBarShownForTests()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetWaterPercentForTests(), 0.f)));

			// An item that holds no water has no bar, and a bar never goes past full.
			SlotWidget->SetupSlot(MakeView(&Can, 1));
			ASSERT_THAT(IsFalse(SlotWidget->IsWaterBarShownForTests()));
			View.Water = 20;
			SlotWidget->SetupSlot(View);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetWaterPercentForTests(), 1.f)));
		}

		TEST_METHOD(TheKeyShowsWhenTheSlotHasOne)
		{
			const UVestigeItemData& Seeds = MakeItem(TEXT("Seeds"), nullptr);
			FVestigeItemSlotView View = MakeView(&Seeds, 1);
			View.Key = FText::FromString(TEXT("3"));

			SlotWidget->SetupSlot(View);
			ASSERT_THAT(AreEqual(SlotWidget->GetKeyTextForTests().ToString(), FString(TEXT("3"))));

			// An empty slot shows its key too, so the row keeps its numbers.
			View.Item = nullptr;
			View.Count = 0;
			SlotWidget->SetupSlot(View);
			ASSERT_THAT(AreEqual(SlotWidget->GetKeyTextForTests().ToString(), FString(TEXT("3"))));
		}

		TEST_METHOD(TheSelectedSlotShowsTheRingAndStaysLevel)
		{
			ASSERT_THAT(IsFalse(SlotWidget->IsSelectionRingShownForTests()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetRaiseForTests(), 0.f)));

			SlotWidget->SetSelected(true);
			ASSERT_THAT(IsTrue(SlotWidget->IsSelected()));
			ASSERT_THAT(IsTrue(SlotWidget->IsSelectionRingShownForTests()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetRaiseForTests(), 0.f)));

			SlotWidget->SetSelected(false);
			ASSERT_THAT(IsFalse(SlotWidget->IsSelected()));
			ASSERT_THAT(IsFalse(SlotWidget->IsSelectionRingShownForTests()));
		}

		TEST_METHOD(ThePickedStackStillRaisesWhileTheRingShows)
		{
			SlotWidget->SetSelected(true);
			SlotWidget->SetPicked(true);

			ASSERT_THAT(IsTrue(SlotWidget->IsSelectionRingShownForTests()));
			ASSERT_THAT(IsTrue(SlotWidget->GetRaiseForTests() > 0.f));
		}

		TEST_METHOD(TheRingDimsWhileTheHandSlotIsFocusedOrPicked)
		{
			// The ring covers the frame, so at full strength a focused or picked hand slot would look only selected.
			SlotWidget->SetSelected(true);
			const float FullOpacity = SlotWidget->GetSelectionRingOpacityForTests();
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(FullOpacity, 1.f)));

			SlotWidget->SetFocused(true);
			ASSERT_THAT(IsTrue(SlotWidget->IsSelectionRingShownForTests()));
			ASSERT_THAT(IsTrue(SlotWidget->GetSelectionRingOpacityForTests() < FullOpacity));

			SlotWidget->SetFocused(false);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetSelectionRingOpacityForTests(), FullOpacity)));

			SlotWidget->SetPicked(true);
			ASSERT_THAT(IsTrue(SlotWidget->IsSelectionRingShownForTests()));
			ASSERT_THAT(IsTrue(SlotWidget->GetSelectionRingOpacityForTests() < FullOpacity));

			SlotWidget->SetPicked(false);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetSelectionRingOpacityForTests(), FullOpacity)));
		}

		TEST_METHOD(APickedSlotsFrameIsAsThickAsAFocusedOnes)
		{
			const float PlainThickness = SlotWidget->GetFrameThicknessForTests();

			SlotWidget->SetFocused(true);
			const float FocusedThickness = SlotWidget->GetFrameThicknessForTests();
			ASSERT_THAT(IsTrue(FocusedThickness > PlainThickness));

			// The dark edge takes part of the frame, so a picked slot with the thin frame hardly shows its colour.
			SlotWidget->SetPicked(true);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetFrameThicknessForTests(), FocusedThickness)));
			SlotWidget->SetFocused(false);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetFrameThicknessForTests(), FocusedThickness)));

			SlotWidget->SetPicked(false);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetFrameThicknessForTests(), PlainThickness)));
		}

		TEST_METHOD(APickedSlotIsRaisedAndTheFocusDoesNotMoveIt)
		{
			SlotWidget->SetFocused(true);
			ASSERT_THAT(IsTrue(SlotWidget->IsFocused()));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetRaiseForTests(), 0.f)));

			SlotWidget->SetPicked(true);
			ASSERT_THAT(IsTrue(SlotWidget->IsPicked()));
			ASSERT_THAT(IsTrue(SlotWidget->GetRaiseForTests() > 0.f));

			SlotWidget->SetPicked(false);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SlotWidget->GetRaiseForTests(), 0.f)));
		}

		TEST_METHOD(TheSlotTextsReadAt1280x800)
		{
			// The smallest text on the handheld at 1280x800 is 12 px: every slot text is at least size 13, and the count larger.
			const UWidgetTree* Tree = SlotWidget->WidgetTree;
			ASSERT_THAT(IsNotNull(Tree));
			int32 Texts = 0;
			FString TooSmall;
			Tree->ForEachWidget(
				[&Texts, &TooSmall](UWidget* Widget)
				{
					if (const UTextBlock* Text = Cast<UTextBlock>(Widget))
					{
						++Texts;
						const float Minimum = Text->GetFName() == TEXT("CountText") ? 15.f : 13.f;
						if (Text->GetFont().Size < Minimum)
						{
							TooSmall += Text->GetName() + TEXT(" ");
						}
					}
				});
			ASSERT_THAT(IsTrue(TooSmall.IsEmpty(), *TooSmall));
			ASSERT_THAT(IsTrue(Texts == 3));
		}
	};
}

#endif
