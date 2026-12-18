// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Widget.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "Inventory/VestigeInventorySaveData.h"
#include "Tests/VestigeTestSeatedFarmer.h"
#include "Tests/VestigeWidgetLayout.h"
#include "UI/VestigeCompassWidget.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeHudLayoutTests
{
	/** Looser than a pixel: neighbouring rectangles that touch on an edge are not overlapping. */
	constexpr float OverlapTolerance = 0.5f;

	bool Overlap(const FSlateRect& A, const FSlateRect& B)
	{
		return A.Left < B.Right - OverlapTolerance && B.Left < A.Right - OverlapTolerance && A.Top < B.Bottom - OverlapTolerance
			&& B.Top < A.Bottom - OverlapTolerance;
	}

	TEST_CLASS(HudLayout, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeHudWidget* Hud = nullptr;
		TSharedPtr<SWidget> SlateWidget;

		// Every test method gets its own HUD, so a size is never measured on geometry left from another size.
		BEFORE_EACH()
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
			ASSERT_THAT(IsNotNull(Hud));
		}

		/** Lays the HUD out for a window of PixelSize at UIScalePercent and checks that no two parts overlap and all stay on screen. */
		void CheckPartsDoNotOverlap(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
			ASSERT_THAT(IsTrue(DpiScale > 0.f));
			const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
			Hud->UpdateCardLayoutForTests(WindowSize, UIScalePercent);

			const TCHAR* Names[] = {TEXT("StatusCard"), TEXT("TargetCard"), TEXT("Hotbar"), TEXT("Compass")};
			TArray<const UWidget*> Parts;
			for (const TCHAR* Name : Names)
			{
				const UWidget* Part = Hud->GetWidgetFromName(Name);
				ASSERT_THAT(IsNotNull(Part));
				Parts.Add(Part);
			}

			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeInWindow(*Hud, WindowSize, Parts);
			for (int32 Index = 0; Index < Parts.Num(); ++Index)
			{
				const FSlateRect* Rect = Rects.Find(Parts[Index]);
				ASSERT_THAT(IsTrue(
					Rect != nullptr, *FString::Printf(TEXT("%s was not laid out at %dx%d"), Names[Index], PixelSize.X, PixelSize.Y)));
				const bool bInside = Rect->Left >= -OverlapTolerance && Rect->Top >= -OverlapTolerance
					&& Rect->Right <= WindowSize.X + OverlapTolerance && Rect->Bottom <= WindowSize.Y + OverlapTolerance;
				ASSERT_THAT(
					IsTrue(bInside, *FString::Printf(TEXT("%s leaves the screen at %dx%d"), Names[Index], PixelSize.X, PixelSize.Y)));
				for (int32 Other = Index + 1; Other < Parts.Num(); ++Other)
				{
					const FSlateRect* OtherRect = Rects.Find(Parts[Other]);
					ASSERT_THAT(IsTrue(OtherRect != nullptr, *FString::Printf(TEXT("%s was not laid out"), Names[Other])));
					ASSERT_THAT(IsFalse(Overlap(*Rect, *OtherRect),
						*FString::Printf(TEXT("%s and %s overlap at %dx%d"), Names[Index], Names[Other], PixelSize.X, PixelSize.Y)));
				}
			}
		}

		/** The compass shows only with a zone and its panorama loaded, so the check waits for it. */
		void CheckWhenTheCompassShows(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			Spawner.InitializeGameSubsystems();
			SlateWidget = Hud->TakeWidget();
			ASSERT_THAT(IsNotNull(VestigeWidgetLayout::BringUpCompass(*Hud, Spawner.GetWorld())));
			const UVestigeCompassWidget* Compass = Cast<UVestigeCompassWidget>(Hud->GetWidgetFromName(TEXT("Compass")));
			ASSERT_THAT(IsNotNull(Compass));
			TestCommandBuilder
				.Until(
					TEXT("the compass loads its panorama"),
					[Compass]()
					{
						return Compass->GetVisibility() == ESlateVisibility::HitTestInvisible;
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this, PixelSize, UIScalePercent]()
					{
						CheckPartsDoNotOverlap(PixelSize, UIScalePercent);
					});
		}

		TEST_METHOD(ThePartsNeverOverlapAt1280x800) { CheckWhenTheCompassShows(FIntPoint(1280, 800), 100); }

		TEST_METHOD(ThePartsNeverOverlapAt1920x1080) { CheckWhenTheCompassShows(FIntPoint(1920, 1080), 100); }

		TEST_METHOD(ThePartsNeverOverlapAt150PercentOn1280x800) { CheckWhenTheCompassShows(FIntPoint(1280, 800), 150); }

		/**
		 * The tray's tabs for a held item with a long label, with the player seated: the tray rises to hold the two-line tab, and
		 * neither the tray nor a tab overlaps a card or leaves the screen. Measured with the long label put in hand after the
		 * first layout, as in play.
		 */
		void CheckTabsDoNotOverlap(const FIntPoint& PixelSize, int32 UIScalePercent)
		{
			Spawner.InitializeGameSubsystems();
			UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Catalog));
			const VestigeTestSeatedFarmer::FSeat Seat = VestigeTestSeatedFarmer::Seat(Spawner);
			UVestigeItemData& Long = Spawner.SpawnObject<UVestigeItemData>();
			Long.SetContentIdForTests(TEXT("Test.LongLabel"));
			Long.SetDisplayNameForTests(FText::FromString(TEXT("Extra Large Cabbage Seeds (10 days to ripen)")));
			Catalog->AddForTests(Long);
			FVestigeInventorySaveData Bag;
			Bag.Slots = {{1, Long.GetContentId(), 1}};
			ASSERT_THAT(IsTrue(Seat.Inventory->RestoreFromSaveData(Bag) == 0));
			Hud = CreateWidget<UVestigeHudWidget>(Seat.Controller, Hud->GetClass());
			ASSERT_THAT(IsNotNull(Hud));

			const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * UIScalePercent / 100.f;
			ASSERT_THAT(IsTrue(DpiScale > 0.f));
			const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
			const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
			Window->SetContent(Hud->TakeWidget());
			// After the widget is built, which finds the card slots the layout moves.
			Hud->UpdateCardLayoutForTests(WindowSize, UIScalePercent);
			Window->Resize(WindowSize);
			ASSERT_THAT(IsTrue(Seat.Inventory->SelectHotbarSlot(1)));

			const UUserWidget* Tray = Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("Hotbar")));
			ASSERT_THAT(IsNotNull(Tray));
			const TCHAR* Names[] = {TEXT("StatusCard"), TEXT("TargetCard")};
			TArray<const UWidget*> Cards;
			for (const TCHAR* Name : Names)
			{
				Cards.Add(Hud->GetWidgetFromName(Name));
				ASSERT_THAT(IsNotNull(Cards.Last()));
			}
			const UWidget* HeldTab = Tray->GetWidgetFromName(TEXT("HeldTab"));
			const UWidget* BagTab = Tray->GetWidgetFromName(TEXT("BagTab"));
			ASSERT_THAT(IsTrue(HeldTab && BagTab));
			TArray<const UWidget*> Parts = Cards;
			Parts.Append({Tray, HeldTab, BagTab});
			const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeAgain(Window, Parts);

			const FString Where = FString::Printf(TEXT("at %dx%d, %d%%"), PixelSize.X, PixelSize.Y, UIScalePercent);
			for (const UWidget* Part : Parts)
			{
				const FSlateRect* Rect = Rects.Find(Part);
				ASSERT_THAT(IsTrue(Rect != nullptr, *(Part->GetName() + TEXT(" was not laid out ") + Where)));
				const bool bInside = Rect->Left >= -OverlapTolerance && Rect->Top >= -OverlapTolerance
					&& Rect->Right <= WindowSize.X + OverlapTolerance && Rect->Bottom <= WindowSize.Y + OverlapTolerance;
				ASSERT_THAT(IsTrue(bInside, *(Part->GetName() + TEXT(" leaves the screen ") + Where)));
			}

			// The tray must hold its tabs, and the cards must clear the tray and its tabs.
			const FSlateRect& TrayRect = Rects.FindChecked(Tray);
			for (const UWidget* Tab : {HeldTab, BagTab})
			{
				const FSlateRect& TabRect = Rects.FindChecked(Tab);
				ASSERT_THAT(IsTrue(TabRect.Top >= TrayRect.Top - OverlapTolerance,
					*FString::Printf(TEXT("%s rises %.1f above the tray's top, %s (tray height %.1f)"), *Tab->GetName(),
						TrayRect.Top - TabRect.Top, *Where, TrayRect.Bottom - TrayRect.Top)));
				for (const UWidget* Card : Cards)
				{
					const FSlateRect& CardRect = Rects.FindChecked(Card);
					const FString Message = FString::Printf(TEXT("%s [%.0f,%.0f,%.0f,%.0f] overlaps %s [%.0f,%.0f,%.0f,%.0f] %s"), *Tab->GetName(),
						TabRect.Left, TabRect.Top, TabRect.Right, TabRect.Bottom, *Card->GetName(), CardRect.Left, CardRect.Top, CardRect.Right,
						CardRect.Bottom, *Where);
					ASSERT_THAT(IsFalse(Overlap(TabRect, Rects.FindChecked(Card)), *Message));
				}
			}
			for (const UWidget* Card : Cards)
			{
				const FSlateRect& CardRect = Rects.FindChecked(Card);
				const FString Message = FString::Printf(TEXT("%s [%.0f,%.0f,%.0f,%.0f] overlaps the tray [%.0f,%.0f,%.0f,%.0f] %s"), *Card->GetName(),
					CardRect.Left, CardRect.Top, CardRect.Right, CardRect.Bottom, TrayRect.Left, TrayRect.Top, TrayRect.Right, TrayRect.Bottom, *Where);
				ASSERT_THAT(IsFalse(Overlap(TrayRect, CardRect), *Message));
			}
		}

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt1280x800) { CheckTabsDoNotOverlap(FIntPoint(1280, 800), 100); }

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt1920x1080) { CheckTabsDoNotOverlap(FIntPoint(1920, 1080), 100); }

		TEST_METHOD(TheTabsNeverOverlapTheCardsAt150PercentOn1280x800) { CheckTabsDoNotOverlap(FIntPoint(1280, 800), 150); }

		TEST_METHOD(TheCompassKeepsItsAuthoredWidthAtEveryScale)
		{
			SlateWidget = Hud->TakeWidget();
			const UWidget* Compass = Hud->GetWidgetFromName(TEXT("Compass"));
			ASSERT_THAT(IsNotNull(Compass));
			const UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Compass->Slot);
			ASSERT_THAT(IsNotNull(Slot));
			const FVector2D AuthoredSize = Slot->GetSize();
			const FAnchors AuthoredAnchors = Slot->GetAnchors();
			const FVector2D AuthoredAlignment = Slot->GetAlignment();
			ASSERT_THAT(IsTrue(AuthoredSize.X > 0.f));
			const UVestigeCompassWidget* CompassWidget = Cast<UVestigeCompassWidget>(Compass);
			ASSERT_THAT(IsNotNull(CompassWidget));
			const UWidget* Marker = CompassWidget->GetWidgetFromName(TEXT("HeadingMarker"));
			const UWidget* Viewport = CompassWidget->GetWidgetFromName(TEXT("CompassViewport"));
			ASSERT_THAT(IsNotNull(Marker));
			ASSERT_THAT(IsNotNull(Viewport));
			const float Left = Cast<UCanvasPanelSlot>(Viewport->Slot)->GetOffsets().Left;
			for (const int32 UIScalePercent : {60, 100, 150})
			{
				Hud->UpdateCardLayoutForTests(FVector2D(1920.f, 1080.f), UIScalePercent);
				const FString Message = FString::Printf(TEXT("at %d%%"), UIScalePercent);
				ASSERT_THAT(IsNear(Slot->GetSize().X, AuthoredSize.X, 0.01, *Message));
				ASSERT_THAT(IsNear(Slot->GetSize().Y, AuthoredSize.Y, 0.01, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Minimum.X, AuthoredAnchors.Minimum.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Minimum.Y, AuthoredAnchors.Minimum.Y, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAnchors().Maximum.X, AuthoredAnchors.Maximum.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAlignment().X, AuthoredAlignment.X, 0.001, *Message));
				ASSERT_THAT(IsNear(Slot->GetAlignment().Y, AuthoredAlignment.Y, 0.001, *Message));

				// A centred player puts the marker at the middle of the frame, whatever the interface scale.
				Hud->SetCompassView(0.f, 960.f, 1920.f);
				const UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(Marker->Slot);
				ASSERT_THAT(IsNotNull(MarkerSlot));
				ASSERT_THAT(IsNear(MarkerSlot->GetPosition().X, AuthoredSize.X / 2.0 - Left, 0.1, *Message));
			}
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
