// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/VolumetricCloudComponent.h"
#include "CQTest.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Scalability.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeRenderingTests
{
	/** The clouds' sample caps in one effects scalability level, as written in the scalability config. */
	struct FCloudSampleCaps
	{
		int32 View = 0;
		int32 Shadow = 0;
	};

	/** Reads a level's cloud sample caps. False when the level doesn't set both, so switching to it keeps the old ones. */
	bool ReadCloudSampleCaps(const FString& Level, FCloudSampleCaps& OutCaps)
	{
		const FString Section = TEXT("EffectsQuality@") + Level;
		return GConfig->GetInt(*Section, TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), OutCaps.View, GScalabilityIni)
			&& GConfig->GetInt(*Section, TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"), OutCaps.Shadow, GScalabilityIni);
	}

	constexpr const TCHAR* ScalabilityLevels[] = {TEXT("0"), TEXT("1"), TEXT("2"), TEXT("3"), TEXT("Cine")};

	/** The variables that each, at 0, would leave the farmer bald: there are no hair cards to fall back to. */
	constexpr const TCHAR* HairSwitches[] = {
		TEXT("r.HairStrands.Enable"), TEXT("r.HairStrands.Strands"), TEXT("r.HairStrands.Binding"), TEXT("r.HairStrands.Simulation")};

	/** The console variable's current integer value, or MIN_int32 when the engine has no such variable. */
	int32 ReadVariable(const TCHAR* Name)
	{
		const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		return Variable ? Variable->GetInt() : MIN_int32;
	}

	/** An integer the merged scalability config (the engine's, then the project's) sets in a group at a level, or MIN_int32. */
	int32 ReadScalabilityInt(const FString& Group, const FString& Level, const TCHAR* Key)
	{
		int32 Value = MIN_int32;
		GConfig->GetInt(*(Group + TEXT("@") + Level), Key, Value, GScalabilityIni);
		return Value;
	}

	/** A float the merged scalability config sets in a group at a level, or 0 when it sets none. */
	float ReadScalabilityFloat(const FString& Group, const FString& Level, const TCHAR* Key)
	{
		float Value = 0.f;
		GConfig->GetFloat(*(Group + TEXT("@") + Level), Key, Value, GScalabilityIni);
		return Value;
	}

	/** Checks the rendering settings for the target PC (Architecture.md, section 10), as the engine reads them. */
	TEST_CLASS(Rendering, "Vestige")
	{
		TEST_METHOD(HardwareRayTracingIsOff)
		{
			const IConsoleVariable* RayTracing = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing"));
			ASSERT_THAT(IsNotNull(RayTracing));
			ASSERT_THAT(IsTrue(RayTracing->GetInt() == 0));
		}

		/** Below Epic the clouds take at most the engine's own sample counts, and never more at a lower level. */
		TEST_METHOD(CloudSamplesAreCappedBelowEpic)
		{
			FCloudSampleCaps HigherLevelCaps;
			HigherLevelCaps.View = static_cast<int32>(UVolumetricCloudComponent::BaseViewRaySampleCount);
			HigherLevelCaps.Shadow = static_cast<int32>(UVolumetricCloudComponent::BaseShadowRaySampleCount);
			for (const TCHAR* Level : {TEXT("2"), TEXT("1"), TEXT("0")})
			{
				FCloudSampleCaps Caps;
				ASSERT_THAT(IsTrue(ReadCloudSampleCaps(Level, Caps)));
				ASSERT_THAT(IsTrue(Caps.View > 0 && Caps.View <= HigherLevelCaps.View));
				ASSERT_THAT(IsTrue(Caps.Shadow > 0 && Caps.Shadow <= HigherLevelCaps.Shadow));
				HigherLevelCaps = Caps;
			}
		}

		/** Epic and Cinematic set the caps back to at least the engine's counts after a lower level lowered them. */
		TEST_METHOD(CloudSamplesAreFullAtEpic)
		{
			for (const TCHAR* Level : {TEXT("3"), TEXT("Cine")})
			{
				FCloudSampleCaps Caps;
				ASSERT_THAT(IsTrue(ReadCloudSampleCaps(Level, Caps)));
				ASSERT_THAT(IsTrue(Caps.View >= UVolumetricCloudComponent::BaseViewRaySampleCount));
				ASSERT_THAT(IsTrue(Caps.Shadow >= UVolumetricCloudComponent::BaseShadowRaySampleCount));
			}
		}

		/** The dead grass's maps are made by the game as the ground comes into range, not read from the map's last editor save (Systems/30-Landscape.md). */
		TEST_METHOD(GrassMapsAreGeneratedAtRuntime)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("grass.GrassMap.UseRuntimeGeneration")), 1));
		}

		TEST_METHOD(MotionBlurIsOffByDefault)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.DefaultFeature.MotionBlur")), 0));
		}

		TEST_METHOD(LensFlaresAreOffByDefault)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.DefaultFeature.LensFlare")), 0));
		}

		TEST_METHOD(MegaLightsAreOff)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.MegaLights.EnableForProject")), 0));
		}

		/** The focus outline is drawn after TSR, so a jittered custom depth would make its line shake (Systems/15-EffectsAndFeedback.md). */
		TEST_METHOD(CustomDepthHasNoJitter) { ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.CustomDepthTemporalAAJitter")), 0)); }

		/**
		 * Mode 2 prepares a mesh's custom-depth shader states when it loads. At the default a packaged game doesn't draw a thing for
		 * a moment when it is first outlined, which no editor build shows.
		 */
		TEST_METHOD(CustomDepthIsPrecachedWithTheMesh) { ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.PSOPrecache.CustomDepth")), 2)); }

		/** Lumen traces the global distance field only, at every level (Systems/29-Lighting.md). */
		TEST_METHOD(LumenTracesTheGlobalDistanceFieldOnly)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.Lumen.TraceMeshSDFs")), 0));
		}

		/** Lumen reflections are an Epic and Cinematic feature; below that the farm has none (no screen-space reflections at High). */
		TEST_METHOD(LumenReflectionsAreEpicOnly)
		{
			for (const TCHAR* Level : {TEXT("0"), TEXT("1"), TEXT("2")})
			{
				ASSERT_THAT(AreEqual(ReadScalabilityInt(TEXT("ReflectionQuality"), Level, TEXT("r.Lumen.Reflections.Allow")), 0));
			}
			for (const TCHAR* Level : {TEXT("3"), TEXT("Cine")})
			{
				ASSERT_THAT(AreEqual(ReadScalabilityInt(TEXT("ReflectionQuality"), Level, TEXT("r.Lumen.Reflections.Allow")), 1));
			}
			ASSERT_THAT(AreEqual(ReadScalabilityInt(TEXT("ReflectionQuality"), TEXT("2"), TEXT("r.SSR.Quality")), 0));
		}

		/**
		 * Levels 0 to 3 set the variable to 2, which gives the farmer's hair orange and grey patches. The project's line outranks
		 * the quality groups, so it stays 1 whichever level is applied (Systems/13-Animation.md).
		 */
		TEST_METHOD(HairTakesTheSkyLightEvenly)
		{
			const Scalability::FQualityLevels Before = Scalability::GetQualityLevels();
			// From Low (0) to Cinematic (4).
			for (int32 Level = 0; Level <= 4; ++Level)
			{
				Scalability::FQualityLevels Levels = Before;
				Levels.SetShadingQuality(Level);
				Scalability::SetQualityLevels(Levels, true);
				const int32 Applied = ReadVariable(TEXT("r.HairStrands.SkyLighting.IntegrationType"));
				if (Applied != 1)
				{
					AddError(FString::Printf(TEXT("At shading quality %d the hair's sky light integration is %d, not 1."), Level, Applied));
				}
			}
			Scalability::SetQualityLevels(Before, true);
		}

		/** Never a bald farmer. This holds on Windows: the engine's Android and iOS configs turn three of the switches off. */
		TEST_METHOD(NoQualityLevelTurnsHairOff)
		{
			for (const TCHAR* Switch : HairSwitches)
			{
				ASSERT_THAT(AreEqual(ReadVariable(Switch), 1, Switch));
			}

			const FConfigFile* Merged = GConfig->FindConfigFile(GScalabilityIni);
			ASSERT_THAT(IsNotNull(Merged));
			int32 LevelsChecked = 0;
			for (const TPair<FString, FConfigSection>& Section : AsConst(*Merged))
			{
				if (!Section.Key.Contains(TEXT("@")))
				{
					continue;
				}
				++LevelsChecked;
				for (const TCHAR* Switch : HairSwitches)
				{
					int32 Value = 1;
					if (GConfig->GetInt(*Section.Key, Switch, Value, GScalabilityIni) && Value == 0)
					{
						AddError(FString::Printf(TEXT("%s sets %s to 0."), *Section.Key, Switch));
					}
				}
			}
			ASSERT_THAT(IsTrue(LevelsChecked > 0));
		}

		/** The engine's Low has no shadows: the sun would light the farmhouse floor through its roof. */
		TEST_METHOD(LowKeepsShadows)
		{
			ASSERT_THAT(IsTrue(ReadScalabilityInt(TEXT("ShadowQuality"), TEXT("0"), TEXT("r.ShadowQuality")) > 0));
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.Shadow.Virtual.Enable")), 1));
		}

		/** Low occludes the sky light with distance field AO, or the room reads lit through the roof. */
		TEST_METHOD(LowOccludesTheSkyLight)
		{
			ASSERT_THAT(AreEqual(ReadScalabilityInt(TEXT("GlobalIlluminationQuality"), TEXT("0"), TEXT("r.DistanceFieldAO")), 1));
			ASSERT_THAT(IsTrue(ReadScalabilityInt(TEXT("GlobalIlluminationQuality"), TEXT("0"), TEXT("r.AOQuality")) >= 1));
			ASSERT_THAT(IsTrue(ReadScalabilityFloat(TEXT("GlobalIlluminationQuality"), TEXT("0"), TEXT("r.SkylightIntensityMultiplier")) >= 1.f));
		}

		/** The fog takes its colour from the sky atmosphere, so the atmosphere must be allowed to colour it. */
		TEST_METHOD(TheSkyColoursTheFog)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.SupportSkyAtmosphere")), 1));
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.SupportSkyAtmosphereAffectsHeightFog")), 1));
		}

		/**
		 * A scalability level that doesn't set a key keeps the value the last switch left, so every key the project sets at one level
		 * must be set at all five (the same reason as the cloud caps).
		 */
		TEST_METHOD(EveryScalabilityOverrideIsSetAtEveryLevel)
		{
			FConfigFile Project;
			Project.Read(FPaths::ProjectConfigDir() / TEXT("DefaultScalability.ini"));
			int32 KeysChecked = 0;
			for (const TPair<FString, FConfigSection>& Section : AsConst(Project))
			{
				FString Group;
				FString Level;
				if (!Section.Key.Split(TEXT("@"), &Group, &Level))
				{
					continue;
				}
				for (const TPair<FName, FConfigValue>& Entry : Section.Value)
				{
					for (const TCHAR* Every : ScalabilityLevels)
					{
						FString Value;
						ASSERT_THAT(IsTrue(GConfig->GetString(*(Group + TEXT("@") + Every), *Entry.Key.ToString(), Value, GScalabilityIni)));
					}
					++KeysChecked;
				}
			}
			ASSERT_THAT(IsTrue(KeysChecked > 0));
		}
	};
}

#endif
