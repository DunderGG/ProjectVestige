// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/VolumetricCloudComponent.h"
#include "CQTest.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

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


	/** The console variable's current integer value, or MIN_int32 when the engine has no such variable. */
	int32 ReadVariable(const TCHAR* Name)
	{
		const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		return Variable ? Variable->GetInt() : MIN_int32;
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

		/** Lumen traces the global distance field only, at every level (Systems/29-Lighting.md). */
		TEST_METHOD(LumenTracesTheGlobalDistanceFieldOnly)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.Lumen.TraceMeshSDFs")), 0));
		}

		/** The fog takes its colour from the sky atmosphere, so the atmosphere must be allowed to colour it. */
		TEST_METHOD(TheSkyColoursTheFog)
		{
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.SupportSkyAtmosphere")), 1));
			ASSERT_THAT(AreEqual(ReadVariable(TEXT("r.SupportSkyAtmosphereAffectsHeightFog")), 1));
		}
	};
}

#endif
