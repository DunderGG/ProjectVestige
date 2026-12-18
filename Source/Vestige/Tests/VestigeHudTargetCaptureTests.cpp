// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/TextBlock.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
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
#include "Player/VestigeKeyHints.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestTargetCard.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigeTargetCardView.h"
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
		/** Growth meter shots: a 3-day crop two days in, a ripe 10-day crop and a 20-day crop (the bar) at day 6. */
		FString GrowthPaths[3];
		/** The tallest card: a ripe crop with the water and contamination lines and the prompt. */
		FString TallestPath;
		/** A ripe crop with its prompt, and the well, whose card names it and leaves the rest to the prompt. */
		FString RipePath;
		FString WellPath;
		double ChangedAt = 0.0;

		/** The turnip's item, whose icon is the capture cards' picture, or null when the catalogue lacks it. */
		const UVestigeItemData* FindTurnip() const
		{
			const UWorld* World = VestigeTestGame::FindGameWorld();
			const UVestigeContentCatalog* Catalog = UVestigeContentCatalog::Get(World);
			return Catalog ? Catalog->Find<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, TEXT("Base.Turnip"))) : nullptr;
		}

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
						const UTextBlock* Name = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Card, TEXT("TargetNameText")));
						const UTextBlock* Details = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Card, TEXT("TargetDetailsText")));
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
						Card->SetTargetCard(FVestigeTargetCardView{BedName, BedDetails});
						Card->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Sleep"))});
						const FIntPoint Size = World->GetGameViewport()->Viewport->GetSizeXY();
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						TargetPath = Directory / FString::Printf(TEXT("HudTarget_%dx%d.png"), Size.X, Size.Y);
						IdlePath = Directory / FString::Printf(TEXT("HudIdle_%dx%d.png"), Size.X, Size.Y);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*TargetPath)));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*IdlePath)));
						TallestPath = Directory / FString::Printf(TEXT("HudTallest_%dx%d.png"), Size.X, Size.Y);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*TallestPath)));
						RipePath = Directory / FString::Printf(TEXT("HudRipe_%dx%d.png"), Size.X, Size.Y);
						WellPath = Directory / FString::Printf(TEXT("HudWell_%dx%d.png"), Size.X, Size.Y);
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*RipePath)));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*WellPath)));
						static const TCHAR* const GrowthNames[] = {TEXT("Growing3"), TEXT("Ripe10"), TEXT("Growing20")};
						for (int32 Index = 0; Index < 3; ++Index)
						{
							GrowthPaths[Index] =
								Directory / FString::Printf(TEXT("HudGrowth_%s_%dx%d.png"), GrowthNames[Index], Size.X, Size.Y);
							ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*GrowthPaths[Index])));
						}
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
					Widget->SetPrompt(FVestigeKeyHint());
					Widget->SetIdleCardText(Hud->GetZoneData()->GetTips()[0]);
				});
			Capture(&IdlePath);
			const struct
			{
				int32 Days;
				int32 DaysToMature;
			} Growths[] = {{2, 3}, {10, 10}, {6, 20}};
			for (int32 Index = 0; Index < 3; ++Index)
			{
				TestCommandBuilder.Then(
					[this, Index, Growths]()
					{
						ASSERT_THAT(IsTrue(Widget.IsValid()));
						FVestigeTargetCardView View;
						View.Name = FText::FromString(TEXT("Turnip"));
						View.Details = FText::FromString(TEXT("Growth 2 / 3"));
						View.Note = FText::FromString(TEXT("Water 1 · grows tonight"));
						View.bWatered = true;
						View.PictureItem = FindTurnip();
						View.GrowthDays = Growths[Index].Days;
						View.GrowthDaysToMature = Growths[Index].DaysToMature;
						Widget->SetTargetCard(View);
					});
				Capture(&GrowthPaths[Index]);
			}
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(Widget.IsValid()));
					FVestigeTargetCardView View;
					View.Name = FText::FromString(TEXT("Turnip"));
					View.Details = FText::FromString(TEXT("Growth 2 / 3"));
					View.Note = FText::FromString(TEXT("No growth tonight · 1 more watered night"));
					View.Contamination = 2;
					View.PictureItem = FindTurnip();
					View.GrowthDays = 2;
					View.GrowthDaysToMature = 3;
					Widget->SetTargetCard(View);
					Widget->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Harvest"))});
				});
			Capture(&TallestPath);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(Widget.IsValid()));
					FVestigeTargetCardView View;
					View.Name = FText::FromString(TEXT("Turnip"));
					View.Details = FText::FromString(TEXT("Ready to harvest"));
					View.PictureItem = FindTurnip();
					View.GrowthDays = 3;
					View.GrowthDaysToMature = 3;
					Widget->SetTargetCard(View);
					Widget->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Harvest"))});
				});
			Capture(&RipePath);
			TestCommandBuilder.Then(
				[this]()
				{
					ASSERT_THAT(IsTrue(Widget.IsValid()));
					FVestigeTargetCardView View;
					View.Name = FText::FromString(TEXT("Well"));
					Widget->SetTargetCard(View);
					Widget->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Fill can (24 left)"))});
				});
			Capture(&WellPath);
			TestCommandBuilder.Then(
				[this]()
				{
					if (Widget.IsValid())
					{
						Widget->SetPrompt(FVestigeKeyHint());
						Widget->SetTargetCard(FVestigeTargetCardView{OriginalName, OriginalDetails});
					}
				});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
