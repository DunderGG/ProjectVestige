// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/VestigeGameplayTags.h"
#include "CQTest.h"
#include "GameplayCueNotify_Burst.h"
#include "GameplayCueNotifyTypes.h"
#include "Materials/Material.h"
#include "NiagaraDataSetAccessor.h"
#include "NiagaraEffectType.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraPlatformSet.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeFarmBurstTests
{
	const TCHAR* const EffectsFolder = TEXT("/Game/Vestige/Effects/FarmActions");
	const TCHAR* const EffectTypeName = TEXT("NET_FarmAction");
	const TCHAR* const BitMaterialName = TEXT("M_Particle_FarmBit");
	const TCHAR* const DustMaterialName = TEXT("M_Particle_FarmDust");

	// The effect type's rule (Docs/Systems/15-EffectsAndFeedback.md, *The effects*).
	constexpr float CullDistanceCm = 2000.0f;
	constexpr int32 MaxInstances = 8;
	constexpr float LowSpawnCountScale = 0.5f;
	constexpr int32 LowEffectsQuality = 0;
	constexpr int32 EffectsQualityLevels = 4;

	// Each burst's bounds around the tile: 180 cm each way and 230 cm up (BOUNDS_EXTENT_CM in SetUpFarmActionFeedback.py).
	const FVector BoundsMin(-180.0, -180.0, 0.0);
	const FVector BoundsMax(180.0, 180.0, 230.0);

	struct FBurstCase
	{
		const TCHAR* SystemName;
		const TCHAR* NotifyPath;
		FGameplayTag Tag;
		int32 Emitters;
	};

	/** The five bursts, each with the cue notify that plays it and its emitter count (the till and the plant have a dust puff too). */
	TArray<FBurstCase> GetBurstCases()
	{
		return {
			{TEXT("NS_Farm_Till"), TEXT("/Game/Vestige/Abilities/GCN_Farm_Till.GCN_Farm_Till_C"),
				VestigeGameplayTags::GameplayCue_Farm_Till, 2},
			{TEXT("NS_Farm_Plant"), TEXT("/Game/Vestige/Abilities/GCN_Farm_Plant.GCN_Farm_Plant_C"),
				VestigeGameplayTags::GameplayCue_Farm_Plant, 2},
			{TEXT("NS_Farm_Water"), TEXT("/Game/Vestige/Abilities/GCN_Farm_Water.GCN_Farm_Water_C"),
				VestigeGameplayTags::GameplayCue_Farm_Water, 1},
			{TEXT("NS_Farm_Harvest"), TEXT("/Game/Vestige/Abilities/GCN_Farm_Harvest.GCN_Farm_Harvest_C"),
				VestigeGameplayTags::GameplayCue_Farm_Harvest, 1},
			{TEXT("NS_Farm_ClearWithered"), TEXT("/Game/Vestige/Abilities/GCN_Farm_ClearWithered.GCN_Farm_ClearWithered_C"),
				VestigeGameplayTags::GameplayCue_Farm_ClearWithered, 1},
		};
	}

	FString GetAssetPath(const TCHAR* Name)
	{
		return FString::Printf(TEXT("%s/%s.%s"), EffectsFolder, Name, Name);
	}

	/**
	 * Names what keeps a system from playing: compiled system scripts that don't carry the execution state of the system or of
	 * an enabled emitter. Niagara reads an emitter's state from the system data set with
	 * Disabled as the default, so an emitter with no bound state never ticks and draws nothing, with no error (the bug that left
	 * the first emitter of each burst disabled). Returns an empty string when all is bound.
	 */
	FString DescribeWhatKeepsASystemFromRunning(const UNiagaraSystem& System)
	{
		if (!System.GetSystemExecutionStateAccessor().IsValid())
		{
			return TEXT("the system's own execution state isn't bound in its compiled scripts");
		}
		TConstArrayView<FNiagaraDataSetAccessor<ENiagaraExecutionState>> EmitterAccessors = System.GetEmitterExecutionStateAccessors();
		const TArray<FNiagaraEmitterHandle>& Handles = System.GetEmitterHandles();
		for (int32 Index = 0; Index < Handles.Num(); ++Index)
		{
			if (Handles[Index].GetIsEnabled() && !(EmitterAccessors.IsValidIndex(Index) && EmitterAccessors[Index].IsValid()))
			{
				return FString::Printf(TEXT("the emitter %s has no bound ExecutionState"), *Handles[Index].GetName().ToString());
			}
		}
		// IsReadyToRun() isn't checked: in the editor it stays false while shaders and PSOs compile, so it depends on the run.
		return FString();
	}

	TEST_CLASS(FarmBursts, "Vestige")
	{
		TEST_METHOD(EveryFarmBurstEmitterIsBoundInTheCompiledScripts)
		{
			// Whether this would have failed on a broken asset couldn't be shown: the bad assets were never committed and the fault
			// depended on the shader cache, so it can't be made on demand. The check itself is shown to report by the next test.
			for (const FBurstCase& Case : GetBurstCases())
			{
				const UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *GetAssetPath(Case.SystemName));
				ASSERT_THAT(IsNotNull(System, *FString::Printf(TEXT("%s is missing"), Case.SystemName)));
				const FString Problem = DescribeWhatKeepsASystemFromRunning(*System);
				ASSERT_THAT(IsTrue(Problem.IsEmpty(), *FString::Printf(TEXT("%s: %s"), Case.SystemName, *Problem)));
			}
		}

		TEST_METHOD(ASystemWithoutBoundExecutionStatesIsReported)
		{
			// A system that was never compiled has no accessors, which is what a stale compiled script looks like to the check.
			const UNiagaraSystem* Fresh = NewObject<UNiagaraSystem>(GetTransientPackage());
			ASSERT_THAT(IsNotNull(Fresh));
			ASSERT_THAT(IsFalse(DescribeWhatKeepsASystemFromRunning(*Fresh).IsEmpty()));
		}

		TEST_METHOD(TheFarmCueNotifiesPlayTheirBurst)
		{
			// BurstEffects and its BurstParticles are protected, so both are read by reflection, as the audio tests read BurstSounds.
			const FStructProperty* EffectsProperty =
				FindFProperty<FStructProperty>(UGameplayCueNotify_Burst::StaticClass(), TEXT("BurstEffects"));
			ASSERT_THAT(IsNotNull(EffectsProperty));
			const FArrayProperty* ParticlesProperty = FindFProperty<FArrayProperty>(EffectsProperty->Struct, TEXT("BurstParticles"));
			ASSERT_THAT(IsNotNull(ParticlesProperty));
			const FStructProperty* InnerProperty = CastField<FStructProperty>(ParticlesProperty->Inner);
			ASSERT_THAT(IsTrue(InnerProperty && InnerProperty->Struct == FGameplayCueNotify_ParticleInfo::StaticStruct()));

			for (const FBurstCase& Case : GetBurstCases())
			{
				const UClass* NotifyClass = LoadClass<UGameplayCueNotify_Burst>(nullptr, Case.NotifyPath);
				ASSERT_THAT(IsNotNull(NotifyClass, *FString::Printf(TEXT("%s is missing"), Case.NotifyPath)));
				const UGameplayCueNotify_Burst* Notify = NotifyClass->GetDefaultObject<UGameplayCueNotify_Burst>();
				ASSERT_THAT(IsTrue(Notify->GameplayCueTag == Case.Tag, *FString::Printf(TEXT("%s has the wrong tag"), Case.NotifyPath)));

				const UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *GetAssetPath(Case.SystemName));
				ASSERT_THAT(IsNotNull(System, *FString::Printf(TEXT("%s is missing"), Case.SystemName)));

				const void* BurstEffects = EffectsProperty->ContainerPtrToValuePtr<void>(Notify);
				FScriptArrayHelper Particles(ParticlesProperty, ParticlesProperty->ContainerPtrToValuePtr<void>(BurstEffects));
				ASSERT_THAT(
					AreEqual(Particles.Num(), 1, *FString::Printf(TEXT("%s has the wrong number of burst particles"), Case.NotifyPath)));
				const FGameplayCueNotify_ParticleInfo* Info =
					reinterpret_cast<const FGameplayCueNotify_ParticleInfo*>(Particles.GetRawPtr(0));
				ASSERT_THAT(IsTrue(Info->NiagaraSystem == System, *FString::Printf(TEXT("%s plays the wrong system"), Case.NotifyPath)));

				// The defaults place it: no override, so the notify's own condition and placement apply, as for its sound.
				ASSERT_THAT(IsFalse(Info->bOverrideSpawnCondition));
				ASSERT_THAT(IsFalse(Info->bOverridePlacementInfo));
			}
		}

		TEST_METHOD(TheFarmEffectTypeCullsAndScales)
		{
			const UNiagaraEffectType* EffectType = LoadObject<UNiagaraEffectType>(nullptr, *GetAssetPath(EffectTypeName));
			ASSERT_THAT(IsNotNull(EffectType));

			// Checked at spawn only: the cheapest, and the ninth burst isn't spawned.
			ASSERT_THAT(IsTrue(EffectType->UpdateFrequency == ENiagaraScalabilityUpdateFrequency::SpawnOnly));

			const TArray<FNiagaraSystemScalabilitySettings>& Systems = EffectType->GetSystemScalabilitySettings().Settings;
			ASSERT_THAT(AreEqual(Systems.Num(), 1));
			ASSERT_THAT(IsTrue(Systems[0].bCullByDistance));
			ASSERT_THAT(IsNear(CullDistanceCm, Systems[0].MaxDistance, UE_KINDA_SMALL_NUMBER));
			ASSERT_THAT(IsTrue(Systems[0].bCullMaxInstanceCount));
			ASSERT_THAT(AreEqual(Systems[0].MaxInstances, MaxInstances));
			ASSERT_THAT(IsFalse(Systems[0].bCullPerSystemMaxInstanceCount));
			for (int32 Quality = 0; Quality < EffectsQualityLevels; ++Quality)
			{
				ASSERT_THAT(IsTrue(Systems[0].Platforms.IsEnabledForQualityLevel(Quality),
					*FString::Printf(TEXT("the culling doesn't apply at effects quality %d"), Quality)));
			}

			// Spawn counts are scaled at Low and only there.
			const TArray<FNiagaraEmitterScalabilitySettings>& Emitters = EffectType->GetEmitterScalabilitySettings().Settings;
			ASSERT_THAT(AreEqual(Emitters.Num(), 1));
			ASSERT_THAT(IsTrue(Emitters[0].bScaleSpawnCount));
			ASSERT_THAT(IsNear(LowSpawnCountScale, Emitters[0].SpawnCountScale, UE_KINDA_SMALL_NUMBER));
			for (int32 Quality = 0; Quality < EffectsQualityLevels; ++Quality)
			{
				ASSERT_THAT(AreEqual(Emitters[0].Platforms.IsEnabledForQualityLevel(Quality), Quality == LowEffectsQuality,
					*FString::Printf(TEXT("the spawn count scale is wrong at effects quality %d"), Quality)));
			}
		}

		TEST_METHOD(EveryFarmBurstHasTheEffectTypeAndFixedBounds)
		{
			const UNiagaraEffectType* EffectType = LoadObject<UNiagaraEffectType>(nullptr, *GetAssetPath(EffectTypeName));
			ASSERT_THAT(IsNotNull(EffectType));
			for (const FBurstCase& Case : GetBurstCases())
			{
				const UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *GetAssetPath(Case.SystemName));
				ASSERT_THAT(IsNotNull(System, *FString::Printf(TEXT("%s is missing"), Case.SystemName)));
				ASSERT_THAT(
					IsTrue(System->GetEffectType() == EffectType, *FString::Printf(TEXT("%s has another effect type"), Case.SystemName)));

				// Fixed bounds keep a burst from computing its bounds every frame, and 1.5 m around the tile holds the bits' reach.
				ASSERT_THAT(IsTrue(System->bFixedBounds, *FString::Printf(TEXT("%s has no fixed bounds"), Case.SystemName)));
				const FBox Bounds = System->GetFixedBounds();
				ASSERT_THAT(IsTrue(Bounds.Min.Equals(BoundsMin) && Bounds.Max.Equals(BoundsMax),
					*FString::Printf(TEXT("%s has the bounds %s"), Case.SystemName, *Bounds.ToString())));
			}
		}

		TEST_METHOD(EveryFarmBurstEmitterRunsOnTheCpuWithoutAParent)
		{
			for (const FBurstCase& Case : GetBurstCases())
			{
				const UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *GetAssetPath(Case.SystemName));
				ASSERT_THAT(IsNotNull(System, *FString::Printf(TEXT("%s is missing"), Case.SystemName)));
				const TArray<FNiagaraEmitterHandle>& Handles = System->GetEmitterHandles();
				ASSERT_THAT(
					AreEqual(Handles.Num(), Case.Emitters, *FString::Printf(TEXT("%s has the wrong emitter count"), Case.SystemName)));
				for (const FNiagaraEmitterHandle& Handle : Handles)
				{
					ASSERT_THAT(IsTrue(Handle.GetIsEnabled()));
					const FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
					ASSERT_THAT(IsNotNull(Data));
					ASSERT_THAT(IsTrue(Data->SimTarget == ENiagaraSimTarget::CPUSim,
						*FString::Printf(TEXT("%s's %s doesn't run on the CPU"), Case.SystemName, *Handle.GetName().ToString())));
#if WITH_EDITORONLY_DATA
					// The parent link exists only in editor builds (the packaged game has none either way), so a game target skips it.
					ASSERT_THAT(IsNull(Data->GetParent().Emitter.Get(),
						*FString::Printf(TEXT("%s's %s still has a parent emitter"), Case.SystemName, *Handle.GetName().ToString())));
#endif
				}
			}
		}

		TEST_METHOD(TheParticleMaterialsAreMadeForSprites)
		{
			const UMaterial* Bit = LoadObject<UMaterial>(nullptr, *GetAssetPath(BitMaterialName));
			const UMaterial* Dust = LoadObject<UMaterial>(nullptr, *GetAssetPath(DustMaterialName));
			ASSERT_THAT(IsNotNull(Bit));
			ASSERT_THAT(IsNotNull(Dust));

			// The bits are masked, lit and two-sided: no translucency overdraw, and they darken at night like the soil.
			ASSERT_THAT(IsTrue(Bit->GetUsageByFlag(MATUSAGE_NiagaraSprites)));
			ASSERT_THAT(IsTrue(Bit->GetBlendMode() == BLEND_Masked));
			ASSERT_THAT(IsTrue(Bit->IsTwoSided()));
			ASSERT_THAT(IsFalse(Bit->GetShadingModels().HasShadingModel(MSM_Unlit)));

			// The dust puff is the one translucent material, with the cheapest lit translucency.
			ASSERT_THAT(IsTrue(Dust->GetUsageByFlag(MATUSAGE_NiagaraSprites)));
			ASSERT_THAT(IsTrue(Dust->GetBlendMode() == BLEND_Translucent));
			ASSERT_THAT(IsTrue(Dust->TranslucencyLightingMode == TLM_VolumetricNonDirectional));
			ASSERT_THAT(IsFalse(Dust->GetShadingModels().HasShadingModel(MSM_Unlit)));

			// Every renderer of every burst is a sprite renderer with one of the two.
			for (const FBurstCase& Case : GetBurstCases())
			{
				const UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, *GetAssetPath(Case.SystemName));
				ASSERT_THAT(IsNotNull(System, *FString::Printf(TEXT("%s is missing"), Case.SystemName)));
				for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
				{
					const FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
					ASSERT_THAT(IsNotNull(Data));
					ASSERT_THAT(AreEqual(Data->GetRenderers().Num(), 1));
					const UNiagaraSpriteRendererProperties* Renderer = Cast<UNiagaraSpriteRendererProperties>(Data->GetRenderers()[0]);
					ASSERT_THAT(IsNotNull(
						Renderer, *FString::Printf(TEXT("%s's %s has no sprite renderer"), Case.SystemName, *Handle.GetName().ToString())));
					ASSERT_THAT(IsTrue(Renderer->Material == Bit || Renderer->Material == Dust,
						*FString::Printf(TEXT("%s's %s uses another material"), Case.SystemName, *Handle.GetName().ToString())));
				}
			}
		}
	};
}

#endif
