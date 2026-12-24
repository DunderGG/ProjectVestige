// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Audio/VestigeVolumeSettings.h"
#include "Audio/VestigeVolumeSubsystem.h"
#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "SoundControlBus.h"
#include "Tests/VestigeTestSettingsLocal.h"
#include "Tests/VestigeTestVolumeSubsystem.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeVolumeTests
{
	const TCHAR* const OverallClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall");
	const TCHAR* const EffectsClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Effects.SCL_Effects");
	const TCHAR* const AmbienceClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Ambience.SCL_Ambience");
	const TCHAR* const VoiceClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Voice.SCL_Voice");
	const TCHAR* const MusicClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Music.SCL_Music");
	const TCHAR* const UIClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_UI.SCL_UI");

	/** The buses a sound class's volume modulation lists, as asset names. */
	TSet<FString> GetVolumeBusNames(const USoundClass& SoundClass)
	{
		TSet<FString> Names;
		for (const USoundModulatorBase* Modulator : SoundClass.Properties.ModulationSettings.VolumeModulationDestination.Modulators)
		{
			if (Modulator)
			{
				Names.Add(Modulator->GetName());
			}
		}
		return Names;
	}

	bool IsUnderOverall(const USoundClass& SoundClass, const USoundClass& Overall)
	{
		for (const USoundClass* Parent = &SoundClass; Parent; Parent = Parent->ParentClass)
		{
			if (Parent == &Overall)
			{
				return true;
			}
		}
		return false;
	}

	/** The curve and the buses' routing, and the subsystem that sets the buses from the settings. */
	TEST_CLASS(Volume, "Vestige")
	{
		FActorTestSpawner Spawner;
		UVestigeTestSettingsLocal* Settings = nullptr;
		UVestigeTestVolumeSubsystem* Subsystem = nullptr;

		BEFORE_EACH()
		{
			Settings = NewObject<UVestigeTestSettingsLocal>();
			ASSERT_THAT(IsNotNull(Settings));
			// A new object copies the engine's settings class default, so every volume is set here.
			Settings->SetToDefaults();
			Subsystem = NewObject<UVestigeTestVolumeSubsystem>(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Subsystem));
			Subsystem->SetSettings(Settings);
		}

		// ---- The curve ----

		TEST_METHOD(TheCurveIsSquared)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(0), 0.f)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(10), 0.01f)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(50), 0.25f)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(100), 1.f)));
			// Out of range reads as the nearest end.
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(-30), 0.f)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::ToGain(300), 1.f)));
		}

		TEST_METHOD(TheBusValuesFollowTheSettings)
		{
			Settings->SetVolumePercent(EVestigeVolumeCategory::Master, 100);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 50);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Effects, 10);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Voice, 0);

			const TArray<VestigeVolume::FBusValue, TInlineAllocator<4>> Values = VestigeVolume::MakeBusValues(*Settings);

			ASSERT_THAT(IsTrue(Values.Num() == 4));
			ASSERT_THAT(IsTrue(Values[0].Category == EVestigeVolumeCategory::Master && FMath::IsNearlyEqual(Values[0].Gain, 1.f)));
			ASSERT_THAT(IsTrue(Values[1].Category == EVestigeVolumeCategory::Music && FMath::IsNearlyEqual(Values[1].Gain, 0.25f)));
			ASSERT_THAT(IsTrue(Values[2].Category == EVestigeVolumeCategory::Effects && FMath::IsNearlyEqual(Values[2].Gain, 0.01f)));
			ASSERT_THAT(IsTrue(Values[3].Category == EVestigeVolumeCategory::Voice && FMath::IsNearlyEqual(Values[3].Gain, 0.f)));
		}

		// ---- The routing assets ----

		TEST_METHOD(EveryCategoryHasABus)
		{
			for (const EVestigeVolumeCategory Category : VestigeVolume::Categories)
			{
				const USoundControlBus* Bus = UVestigeVolumeSettings::Get().GetBus(Category).LoadSynchronous();
				ASSERT_THAT(IsNotNull(Bus, VestigeVolume::GetName(Category)));
				ASSERT_THAT(IsNotNull(Bus->Parameter.Get(), VestigeVolume::GetName(Category)));
				// One volume each, on the plugin's own Volume parameter, so the buses multiply like gains.
				ASSERT_THAT(
					IsTrue(Bus->Parameter->GetPathName().StartsWith(TEXT("/AudioModulation/Volume")), VestigeVolume::GetName(Category)));
			}
		}

		TEST_METHOD(EveryClassHasTheMasterAndItsCategoryBus)
		{
			struct FRouting
			{
				const TCHAR* Path;
				TArray<FString> Buses;
			};
			const FRouting Routings[] = {{OverallClassPath, {TEXT("CB_Volume_Master")}},
				{EffectsClassPath, {TEXT("CB_Volume_Master"), TEXT("CB_Volume_Effects")}},
				{AmbienceClassPath, {TEXT("CB_Volume_Master"), TEXT("CB_Volume_Effects")}},
				{VoiceClassPath, {TEXT("CB_Volume_Master"), TEXT("CB_Volume_Voice")}},
				{MusicClassPath, {TEXT("CB_Volume_Master"), TEXT("CB_Volume_Music")}},
				{UIClassPath, {TEXT("CB_Volume_Master"), TEXT("CB_Volume_Effects")}}};

			for (const FRouting& Routing : Routings)
			{
				const USoundClass* SoundClass = LoadObject<USoundClass>(nullptr, Routing.Path);
				ASSERT_THAT(IsNotNull(SoundClass, Routing.Path));
				// A sound takes the modulation of its own class only, never of the class's parents, so each lists both.
				const TSet<FString> Listed = GetVolumeBusNames(*SoundClass);
				ASSERT_THAT(IsTrue(Listed.Num() == Routing.Buses.Num(), Routing.Path));
				for (const FString& Bus : Routing.Buses)
				{
					ASSERT_THAT(IsTrue(Listed.Contains(Bus), *FString::Printf(TEXT("%s lacks %s"), Routing.Path, *Bus)));
				}
			}
		}

		TEST_METHOD(EveryClassUnderOverallHasTheMasterBus)
		{
			const USoundClass* Overall = LoadObject<USoundClass>(nullptr, OverallClassPath);
			ASSERT_THAT(IsNotNull(Overall));

			FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			FARFilter Filter;
			Filter.ClassPaths.Add(USoundClass::StaticClass()->GetClassPathName());
			Filter.PackagePaths.Add(TEXT("/Game/Vestige/Audio"));
			Filter.bRecursivePaths = true;
			TArray<FAssetData> Classes;
			Module.Get().GetAssets(Filter, Classes);
			ASSERT_THAT(IsTrue(!Classes.IsEmpty()));

			for (const FAssetData& Asset : Classes)
			{
				const USoundClass* SoundClass = Cast<USoundClass>(Asset.GetAsset());
				ASSERT_THAT(IsNotNull(SoundClass));
				if (!IsUnderOverall(*SoundClass, *Overall))
				{
					continue;
				}
				// A new class that forgets the master bus would play at full volume whatever the player chose.
				ASSERT_THAT(IsTrue(GetVolumeBusNames(*SoundClass).Contains(TEXT("CB_Volume_Master")),
					*FString::Printf(TEXT("%s has no master volume bus"), *Asset.AssetName.ToString())));
			}
		}

		TEST_METHOD(NoSoundBypassesItsClassVolume)
		{
			FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			FARFilter Filter;
			Filter.ClassPaths.Add(USoundWave::StaticClass()->GetClassPathName());
			Filter.bRecursiveClasses = true;
			Filter.PackagePaths.Add(TEXT("/Game/Vestige"));
			Filter.bRecursivePaths = true;
			TArray<FAssetData> Waves;
			Module.Get().GetAssets(Filter, Waves);
			ASSERT_THAT(IsTrue(!Waves.IsEmpty()));

			for (const FAssetData& Asset : Waves)
			{
				const USoundWave* Wave = Cast<USoundWave>(Asset.GetAsset());
				ASSERT_THAT(IsNotNull(Wave));
				// Disable and Override ignore the class's buses, so the sliders would not reach the sound.
				const EModulationRouting Routing = Wave->ModulationSettings.VolumeRouting;
				ASSERT_THAT(IsTrue(Routing == EModulationRouting::Inherit || Routing == EModulationRouting::Union,
					*FString::Printf(TEXT("%s bypasses its class's volume"), *Asset.AssetName.ToString())));
			}
		}

		TEST_METHOD(AudioModulationIsEnabled) { ASSERT_THAT(IsTrue(FModuleManager::Get().IsModuleLoaded(TEXT("AudioModulation")))); }

		TEST_METHOD(TheMixFolderIsCooked)
		{
			// The classes and buses are named only in config, so the cook would leave them out without this.
			TArray<FString> Folders;
			ASSERT_THAT(IsNotNull(GConfig));
			GConfig->GetArray(TEXT("/Script/UnrealEd.ProjectPackagingSettings"), TEXT("DirectoriesToAlwaysCook"), Folders, GGameIni);

			bool bCooked = false;
			for (const FString& Folder : Folders)
			{
				bCooked |= Folder.Contains(TEXT("/Game/Vestige/Audio/Mix"));
			}
			ASSERT_THAT(IsTrue(bCooked));
		}

		// ---- The subsystem ----

		TEST_METHOD(TheSubsystemRunsOnlyInGameWorlds)
		{
			const UVestigeVolumeSubsystem* Defaults = GetDefault<UVestigeVolumeSubsystem>();

			ASSERT_THAT(IsTrue(Defaults->DoesSupportWorldType(EWorldType::Game)));
			ASSERT_THAT(IsTrue(Defaults->DoesSupportWorldType(EWorldType::PIE)));
			ASSERT_THAT(IsFalse(Defaults->DoesSupportWorldType(EWorldType::Editor)));
			ASSERT_THAT(IsFalse(Defaults->DoesSupportWorldType(EWorldType::EditorPreview)));
			ASSERT_THAT(IsFalse(Defaults->DoesSupportWorldType(EWorldType::Inactive)));
		}

		TEST_METHOD(BeginPlaySetsEveryBusAtOnce)
		{
			Settings->SetVolumePercent(EVestigeVolumeCategory::Master, 100);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 50);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Effects, 10);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Voice, 0);

			Subsystem->OnWorldBeginPlay(Spawner.GetWorld());

			ASSERT_THAT(IsTrue(Subsystem->Calls.Num() == 4));
			const float ExpectedGains[] = {1.f, 0.25f, 0.01f, 0.f};
			for (int32 Index = 0; Index < 4; ++Index)
			{
				ASSERT_THAT(IsTrue(Subsystem->Calls[Index].Category == VestigeVolume::Categories[Index]));
				ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Subsystem->Calls[Index].Gain, ExpectedGains[Index])));
				// Exactly zero: a negative fade would mean "the last fade, else 100 ms", and the world would start by fading in.
				ASSERT_THAT(IsTrue(Subsystem->Calls[Index].FadeSeconds == 0.f));
			}
		}

		TEST_METHOD(AChangeSetsItsBusWithAFade)
		{
			Subsystem->OnWorldBeginPlay(Spawner.GetWorld());
			Subsystem->Calls.Reset();

			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 30);

			ASSERT_THAT(IsTrue(Subsystem->Calls.Num() == 1));
			ASSERT_THAT(IsTrue(Subsystem->Calls[0].Category == EVestigeVolumeCategory::Music));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Subsystem->Calls[0].Gain, 0.09f)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Subsystem->Calls[0].FadeSeconds, VestigeVolume::VolumeFadeSeconds)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(VestigeVolume::VolumeFadeSeconds, 0.1f)));
		}

		TEST_METHOD(TheSameValueSetsNothing)
		{
			Subsystem->OnWorldBeginPlay(Spawner.GetWorld());
			Subsystem->Calls.Reset();

			Settings->SetVolumePercent(EVestigeVolumeCategory::Voice, 100);
			Settings->SetVolumePercent(EVestigeVolumeCategory::Master, 400);

			ASSERT_THAT(IsTrue(Subsystem->Calls.IsEmpty()));
		}

		TEST_METHOD(ASubsystemThatEndsStopsFollowing)
		{
			Subsystem->OnWorldBeginPlay(Spawner.GetWorld());
			Subsystem->Calls.Reset();

			Subsystem->Deinitialize();
			Settings->SetVolumePercent(EVestigeVolumeCategory::Effects, 20);

			ASSERT_THAT(IsTrue(Subsystem->Calls.IsEmpty()));
		}

		TEST_METHOD(WithoutSettingsNothingIsSet)
		{
			Subsystem->SetSettings(nullptr);

			Subsystem->OnWorldBeginPlay(Spawner.GetWorld());
			Settings->SetVolumePercent(EVestigeVolumeCategory::Music, 30);

			ASSERT_THAT(IsTrue(Subsystem->Calls.IsEmpty()));
		}

		TEST_METHOD(OnlyPlayInEditorClearsTheBuses)
		{
			ASSERT_THAT(IsTrue(VestigeVolume::ShouldClearOnEnd(EWorldType::PIE)));
			ASSERT_THAT(IsFalse(VestigeVolume::ShouldClearOnEnd(EWorldType::Game)));
			ASSERT_THAT(IsFalse(VestigeVolume::ShouldClearOnEnd(EWorldType::Editor)));
			ASSERT_THAT(IsFalse(VestigeVolume::ShouldClearOnEnd(EWorldType::EditorPreview)));
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
