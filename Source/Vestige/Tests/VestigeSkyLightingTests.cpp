// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ActorTestSpawner.h"
#include "CQTest.h"
#include "Engine/DirectionalLight.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Time/VestigeClockSaveData.h"
#include "UObject/CoreRedirects.h"
#include "Time/VestigeClockSubsystem.h"
#include "Time/VestigeSkyDomeComponent.h"
#include "Time/VestigeSkyLighting.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeSkyLightingTests
{
	TEST_CLASS(SkyLighting, "Vestige")
	{
		FActorTestSpawner Spawner;

		/** The test game instance's clock, which the sky lighting follows. */
		UVestigeClockSubsystem* Clock = nullptr;

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
			Clock = UVestigeClockSubsystem::Get(&Spawner.GetWorld());
			ASSERT_THAT(IsNotNull(Clock));
		}

		/** Runs the clock forward by GameHours, then lets the sky lighting follow it, the way a frame does. */
		void PassHours(AVestigeSkyLighting& Sky, float GameHours)
		{
			const float Seconds = GameHours * Clock->GetRealSecondsPerGameHour();
			Clock->Tick(Seconds);
			Sky.TickActor(Seconds, LEVELTICK_All, Sky.PrimaryActorTick);
		}

		/** Sky lighting that moves a directional light placed before it, as in L_Farm. */
		AVestigeSkyLighting& SpawnSkyLightingWithSun(ADirectionalLight*& OutSun)
		{
			OutSun = &Spawner.SpawnActor<ADirectionalLight>();
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.DispatchBeginPlay();
			return Sky;
		}

		/** Allowed error from storing a rotation on the light, in degrees: far below a step. */
		static constexpr double RoundingDegrees = 1e-4;

		static double DegreesBetween(const FQuat& A, const FQuat& B) { return FMath::RadiansToDegrees(A.AngularDistance(B)); }

		TEST_METHOD(SunWaitsUntilTheClockHasMovedItAStep)
		{
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const FQuat Start = Sun->GetActorQuat();

			// A few game seconds move the sun far less than a step.
			PassHours(Sky, 0.001f);

			ASSERT_THAT(IsTrue(DegreesBetween(Start, Sky.GetSunRotation().Quaternion()) > 0.0));
			ASSERT_THAT(IsTrue(Sun->GetActorQuat().Equals(Start, 0.0)));
		}

		TEST_METHOD(SunTurnsInStepsAndStaysWithinAStepOfTheClock)
		{
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const double Step = Sky.GetSunStepDegrees();
			ASSERT_THAT(IsTrue(Step > 0.0));

			// One and a half game seconds per frame keep each frame's movement well under a step, day and night.
			constexpr int32 FramesPerGameHour = 2400;
			const int32 Frames = FMath::FloorToInt32((Clock->GetDayEndHour() - Clock->GetDayStartHour()) * FramesPerGameHour);
			int32 Turns = 0;
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				const FQuat Before = Sun->GetActorQuat();
				PassHours(Sky, 1.f / FramesPerGameHour);
				if (!Sun->GetActorQuat().Equals(Before, 0.0))
				{
					++Turns;
					ASSERT_THAT(IsTrue(DegreesBetween(Before, Sun->GetActorQuat()) >= Step - RoundingDegrees));
				}
				ASSERT_THAT(IsTrue(DegreesBetween(Sun->GetActorQuat(), Sky.GetSunRotation().Quaternion()) < Step));
			}

			ASSERT_THAT(IsTrue(Turns > 0));
			ASSERT_THAT(IsTrue(Turns < Frames / 2));
		}

		TEST_METHOD(SunFollowsTheClockOnTheNextFrameOfANewDay)
		{
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			PassHours(Sky, 9.f);

			Clock->StartNextDay();
			PassHours(Sky, 0.f);

			ASSERT_THAT(IsTrue(DegreesBetween(Sun->GetActorQuat(), Sky.GetSunRotation().Quaternion()) < RoundingDegrees));
		}

		/** Degrees above the horizon that Sky puts the sun at Hour on the clock. */
		float SunElevationAt(const AVestigeSkyLighting& Sky, float Hour)
		{
			FVestigeClockSaveData Time;
			Time.Day = Clock->GetCurrentDay();
			Time.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Time);
			return -Sky.GetSunRotation().Pitch;
		}

		TEST_METHOD(SunRisesAndSetsAtTheClocksHours)
		{
			ADirectionalLight* Sun = nullptr;
			const AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const float Sunrise = Clock->GetSunriseHour();
			const float Sunset = Clock->GetSunsetHour();
			const float Midday = (Sunrise + Sunset) / 2.f;
			const float JustAfterSunrise = Sunrise + 0.5f;
			const float JustBeforeSunset = Sunset - 0.5f;

			// The sun climbs from its lowest at sunrise to its highest halfway to sunset, then sinks again.
			const float AtMidday = SunElevationAt(Sky, Midday);
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, Sunrise) < SunElevationAt(Sky, JustAfterSunrise)));
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, JustAfterSunrise) < AtMidday));
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, Midday - 1.f) < AtMidday));
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, Midday + 1.f) < AtMidday));
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, JustBeforeSunset) < AtMidday));
			ASSERT_THAT(IsTrue(SunElevationAt(Sky, Sunset) < SunElevationAt(Sky, JustBeforeSunset)));
		}

		/** The expected warning of a sky dome with no additive star material, which every test world has. */
		void ExpectNoSkyMaterialWarning(int32 Count = 1)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("isn't an additive star material"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, Count);
		}

		/** The stars' strength Sky shows at Hour on the clock, after a frame that follows the clock. */
		float StarFadeAt(AVestigeSkyLighting& Sky, float Hour)
		{
			FVestigeClockSaveData Time;
			Time.Day = Clock->GetCurrentDay();
			Time.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Time);
			Sky.TickActor(0.f, LEVELTICK_All, Sky.PrimaryActorTick);
			return Sky.GetSkyDome()->GetStarFade();
		}

		TEST_METHOD(NoStarsByDay)
		{
			ExpectNoSkyMaterialWarning();
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const float Midday = (Clock->GetSunriseHour() + Clock->GetSunsetHour()) / 2.f;

			ASSERT_THAT(IsTrue(0.f == StarFadeAt(Sky, Midday)));
		}

		TEST_METHOD(StarsAreOutAtMidnight)
		{
			ExpectNoSkyMaterialWarning();
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);

			ASSERT_THAT(IsTrue(1.f == StarFadeAt(Sky, 24.f)));
		}

		TEST_METHOD(StarsFadeInAfterSunset)
		{
			ExpectNoSkyMaterialWarning();
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const float Sunset = Clock->GetSunsetHour();

			const float JustAfter = StarFadeAt(Sky, Sunset + 0.1f);
			const float Later = StarFadeAt(Sky, Sunset + 0.3f);
			ASSERT_THAT(IsTrue(JustAfter > 0.f && JustAfter < 1.f));
			ASSERT_THAT(IsTrue(Later > JustAfter && Later < 1.f));
			ASSERT_THAT(IsTrue(1.f == StarFadeAt(Sky, Sunset + 1.f)));
		}

		TEST_METHOD(StarsFadeOutBeforeSunrise)
		{
			ExpectNoSkyMaterialWarning();
			ADirectionalLight* Sun = nullptr;
			AVestigeSkyLighting& Sky = SpawnSkyLightingWithSun(Sun);
			const float Sunrise = Clock->GetSunriseHour();

			ASSERT_THAT(IsTrue(1.f == StarFadeAt(Sky, Sunrise + 22.f)));
			const float JustBefore = StarFadeAt(Sky, Sunrise + 23.9f);
			ASSERT_THAT(IsTrue(JustBefore > 0.f && JustBefore < 1.f));
			ASSERT_THAT(IsTrue(0.f == StarFadeAt(Sky, Sunrise + 24.1f)));
		}

		TEST_METHOD(StarsFollowTheClockWithoutASun)
		{
			ExpectNoSkyMaterialWarning();
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(1.f == StarFadeAt(Sky, 24.f)));
			ASSERT_THAT(IsTrue(0.f == StarFadeAt(Sky, (Clock->GetSunriseHour() + Clock->GetSunsetHour()) / 2.f)));
		}

		// The night value for materials (Systems/15-EffectsAndFeedback.md, "The ripe crop glow").

		/** A material parameter collection with the scalar NightFade, or one without it. */
		UMaterialParameterCollection& MakeWorldParameters(bool bWithNightFade = true)
		{
			UMaterialParameterCollection& Collection = Spawner.SpawnObject<UMaterialParameterCollection>();
			if (bWithNightFade)
			{
				FCollectionScalarParameter NightFade;
				NightFade.ParameterName = VestigeSkyLighting::NightFadeParameter;
				Collection.ScalarParameters.Add(NightFade);
			}
			return Collection;
		}

		/** The world's instance of Collection, as the sky lighting finds it. */
		UMaterialParameterCollectionInstance& InstanceOf(UMaterialParameterCollection& Collection)
		{
			UMaterialParameterCollectionInstance* Instance = Spawner.GetWorld().GetParameterCollectionInstance(&Collection);
			check(Instance);
			return *Instance;
		}

		static float NightFadeOf(const UMaterialParameterCollectionInstance& Instance)
		{
			float NightFade = -1.f;
			Instance.GetScalarParameterValue(VestigeSkyLighting::NightFadeParameter, NightFade);
			return NightFade;
		}

		/** The NightFade Sky writes at Hour on the clock, after a frame that follows the clock. */
		float NightFadeAt(AVestigeSkyLighting& Sky, const UMaterialParameterCollectionInstance& Instance, float Hour)
		{
			FVestigeClockSaveData Time;
			Time.Day = Clock->GetCurrentDay();
			Time.TimeOfDay = Hour;
			Clock->RestoreFromSaveData(Time);
			Sky.TickActor(0.f, LEVELTICK_All, Sky.PrimaryActorTick);
			return NightFadeOf(Instance);
		}

		TEST_METHOD(NightFadeIsZeroInDaylight)
		{
			ExpectNoSkyMaterialWarning();
			UMaterialParameterCollection& Collection = MakeWorldParameters();
			const UMaterialParameterCollectionInstance& Instance = InstanceOf(Collection);
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.SetWorldParametersForTests(&Collection);
			Sky.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(0.f == NightFadeAt(Sky, Instance, (Clock->GetSunriseHour() + Clock->GetSunsetHour()) / 2.f)));
		}

		TEST_METHOD(NightFadeIsOneAtMidnight)
		{
			ExpectNoSkyMaterialWarning();
			UMaterialParameterCollection& Collection = MakeWorldParameters();
			const UMaterialParameterCollectionInstance& Instance = InstanceOf(Collection);
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.SetWorldParametersForTests(&Collection);
			Sky.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(1.f == NightFadeAt(Sky, Instance, 24.f)));
		}

		TEST_METHOD(NightFadeRisesBeforeSunsetAndFallsAfterSunrise)
		{
			ExpectNoSkyMaterialWarning();
			UMaterialParameterCollection& Collection = MakeWorldParameters();
			const UMaterialParameterCollectionInstance& Instance = InstanceOf(Collection);
			Spawner.SpawnActor<ADirectionalLight>();
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.SetWorldParametersForTests(&Collection);
			Sky.DispatchBeginPlay();
			const float Sunset = Clock->GetSunsetHour();
			const float Sunrise = Clock->GetSunriseHour();

			const float Early = NightFadeAt(Sky, Instance, Sunset - 1.f);
			const float Late = NightFadeAt(Sky, Instance, Sunset - 0.1f);
			ASSERT_THAT(IsTrue(Early >= 0.f && Early < Late && Late < 1.f));
			ASSERT_THAT(IsTrue(1.f == NightFadeAt(Sky, Instance, Sunset + 0.5f)));

			const float JustAfterSunrise = NightFadeAt(Sky, Instance, Sunrise + 0.1f);
			const float Later = NightFadeAt(Sky, Instance, Sunrise + 1.f);
			ASSERT_THAT(IsTrue(JustAfterSunrise <= 1.f && Later < JustAfterSunrise));
			ASSERT_THAT(IsTrue(0.f == NightFadeAt(Sky, Instance, Sunrise + 8.f)));
		}

		TEST_METHOD(NightFadeFollowsTheClockWithoutASun)
		{
			ExpectNoSkyMaterialWarning();
			UMaterialParameterCollection& Collection = MakeWorldParameters();
			const UMaterialParameterCollectionInstance& Instance = InstanceOf(Collection);
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.SetWorldParametersForTests(&Collection);
			Sky.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(1.f == NightFadeAt(Sky, Instance, 24.f)));
			ASSERT_THAT(IsTrue(0.f == NightFadeAt(Sky, Instance, (Clock->GetSunriseHour() + Clock->GetSunsetHour()) / 2.f)));
		}

		/** The first frame already has the night: the instance is found before BeginPlay's own UpdateLighting. */
		TEST_METHOD(NightFadeIsWrittenAtBeginPlay)
		{
			ExpectNoSkyMaterialWarning();
			UMaterialParameterCollection& Collection = MakeWorldParameters();
			const UMaterialParameterCollectionInstance& Instance = InstanceOf(Collection);
			ASSERT_THAT(IsTrue(0.f == NightFadeOf(Instance)));
			FVestigeClockSaveData Time;
			Time.Day = Clock->GetCurrentDay();
			Time.TimeOfDay = 24.f;
			Clock->RestoreFromSaveData(Time);
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.SetWorldParametersForTests(&Collection);

			Sky.DispatchBeginPlay();

			ASSERT_THAT(IsTrue(1.f == NightFadeOf(Instance)));
		}

		TEST_METHOD(WithoutWorldParametersNothingIsWritten)
		{
			ExpectNoSkyMaterialWarning(2);
			TestRunner->AddExpectedMessagePlain(
				TEXT("are unset or have no scalar NightFade"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
			UMaterialParameterCollection& Unrelated = MakeWorldParameters();
			UMaterialParameterCollection& WithoutNightFade = MakeWorldParameters(false);
			const UMaterialParameterCollectionInstance& UnrelatedInstance = InstanceOf(Unrelated);
			const UMaterialParameterCollectionInstance& OtherInstance = InstanceOf(WithoutNightFade);
			AVestigeSkyLighting& Unset = Spawner.SpawnActor<AVestigeSkyLighting>();
			AVestigeSkyLighting& Incomplete = Spawner.SpawnActor<AVestigeSkyLighting>();
			Incomplete.SetWorldParametersForTests(&WithoutNightFade);

			Unset.DispatchBeginPlay();
			Incomplete.DispatchBeginPlay();
			NightFadeAt(Unset, UnrelatedInstance, 24.f);
			NightFadeAt(Incomplete, UnrelatedInstance, 24.f);

			ASSERT_THAT(IsTrue(Unset.GetWorldParameters() == nullptr));
			ASSERT_THAT(IsTrue(0.f == NightFadeOf(UnrelatedInstance)));
			float Value = 0.f;
			ASSERT_THAT(IsFalse(OtherInstance.GetScalarParameterValue(VestigeSkyLighting::NightFadeParameter, Value)));
		}

		TEST_METHOD(OldClassNamesLoadAsTheSkyLighting)
		{
			// L_Farm places the actor under an older class name until the level is saved again (Config/DefaultEngine.ini).
			const FString NewName = AVestigeSkyLighting::StaticClass()->GetPathName();
			for (const TCHAR* OldName : {TEXT("/Script/Vestige.VestigeDayCycle"), TEXT("/Script/Vestige.FarmDayCycle")})
			{
				const FCoreRedirectObjectName Redirected =
					FCoreRedirects::GetRedirectedName(ECoreRedirectFlags::Type_Class, FCoreRedirectObjectName(OldName));
				ASSERT_THAT(AreEqual(NewName, Redirected.ToString()));
			}
		}
	};

	TEST_CLASS(SkyDome, "Vestige")
	{
		FActorTestSpawner Spawner;

		static constexpr const TCHAR* NightSkyPath = TEXT("/Game/Vestige/Materials/MI_NightSky.MI_NightSky");

		BEFORE_EACH()
		{
			Spawner.InitializeGameSubsystems();
		}

		/** A sky lighting actor, begun, whose dome has no material set. */
		UVestigeSkyDomeComponent& SpawnDome()
		{
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			Sky.DispatchBeginPlay();
			UVestigeSkyDomeComponent* Dome = Sky.FindComponentByClass<UVestigeSkyDomeComponent>();
			check(Dome);
			return *Dome;
		}

		TEST_METHOD(StaysHiddenWithoutAStarMaterial)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("isn't an additive star material"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			UVestigeSkyDomeComponent& Dome = SpawnDome();
			Dome.SetStarFade(1.f);

			ASSERT_THAT(IsFalse(Dome.HasStarMaterial()));
			ASSERT_THAT(IsFalse(Dome.IsVisible()));

			// A material that isn't additive, as the engine's default surface material (opaque), gives the same.
			Dome.SetMaterial(0, UMaterial::GetDefaultMaterial(MD_Surface));
			Dome.ReregisterComponent();
			Dome.SetStarFade(1.f);
			ASSERT_THAT(IsFalse(Dome.HasStarMaterial()));
			ASSERT_THAT(IsFalse(Dome.IsVisible()));
		}

		TEST_METHOD(TheStarFadeIsClamped)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("isn't an additive star material"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			UVestigeSkyDomeComponent& Dome = SpawnDome();
			ASSERT_THAT(IsTrue(0.f == Dome.GetStarFade()));

			Dome.SetStarFade(2.f);
			ASSERT_THAT(IsTrue(1.f == Dome.GetStarFade()));
			Dome.SetStarFade(-1.f);
			ASSERT_THAT(IsTrue(0.f == Dome.GetStarFade()));
			Dome.SetStarFade(0.25f);
			ASSERT_THAT(IsTrue(0.25f == Dome.GetStarFade()));
		}

		TEST_METHOD(TheNightSkyMaterialAddsStarsBehindTheClouds)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("isn't an additive star material"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			UMaterialInterface* NightSky = LoadObject<UMaterialInterface>(nullptr, NightSkyPath);
			ASSERT_THAT(IsNotNull(NightSky));
			const UMaterial* Base = NightSky->GetMaterial();
			ASSERT_THAT(IsNotNull(Base));
			ASSERT_THAT(IsFalse(Base->bIsSky));
			ASSERT_THAT(IsTrue(Base->GetShadingModels().IsUnlit()));
			ASSERT_THAT(IsTrue(Base->GetBlendMode() == BLEND_Additive));
			ASSERT_THAT(IsTrue(Base->IsTwoSided()));
			ASSERT_THAT(IsTrue(Base->bUseTranslucencyVertexFog));
			ASSERT_THAT(IsTrue(Base->bComputeFogPerPixel));
			ASSERT_THAT(IsTrue(Base->bApplyCloudFogging));
			ASSERT_THAT(IsFalse(Base->bDisableDepthTest));
			ASSERT_THAT(IsTrue(Base->TranslucencyPass == MTP_BeforeDOF));

			float Fade = -1.f;
			ASSERT_THAT(IsTrue(NightSky->GetScalarParameterValue(FHashedMaterialParameterInfo(VestigeSkyDome::StarFadeParameter), Fade)));
			ASSERT_THAT(IsTrue(0.f == Fade));

			UVestigeSkyDomeComponent& Dome = SpawnDome();
			Dome.SetMaterial(0, NightSky);
			Dome.SetStarFade(1.f);
			ASSERT_THAT(IsTrue(Dome.HasStarMaterial()));
			ASSERT_THAT(IsFalse(Dome.bVisibleInRealTimeSkyCaptures));
			ASSERT_THAT(IsFalse(Dome.bVisibleInReflectionCaptures));
			ASSERT_THAT(IsFalse(Dome.CastShadow));
			ASSERT_THAT(IsTrue(Dome.GetCollisionEnabled() == ECollisionEnabled::NoCollision));
			ASSERT_THAT(IsTrue(Dome.TranslucencySortPriority == VestigeSkyDome::TranslucencySortPriority));
		}

		TEST_METHOD(ShowsOnlyWhileTheStarsAreOut)
		{
			TestRunner->AddExpectedMessagePlain(TEXT("isn't an additive star material"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			UMaterialInterface* NightSky = LoadObject<UMaterialInterface>(nullptr, NightSkyPath);
			ASSERT_THAT(IsNotNull(NightSky));
			UVestigeSkyDomeComponent& Dome = SpawnDome();
			Dome.SetMaterial(0, NightSky);
			Dome.ReregisterComponent();
			ASSERT_THAT(IsTrue(Dome.HasStarMaterial()));
			ASSERT_THAT(IsFalse(Dome.IsVisible()));

			Dome.SetStarFade(0.5f);
			ASSERT_THAT(IsTrue(Dome.IsVisible()));
			Dome.SetStarFade(0.f);
			ASSERT_THAT(IsFalse(Dome.IsVisible()));
		}

		TEST_METHOD(TheStarFadeReachesTheDynamicMaterial)
		{
			UMaterialInterface* NightSky = LoadObject<UMaterialInterface>(nullptr, NightSkyPath);
			ASSERT_THAT(IsNotNull(NightSky));
			AVestigeSkyLighting& Sky = Spawner.SpawnActor<AVestigeSkyLighting>();
			UVestigeSkyDomeComponent* Dome = Sky.FindComponentByClass<UVestigeSkyDomeComponent>();
			ASSERT_THAT(IsNotNull(Dome));
			Dome->SetMaterial(0, NightSky);
			Dome->SetStarFade(0.5f);

			Sky.DispatchBeginPlay();

			// The sky lighting sets its own fade at BeginPlay (0 at the start of the day); the instance must hold what the dome keeps.
			const float Kept = Dome->GetStarFade();

			// BeginPlay swapped slot 0 for a dynamic instance.
			UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0));
			ASSERT_THAT(IsNotNull(Instance));
			float Fade = -1.f;
			ASSERT_THAT(IsTrue(Instance->GetScalarParameterValue(FHashedMaterialParameterInfo(VestigeSkyDome::StarFadeParameter), Fade)));
			ASSERT_THAT(IsTrue(Fade == Kept));

			Dome->SetStarFade(0.8f);
			ASSERT_THAT(IsTrue(Instance->GetScalarParameterValue(FHashedMaterialParameterInfo(VestigeSkyDome::StarFadeParameter), Fade)));
			ASSERT_THAT(IsTrue(Fade == 0.8f));
			ASSERT_THAT(IsTrue(Dome->HasStarMaterial()));
		}
	};
}

#endif
