// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "UI/VestigeHudWidget.h"

namespace VestigeUIScaleTests
{
	/** Restore the process-wide engine setting even if an assertion stops a test. */
	class FScopedApplicationScale
	{
	public:
		FScopedApplicationScale() : Original(GetDefault<UUserInterfaceSettings>()->ApplicationScale) {}
		~FScopedApplicationScale() { GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = Original; }

	private:
		float Original;
	};

	/** A unique temporary config file, removed even on an assertion failure. */
	class FScopedSettingsFile
	{
	public:
		FScopedSettingsFile()
		{
			const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Automation/Temp"));
			IFileManager::Get().MakeDirectory(*Directory, true);
			Path = FPaths::CreateTempFilename(*Directory, TEXT("UIScale"), TEXT(".ini"));
		}
		~FScopedSettingsFile()
		{
			GConfig->UnloadFile(Path);
			IFileManager::Get().Delete(*Path);
		}

		FString Path;
	};

	TEST_CLASS(UIScale, "Vestige")
	{
		TEST_METHOD(ScaleClampsAndSnapsToTenPointSteps)
		{
			FScopedApplicationScale Restore;
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetUIScalePercent(0);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 80));
			Settings->SetUIScalePercent(114);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 110));
			Settings->SetUIScalePercent(116);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 120));
			Settings->SetUIScalePercent(999);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 150));
		}

		TEST_METHOD(ResetChangesOnlyUIScale)
		{
			FScopedApplicationScale Restore;
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 40);
			Settings->SetUIScalePercent(140);
			Settings->ResetUIScale();
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 100));
			ASSERT_THAT(IsTrue(Settings->GetVolumePercent(EVestigeVolumeCategory::Music) == 40));
		}

		TEST_METHOD(ScaleChangesAreAnnouncedOnce)
		{
			FScopedApplicationScale Restore;
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetUIScalePercent(100);
			TArray<int32> Heard;
			Settings->OnUIScaleChanged().AddLambda(
				[&Heard](int32 Percent)
				{
					Heard.Add(Percent);
				});
			Settings->SetUIScalePercent(130);
			Settings->SetUIScalePercent(131);
			ASSERT_THAT(IsTrue(Heard.Num() == 1));
			ASSERT_THAT(IsTrue(Heard[0] == 130));
			Settings->ResetUIScale();
			ASSERT_THAT(IsTrue(Heard.Num() == 2));
			ASSERT_THAT(IsTrue(Heard[1] == 100));
		}

		TEST_METHOD(ScaleMultipliesTheDpiCurveWithoutCompounding)
		{
			FScopedApplicationScale Restore;
			UUserInterfaceSettings* Ui = GetMutableDefault<UUserInterfaceSettings>();
			Ui->ApplicationScale = 1.f;
			const FIntPoint Sizes[] = {FIntPoint(1280, 800), FIntPoint(1920, 1080)};
			const float Baselines[] = {Ui->GetDPIScaleBasedOnSize(Sizes[0]), Ui->GetDPIScaleBasedOnSize(Sizes[1])};
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetUIScalePercent(150);
			Settings->ApplyUIScale();
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Sizes); ++Index)
			{
				ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Ui->GetDPIScaleBasedOnSize(Sizes[Index]), Baselines[Index] * 1.5f)));
			}
			Settings->SetUIScalePercent(150);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Ui->ApplicationScale, 1.5f)));
			Settings->SetUIScalePercent(80);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Ui->GetDPIScaleBasedOnSize(Sizes[0]), Baselines[0] * 0.8f)));
		}

		TEST_METHOD(ScaleSurvivesAConfigRoundTrip)
		{
			FScopedApplicationScale Restore;
			FScopedSettingsFile File;
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetUIScalePercent(130);
			// Use the engine's normal config cache and an absolute, isolated file path.
			Settings->SaveConfig(CPF_Config, *File.Path, GConfig, false);
			FConfigFile Saved;
			Saved.Read(File.Path);
			int32 Stored = 0;
			ASSERT_THAT(IsTrue(Saved.GetInt(TEXT("/Script/Vestige.VestigeSettingsLocal"), TEXT("UIScalePercent"), Stored)));
			ASSERT_THAT(IsTrue(Stored == 130));
			UVestigeSettingsLocal* Loaded = NewObject<UVestigeSettingsLocal>();
			UObject::FLoadConfigParams Load;
			Load.ConfigClass = UVestigeSettingsLocal::StaticClass();
			Load.OverrideFile = &Saved;
			Loaded->LoadConfig(Load);
			ASSERT_THAT(IsTrue(Loaded->GetUIScalePercent() == 130));
		}

		TEST_METHOD(CardsKeepReadableBoundsAtLargeScale)
		{
			const FVestigeHudCardLayout Normal = UVestigeHudWidget::CalculateCardLayout(FVector2D(1920, 1080));
			ASSERT_THAT(IsTrue(Normal.CardSize.Equals(FVector2D(480, 270), 0.1)));
			ASSERT_THAT(IsFalse(Normal.bAboveHotbar));
			const FVestigeHudCardLayout Large = UVestigeHudWidget::CalculateCardLayout(FVector2D(1152, 720));
			ASSERT_THAT(IsTrue(Large.CardSize.X >= 432 && Large.CardSize.Y >= 270));
			ASSERT_THAT(IsTrue(Large.bAboveHotbar));
			ASSERT_THAT(IsTrue(Large.CardBottom >= Large.Margin + 162));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
