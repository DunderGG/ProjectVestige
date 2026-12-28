// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/VestigeTuneData.h"
#include "Audio/VestigeTuneSubsystem.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/TextBlock.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Layout/Geometry.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "Player/VestigePlayerCharacter.h"
#include "Tests/VestigeTestGame.h"
#include "Tests/VestigeTestTargetCard.h"
#include "Time/VestigeClockSaveData.h"
#include "Time/VestigeClockSubsystem.h"
#include "UI/VestigeFocusMarkerComponent.h"
#include "UI/VestigeFocusPromptWidget.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeHotbarWidget.h"
#include "UI/VestigeHudWidget.h"
#include "UI/VestigePromptPlacement.h"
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
		FText OriginalContamination;
		ESlateVisibility OriginalNameVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalDetailsVisibility = ESlateVisibility::Collapsed;
		ESlateVisibility OriginalContaminationVisibility = ESlateVisibility::Collapsed;

		/** One step of a capture: what to do, then how long to wait before the next step. */
		struct FCaptureStep
		{
			TFunction<void()> Action;
			double WaitSeconds = 1.0;
		};

		int32 CaptureStepIndex = 0;
		double CaptureStepAt = 0.0;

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
						return Hud && Hud->GetWidgetFromName(TEXT("StatusText"))
							&& VestigeTestTargetCard::FindPart(Hud, TEXT("TargetNameText"))
							&& VestigeTestTargetCard::FindPart(Hud, TEXT("TargetDetailsText"));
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
						const FVector2D ViewSize(Size.X, Size.Y);
						// The cards' drawn rectangles: both stay inside the viewport and the status card ends before the target card begins.
						TMap<FName, FBox2D> CardRects;
						for (const FName CardName : {FName(TEXT("StatusCard")), FName(TEXT("TargetCard"))})
						{
							const UWidget* Card = Hud->GetWidgetFromName(CardName);
							ASSERT_THAT(IsNotNull(Card));
							const FGeometry& Geometry = Card->GetCachedGeometry();
							FVector2D Min;
							FVector2D Max;
							FVector2D Unused;
							USlateBlueprintLibrary::LocalToViewport(World, Geometry, FVector2D::ZeroVector, Min, Unused);
							USlateBlueprintLibrary::LocalToViewport(World, Geometry, Geometry.GetLocalSize(), Max, Unused);
							const FBox2D Rect(Min, Max);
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
						UTextBlock* Name = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TargetNameText")));
						UTextBlock* Details = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TargetDetailsText")));
						UTextBlock* Contamination = Cast<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TileText")));
						ASSERT_THAT(IsTrue(Status && Name && Details && Contamination));
						OriginalStatus = Status->GetText();
						OriginalName = Name->GetText();
						OriginalDetails = Details->GetText();
						OriginalContamination = Contamination->GetText();
						OriginalNameVisibility = Name->GetVisibility();
						OriginalDetailsVisibility = Details->GetVisibility();
						OriginalContaminationVisibility = Contamination->GetVisibility();
						Status->SetText(FText::FromString(TEXT("Late Summer Harvest, Day 28")));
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
						Hud->SetIdleCardText(
							FText::FromString(TEXT("A mountain range rises beyond the northern edge of the wide valley around the farm.")));
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the longer idle text is rendered"),
					[this]()
					{
						return FPlatformTime::Seconds() - ChangedAt >= 1.0;
					},
					FTimespan::FromSeconds(10.0))
				.Then(
					[this]()
					{
						FScreenshotRequest::RequestScreenshot(IdlePath, true, false);
					})
				.Until(
					TEXT("the longer idle screenshot is written"),
					[this]()
					{
						return IFileManager::Get().FileExists(*IdlePath);
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[this]()
					{
						UVestigeHudWidget* Hud = FindHud();
						ASSERT_THAT(IsNotNull(Hud));
						CastChecked<UTextBlock>(Hud->GetWidgetFromName(TEXT("StatusText")))->SetText(OriginalStatus);
						Hud->SetTargetCard(FVestigeTargetCardView{OriginalName, OriginalDetails});
						UTextBlock* Name = CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TargetNameText")));
						UTextBlock* Details = CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TargetDetailsText")));
						UTextBlock* Contamination = CastChecked<UTextBlock>(VestigeTestTargetCard::FindPart(Hud, TEXT("TileText")));
						Name->SetVisibility(OriginalNameVisibility);
						Details->SetVisibility(OriginalDetailsVisibility);
						Contamination->SetText(OriginalContamination);
						Contamination->SetVisibility(OriginalContaminationVisibility);
						UE_LOG(LogTemp, Display, TEXT("HUD captures written to %s, %s and %s"), *NormalPath, *LongPath, *IdlePath);
					});
		}

		/**
		 * Opt-in: with -TuneNameCapture, shoots the longest tune's name in the live game by day, on white cloud, at night, at
		 * 1280x800 and at 150% interface scale with a target prompt under the compass, then a plain shot of the farm by day. Run in
		 * a -userdir of its own: it sets the interface scale.
		 */
		TEST_METHOD(CaptureTuneName)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("TuneNameCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local farm HUD is active"),
					[]()
					{
						return FindHud() != nullptr;
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						CaptureStepIndex = 0;
						// The first frames settle, and the morning's own piece and name pass.
						CaptureStepAt = FPlatformTime::Seconds() + 15.0;
					})
				.Until(
					TEXT("every tune name capture has run"),
					[this]()
					{
						const TArray<FCaptureStep> Steps = MakeTuneNameSteps();
						const double Wait = CaptureStepIndex == 0 ? 0.0 : Steps[CaptureStepIndex - 1].WaitSeconds;
						if (FPlatformTime::Seconds() - CaptureStepAt < Wait)
						{
							return false;
						}
						if (CaptureStepIndex >= Steps.Num())
						{
							return true;
						}
						Steps[CaptureStepIndex].Action();
						++CaptureStepIndex;
						CaptureStepAt = FPlatformTime::Seconds();
						return false;
					},
					FTimespan::FromSeconds(360.0))
				.Then(
					[]()
					{
						UE_LOG(LogTemp, Display, TEXT("Tune name captures written to %s"), *FPaths::ScreenShotDir());
					});
		}

		/** Says a tune with TuneName started, as the music does. A new tune each time, so its name shows again. */
		static void ReportTune(const FString& TuneName)
		{
			UVestigeTuneData* Tune = NewObject<UVestigeTuneData>();
			Tune->AddToRoot();
			Tune->SetForTests(FText::FromString(TuneName), {});
			if (UVestigeTuneSubsystem* Tunes = UVestigeTuneSubsystem::Get(VestigeTestGame::FindGameWorld()))
			{
				Tunes->ReportStarted(*Tune);
			}
		}

		static FString FindLongestTuneName()
		{
			FString Longest;
			for (const TCHAR* Suffix :
				{TEXT("Morning1"), TEXT("Morning2"), TEXT("Morning3"), TEXT("Day1"), TEXT("Day2"), TEXT("Evening1"), TEXT("Evening2")})
			{
				const UVestigeTuneData* Tune = LoadObject<UVestigeTuneData>(
					nullptr, *FString::Printf(TEXT("/Game/Vestige/Audio/Music/DA_Tune_%s.DA_Tune_%s"), Suffix, Suffix));
				const FString Name = Tune ? Tune->GetTuneName().ToString() : FString();
				if (Name.Len() > Longest.Len())
				{
					Longest = Name;
				}
			}
			return Longest;
		}

		static void Command(const TCHAR* Text)
		{
			const UWorld* World = VestigeTestGame::FindGameWorld();
			if (APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr)
			{
				Controller->ConsoleCommand(Text);
			}
		}

		static void Look(float Pitch, float Yaw)
		{
			const UWorld* World = VestigeTestGame::FindGameWorld();
			if (APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr)
			{
				Controller->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
			}
		}

		static void SetHour(float Hour)
		{
			if (UVestigeClockSubsystem* Clock = UVestigeClockSubsystem::Get(VestigeTestGame::FindGameWorld()))
			{
				FVestigeClockSaveData Time = Clock->GetSaveData();
				Time.TimeOfDay = Hour;
				Clock->RestoreFromSaveData(Time);
			}
		}

		/** Stands a made-up prompt where the game puts one whose thing is at the top right corner of the screen. */
		static void ShowPromptTopRight()
		{
			UWorld* World = VestigeTestGame::FindGameWorld();
			UVestigeHudWidget* Hud = FindHud();
			APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
			if (!Hud || !Controller || !Controller->GetHUD() || !World->GetGameViewport())
			{
				return;
			}
			if (UVestigeFocusMarkerComponent* Marker = Controller->GetHUD()->FindComponentByClass<UVestigeFocusMarkerComponent>())
			{
				Marker->SetComponentTickEnabled(false);
			}
			FVector2D ViewSize;
			World->GetGameViewport()->GetViewportSize(ViewSize);
			const FVector2D LayoutSize = ViewSize / UWidgetLayoutLibrary::GetViewportScale(World);
			UVestigeFocusPromptWidget* Prompt = Hud->GetFocusPrompt();
			Hud->SetPrompt({FText::FromString(TEXT("F")), FText::FromString(TEXT("Buy Cabbage Seeds (40)"))});
			Prompt->SetShown(true);
			Prompt->ForceLayoutPrepass();
			Prompt->Place(
				VestigePromptPlacement::GetTopLeft(FVector2D(LayoutSize.X, 0.0), Prompt->GetDesiredSize(), Hud->GetPromptArea(LayoutSize)));
		}

		/** Adds a shot of the longest name, or of Shown, once it is fully visible. */
		static void AddNameShot(TArray<FCaptureStep>& Steps, const TCHAR* File, const FString& Shown)
		{
			const FString Path =
				FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()) / FString::Printf(TEXT("TuneName_%s.png"), File);
			Steps.Add({[Shown]()
				{
					ReportTune(Shown);
				},
				3.8});
			Steps.Add({[Path]()
				{
					FScreenshotRequest::RequestScreenshot(Path, true, false);
				},
				4.0});
		}

		static TArray<FCaptureStep> MakeTuneNameSteps()
		{
			const FString Longest = FindLongestTuneName();
			TArray<FCaptureStep> Steps;
			Steps.Add({[]()
				{
					Command(TEXT("r.SetRes 1920x1080w"));
				},
				4.0});
			Steps.Add({[]()
				{
					SetHour(11.5f);
				},
				8.0});
			AddNameShot(Steps, TEXT("Devlog_1920"), TEXT("How Tall We Were"));
			AddNameShot(Steps, TEXT("Day_1920"), Longest);
			// Up into the sky, all round, to find cloud behind the corner.
			for (int32 Turn = 0; Turn < 12; ++Turn)
			{
				const float Yaw = Turn * 30.f;
				Steps.Add({[Yaw]()
					{
						Look(30.f, Yaw);
					},
					3.0});
				AddNameShot(Steps, *FString::Printf(TEXT("Sky_%d"), Turn * 30), Longest);
			}
			Steps.Add({[]()
				{
					Look(-10.f, 0.f);
					SetHour(23.f);
				},
				8.0});
			AddNameShot(Steps, TEXT("Night_1920"), Longest);
			Steps.Add({[]()
				{
					Look(25.f, 0.f);
				},
				4.0});
			AddNameShot(Steps, TEXT("NightSky_1920"), Longest);
			Steps.Add({[]()
				{
					Look(-10.f, 0.f);
					SetHour(11.5f);
					Command(TEXT("r.SetRes 1280x800w"));
				},
				8.0});
			AddNameShot(Steps, TEXT("Day_1280"), Longest);
			Steps.Add({[]()
				{
					if (UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get())
					{
						Settings->SetUIScalePercent(150);
					}
				},
				3.0});
			AddNameShot(Steps, TEXT("Scale150_1280_Clear"), Longest);
			// The prompt is placed once the name shows, as the marker places it every frame in the game.
			const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()) / TEXT("TuneName_Scale150_1280.png");
			Steps.Add({[Longest]()
				{
					ReportTune(Longest);
				},
				3.8});
			Steps.Add({[]()
				{
					ShowPromptTopRight();
				},
				0.5});
			Steps.Add({[Path]()
				{
					FScreenshotRequest::RequestScreenshot(Path, true, false);
				},
				4.0});
			return Steps;
		}

		FText ShortLabel;

		/**
		 * Opt-in: with -HotbarCapture, shoots the hotbar in the live game on the keyboard and on a gamepad, with a long label,
		 * at 1920x1080 and 1280x800, and with the bag open at 1280x800. The pictures go in the userdir's screenshot folder.
		 */
		TEST_METHOD(CaptureHotbar)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("HotbarCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local farm HUD is active"),
					[]()
					{
						const UVestigeHudWidget* Hud = FindHud();
						return Hud && Hud->GetWidgetFromName(TEXT("Hotbar"));
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						CaptureStepIndex = 0;
						CaptureStepAt = FPlatformTime::Seconds();
						// The label of the hotbar as the game starts it, read once: the steps change the text.
						const UVestigeHudWidget* Hud = FindHud();
						const UWidget* Hotbar = Hud ? Hud->GetWidgetFromName(TEXT("Hotbar")) : nullptr;
						const UUserWidget* Tray = Cast<UUserWidget>(Hotbar);
						const UTextBlock* HeldText = Tray ? Cast<UTextBlock>(Tray->GetWidgetFromName(TEXT("ItemInHandText"))) : nullptr;
						ShortLabel = HeldText ? HeldText->GetText() : FText::GetEmpty();
					})
				.Until(
					TEXT("every capture step has run"),
					[this]()
					{
						UWorld* World = VestigeTestGame::FindGameWorld();
						APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
						UVestigeHudWidget* Hud = FindHud();
						UVestigeHotbarWidget* Hotbar = Hud ? Cast<UVestigeHotbarWidget>(Hud->GetWidgetFromName(TEXT("Hotbar"))) : nullptr;
						UTextBlock* HeldText = Hotbar ? Cast<UTextBlock>(Hotbar->GetWidgetFromName(TEXT("ItemInHandText"))) : nullptr;
						AVestigePlayerCharacter* Farmer = Controller ? Cast<AVestigePlayerCharacter>(Controller->GetPawn()) : nullptr;
						if (!Controller || !Hotbar || !HeldText || !Farmer)
						{
							return false;
						}
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						const FText LongLabel = FText::FromString(TEXT("Extra Large Cabbage Seeds (10 days to ripen)"));
						const FText Short = ShortLabel;
						auto Shoot = [Directory](const TCHAR* Name)
						{
							const FString Path = Directory / FString::Printf(TEXT("Hotbar_%s.png"), Name);
							FScreenshotRequest::RequestScreenshot(Path, true, false);
						};
						auto Device = [Hotbar, HeldText](EVestigeHintDevice Pad, const FText& Label)
						{
							Hotbar->SetDeviceForTests(Pad);
							HeldText->SetText(Label);
						};
						const EVestigeHintDevice Keys = EVestigeHintDevice::KeyboardAndMouse;
						const EVestigeHintDevice Pad = EVestigeHintDevice::Gamepad;
						const TArray<FCaptureStep> Steps = {
							{[=]()
								{
									Controller->ConsoleCommand(TEXT("r.SetRes 1920x1080w"));
								},
								4.0},
							{[=]()
								{
									Shoot(TEXT("1920_Keyboard"));
								},
								3.0},
							{[=]()
								{
									Device(Pad, Short);
								},
								1.5},
							{[=]()
								{
									Shoot(TEXT("1920_Gamepad"));
								},
								3.0},
							{[=]()
								{
									Device(Pad, LongLabel);
								},
								1.5},
							{[=]()
								{
									Shoot(TEXT("1920_GamepadLong"));
								},
								3.0},
							{[=]()
								{
									Device(Keys, LongLabel);
								},
								1.5},
							{[=]()
								{
									Shoot(TEXT("1920_KeyboardLong"));
								},
								3.0},
							{[=]()
								{
									Controller->ConsoleCommand(TEXT("r.SetRes 1280x800w"));
								},
								4.0},
							{[=]()
								{
									Shoot(TEXT("1280_KeyboardLong"));
								},
								3.0},
							{[=]()
								{
									Device(Pad, LongLabel);
								},
								1.5},
							{[=]()
								{
									Shoot(TEXT("1280_GamepadLong"));
								},
								3.0},
							{[=]()
								{
									Device(Keys, Short);
								},
								1.5},
							{[=]()
								{
									Shoot(TEXT("1280_Keyboard"));
								},
								3.0},
							{[=]()
								{
									Farmer->RequestBag();
								},
								3.0},
							{[=]()
								{
									Shoot(TEXT("1280_Bag"));
								},
								3.0},
						};
						const double Wait = CaptureStepIndex == 0 ? 3.0 : Steps[CaptureStepIndex - 1].WaitSeconds;
						if (FPlatformTime::Seconds() - CaptureStepAt < Wait)
						{
							return false;
						}
						if (CaptureStepIndex >= Steps.Num())
						{
							return true;
						}
						Steps[CaptureStepIndex].Action();
						++CaptureStepIndex;
						CaptureStepAt = FPlatformTime::Seconds();
						return false;
					},
					FTimespan::FromSeconds(150.0))
				.Then(
					[]()
					{
						UE_LOG(LogTemp, Display, TEXT("Hotbar captures written to %s"), *FPaths::ScreenShotDir());
					});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
