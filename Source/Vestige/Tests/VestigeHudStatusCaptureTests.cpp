// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/WidgetAnimation.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "CQTest.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Layout/Geometry.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardPresenter.h"
#include "UI/VestigeTargetCardView.h"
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

	bool HasLiveHudAndStatusArtwork()
	{
		UVestigeHudWidget* Hud = FindStatusHud();
		UWorld* World = VestigeTestGame::FindGameWorld();
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		const UImage* Vignette = Hud ? Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette"))) : nullptr;
		const UUserWidget* Money = Hud ? Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("MoneyLine"))) : nullptr;
		const UTextBlock* MoneyText = Money ? Cast<UTextBlock>(Money->GetWidgetFromName(TEXT("MoneyText"))) : nullptr;
		return Hud && Viewport && Viewport->Viewport && Vignette && Vignette->GetVisibility() != ESlateVisibility::Collapsed && MoneyText
			&& !MoneyText->GetText().IsEmpty();
	}

	struct FCoinsVignetteClearance
	{
		double Pixels = -1.0;
		FVector2D CoinsLeftPixel = FVector2D::ZeroVector;
		FVector2D VignetteRightPixel = FVector2D::ZeroVector;
		FIntPoint ViewportSize = FIntPoint::ZeroValue;
		double DpiScale = 0.0;
		bool bIsValid = false;
	};

	FCoinsVignetteClearance MeasurePhysicalClearanceBesideCoins(const UVestigeHudWidget* Hud)
	{
		FCoinsVignetteClearance Clearance;
		UWorld* World = VestigeTestGame::FindGameWorld();
		UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
		const UImage* Vignette = Hud ? Cast<UImage>(Hud->GetWidgetFromName(TEXT("ZoneVignette"))) : nullptr;
		const UUserWidget* Money = Hud ? Cast<UUserWidget>(Hud->GetWidgetFromName(TEXT("MoneyLine"))) : nullptr;
		const UTextBlock* MoneyText = Money ? Cast<UTextBlock>(Money->GetWidgetFromName(TEXT("MoneyText"))) : nullptr;
		if (!World || !Viewport || !Viewport->Viewport || !Vignette || !MoneyText)
		{
			return Clearance;
		}

		const FGeometry& CoinsGeometry = MoneyText->GetCachedGeometry();
		const FGeometry& VignetteGeometry = Vignette->GetCachedGeometry();
		FVector2D CoinsViewportPosition;
		FVector2D VignetteViewportPosition;
		USlateBlueprintLibrary::LocalToViewport(World, CoinsGeometry, FVector2D(0.0, 0.0), Clearance.CoinsLeftPixel, CoinsViewportPosition);
		USlateBlueprintLibrary::LocalToViewport(
			World, VignetteGeometry, FVector2D(VignetteGeometry.GetLocalSize().X, 0.0), Clearance.VignetteRightPixel, VignetteViewportPosition);
		Clearance.ViewportSize = Viewport->Viewport->GetSizeXY();
		Clearance.DpiScale = UWidgetLayoutLibrary::GetViewportScale(World);
		Clearance.Pixels = Clearance.CoinsLeftPixel.X - Clearance.VignetteRightPixel.X;
		Clearance.bIsValid = true;
		return Clearance;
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
		double ChangedAt = 0.0;
		FCoinsVignetteClearance LastClearance;
		bool bClearanceCheckStarted = false;

		/** Near the ends of the authored pulse (10% and 100%), with room for the frame a poll lands on. */
		static constexpr float LowPointOpacity = 0.15f;
		static constexpr float HighPointOpacity = 0.95f;

		bool IsPulsing() const
		{
			return Hud.IsValid() && Pulse.IsValid() && Light.IsValid() && Hud->IsAnimationPlaying(Pulse.Get());
		}

		AFTER_EACH()
		{
			if (bClearanceCheckStarted && (!LastClearance.bIsValid || LastClearance.Pixels < 8.0))
			{
				UE_LOG(LogTemp, Warning,
					TEXT("Coins/vignette clearance check %s: %.2f physical px at %dx%d "
						 "(Coins left X %.2f, vignette right X %.2f, viewport DPI scale %.3f)"),
					LastClearance.bIsValid ? TEXT("below 8 px") : TEXT("unavailable"), LastClearance.Pixels, LastClearance.ViewportSize.X,
					LastClearance.ViewportSize.Y, LastClearance.CoinsLeftPixel.X, LastClearance.VignetteRightPixel.X,
					LastClearance.DpiScale);
			}
			LastClearance = FCoinsVignetteClearance();
			bClearanceCheckStarted = false;
		}

		void CaptureState(int32 Index, const TCHAR* Name, int32 Stamina, bool bWarning, bool bExhausted, int32 Water, int32 Contamination)
		{
			const FString Path = CaptureDirectory / FString::Printf(TEXT("HudStatus_%s.png"), Name);
			TestCommandBuilder
				.Then(
					[this, Index, Stamina, bWarning, bExhausted, Water, Contamination]()
					{
						UVestigeHudWidget* Current = Hud.Get();
						ASSERT_THAT(IsNotNull(Current));
						Current->SetStamina(
							FText::FromString(FString::Printf(TEXT("Stamina %d / 100"), Stamina)), Stamina, 100, bWarning, bExhausted);
						FVestigeTargetCardView Tile;
						Tile.Name = FText::FromString(TEXT("Tilled soil"));
						Tile.Note = FVestigeTargetCardPresenter::FormatWater(Water);
						Tile.bWatered = Water > 0;
						Tile.Contamination = Contamination;
						Current->SetTargetCard(Tile);
						ChangedAt = FPlatformTime::Seconds();
						UE_LOG(LogTemp, Display, TEXT("Preparing HUD status capture %d"), Index);
					})
				.Until(
					TEXT("the status card settles"),
					[this]()
					{
						return FPlatformTime::Seconds() - ChangedAt >= 3.0;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[Path]()
					{
						FScreenshotRequest::RequestScreenshot(Path, true, false);
					})
				.Until(
					TEXT("the status screenshot is written"),
					[Path]()
					{
						return IFileManager::Get().FileExists(*Path);
					},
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
					TEXT("the local HUD and enlarged vignette are active"),
					[]()
					{
						return HasLiveHudAndStatusArtwork();
					},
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
						ASSERT_THAT(IsTrue(Stamina && Meter && Warning && Exhausted));
						OriginalStamina = Stamina->GetText();
						OriginalPercent = Meter->GetPercent();
						bOriginalWarning = Warning->GetVisibility() != ESlateVisibility::Collapsed;
						bOriginalExhausted = Exhausted->GetVisibility() != ESlateVisibility::Collapsed;
					});
			CaptureState(0, TEXT("Normal"), 72, false, false, 1, 0);
			CaptureState(1, TEXT("Zero"), 0, true, false, 1, 1);
			CaptureState(2, TEXT("Exhausted"), 0, true, true, 2, 2);
			TestCommandBuilder.Then(
				[this]()
				{
					if (UVestigeHudWidget* Current = Hud.Get())
					{
						Current->SetStamina(
							OriginalStamina, FMath::RoundToInt(OriginalPercent * 10000.f), 10000, bOriginalWarning, bOriginalExhausted);
						Current->SetTargetCard(FVestigeTargetCardView());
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
			CaptureDirectory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
			IFileManager::Get().MakeDirectory(*CaptureDirectory, true);
			const FString LowCapturePath = CaptureDirectory / TEXT("HudStatus_StaminaPulseLow.png");
			const FString HighCapturePath = CaptureDirectory / TEXT("HudStatus_StaminaPulseHigh.png");
			TestCommandBuilder
				.Until(
					TEXT("the local HUD, vignette and Coins line are active"),
					[]()
					{
						return HasLiveHudAndStatusArtwork();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						Hud = FindStatusHud();
						UVestigeHudWidget* Current = Hud.Get();
						ASSERT_THAT(IsNotNull(Current));
						const FObjectProperty* Property =
							FindFProperty<FObjectProperty>(UVestigeHudWidget::StaticClass(), TEXT("StaminaPulse"));
						ASSERT_THAT(IsNotNull(Property));
						Pulse = Cast<UWidgetAnimation>(Property->GetObjectPropertyValue_InContainer(Current));
						ASSERT_THAT(IsNotNull(Pulse.Get()));
						Light = Cast<UImage>(Current->GetWidgetFromName(TEXT("StaminaLight")));
						ASSERT_THAT(IsNotNull(Light.Get()));
						const UTextBlock* Stamina = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaText")));
						const UProgressBar* Meter = Cast<UProgressBar>(Current->GetWidgetFromName(TEXT("StaminaMeter")));
						const UTextBlock* Warning = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("StaminaWarningText")));
						const UTextBlock* Exhausted = Cast<UTextBlock>(Current->GetWidgetFromName(TEXT("ExhaustedText")));
						UImage* Vignette = Cast<UImage>(Current->GetWidgetFromName(TEXT("ZoneVignette")));
						ASSERT_THAT(IsTrue(Stamina && Meter && Warning && Exhausted && Vignette));
						UWorld* World = VestigeTestGame::FindGameWorld();
						UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
						ASSERT_THAT(IsTrue(Viewport && Viewport->Viewport));
						const FIntPoint ViewportSize = Viewport->Viewport->GetSizeXY();
						const bool bSupportedResolution = ViewportSize == FIntPoint(1280, 800) || ViewportSize == FIntPoint(1920, 1080);
						ASSERT_THAT(IsTrue(bSupportedResolution));
						ASSERT_THAT(IsTrue(Vignette->GetVisibility() != ESlateVisibility::Collapsed));
						OriginalTargetName = CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetNameText")))->GetText();
						OriginalTargetDetails = CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetDetailsText")))->GetText();
						OriginalTargetNameVisibility =
							CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetNameText")))->GetVisibility();
						OriginalTargetDetailsVisibility =
							CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetDetailsText")))->GetVisibility();
						OriginalStamina = Stamina->GetText();
						OriginalPercent = Meter->GetPercent();
						bOriginalWarning = Warning->GetVisibility() != ESlateVisibility::Collapsed;
						bOriginalExhausted = Exhausted->GetVisibility() != ESlateVisibility::Collapsed;
						Current->SetTargetCard(FVestigeTargetCardView{
							FText::FromString(TEXT("HUD capture target")), FText::FromString(TEXT("Resolved target details."))});
						Current->SetStamina(FText::FromString(TEXT("Stamina 1 / 100")), 1, 100, false, false);
					})
				.Until(
					TEXT("the rendered Coins line clears the vignette by at least eight physical pixels"),
					[this]()
					{
						bClearanceCheckStarted = true;
						LastClearance = MeasurePhysicalClearanceBesideCoins(Hud.Get());
						return LastClearance.bIsValid && LastClearance.Pixels >= 8.0;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						LastClearance = MeasurePhysicalClearanceBesideCoins(Hud.Get());
						ASSERT_THAT(IsTrue(LastClearance.bIsValid));
						UE_LOG(LogTemp, Display, TEXT("Coins-to-vignette physical clearance: %.2f px at %dx%d"), LastClearance.Pixels,
							LastClearance.ViewportSize.X, LastClearance.ViewportSize.Y);
					})
				.Until(
					TEXT("the pulse stops"),
					[this]()
					{
						return Hud.IsValid() && Pulse.IsValid() && !Hud->IsAnimationPlaying(Pulse.Get());
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						Hud->SetStamina(FText::FromString(TEXT("Stamina 0 / 100")), 0, 100, true, false);
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the pulse plays"),
					[this]()
					{
						return Hud.IsValid() && Pulse.IsValid() && Hud->IsAnimationPlaying(Pulse.Get());
					},
					FTimespan::FromSeconds(10.0))
				.Until(
					TEXT("the pulse reaches its low point"),
					[this]()
					{
						return IsPulsing() && Light->GetRenderOpacity() < LowPointOpacity;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[LowCapturePath]()
					{
						FScreenshotRequest::RequestScreenshot(LowCapturePath, true, false);
					})
				.Until(
					TEXT("the low point screenshot is written"),
					[LowCapturePath]()
					{
						return IFileManager::Get().FileExists(*LowCapturePath);
					},
					FTimespan::FromSeconds(15.0))
				.Until(
					TEXT("the pulse is back at its high point"),
					[this]()
					{
						return IsPulsing() && Light->GetRenderOpacity() > HighPointOpacity;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[HighCapturePath]()
					{
						FScreenshotRequest::RequestScreenshot(HighCapturePath, true, false);
					})
				.Until(
					TEXT("the high point screenshot is written"),
					[HighCapturePath]()
					{
						return IFileManager::Get().FileExists(*HighCapturePath);
					},
					FTimespan::FromSeconds(15.0))
				.Until(
					TEXT("more than two whole cycles have passed"),
					[this]()
					{
						return Pulse.IsValid() && FPlatformTime::Seconds() - ChangedAt > 2.5 * Pulse->GetEndTime();
					},
					FTimespan::FromSeconds(20.0))
				.Until(
					TEXT("the pulse still loops and is dim again"),
					[this]()
					{
						return IsPulsing() && Light->GetRenderOpacity() < LowPointOpacity;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						Hud->SetStamina(FText::GetEmpty(), 1, 100, false, false);
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the pulse has stopped for half a second"),
					[this]()
					{
						return FPlatformTime::Seconds() - ChangedAt > 0.5;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						ASSERT_THAT(IsTrue(Hud.IsValid() && Pulse.IsValid() && Light.IsValid()));
						ASSERT_THAT(IsFalse(Hud->IsAnimationPlaying(Pulse.Get())));
						ASSERT_THAT(IsTrue(Light->IsVisible()));
						ASSERT_THAT(IsNear(Light->GetRenderOpacity(), 1.f, 0.001f));
						Hud->SetStamina(FText::GetEmpty(), 0, 100, true, false);
					})
				.Until(
					TEXT("the pulse replays"),
					[this]()
					{
						return IsPulsing() && Light->GetRenderOpacity() < LowPointOpacity;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						if (UVestigeHudWidget* Current = Hud.Get())
						{
							Current->SetStamina(
								OriginalStamina, FMath::RoundToInt(OriginalPercent * 10000.f), 10000, bOriginalWarning, bOriginalExhausted);
							const FText OriginalName = OriginalTargetName;
							const FText OriginalDetails = OriginalTargetDetails;
							Current->SetTargetCard(FVestigeTargetCardView{OriginalName, OriginalDetails});
							UTextBlock* Name = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetNameText")));
							UTextBlock* Details = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Current, TEXT("TargetDetailsText")));
							if (Name && Details)
							{
								Name->SetText(OriginalName);
								Name->SetVisibility(OriginalTargetNameVisibility);
								Details->SetText(OriginalDetails);
								Details->SetVisibility(OriginalTargetDetailsVisibility);
							}
						}
					});
		}

		FText OriginalTargetName;
		FText OriginalTargetDetails;
		ESlateVisibility OriginalTargetNameVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalTargetDetailsVisibility = ESlateVisibility::Collapsed;
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
