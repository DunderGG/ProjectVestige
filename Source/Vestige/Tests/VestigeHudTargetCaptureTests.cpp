// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/TextBlock.h"
#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/VestigeBed.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Interaction/VestigeInteractable.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UnrealClient.h"

namespace VestigeHudTargetCaptureTests
{
	/** Opt-in visual check using the farm's bed and zone copy in the live HUD. */
	TEST_CLASS_WITH_FLAGS(HudTargetCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TWeakObjectPtr<UVestigeHudWidget> Widget;
		FText OriginalName;
		FText OriginalDetails;
		FString TargetPath;
		FString IdlePath;
		double ChangedAt = 0.0;

		void Capture(const FString* Path)
		{
			TestCommandBuilder
				.Then([this]() { ChangedAt = FPlatformTime::Seconds(); })
				.Until(
					TEXT("the card settles"),
					[this]() { return FPlatformTime::Seconds() - ChangedAt >= 2.0; },
					FTimespan::FromSeconds(10.0))
				.Then([Path]() { FScreenshotRequest::RequestScreenshot(*Path, true, false); })
				.Until(
					TEXT("the card screenshot is written"),
					[Path]() { return IFileManager::Get().FileExists(**Path); },
					FTimespan::FromSeconds(15.0));
		}

		TEST_METHOD(CaptureBedAndIdleCards)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("HudTargetCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the farm HUD and zone are available"),
					[]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
						const AVestigeHUD* Hud = Local ? Cast<AVestigeHUD>(Local->GetHUD()) : nullptr;
						return Local && Local->GetLocalPlayer() && Hud && Hud->GetZoneData();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						ASSERT_THAT(IsNotNull(World));
						APlayerController* Local = World->GetFirstPlayerController();
						const AVestigeHUD* Hud = Local ? Cast<AVestigeHUD>(Local->GetHUD()) : nullptr;
						ASSERT_THAT(IsNotNull(Hud));
						const UVestigeZoneData* Zone = Hud->GetZoneData();
						ASSERT_THAT(IsNotNull(Zone));
						ASSERT_THAT(IsFalse(Zone->GetTips().IsEmpty()));
						TArray<UUserWidget*> Widgets;
						UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UVestigeHudWidget::StaticClass(), false);
						for (UUserWidget* Candidate : Widgets)
						{
							UVestigeHudWidget* Card = Cast<UVestigeHudWidget>(Candidate);
							if (Card && Card->IsActivated())
							{
								Widget = Card;
								break;
							}
						}
						UVestigeHudWidget* Card = Widget.Get();
						ASSERT_THAT(IsNotNull(Card));
						const UTextBlock* Name = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("TargetNameText")));
						const UTextBlock* Details = Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("TargetDetailsText")));
						ASSERT_THAT(IsTrue(Name && Details));
						OriginalName = Name->GetText();
						OriginalDetails = Details->GetText();
						AVestigeBed* Bed = nullptr;
						for (TActorIterator<AVestigeBed> It(World); It; ++It)
						{
							Bed = *It;
							break;
						}
						ASSERT_THAT(IsNotNull(Bed));
						FText BedName;
						FText BedDetails;
						TArray<FVestigeInteractionOption> Options;
						IVestigeInteractable::Execute_GetInteractionOptions(Bed, Local->GetPawn(), Options);
						ASSERT_THAT(IsFalse(Options.IsEmpty()));
						IVestigeInteractable::Execute_GetTargetCardInfo(Bed, Local->GetPawn(), Options[0], BedName, BedDetails);
						ASSERT_THAT(IsFalse(BedName.IsEmpty()));
						ASSERT_THAT(IsFalse(BedDetails.IsEmpty()));
						Card->SetTargetCardText(BedName, BedDetails);
						const FIntPoint Size = World->GetGameViewport()->Viewport->GetSizeXY();
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						TargetPath = Directory / FString::Printf(TEXT("HudTarget_%dx%d.png"), Size.X, Size.Y);
						IdlePath = Directory / FString::Printf(TEXT("HudIdle_%dx%d.png"), Size.X, Size.Y);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*TargetPath)));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*IdlePath)));
					});
			// Paths are resolved by the queued setup command.
			Capture(&TargetPath);
			TestCommandBuilder.Then(
				[this]()
				{
					UWorld* World = VestigeTestGame::FindGameWorld();
					APlayerController* Local = World ? World->GetFirstPlayerController() : nullptr;
					const AVestigeHUD* Hud = Local ? Cast<AVestigeHUD>(Local->GetHUD()) : nullptr;
					ASSERT_THAT(IsTrue(Widget.IsValid() && Hud && Hud->GetZoneData() && !Hud->GetZoneData()->GetTips().IsEmpty()));
					Widget->SetIdleCardText(Hud->GetZoneData()->GetTips()[0]);
				});
			Capture(&IdlePath);
			TestCommandBuilder.Then(
				[this]()
				{
					if (Widget.IsValid())
					{
						Widget->SetTargetCardText(OriginalName, OriginalDetails);
					}
				});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
