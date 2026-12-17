// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Content/VestigeZoneData.h"
#include "CQTest.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Tests/VestigeTestGame.h"
#include "UI/VestigeHUD.h"
#include "UnrealClient.h"

namespace VestigeCompassCaptureTests
{
	APlayerController* FindController()
	{
		UWorld* World = VestigeTestGame::FindGameWorld();
		return World ? World->GetFirstPlayerController() : nullptr;
	}

	/** Opt-in visual evidence in a local game with a separate userdir. */
	TEST_CLASS_WITH_FLAGS(CompassCapture, "Vestige", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	{
		TWeakObjectPtr<APlayerController> Controller;
		FRotator OriginalRotation = FRotator::ZeroRotator;
		float NorthYaw = 0.f;
		float DesiredYaw = 0.f;
		double ChangedAt = 0.0;
		FString CapturePath;

		AFTER_EACH()
		{
			if (APlayerController* Local = Controller.Get())
			{
				Local->SetControlRotation(OriginalRotation);
			}
			Controller.Reset();
		}

		void CaptureView(float Offset, const FString& Label)
		{
			TestCommandBuilder
				.Then(
					[this, Offset, Label]()
					{
						APlayerController* Local = Controller.Get();
						ASSERT_THAT(IsTrue(Local && Local->PlayerCameraManager));
						const float ViewYaw = Local->PlayerCameraManager->GetCameraRotation().Yaw;
						DesiredYaw = FRotator::NormalizeAxis(NorthYaw + Offset);
						FRotator Control = Local->GetControlRotation();
						Control.Yaw += FMath::FindDeltaAngleDegrees(ViewYaw, DesiredYaw);
						Local->SetControlRotation(Control);
						ChangedAt = FPlatformTime::Seconds();
						const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
						IFileManager::Get().MakeDirectory(*Directory, true);
						CapturePath = Directory / (TEXT("Compass_") + Label + TEXT(".png"));
						ASSERT_THAT(IsFalse(IFileManager::Get().FileExists(*CapturePath)));
					})
				.Until(
					TEXT("the camera reaches the requested bearing and settles"),
					[this]()
					{
						const APlayerController* Local = Controller.Get();
						return Local && Local->PlayerCameraManager && FPlatformTime::Seconds() - ChangedAt >= 3.0
							&& FMath::Abs(FMath::FindDeltaAngleDegrees(Local->PlayerCameraManager->GetCameraRotation().Yaw, DesiredYaw)) < 1.f;
					},
					FTimespan::FromSeconds(15.0))
				.Then([this]() { FScreenshotRequest::RequestScreenshot(CapturePath, true, false); })
				.Until(
					TEXT("the compass screenshot is written"),
					[this]() { return IFileManager::Get().FileExists(*CapturePath); },
					FTimespan::FromSeconds(15.0))
				.Then([this]() { UE_LOG(LogTemp, Display, TEXT("Compass capture written to %s"), *CapturePath); });
		}

		TEST_METHOD(CaptureNorthAndTurnedViews)
		{
			if (!FParse::Param(FCommandLine::Get(), TEXT("CompassCapture")))
			{
				return;
			}
			TestCommandBuilder
				.Until(
					TEXT("the local HUD has zone data"),
					[]()
					{
						const APlayerController* Local = FindController();
						const AVestigeHUD* Hud = Local ? Cast<AVestigeHUD>(Local->GetHUD()) : nullptr;
						return Local && Local->GetLocalPlayer() && Local->PlayerCameraManager && Hud && Hud->GetZoneData();
					},
					FTimespan::FromSeconds(60.0))
				.Then(
					[this]()
					{
						APlayerController* Local = FindController();
						ASSERT_THAT(IsNotNull(Local));
						const AVestigeHUD* Hud = Cast<AVestigeHUD>(Local->GetHUD());
						ASSERT_THAT(IsTrue(Hud && Hud->GetZoneData()));
						Controller = Local;
						OriginalRotation = Local->GetControlRotation();
						NorthYaw = Hud->GetZoneData()->GetNorthYaw();
					});
			CaptureView(0.f, TEXT("North"));
			CaptureView(-1.f, TEXT("Seam"));
			CaptureView(90.f, TEXT("Turned"));
			CaptureView(180.f, TEXT("South"));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
