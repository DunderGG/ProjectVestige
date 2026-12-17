// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Components/Widget.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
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
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
