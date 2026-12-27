// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Game/VestigePlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeHUD.h"
#include "UI/VestigeSettingsWidget.h"
#include "UnrealClient.h"

namespace VestigeUIScaleCaptureTests
{
	AVestigePlayerController* FindController()
	{
		const UWorld* World = VestigeTestGame::FindGameWorld();
		return World ? Cast<AVestigePlayerController>(World->GetFirstPlayerController()) : nullptr;
	}

	UVestigeSettingsWidget* FindOpenSettings()
	{
		const UWorld* World = VestigeTestGame::FindGameWorld();
		for (TObjectIterator<UVestigeSettingsWidget> It; It; ++It)
		{
			if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->GetWorld() == World && It->IsActivated())
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Capture in a separate userdir at the desired resolution with -UIScaleCapture. */
	TEST_CLASS_WITH_FLAGS(UIScaleCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		int32 OriginalPercent = 100;
		double ChangedAt = 0.0;
		FString Directory;

		void Capture(int32 Percent, bool bSettings)
		{
			const FString Path =
				Directory / FString::Printf(TEXT("UIScale_%d_%s.png"), Percent, bSettings ? TEXT("Settings") : TEXT("Hud"));
			TestCommandBuilder
				.Then(
					[this, Percent, bSettings]()
					{
						UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get();
						AVestigePlayerController* Controller = FindController();
						ASSERT_THAT(IsTrue(Settings && Controller));
						if (bSettings)
						{
							Controller->GetHUD<AVestigeHUD>()->ShowSettings();
						}
						else
						{
							Settings->SetUIScalePercent(Percent);
							Settings->ApplyUIScale();
						}
						ChangedAt = FPlatformTime::Seconds();
					})
				.Until(
					TEXT("the requested UI state settles"),
					[this, bSettings]()
					{
						return (FindOpenSettings() != nullptr) == bSettings && FPlatformTime::Seconds() - ChangedAt >= 3.0;
					},
					FTimespan::FromSeconds(15.0))
				.Then(
					[Path]()
					{
						FScreenshotRequest::RequestScreenshot(Path, true, false);
					})
				.Until(
					TEXT("the UI scale screenshot is written"),
					[Path]()
					{
						return IFileManager::Get().FileExists(*Path);
					},
					FTimespan::FromSeconds(15.0));
			if (bSettings)
			{
				TestCommandBuilder.Then(
					[]()
					{
						if (UVestigeSettingsWidget* Screen = FindOpenSettings())
						{
							Screen->DeactivateWidget();
						}
					});
			}
		}

		TEST_METHOD(CaptureHudAndSettingsAtEachScale)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("UIScaleCapture")))
			{
				return;
			}
			Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
			IFileManager::Get().MakeDirectory(*Directory, true);
			TestCommandBuilder
				.Until(
					TEXT("the player and settings are ready"),
					[]()
					{
						return FindController() && UVestigeSettingsLocal::Get() && !FindOpenSettings();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						OriginalPercent = UVestigeSettingsLocal::Get()->GetUIScalePercent();
					});
			for (const int32 Percent : {60, 100, 150})
			{
				Capture(Percent, false);
				Capture(Percent, true);
			}
			TestCommandBuilder.Then(
				[this]()
				{
					if (UVestigeSettingsLocal* Settings = UVestigeSettingsLocal::Get())
					{
						Settings->SetUIScalePercent(OriginalPercent);
						Settings->ApplyUIScale();
					}
					UE_LOG(LogTemp, Display, TEXT("UI scale captures written to %s"), *Directory);
				});
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
