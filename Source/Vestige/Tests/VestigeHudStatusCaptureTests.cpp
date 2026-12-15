// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeHudWidget.h"
#include "UObject/UnrealType.h"
#include "UnrealClient.h"

namespace VestigeHudStatusCaptureTests
{
	UVestigeHudWidget* FindStatusHud()
	{
		UWorld* World = VestigeTestGame::FindGameWorld();
		if (!World)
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

	/** Opt-in presentation captures in a local game. Use a separate userdir for each run. */
	TEST_CLASS_WITH_FLAGS(HudStatusCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TWeakObjectPtr<UVestigeHudWidget> Hud;
		TWeakObjectPtr<UWidgetAnimation> Pulse;
		TWeakObjectPtr<UImage> Light;
		FString CaptureDirectory;
		FText OriginalStamina;
		float OriginalPercent = 0.f;
		bool bOriginalWarning = false;
		bool bOriginalExhausted = false;
		bool bOriginalHasTile = false;
		int32 OriginalWater = 0;
		int32 OriginalContamination = 0;
		double ChangedAt = 0.0;

		void CaptureState(int32 Index, const TCHAR* Name, int32 Stamina, bool bWarning, bool bExhausted, int32 Water, int32 Contamination)
		{
			const FString Path = CaptureDirectory / FString::Printf(TEXT("HudStatus_%s.png"), Name);
			TestCommandBuilder
				.Then(
					[this, Index, Stamina, bWarning, bExhausted, Water, Contamination]()
					{
						UVestigeHudWidget* Current = Hud.Get();
						ASSERT_THAT(IsNotNull(Current));
						Current->SetStamina(FText::FromString(FString::Printf(TEXT("Stamina %d / 100"), Stamina)), Stamina, 100, bWarning, bExhausted);
						Current->SetTileStatus(Water, Contamination);
						ChangedAt = FPlatformTime::Seconds();
						UE_LOG(LogTemp, Display, TEXT("Preparing HUD status capture %d"), Index);
					})
				.Until(
					TEXT("the status card settles"),
					[this]() { return FPlatformTime::Seconds() - ChangedAt >= 3.0; },
					FTimespan::FromSeconds(10.0))
				.Then(
					[Path]()
					{
						FScreenshotRequest::RequestScreenshot(Path, true, false);
					})
				.Until(
					TEXT("the status screenshot is written"),
					[Path]() { return IFileManager::Get().FileExists(*Path); },
					FTimespan::FromSeconds(15.0));
		}

		TEST_METHOD(CaptureStatusStates)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("HudStatusCapture")))
			{
				return;
			}
			// Paths are resolved after the game is ready, before the state commands are queued.
			CaptureDirectory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
			IFileManager::Get().MakeDirectory(*CaptureDirectory, true);
			TestCommandBuilder
				.Until(
					TEXT("the local HUD is active"),
					[]() { return FindStatusHud() != nullptr; },
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						Hud = FindStatusHud();
						UVestigeHudWidget* Current = Hud.Get();
						ASSERT_THAT(IsNotNull(Current));
						const UTextBlock* Stamina = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaText")));
						const UProgressBar* Meter = Cast<UProgressBar>(Current->GetWidgetFromName(TEXT("StaminaMeter")));
						const UTextBlock* Warning = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaWarningText")));
						const UTextBlock* Exhausted = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("ExhaustedText")));
						const UTextBlock* Water = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("WaterText")));
						const UTextBlock* Contamination = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("TileText")));
						ASSERT_THAT(IsTrue(Stamina && Meter && Warning && Exhausted && Water && Contamination));
						OriginalStamina = Stamina->GetText();
						OriginalPercent = Meter->GetPercent();
						bOriginalWarning = Warning->GetVisibility() != ESlateVisibility::Collapsed;
						bOriginalExhausted = Exhausted->GetVisibility() != ESlateVisibility::Collapsed;
						bOriginalHasTile = Water->GetVisibility() != ESlateVisibility::Collapsed;
						OriginalWater = Water->GetText().EqualTo(UVestigeHudWidget::FormatWater(1)) ? 1 :
							Water->GetText().EqualTo(UVestigeHudWidget::FormatWater(2)) ? 2 : 0;
						OriginalContamination = Contamination->GetText().EqualTo(UVestigeHudWidget::FormatContamination(1)) ? 1 :
							Contamination->GetText().EqualTo(UVestigeHudWidget::FormatContamination(2)) ? 2 : 0;
					});
			CaptureState(0, TEXT("Normal"), 72, false, false, 1, 0);
			CaptureState(1, TEXT("Zero"), 0, true, false, 1, 1);
			CaptureState(2, TEXT("Exhausted"), 0, true, true, 2, 2);
			TestCommandBuilder.Then(
				[this]()
				{
					if (UVestigeHudWidget* Current = Hud.Get())
					{
						Current->SetStamina(OriginalStamina, FMath::RoundToInt(OriginalPercent * 10000.f), 10000, bOriginalWarning, bOriginalExhausted);
						if (bOriginalHasTile)
						{
							Current->SetTileStatus(OriginalWater, OriginalContamination);
						}
						else
						{
							Current->ClearTileStatus();
						}
					}
					UE_LOG(LogTemp, Display, TEXT("HUD status captures written to %s"), *CaptureDirectory);
				});
		}

		/** Queued animation playback needs the live game widget's animation tick. */
		TEST_METHOD(PulsePlaysStopsAndReplays)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("HudStatusCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local HUD is active"),
					[]() { return FindStatusHud() != nullptr; },
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						Hud = FindStatusHud();
						UVestigeHudWidget* Current = Hud.Get();
						ASSERT_THAT(IsNotNull(Current));
						const FObjectProperty* Property = FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), TEXT("StaminaPulse"));
						ASSERT_THAT(IsNotNull(Property));
						Pulse = Cast<UWidgetAnimation>(Property->GetObjectPropertyValue_InContainer(Current));
						ASSERT_THAT(IsNotNull(Pulse.Get()));
						Light = Cast<UImage>(Current->GetWidgetFromName(TEXT("StaminaLight")));
						ASSERT_THAT(IsNotNull(Light.Get()));
						const UTextBlock* Stamina = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaText")));
						const UProgressBar* Meter = Cast<UProgressBar>(Current->GetWidgetFromName(TEXT("StaminaMeter")));
						const UTextBlock* Warning = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaWarningText")));
						const UTextBlock* Exhausted = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("ExhaustedText")));
						ASSERT_THAT(IsTrue(Stamina && Meter && Warning && Exhausted));
						OriginalStamina = Stamina->GetText();
						OriginalPercent = Meter->GetPercent();
						bOriginalWarning = Warning->GetVisibility() != ESlateVisibility::Collapsed;
						bOriginalExhausted = Exhausted->GetVisibility() != ESlateVisibility::Collapsed;
						Current->SetStamina(FText::GetEmpty(), 1, 100, false, false);
					})
				.Until(
					TEXT("the pulse stops"),
					[this]() { return Hud.IsValid() && Pulse.IsValid() && !Hud->IsAnimationPlaying(Pulse.Get()); },
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]() { Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false); })
				.Until(
					TEXT("the pulse plays"),
					[this]() { return Hud.IsValid() && Pulse.IsValid() && Hud->IsAnimationPlaying(Pulse.Get()); },
					FTimespan::FromSeconds(10.0))
				.Until(
					TEXT("the authored pulse dims the stamina light"),
					[this]()
					{
						return Hud.IsValid() && Pulse.IsValid() && Light.IsValid() && Hud->IsAnimationPlaying(Pulse.Get())
							&& Light->GetRenderOpacity() < 0.9f;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]() { Hud->SetStamina(FText::GetEmpty(), 1, 100, false, false); })
				.Until(
					TEXT("the pulse stops after playing"),
					[this]()
					{
						return Hud.IsValid() && Pulse.IsValid() && Light.IsValid() && !Hud->IsAnimationPlaying(Pulse.Get())
							&& FMath::IsNearlyEqual(Light->GetRenderOpacity(), 1.f, 0.02f);
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]() { Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false); })
				.Until(
					TEXT("the pulse replays"),
					[this]() { return Hud.IsValid() && Pulse.IsValid() && Hud->IsAnimationPlaying(Pulse.Get()); },
					FTimespan::FromSeconds(10.0))
				.Until(
					TEXT("the replay finishes at full opacity"),
					[this]()
					{
						return Hud.IsValid() && Pulse.IsValid() && Light.IsValid() && !Hud->IsAnimationPlaying(Pulse.Get())
							&& FMath::IsNearlyEqual(Light->GetRenderOpacity(), 1.f, 0.02f);
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						if (UVestigeHudWidget* Current = Hud.Get())
						{
							Current->SetStamina(OriginalStamina, FMath::RoundToInt(OriginalPercent * 10000.f), 10000, bOriginalWarning, bOriginalExhausted);
						}
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
