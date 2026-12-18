// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardView.h"
#include "UnrealClient.h"

namespace VestigeHudCaptureTests
{
	UVestigeHudWidget* FindHud()
	{
		UWorld* World = VestigeTestGame::FindGameWorld();
		if (!World || !World->GetFirstPlayerController() || !World->GetFirstPlayerController()->GetLocalPlayer())
		{
			return nullptr;
		}
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UVestigeHudWidget::StaticClass(), false);
		for (UUserWidget* Widget : Widgets)
		{
			if (UVestigeHudWidget* Hud = Cast<UVestigeHudWidget>(Widget))
			{
				if (Hud->IsActivated())
				{
					return Hud;
				}
			}
		}
		return nullptr;
	}

	/**
	 * Opt-in capture in a real local game. Run with -HudCompositionCapture and a separate -userdir.
	 * The screenshot directory belongs to that userdir. Text is restored after the captures.
	 */
	TEST_CLASS_WITH_FLAGS(HudCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		double ChangedAt = 0.0;
		FString NormalPath;
		FString LongPath;
		FString IdlePath;
		FText OriginalStatus;
		FText OriginalName;
		FText OriginalDetails;
		FText OriginalWater;
		FText OriginalContamination;
		ESlateVisibility OriginalNameVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalDetailsVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalWaterVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalContaminationVisibility = ESlateVisibility::Collapsed;

		TEST_METHOD(CaptureComposition)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("HudCompositionCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local farm HUD is active"),
					[]()
					{
						const UVestigeHudWidget* Hud = FindHud();
						return Hud && Hud->GetWidgetFromName(TEXT("StatusText")) && Hud->GetWidgetFromName(TEXT("TargetNameText"))
							&& Hud->GetWidgetFromName(TEXT("TargetDetailsText"));
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
						ASSERT_THAT(IsTrue(Viewport && Viewport->Viewport));
						const FIntPoint Size = Viewport->Viewport->GetSizeXY();
						const UVestigeHudWidget* Hud = FindHud();
						ASSERT_THAT(IsNotNull(Hud));
						const float Scale = UWidgetLayoutLibrary::GetViewportScale(World);
						const FVector2D ViewSize(Size.X, Size.Y);
						// The cards sit on point anchors (offsets are position and size), so their rectangles come from those:
						// both stay inside the viewport and the status card ends before the target card begins.
						TMap<FName, FBox2D> CardRects;
						for (const FName CardName : {FName(TEXT("StatusCard")), FName(TEXT("TargetCard"))})
						{
							const UWidget* Card = Hud->GetWidgetFromName(CardName);
							const UCanvasPanelSlot* Slot = Card ? Cast<UCanvasPanelSlot>(Card->Slot) : nullptr;
							ASSERT_THAT(IsNotNull(Slot));
							const FAnchors Anchors = Slot->GetAnchors();
							const FMargin Offsets = Slot->GetOffsets();
							const FVector2D CardSize = FVector2D(Offsets.Right, Offsets.Bottom) * Scale;
							const FVector2D Min =
								Anchors.Minimum * ViewSize + FVector2D(Offsets.Left, Offsets.Top) * Scale - Slot->GetAlignment() * CardSize;
							const FBox2D Rect(Min, Min + CardSize);
							const bool bInside = Rect.Min.X >= -0.5 && Rect.Min.Y >= -0.5 && Rect.Max.X <= ViewSize.X + 0.5
								&& Rect.Max.Y <= ViewSize.Y + 0.5;
							ASSERT_THAT(IsTrue(bInside, *CardName.ToString()));
							CardRects.Add(CardName, Rect);
						}
						ASSERT_THAT(IsTrue(CardRects[TEXT("StatusCard")].Max.X <= CardRects[TEXT("TargetCard")].Min.X));
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						NormalPath = Directory / FString::Printf(TEXT("Hud_%dx%d.png"), Size.X, Size.Y);
						LongPath = Directory / FString::Printf(TEXT("Hud_%dx%d_Long.png"), Size.X, Size.Y);
						IdlePath = Directory / FString::Printf(TEXT("Hud_%dx%d_LongIdle.png"), Size.X, Size.Y);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*NormalPath)));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*LongPath)));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*IdlePath)));
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the scene settles"),
					[this]()
					{
						return FPlatformTime::Seconds() - ChangedAt >= 3.0;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						FScreenshotRequest::RequestScreenshot(NormalPath, true, false);
					})
				.Until(
					TEXT("the normal screenshot is written"),
					[this]()
					{
						return IFileManager::Get().FileExists(*NormalPath);
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						UVestigeHudWidget* Hud = FindHud();
						ASSERT_THAT(IsNotNull(Hud));
						UTextBlock* Status = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("StatusText")));
						UTextBlock* Name = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetNameText")));
						UTextBlock* Details = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetDetailsText")));
						UTextBlock* Water = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("WaterText")));
						UTextBlock* Contamination = Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("TileText")));
						ASSERT_THAT(IsTrue(Status && Name && Details && Water && Contamination));
						OriginalStatus = Status->GetText();
						OriginalName = Name->GetText();
						OriginalDetails = Details->GetText();
						OriginalWater = Water->GetText();
						OriginalContamination = Contamination->GetText();
						OriginalNameVisibility = Name->GetVisibility();
						OriginalDetailsVisibility = Details->GetVisibility();
						OriginalWaterVisibility = Water->GetVisibility();
						OriginalContaminationVisibility = Contamination->GetVisibility();
						Status->SetText(FText::FromString(TEXT("Spring, Day 28   21:30")));
						Hud->SetTargetCard(FVestigeTargetCardView{FText::FromString(TEXT("Neighboring farm tile")),
							FText::FromString(TEXT("Growth 2/3 · No growth tonight — needs 1 more watered night before it can grow."))});
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the longer text is rendered"),
					[this]()
					{
						return FPlatformTime::Seconds() - ChangedAt >= 1.0;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						FScreenshotRequest::RequestScreenshot(LongPath, true, false);
					})
				.Until(
					TEXT("the longer screenshot is written"),
					[this]()
					{
						return IFileManager::Get().FileExists(*LongPath);
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						UVestigeHudWidget* Hud = FindHud();
						ASSERT_THAT(IsNotNull(Hud));
						Hud->SetIdleCardText(FText::FromString(TEXT("A mountain range rises beyond the northern edge of the wide valley around the farm.")));
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the longer idle text is rendered"),
					[this]() { return FPlatformTime::Seconds() - ChangedAt >= 1.0; },
					FTimespan::FromSeconds(10.0))
				.Then([this]() { FScreenshotRequest::RequestScreenshot(IdlePath, true, false); })
				.Until(
					TEXT("the longer idle screenshot is written"),
					[this]() { return IFileManager::Get().FileExists(*IdlePath); },
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						UVestigeHudWidget* Hud = FindHud();
						ASSERT_THAT(IsNotNull(Hud));
						CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("StatusText")))->SetText(OriginalStatus);
						Hud->SetTargetCard(FVestigeTargetCardView{OriginalName, OriginalDetails});
						UTextBlock* Name = CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetNameText")));
						UTextBlock* Details = CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("TargetDetailsText")));
						UTextBlock* Water = CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("WaterText")));
						UTextBlock* Contamination = CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("TileText")));
						Name->SetVisibility(OriginalNameVisibility);
						Details->SetVisibility(OriginalDetailsVisibility);
						Water->SetText(OriginalWater);
						Water->SetVisibility(OriginalWaterVisibility);
						Contamination->SetText(OriginalContamination);
						Contamination->SetVisibility(OriginalContaminationVisibility);
						UE_LOG(LogTemp, Display, TEXT("HUD captures written to %s, %s and %s"), *NormalPath, *LongPath, *IdlePath);
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
