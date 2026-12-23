// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Core/VestigeSettingsLocal.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Scalability.h"
#include "Tests/VestigeTestSettingsLocal.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeSettingsTests
{
	const TCHAR* const SettingsSection = TEXT("/Script/Vestige.VestigeSettingsLocal");

	/** What a volume change told its listener. */
	struct FHeardVolume
	{
		EVestigeVolumeCategory Category = EVestigeVolumeCategory::Master;
		int32 Percent = 0;
	};

	/** A project config file as it is on disk, so a test never reads the developer's own saved settings. */
	bool ReadProjectConfig(const TCHAR* FileName, FConfigFile& OutFile)
	{
		OutFile.Read(FPaths::Combine(FPaths::ProjectConfigDir(), FileName));
		return !OutFile.IsEmpty();
	}

	/** The scalability group names of DefaultGameUserSettings.ini, in the order of FQualityLevels. */
	const TCHAR* const QualityGroupKeys[] = {TEXT("sg.ViewDistanceQuality"), TEXT("sg.AntiAliasingQuality"), TEXT("sg.ShadowQuality"),
		TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.TextureQuality"),
		TEXT("sg.EffectsQuality"), TEXT("sg.FoliageQuality"), TEXT("sg.ShadingQuality"), TEXT("sg.LandscapeQuality")};

	TEST_CLASS(Settings, "Vestige")
	{
		UVestigeTestSettingsLocal* Local = nullptr;

		BEFORE_EACH()
		{
			// A new object copies the engine's settings class default, which holds the developer's loaded values.
			Local = NewObject<UVestigeTestSettingsLocal>();
			ASSERT_THAT(IsNotNull(Local));
			Local->SetToDefaults();
		}

		// ---- The engine's settings object ----

		TEST_METHOD(TheGameUsesTheVestigeSettings)
		{
			ASSERT_THAT(IsNotNull(GEngine));
			ASSERT_THAT(IsNotNull(GEngine->GameUserSettingsClass.Get()));
			ASSERT_THAT(IsTrue(GEngine->GameUserSettingsClass->IsChildOf(UVestigeSettingsLocal::StaticClass())));
			ASSERT_THAT(IsNotNull(UVestigeSettingsLocal::Get()));
		}

		TEST_METHOD(TheVolumeKeysAreTheFilesKeys)
		{
			// The names are the player's saved keys in GameUserSettings.ini, so they are never renamed.
			const UClass* SettingsClass = UVestigeSettingsLocal::StaticClass();
			ASSERT_THAT(AreEqual(SettingsClass->ClassConfigName.ToString(), FString(TEXT("GameUserSettings"))));
			for (const TCHAR* Name : {TEXT("MasterVolume"), TEXT("MusicVolume"), TEXT("EffectsVolume"), TEXT("VoiceVolume")})
			{
				const FIntProperty* Property = FindFProperty<FIntProperty>(SettingsClass, Name);
				ASSERT_THAT(IsNotNull(Property, Name));
				ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Config), Name));
			}
		}

		TEST_METHOD(TheDefaultsAreBorderlessVSyncAndFullVolume)
		{
			FConfigFile Defaults;
			ASSERT_THAT(IsTrue(ReadProjectConfig(TEXT("DefaultGameUserSettings.ini"), Defaults)));

			bool bVSync = false;
			ASSERT_THAT(IsTrue(Defaults.GetBool(SettingsSection, TEXT("bUseVSync"), bVSync)));
			ASSERT_THAT(IsTrue(bVSync));

			// 1 is borderless (EWindowMode::WindowedFullscreen); 0 would be exclusive fullscreen.
			for (const TCHAR* Key : {TEXT("FullscreenMode"), TEXT("LastConfirmedFullscreenMode"), TEXT("PreferredFullscreenMode")})
			{
				int32 Mode = INDEX_NONE;
				ASSERT_THAT(IsTrue(Defaults.GetInt(SettingsSection, Key, Mode), Key));
				ASSERT_THAT(IsTrue(Mode == static_cast<int32>(EWindowMode::WindowedFullscreen), Key));
			}
			for (const TCHAR* Key : {TEXT("MasterVolume"), TEXT("MusicVolume"), TEXT("EffectsVolume"), TEXT("VoiceVolume")})
			{
				int32 Percent = INDEX_NONE;
				ASSERT_THAT(IsTrue(Defaults.GetInt(SettingsSection, Key, Percent), Key));
				ASSERT_THAT(IsTrue(Percent == VestigeVolume::MaxPercent, Key));
			}
		}

		TEST_METHOD(VSyncIsNotPinnedByConfig)
		{
			// A r.VSync under [SystemSettings] would override the player's V-sync choice at every start.
			for (const TCHAR* FileName : {TEXT("DefaultEngine.ini"), TEXT("DefaultScalability.ini"), TEXT("DefaultDeviceProfiles.ini")})
			{
				FConfigFile File;
				if (!ReadProjectConfig(FileName, File))
				{
					continue;
				}
				FString Pinned;
				ASSERT_THAT(IsFalse(File.GetString(TEXT("SystemSettings"), TEXT("r.VSync"), Pinned), FileName));
			}
		}

		TEST_METHOD(TheDefaultQualityReadsAsHigh)
		{
			FConfigFile Defaults;
			ASSERT_THAT(IsTrue(ReadProjectConfig(TEXT("DefaultGameUserSettings.ini"), Defaults)));

			float ResolutionQuality = 0.f;
			ASSERT_THAT(IsTrue(Defaults.GetFloat(TEXT("ScalabilityGroups"), TEXT("sg.ResolutionQuality"), ResolutionQuality)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ResolutionQuality, 100.f)));

			Scalability::FQualityLevels Levels;
			int32* Groups[] = {&Levels.ViewDistanceQuality, &Levels.AntiAliasingQuality, &Levels.ShadowQuality,
				&Levels.GlobalIlluminationQuality, &Levels.ReflectionQuality, &Levels.PostProcessQuality, &Levels.TextureQuality,
				&Levels.EffectsQuality, &Levels.FoliageQuality, &Levels.ShadingQuality, &Levels.LandscapeQuality};
			static_assert(UE_ARRAY_COUNT(Groups) == UE_ARRAY_COUNT(QualityGroupKeys));
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Groups); ++Index)
			{
				ASSERT_THAT(
					IsTrue(Defaults.GetInt(TEXT("ScalabilityGroups"), QualityGroupKeys[Index], *Groups[Index]), QualityGroupKeys[Index]));
			}

			// High is 2: the level the frame budget is measured at (Architecture.md, section 10).
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::GetPresetOf(Levels) == 2));
		}

		// ---- Volumes ----

		TEST_METHOD(AVolumeIsClampedTo0To100)
		{
			for (const EVestigeVolumeCategory Category : VestigeVolume::Categories)
			{
				Local->SetVolumePercent(Category, -5);
				ASSERT_THAT(IsTrue(Local->GetVolumePercent(Category) == 0));

				Local->SetVolumePercent(Category, 150);
				ASSERT_THAT(IsTrue(Local->GetVolumePercent(Category) == 100));

				Local->SetVolumePercent(Category, 40);
				ASSERT_THAT(IsTrue(Local->GetVolumePercent(Category) == 40));
			}
		}

		TEST_METHOD(AHandEditedVolumeReadsClamped)
		{
			// A file edited by hand can hold anything: the read keeps the mix sane.
			const FIntProperty* Property = FindFProperty<FIntProperty>(UVestigeSettingsLocal::StaticClass(), TEXT("MusicVolume"));
			ASSERT_THAT(IsNotNull(Property));

			Property->SetPropertyValue_InContainer(Local, 500);
			ASSERT_THAT(IsTrue(Local->GetVolumePercent(EVestigeVolumeCategory::Music) == 100));

			Property->SetPropertyValue_InContainer(Local, -20);
			ASSERT_THAT(IsTrue(Local->GetVolumePercent(EVestigeVolumeCategory::Music) == 0));
		}

		TEST_METHOD(AVolumeChangeIsBroadcastOnce)
		{
			TArray<FHeardVolume> Heard;
			Local->OnVolumeChanged().AddLambda(
				[&Heard](EVestigeVolumeCategory Category, int32 Percent)
				{
					Heard.Add({Category, Percent});
				});

			Local->SetVolumePercent(EVestigeVolumeCategory::Music, 40);
			ASSERT_THAT(IsTrue(Heard.Num() == 1));
			ASSERT_THAT(IsTrue(Heard[0].Category == EVestigeVolumeCategory::Music));
			ASSERT_THAT(IsTrue(Heard[0].Percent == 40));

			// The same value, and a value that clamps to the same one, tell nobody.
			Local->SetVolumePercent(EVestigeVolumeCategory::Music, 40);
			Local->SetVolumePercent(EVestigeVolumeCategory::Master, 150);
			ASSERT_THAT(IsTrue(Heard.Num() == 1));

			Local->SetVolumePercent(EVestigeVolumeCategory::Music, 70);
			ASSERT_THAT(IsTrue(Heard.Num() == 2));
		}

		TEST_METHOD(AVolumeChangeNeitherSavesNorApplies)
		{
			Local->SetVolumePercent(EVestigeVolumeCategory::Voice, 20);

			// The screen saves when it closes; the volume subsystem, not the settings, sets the buses.
			ASSERT_THAT(IsTrue(Local->SaveCount == 0));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 0));
			ASSERT_THAT(IsTrue(Local->GraphicsApplyCount == 0));
		}

		TEST_METHOD(SetToDefaultsRestoresFullVolume)
		{
			for (const EVestigeVolumeCategory Category : VestigeVolume::Categories)
			{
				Local->SetVolumePercent(Category, 20);
			}

			Local->SetToDefaults();

			for (const EVestigeVolumeCategory Category : VestigeVolume::Categories)
			{
				ASSERT_THAT(IsTrue(Local->GetVolumePercent(Category) == 100));
			}
		}

		// ---- Reduced motion ----

		TEST_METHOD(ReducedMotionIsOffByDefault)
		{
			// The class default holds the initializer's value unless this machine's file has one of its own.
			bool bExpected = false;
			GConfig->GetBool(SettingsSection, TEXT("bReducedMotion"), bExpected, GGameUserSettingsIni);
			ASSERT_THAT(IsTrue(GetDefault<UVestigeSettingsLocal>()->IsMotionReduced() == bExpected));

			// The project ships no default that turns it on.
			FConfigFile Defaults;
			ASSERT_THAT(IsTrue(ReadProjectConfig(TEXT("DefaultGameUserSettings.ini"), Defaults)));
			bool bProjectDefault = false;
			Defaults.GetBool(SettingsSection, TEXT("bReducedMotion"), bProjectDefault);
			ASSERT_THAT(IsFalse(bProjectDefault));
		}

		TEST_METHOD(ReducedMotionKeyIsTheFilesKey)
		{
			// The name is the player's saved key in GameUserSettings.ini, so it is never renamed.
			const FBoolProperty* Property = FindFProperty<FBoolProperty>(UVestigeSettingsLocal::StaticClass(), TEXT("bReducedMotion"));
			ASSERT_THAT(IsNotNull(Property));
			ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Config)));
		}

		TEST_METHOD(AReducedMotionChangeIsBroadcastOnce)
		{
			TArray<bool> Heard;
			Local->OnReducedMotionChanged().AddLambda(
				[&Heard](bool bReduced)
				{
					Heard.Add(bReduced);
				});

			Local->SetMotionReduced(true);
			Local->SetMotionReduced(true);
			ASSERT_THAT(IsTrue(Heard.Num() == 1 && Heard[0]));
			ASSERT_THAT(IsTrue(Local->IsMotionReduced()));

			Local->SetMotionReduced(false);
			ASSERT_THAT(IsTrue(Heard.Num() == 2 && !Heard[1]));
			// The screen saves when it closes, not on the change.
			ASSERT_THAT(IsTrue(Local->SaveCount == 0));
		}

		TEST_METHOD(SetToDefaultsRestoresMotion)
		{
			Local->SetMotionReduced(true);
			int32 Restored = 0;
			Local->OnReducedMotionChanged().AddLambda(
				[&Restored](bool bReduced)
				{
					Restored += bReduced ? 0 : 1;
				});

			Local->SetToDefaults();

			ASSERT_THAT(IsFalse(Local->IsMotionReduced()));
			ASSERT_THAT(IsTrue(Restored == 1));
		}

		// ---- Quality ----

		TEST_METHOD(APresetSetsEveryGroupAndKeepsTheRenderResolution)
		{
			Local->ScalabilityQuality.SetFromSingleQualityLevel(2);
			Local->ScalabilityQuality.ResolutionQuality = 70.f;

			Local->SetQualityPreset(0);

			ASSERT_THAT(IsTrue(Local->GetQualityPreset() == 0));
			ASSERT_THAT(IsTrue(Local->ScalabilityQuality.ShadowQuality == 0));
			ASSERT_THAT(IsTrue(Local->ScalabilityQuality.TextureQuality == 0));
			ASSERT_THAT(IsTrue(Local->ScalabilityQuality.LandscapeQuality == 0));
			// The engine's own preset call would drop this to the level's resolution.
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Local->ScalabilityQuality.ResolutionQuality, 70.f)));

			Local->SetQualityPreset(3);
			ASSERT_THAT(IsTrue(Local->GetQualityPreset() == 3));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Local->ScalabilityQuality.ResolutionQuality, 70.f)));
		}

		TEST_METHOD(APresetOutsideTheOfferedOnesIsClamped)
		{
			Local->SetQualityPreset(9);
			ASSERT_THAT(IsTrue(Local->GetQualityPreset() == VestigeQuality::HighestPreset));

			Local->SetQualityPreset(-4);
			ASSERT_THAT(IsTrue(Local->GetQualityPreset() == VestigeQuality::LowestPreset));
		}

		TEST_METHOD(MixedGroupsReadAsCustom)
		{
			Scalability::FQualityLevels Levels;
			Levels.SetFromSingleQualityLevel(2);
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::GetPresetOf(Levels) == 2));

			// The render resolution is not a group of the preset.
			Levels.ResolutionQuality = 50.f;
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::GetPresetOf(Levels) == 2));

			Levels.ShadowQuality = 0;
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::GetPresetOf(Levels) == INDEX_NONE));

			// Cinematic (4) isn't one of the four presets the screen offers.
			Levels.SetFromSingleQualityLevel(4);
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::GetPresetOf(Levels) == INDEX_NONE));
		}

		TEST_METHOD(APresetAppliesTheGraphics)
		{
			Local->SetQualityPreset(1);

			ASSERT_THAT(IsTrue(Local->GraphicsApplyCount == 1));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 0));
		}

		// ---- Display ----

		TEST_METHOD(AVSyncChangeAppliesTheGraphicsOnce)
		{
			Local->SetVSyncAndApply(false);
			ASSERT_THAT(IsFalse(Local->IsVSyncEnabled()));
			ASSERT_THAT(IsTrue(Local->GraphicsApplyCount == 1));

			Local->SetVSyncAndApply(true);
			ASSERT_THAT(IsTrue(Local->IsVSyncEnabled()));
			ASSERT_THAT(IsTrue(Local->GraphicsApplyCount == 2));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 0));
		}

		/** Borderless at 1280 x 720: the display a revert goes back to. */
		void StartBorderless()
		{
			Local->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			Local->SetScreenResolution(FIntPoint(1280, 720));
			Local->ConfirmVideoMode();
		}

		/** The first resolution windowed mode offers, which is another mode than borderless. */
		FIntPoint FirstWindowedResolution() const
		{
			const TArray<FIntPoint> Offered = Local->GetResolutionsFor(EWindowMode::Windowed);
			return Offered.IsEmpty() ? FIntPoint(1280, 720) : Offered[0];
		}

		TEST_METHOD(ApplyingADisplayAppliesOnceUnconfirmed)
		{
			StartBorderless();
			const FIntPoint Wanted = FirstWindowedResolution();

			Local->ApplyDisplay(EWindowMode::Windowed, Wanted);

			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Local->GetScreenResolution() == Wanted));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 1));
			ASSERT_THAT(IsTrue(Local->GraphicsApplyCount == 0));
			ASSERT_THAT(IsTrue(Local->HasUnkeptDisplay()));
			// Not confirmed: the engine's last confirmed mode is still the one before.
			ASSERT_THAT(IsTrue(Local->GetLastConfirmedFullscreenMode() == EWindowMode::WindowedFullscreen));
		}

		TEST_METHOD(BorderlessChoosesTheDesktop)
		{
			ASSERT_THAT(
				IsTrue(Local->ChooseResolution(EWindowMode::WindowedFullscreen, FIntPoint(1280, 720)) == Local->GetDesktopResolution()));

			// Applying borderless draws at the desktop's size whatever resolution was asked for.
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::WindowedFullscreen, FIntPoint(800, 600));
			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Local->GetScreenResolution() == Local->GetDesktopResolution()));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 1));
		}

		TEST_METHOD(KeepingConfirmsWithoutApplying)
		{
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::Windowed, FirstWindowedResolution());

			Local->KeepDisplay();

			ASSERT_THAT(IsFalse(Local->HasUnkeptDisplay()));
			ASSERT_THAT(IsTrue(Local->GetLastConfirmedFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 1));
		}

		TEST_METHOD(RevertingGoesBackAndApplies)
		{
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::Windowed, FirstWindowedResolution());

			Local->RevertDisplay();

			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Local->GetScreenResolution() == FIntPoint(1280, 720)));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 2));
			ASSERT_THAT(IsFalse(Local->HasUnkeptDisplay()));
			ASSERT_THAT(IsTrue(Local->GetLastConfirmedFullscreenMode() == EWindowMode::WindowedFullscreen));
		}

		TEST_METHOD(ARevertGoesBackEvenAfterTheEngineConfirmed)
		{
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::Windowed, FirstWindowedResolution());

			// The engine confirms a windowed resize on its own (a drag of the window's edge, Alt+Enter): our snapshot is what counts.
			Local->ConfirmVideoMode();
			Local->RevertDisplay();

			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Local->GetScreenResolution() == FIntPoint(1280, 720)));
		}

		TEST_METHOD(ASecondApplyStillRevertsToTheFirst)
		{
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::Windowed, FirstWindowedResolution());
			Local->ApplyDisplay(EWindowMode::Fullscreen, FIntPoint(800, 600));

			Local->RevertDisplay();

			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
			ASSERT_THAT(IsTrue(Local->GetScreenResolution() == FIntPoint(1280, 720)));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 3));
		}

		TEST_METHOD(KeepingClearsTheRevert)
		{
			StartBorderless();
			Local->ApplyDisplay(EWindowMode::Windowed, FirstWindowedResolution());
			Local->KeepDisplay();

			Local->RevertDisplay();

			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 1));
		}

		TEST_METHOD(RevertingWithNothingAppliedDoesNothing)
		{
			StartBorderless();

			Local->RevertDisplay();

			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 0));
			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::WindowedFullscreen));
		}

		TEST_METHOD(AWindowedModeLeavesAResolutionItOffers)
		{
			Local->SetScreenResolution(FIntPoint(1234, 567));

			Local->ApplyDisplay(EWindowMode::Windowed, Local->GetScreenResolution());

			const TArray<FIntPoint> Offered = Local->GetResolutionsFor(EWindowMode::Windowed);
			ASSERT_THAT(IsTrue(Local->GetFullscreenMode() == EWindowMode::Windowed));
			ASSERT_THAT(IsTrue(Offered.IsEmpty() || Offered.Contains(Local->GetScreenResolution())));
			ASSERT_THAT(IsTrue(Local->DisplayApplyCount == 1));
		}

		TEST_METHOD(BorderlessOffersTheDesktopResolutionAlone)
		{
			const TArray<FIntPoint> Offered = Local->GetResolutionsFor(EWindowMode::WindowedFullscreen);

			ASSERT_THAT(IsTrue(Offered.Num() == 1));
			ASSERT_THAT(IsTrue(Offered[0] == Local->GetDesktopResolution()));
		}

		TEST_METHOD(AWindowModePicksTheDesktopOrTheLargest)
		{
			const TArray<FIntPoint> Offered = {FIntPoint(800, 600), FIntPoint(1920, 1080), FIntPoint(2560, 1440)};

			// The current one, when the mode offers it.
			ASSERT_THAT(
				IsTrue(UVestigeSettingsLocal::PickResolution(FIntPoint(800, 600), Offered, FIntPoint(1920, 1080)) == FIntPoint(800, 600)));
			// Else the desktop's.
			ASSERT_THAT(IsTrue(
				UVestigeSettingsLocal::PickResolution(FIntPoint(1280, 720), Offered, FIntPoint(1920, 1080)) == FIntPoint(1920, 1080)));
			// Else the largest.
			ASSERT_THAT(IsTrue(
				UVestigeSettingsLocal::PickResolution(FIntPoint(1280, 720), Offered, FIntPoint(3840, 2160)) == FIntPoint(2560, 1440)));
			// Nothing offered: nothing to pick, the current stays.
			ASSERT_THAT(IsTrue(UVestigeSettingsLocal::PickResolution(FIntPoint(1280, 720), TArray<FIntPoint>(), FIntPoint(1920, 1080))
				== FIntPoint(1280, 720)));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
