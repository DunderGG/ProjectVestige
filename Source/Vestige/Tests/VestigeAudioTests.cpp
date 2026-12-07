// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "CQTest.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayCueNotify_Burst.h"
#include "GameplayCueNotifyTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "UI/VestigeFeedbackResponses.h"
#include "UI/VestigeHUD.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeAudioTests
{
	const TCHAR* const GameModePath = TEXT("/Game/Vestige/Blueprints/BP_GameMode.BP_GameMode_C");
	const TCHAR* const SplashPath = TEXT("/Game/Vestige/Audio/Water/S_Water_FillCan.S_Water_FillCan");
	const TCHAR* const OverallClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Overall.SCL_Overall");

	// Duration of the approved well-fill cut, with a millisecond of tolerance for import metadata.
	constexpr float SplashSeconds = 2.2f;
	constexpr float SplashDurationToleranceSeconds = 0.001f;
	constexpr int32 MonoChannels = 1;

	const TCHAR* const MorningSleptPath = TEXT("/Game/Vestige/Audio/Morning/S_Morning_Slept.S_Morning_Slept");
	const TCHAR* const MorningStayedUpPath = TEXT("/Game/Vestige/Audio/Morning/S_Morning_StayedUp.S_Morning_StayedUp");
	const TCHAR* const ShippingDepositPath = TEXT("/Game/Vestige/Audio/Shipping/S_Shipping_Deposit.S_Shipping_Deposit");
	const TCHAR* const RefusalSoundPath = TEXT("/Game/Vestige/Audio/Feedback/S_Feedback_ActionRefused.S_Feedback_ActionRefused");
	const TCHAR* const InsufficientFundsSoundPath = TEXT("/Game/Vestige/Audio/Shop/S_Shop_InsufficientFunds.S_Shop_InsufficientFunds");
	constexpr float MaxShippingDepositSeconds = 0.75f;

	// Bounds of a morning one-shot, in seconds (the waves are about 2.4 and 2.55 s).
	constexpr float MinMorningSeconds = 1.5f;
	constexpr float MaxMorningSeconds = 4.0f;

	const TCHAR* const EffectsClassPath = TEXT("/Game/Vestige/Audio/Mix/SCL_Effects.SCL_Effects");
	const TCHAR* const FarmConcurrencyPath = TEXT("/Game/Vestige/Audio/Mix/SCON_FarmActions.SCON_FarmActions");
	const TCHAR* const FarmAttenuationPath = TEXT("/Game/Vestige/Audio/Mix/ATT_FarmActions.ATT_FarmActions");
	const TCHAR* const FarmAudioFolder = TEXT("/Game/Vestige/Audio/Farming");
	const TCHAR* const FarmWaveNames[] = {TEXT("S_Farm_Till_01"), TEXT("S_Farm_Till_02"), TEXT("S_Farm_Till_03"), TEXT("S_Farm_Till_04"),
		TEXT("S_Farm_Water_01"), TEXT("S_Farm_Water_02"), TEXT("S_Farm_Water_03"), TEXT("S_Farm_Water_04"), TEXT("S_Farm_Water_05"),
		TEXT("S_Farm_Harvest")};

	// The farm actions' mix: voices at once, full volume radius and falloff length in cm
	// (the inner radius is a double, the falloff a float).
	constexpr int32 FarmMaxConcurrent = 2;
	constexpr double FarmInnerRadiusCm = 500.0;
	constexpr float FarmFalloffCm = 1000.0f;

	const TCHAR* const MoneyAudioFolder = TEXT("/Game/Vestige/Audio/Money");
	const TCHAR* const MoneyTickTakeNames[] = {
		TEXT("S_Money_CountTick_01"), TEXT("S_Money_CountTick_02"), TEXT("S_Money_CountTick_03"), TEXT("S_Money_CountTick_04")};

	TEST_CLASS(Audio, "Vestige")
	{
		// The coin takes ring quietly at 9 to 15 kHz, which the project's perceptual codec (Bink Audio) rebuilt with an error
		// only 3 to 10 dB under the ring, heard as short, synthetic coins (2026-11-30): they are imported uncompressed.
		TEST_METHOD(ThePayoutTickTakesAreUncompressed)
		{
			for (const TCHAR* Name : MoneyTickTakeNames)
			{
				const FString Path = FString::Printf(TEXT("%s/%s.%s"), MoneyAudioFolder, Name, Name);
				const USoundWave* Wave = LoadObject<USoundWave>(nullptr, *Path);
				ASSERT_THAT(IsNotNull(Wave));

				// The wave's own setting, not the project default it would resolve to.
				ASSERT_THAT(IsTrue(Wave->GetSoundAssetCompressionTypeEnum() == ESoundAssetCompressionType::PCM, Path));
			}
		}

		TEST_METHOD(TheFilledCanSplashes)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const USoundBase* Splash = LoadObject<USoundBase>(nullptr, SplashPath);
			ASSERT_THAT(IsNotNull(Splash));

			const FVestigeFeedbackResponse* Filled = Responses->FindResponse(VestigeGameplayTags::Feedback_Water_CanFilled);
			const FVestigeFeedbackResponse* RanDry = Responses->FindResponse(VestigeGameplayTags::Feedback_Water_WellRanDry);
			ASSERT_THAT(IsNotNull(Filled));
			ASSERT_THAT(IsNotNull(RanDry));
			ASSERT_THAT(IsTrue(Filled->Sound == Splash));
			ASSERT_THAT(IsTrue(RanDry->Sound == Splash));

			const TArray<FGameplayTag> Silent = {VestigeGameplayTags::Feedback_Water_CanFull, VestigeGameplayTags::Feedback_Water_WellDry};
			for (const FGameplayTag& Tag : Silent)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Tag);
				ASSERT_THAT(IsNotNull(Response));
				ASSERT_THAT(IsNull(Response->Sound.Get()));
			}
		}

		TEST_METHOD(TheSplashIsAShortRetainedOneShot)
		{
			const USoundWave* Splash = LoadObject<USoundWave>(nullptr, SplashPath);
			ASSERT_THAT(IsNotNull(Splash));

			ASSERT_THAT(AreEqual(Splash->NumChannels, MonoChannels));
			ASSERT_THAT(IsFalse(Splash->bLooping));
			ASSERT_THAT(IsNear(SplashSeconds, Splash->Duration, SplashDurationToleranceSeconds));
			ASSERT_THAT(IsNull(Splash->AttenuationSettings.Get()));
			// The property, not GetLoadingBehavior(true), which asserts unless the inherited behavior was cached first.
			ASSERT_THAT(IsTrue(Splash->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad));
		}

		TEST_METHOD(TheMorningsPlayTheirSounds)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const USoundBase* Slept = LoadObject<USoundBase>(nullptr, MorningSleptPath);
			const USoundBase* StayedUp = LoadObject<USoundBase>(nullptr, MorningStayedUpPath);
			ASSERT_THAT(IsNotNull(Slept));
			ASSERT_THAT(IsNotNull(StayedUp));

			const TArray<FGameplayTag> SleptTags = {VestigeGameplayTags::Feedback_Day_Slept,
				VestigeGameplayTags::Feedback_Day_Slept_LastDay, VestigeGameplayTags::Feedback_Day_Slept_NewSeason};
			for (const FGameplayTag& Tag : SleptTags)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Tag);
				ASSERT_THAT(IsNotNull(Response));
				ASSERT_THAT(IsTrue(Response->Sound == Slept, *FString::Printf(TEXT("%s does not play S_Morning_Slept"), *Tag.ToString())));
			}

			const TArray<FGameplayTag> StayedUpTags = {VestigeGameplayTags::Feedback_Day_StayedUp,
				VestigeGameplayTags::Feedback_Day_StayedUp_LastDay, VestigeGameplayTags::Feedback_Day_StayedUp_NewSeason};
			for (const FGameplayTag& Tag : StayedUpTags)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Tag);
				ASSERT_THAT(IsNotNull(Response));
				ASSERT_THAT(
					IsTrue(Response->Sound == StayedUp, *FString::Printf(TEXT("%s does not play S_Morning_StayedUp"), *Tag.ToString())));
			}
		}

		TEST_METHOD(TheMorningSoundsAreShortRetainedOneShots)
		{
			for (const TCHAR* Path : {MorningSleptPath, MorningStayedUpPath})
			{
				const USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path);
				ASSERT_THAT(IsNotNull(Wave, *FString::Printf(TEXT("%s is not imported"), Path)));

				ASSERT_THAT(AreEqual(Wave->NumChannels, MonoChannels, *FString::Printf(TEXT("%s is not mono"), Path)));
				ASSERT_THAT(IsFalse(Wave->bLooping));
				ASSERT_THAT(IsTrue(Wave->Duration >= MinMorningSeconds && Wave->Duration <= MaxMorningSeconds,
					*FString::Printf(TEXT("%s lasts %.2f s, outside the morning sound range"), Path, Wave->Duration)));
				ASSERT_THAT(IsNull(Wave->AttenuationSettings.Get()));
				ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad));
			}
		}

		TEST_METHOD(SelectedRefusalsUseTheirOwnCue)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const USoundWave* RefusalSound = LoadObject<USoundWave>(nullptr, RefusalSoundPath);
			ASSERT_THAT(IsNotNull(RefusalSound));
			const USoundClass* Effects = LoadObject<USoundClass>(nullptr, EffectsClassPath);
			ASSERT_THAT(IsNotNull(Effects));
			ASSERT_THAT(IsTrue(RefusalSound->SoundClassObject == Effects));
			ASSERT_THAT(AreEqual(RefusalSound->NumChannels, MonoChannels));
			ASSERT_THAT(IsFalse(RefusalSound->bLooping));
			ASSERT_THAT(IsNull(RefusalSound->AttenuationSettings.Get()));
			ASSERT_THAT(IsTrue(RefusalSound->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad));

			const TArray<FGameplayTag> RefusalTags = {VestigeGameplayTags::Feedback_Water_CanEmpty,
				VestigeGameplayTags::Feedback_Inventory_Full, VestigeGameplayTags::Feedback_Farm_CantPlant,
				VestigeGameplayTags::Feedback_Farm_OutOfSeason, VestigeGameplayTags::Feedback_Farm_NeedsContamination,
				VestigeGameplayTags::Feedback_Farm_TooContaminated, VestigeGameplayTags::Feedback_Water_CanHoldsClean};
			for (const FGameplayTag& Tag : RefusalTags)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Tag);
				ASSERT_THAT(IsNotNull(Response, Tag.ToString()));
				ASSERT_THAT(IsTrue(Response->Sound.Get() == RefusalSound, Tag.ToString()));
			}

			const USoundBase* InsufficientFundsSound = LoadObject<USoundBase>(nullptr, InsufficientFundsSoundPath);
			ASSERT_THAT(IsNotNull(InsufficientFundsSound));
			const FVestigeFeedbackResponse* ShopResponse = Responses->FindResponse(VestigeGameplayTags::Feedback_Shop_NotEnoughMoney);
			ASSERT_THAT(IsNotNull(ShopResponse));
			ASSERT_THAT(IsTrue(ShopResponse->Sound == InsufficientFundsSound));
		}

		TEST_METHOD(OnlySuccessfulShippingPlaysTheDepositSound)
		{
			const UClass* GameModeClass = LoadClass<AGameModeBase>(nullptr, GameModePath);
			ASSERT_THAT(IsNotNull(GameModeClass));
			const UClass* HudActorClass = GameModeClass->GetDefaultObject<AGameModeBase>()->HUDClass;
			ASSERT_THAT(IsTrue(HudActorClass && HudActorClass->IsChildOf<AVestigeHUD>()));
			const UVestigeFeedbackResponses* Responses = HudActorClass->GetDefaultObject<AVestigeHUD>()->GetFeedbackResponses();
			ASSERT_THAT(IsNotNull(Responses));
			const USoundWave* Deposit = LoadObject<USoundWave>(nullptr, ShippingDepositPath);
			ASSERT_THAT(IsNotNull(Deposit));
			const USoundClass* Effects = LoadObject<USoundClass>(nullptr, EffectsClassPath);
			ASSERT_THAT(IsNotNull(Effects));
			ASSERT_THAT(IsTrue(Deposit->SoundClassObject == Effects));
			ASSERT_THAT(AreEqual(Deposit->NumChannels, MonoChannels));
			ASSERT_THAT(IsTrue(Deposit->Duration > 0.f && Deposit->Duration <= MaxShippingDepositSeconds));
			ASSERT_THAT(IsFalse(Deposit->bLooping));
			ASSERT_THAT(IsNull(Deposit->AttenuationSettings.Get()));
			ASSERT_THAT(IsTrue(Deposit->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad));

			const FVestigeFeedbackResponse* Shipped = Responses->FindResponse(VestigeGameplayTags::Feedback_Shipping_Shipped);
			ASSERT_THAT(IsNotNull(Shipped));
			ASSERT_THAT(IsTrue(Shipped->Sound.Get() == Deposit));

			const FGameplayTag SilentTags[] = {
				VestigeGameplayTags::Feedback_Shipping_NothingToShip, VestigeGameplayTags::Feedback_Shipping_Paid};
			for (const FGameplayTag& Tag : SilentTags)
			{
				const FVestigeFeedbackResponse* Response = Responses->FindResponse(Tag);
				ASSERT_THAT(IsNotNull(Response, Tag.ToString()));
				ASSERT_THAT(IsNull(Response->Sound.Get(), Tag.ToString()));
			}
		}

		TEST_METHOD(EverySoundHasAVolumeCategory)
		{
			const USoundClass* Overall = LoadObject<USoundClass>(nullptr, OverallClassPath);
			ASSERT_THAT(IsNotNull(Overall));

			FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			FARFilter Filter;
			Filter.ClassPaths.Add(USoundBase::StaticClass()->GetClassPathName());
			Filter.bRecursiveClasses = true;
			Filter.PackagePaths.Add(TEXT("/Game/Vestige"));
			Filter.bRecursivePaths = true;
			TArray<FAssetData> Sounds;
			Module.Get().GetAssets(Filter, Sounds);
			ASSERT_THAT(IsTrue(!Sounds.IsEmpty()));

			for (const FAssetData& Asset : Sounds)
			{
				const USoundBase* Sound = Cast<USoundBase>(Asset.GetAsset());
				ASSERT_THAT(IsNotNull(Sound));
				// The property itself: GetSoundClass() returns the default class for none.
				const USoundClass* Category = Sound->SoundClassObject;
				ASSERT_THAT(IsNotNull(Category, *FString::Printf(TEXT("%s has no sound class"), *Asset.AssetName.ToString())));

				bool bBelowOverall = false;
				for (const USoundClass* Parent = Category->ParentClass; Parent; Parent = Parent->ParentClass)
				{
					bBelowOverall |= Parent == Overall;
				}
				ASSERT_THAT(IsTrue(bBelowOverall, *FString::Printf(TEXT("%s is not under SCL_Overall"), *Asset.AssetName.ToString())));
			}
		}

		TEST_METHOD(TheDefaultSoundClassIsOverall)
		{
			const UAudioSettings* Settings = GetDefault<UAudioSettings>();
			ASSERT_THAT(IsNotNull(Settings));
			ASSERT_THAT(AreEqual(Settings->DefaultSoundClassName.ToString(), FString(OverallClassPath)));
		}

		TEST_METHOD(FarmActionCueAssetsAreReady)
		{
			const USoundClass* Effects = LoadObject<USoundClass>(nullptr, EffectsClassPath);
			ASSERT_THAT(IsNotNull(Effects));

			// Farm recordings are mono one-shots in the effects class, kept in memory.
			for (const TCHAR* Name : FarmWaveNames)
			{
				const FString Path = FString::Printf(TEXT("%s/%s.%s"), FarmAudioFolder, Name, Name);
				const USoundWave* Wave = LoadObject<USoundWave>(nullptr, *Path);
				ASSERT_THAT(IsNotNull(Wave, *FString::Printf(TEXT("%s is not imported"), *Path)));
				ASSERT_THAT(AreEqual(Wave->NumChannels, MonoChannels));
				ASSERT_THAT(IsFalse(Wave->bLooping));
				ASSERT_THAT(IsTrue(Wave->SoundClassObject == Effects, *FString::Printf(TEXT("%s is not in SCL_Effects"), Name)));
				ASSERT_THAT(IsTrue(Wave->LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad));
			}

			// The mix: at most two farm sounds at once, the oldest stopped; heard within 500 cm, gone at 1,500.
			const USoundConcurrency* Concurrency = LoadObject<USoundConcurrency>(nullptr, FarmConcurrencyPath);
			ASSERT_THAT(IsNotNull(Concurrency));
			ASSERT_THAT(AreEqual(Concurrency->Concurrency.MaxCount, FarmMaxConcurrent));
			ASSERT_THAT(IsTrue(Concurrency->Concurrency.ResolutionRule == EMaxConcurrentResolutionRule::StopOldest));

			const USoundAttenuation* Attenuation = LoadObject<USoundAttenuation>(nullptr, FarmAttenuationPath);
			ASSERT_THAT(IsNotNull(Attenuation));
			ASSERT_THAT(IsTrue(Attenuation->Attenuation.bAttenuate));
			ASSERT_THAT(IsTrue(Attenuation->Attenuation.AttenuationShape == EAttenuationShape::Sphere));
			ASSERT_THAT(IsTrue(Attenuation->Attenuation.DistanceAlgorithm == EAttenuationDistanceModel::Linear));
			ASSERT_THAT(IsNear(FarmInnerRadiusCm, Attenuation->Attenuation.AttenuationShapeExtents.X, UE_DOUBLE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsNear(FarmFalloffCm, Attenuation->Attenuation.FalloffDistance, UE_KINDA_SMALL_NUMBER));

			// Each cue notify names its tag and plays its sound, and the sound carries the mix.
			struct FCueCase
			{
				const TCHAR* NotifyPath;
				FGameplayTag Tag;
				const TCHAR* SoundPath;
			};
			const FCueCase Cases[] = {
				{TEXT("/Game/Vestige/Abilities/GCN_Farm_Till.GCN_Farm_Till_C"), VestigeGameplayTags::GameplayCue_Farm_Till,
					TEXT("/Game/Vestige/Audio/Farming/MSS_Farm_Till.MSS_Farm_Till")},
				{TEXT("/Game/Vestige/Abilities/GCN_Farm_Plant.GCN_Farm_Plant_C"), VestigeGameplayTags::GameplayCue_Farm_Plant,
					TEXT("/Game/Vestige/Audio/Farming/MSS_Farm_Plant.MSS_Farm_Plant")},
				{TEXT("/Game/Vestige/Abilities/GCN_Farm_Water.GCN_Farm_Water_C"), VestigeGameplayTags::GameplayCue_Farm_Water,
					TEXT("/Game/Vestige/Audio/Farming/MSS_Farm_Water.MSS_Farm_Water")},
				{TEXT("/Game/Vestige/Abilities/GCN_Farm_Harvest.GCN_Farm_Harvest_C"), VestigeGameplayTags::GameplayCue_Farm_Harvest,
					TEXT("/Game/Vestige/Audio/Farming/S_Farm_Harvest.S_Farm_Harvest")},
				{TEXT("/Game/Vestige/Abilities/GCN_Farm_ClearWithered.GCN_Farm_ClearWithered_C"),
					VestigeGameplayTags::GameplayCue_Farm_ClearWithered,
					TEXT("/Game/Vestige/Audio/Farming/MSS_Farm_ClearWithered.MSS_Farm_ClearWithered")},
			};
			const FStructProperty* EffectsProperty =
				FindFProperty<FStructProperty>(UGameplayCueNotify_Burst::StaticClass(), TEXT("BurstEffects"));
			ASSERT_THAT(IsNotNull(EffectsProperty));
			// The defaults are protected too.
			const FStructProperty* SpawnProperty =
				FindFProperty<FStructProperty>(UGameplayCueNotify_Burst::StaticClass(), TEXT("DefaultSpawnCondition"));
			const FStructProperty* PlacementProperty =
				FindFProperty<FStructProperty>(UGameplayCueNotify_Burst::StaticClass(), TEXT("DefaultPlacementInfo"));
			ASSERT_THAT(IsNotNull(SpawnProperty));
			ASSERT_THAT(IsNotNull(PlacementProperty));
			for (const FCueCase& Case : Cases)
			{
				const UClass* NotifyClass = LoadClass<UGameplayCueNotify_Burst>(nullptr, Case.NotifyPath);
				ASSERT_THAT(IsNotNull(NotifyClass, *FString::Printf(TEXT("%s is missing"), Case.NotifyPath)));
				const UGameplayCueNotify_Burst* Notify = NotifyClass->GetDefaultObject<UGameplayCueNotify_Burst>();
				ASSERT_THAT(IsTrue(Notify->GameplayCueTag == Case.Tag, *FString::Printf(TEXT("%s has the wrong tag"), Case.NotifyPath)));

				const USoundBase* Sound = LoadObject<USoundBase>(nullptr, Case.SoundPath);
				ASSERT_THAT(IsNotNull(Sound, *FString::Printf(TEXT("%s is missing"), Case.SoundPath)));
				// BurstEffects and its BurstSounds are protected, so both are read by reflection.
				const void* BurstEffects = EffectsProperty->ContainerPtrToValuePtr<void>(Notify);
				const FArrayProperty* SoundsProperty = FindFProperty<FArrayProperty>(EffectsProperty->Struct, TEXT("BurstSounds"));
				ASSERT_THAT(IsNotNull(SoundsProperty));
				const FStructProperty* InnerProperty = CastField<FStructProperty>(SoundsProperty->Inner);
				ASSERT_THAT(IsTrue(InnerProperty && InnerProperty->Struct == FGameplayCueNotify_SoundInfo::StaticStruct()));
				FScriptArrayHelper Sounds(SoundsProperty, SoundsProperty->ContainerPtrToValuePtr<void>(BurstEffects));
				ASSERT_THAT(AreEqual(Sounds.Num(), 1));
				const FGameplayCueNotify_SoundInfo* SoundInfo = reinterpret_cast<const FGameplayCueNotify_SoundInfo*>(Sounds.GetRawPtr(0));
				ASSERT_THAT(IsTrue(SoundInfo->Sound == Sound, *FString::Printf(TEXT("%s plays the wrong sound"), Case.NotifyPath)));

				// The defaults play it: no override, always at chance 1, not attached, and a one-shot so it is not a looping component.
				ASSERT_THAT(IsFalse(SoundInfo->bOverrideSpawnCondition));
				ASSERT_THAT(IsFalse(SoundInfo->bOverridePlacementInfo));
				ASSERT_THAT(IsFalse(Sound->IsLooping()));
				const FGameplayCueNotify_SpawnCondition* Spawn =
					SpawnProperty->ContainerPtrToValuePtr<FGameplayCueNotify_SpawnCondition>(Notify);
				ASSERT_THAT(IsTrue(Spawn->LocallyControlledPolicy == EGameplayCueNotify_LocallyControlledPolicy::Always));
				ASSERT_THAT(IsNear(1.0f, Spawn->ChanceToPlay, UE_KINDA_SMALL_NUMBER));
				const FGameplayCueNotify_PlacementInfo* Placement =
					PlacementProperty->ContainerPtrToValuePtr<FGameplayCueNotify_PlacementInfo>(Notify);
				ASSERT_THAT(IsTrue(Placement->AttachPolicy == EGameplayCueNotify_AttachPolicy::DoNotAttach));

				ASSERT_THAT(IsTrue(Sound->SoundClassObject == Effects, *FString::Printf(TEXT("%s is not in SCL_Effects"), Case.SoundPath)));
				ASSERT_THAT(AreEqual(Sound->ConcurrencySet.Num(), 1));
				ASSERT_THAT(IsTrue(Sound->ConcurrencySet.Contains(Concurrency)));
				ASSERT_THAT(IsFalse(Sound->bOverrideConcurrency));
				ASSERT_THAT(IsTrue(Sound->AttenuationSettings == Attenuation));
			}

			// The notifies are only cooked with the game because the project says so.
			TArray<FString> CookDirectories;
			GConfig->GetArray(
				TEXT("/Script/UnrealEd.ProjectPackagingSettings"), TEXT("DirectoriesToAlwaysCook"), CookDirectories, GGameIni);
			ASSERT_THAT(IsTrue(CookDirectories.ContainsByPredicate(
				[](const FString& Entry)
				{
					return Entry.Contains(TEXT("/Game/Vestige/Abilities"));
				})));
		}
	};
}

#endif
