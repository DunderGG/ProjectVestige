// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Components/ActorTestSpawner.h"
#include "Core/VestigeSettingsLocal.h"
#include "CQTest.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Tests/VestigeWidgetLayout.h"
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
		FActorTestSpawner Spawner;

		TEST_METHOD(ScaleClampsAndSnapsToTenPointSteps)
		{
			FScopedApplicationScale Restore;
			UVestigeSettingsLocal* Settings = NewObject<UVestigeSettingsLocal>();
			Settings->SetUIScalePercent(0);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 60));
			Settings->SetUIScalePercent(64);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 60));
			Settings->SetUIScalePercent(66);
			ASSERT_THAT(IsTrue(Settings->GetUIScalePercent() == 70));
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
			Settings->SetUIScalePercent(60);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Ui->GetDPIScaleBasedOnSize(Sizes[0]), Baselines[0] * 0.6f)));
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

		TEST_METHOD(CardsStayInsideTheActualViewport)
		{
			UClass* HudClass = LoadClass<UVestigeHudWidget>(nullptr, TEXT("/Game/Vestige/UI/WBP_Hud.WBP_Hud_C"));
			ASSERT_THAT(IsNotNull(HudClass));
			for (const FIntPoint PixelSize : {FIntPoint(1280, 800), FIntPoint(1920, 1080)})
			{
				for (const int32 Percent : {60, 100, 150})
				{
					// A new HUD for every layout, so a rectangle is never read from geometry painted at another size.
					UVestigeHudWidget* Hud = CreateWidget<UVestigeHudWidget>(&Spawner.GetWorld(), HudClass);
					ASSERT_THAT(IsNotNull(Hud));
					const float DpiScale = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(PixelSize) * Percent / 100.f;
					ASSERT_THAT(IsTrue(DpiScale > 0.f));
					const FVector2D WindowSize = FVector2D(PixelSize) / DpiScale;
					const TSharedRef<SWidget> Built = Hud->TakeWidget();
					static_cast<void>(Built);
					Hud->UpdateCardLayoutForTests(WindowSize);
					const UWidget* Status = Hud->GetWidgetFromName(TEXT("StatusCard"));
					const UWidget* Target = Hud->GetWidgetFromName(TEXT("TargetCard"));
					ASSERT_THAT(IsTrue(Status && Target));
					const TMap<const UWidget*, FSlateRect> Rects = VestigeWidgetLayout::ArrangeInWindow(*Hud, WindowSize, {Status, Target});
					for (const UWidget* Card : {Status, Target})
					{
						const FSlateRect* Rect = Rects.Find(Card);
						const FString Where = FString::Printf(TEXT("%s at %dx%d, %d%%"), *Card->GetName(), PixelSize.X, PixelSize.Y, Percent);
						ASSERT_THAT(IsTrue(Rect != nullptr, *Where));
						ASSERT_THAT(IsTrue(Rect->Left >= -0.5f && Rect->Top >= -0.5f && Rect->Right <= WindowSize.X + 0.5f
							&& Rect->Bottom <= WindowSize.Y + 0.5f, *Where));
					}
				}
			}
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
