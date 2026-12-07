// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Time/VestigeSkyLighting.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Time/VestigeClockSettings.h"
#include "Time/VestigeClockSubsystem.h"
#include "Time/VestigeSkyDomeComponent.h"
#include "Time/VestigeTimeLog.h"

namespace VestigeSkyLightingMath
{
	constexpr float HoursPerDay = 24.f;

	/** The sun's path is a half turn of yaw by day and another by night, in degrees. */
	constexpr float HalfTurnYaw = 180.f;

	/** The deepest the sun may sink at night, in degrees, however short the day is. */
	constexpr float MaxNightDepthDegrees = 80.f;

	// Thresholds, in degrees of the sun's elevation S (negative below the horizon).

	/** The sun is fully its warm colour at or below the horizon and fully its placed colour from this elevation up. */
	constexpr float WarmColorFullElevation = 35.f;

	/** Below this depth the sun is hidden: astronomical twilight, no glow left from it in the atmosphere. */
	constexpr float SunHiddenDepthDegrees = 18.f;

	/** Stars are full, and the moon at full strength, at this depth: the end of nautical twilight. */
	constexpr float TwilightDepthDegrees = 12.f;

	/** The sky light and NightFade are at full daylight from this elevation. */
	constexpr float DaylightFullElevation = 25.f;

	/** The night exposure is full at this depth. */
	constexpr float NightExposureFullDepthDegrees = 8.f;

	/** Where the sun is on its path: its elevation above the horizon (negative below) and its yaw from the placed yaw. */
	struct FSunPath
	{
		float Elevation = 0.f;
		float Yaw = 0.f;
	};

	/**
	 * The sun rises at SunriseHour, climbs to MaxElevation, sets at SunsetHour and goes on below the horizon, at the same
	 * speed where it crosses it, to its deepest at the night's middle. The yaw turns half a turn by day and half by night.
	 */
	FSunPath GetSunPath(float TimeOfDay, float SunriseHour, float SunsetHour, float MaxElevation)
	{
		const float Hour = FMath::Fmod(TimeOfDay, HoursPerDay);
		const float DayLength = SunsetHour - SunriseHour;
		const float NightLength = HoursPerDay - DayLength;
		const bool bDaytime = Hour >= SunriseHour && Hour < SunsetHour;

		FSunPath Path;
		if (bDaytime)
		{
			const float DayProgress = (Hour - SunriseHour) / DayLength;
			Path.Elevation = MaxElevation * FMath::Sin(DayProgress * PI);
			Path.Yaw = HalfTurnYaw * DayProgress;
			return Path;
		}

		const float NightDepth = FMath::Min(MaxElevation * NightLength / DayLength, MaxNightDepthDegrees);
		const float NightProgress = FMath::Fmod(Hour - SunsetHour + HoursPerDay, HoursPerDay) / NightLength;
		Path.Elevation = -NightDepth * FMath::Sin(NightProgress * PI);
		Path.Yaw = HalfTurnYaw + HalfTurnYaw * NightProgress;
		return Path;
	}

	/** Where the sun is at the clock's time, or at the start of the day without a clock (outside a game). */
	FSunPath GetSunPath(const UVestigeClockSubsystem* Clock, float MaxElevation)
	{
		if (!Clock)
		{
			const UVestigeClockSettings& Settings = UVestigeClockSettings::Get();
			return GetSunPath(Settings.GetDayStartHour(), Settings.GetSunriseHour(), Settings.GetSunsetHour(), MaxElevation);
		}
		return GetSunPath(Clock->GetTimeOfDay(), Clock->GetSunriseHour(), Clock->GetSunsetHour(), MaxElevation);
	}

	/** Turns Component to Target once it is at least StepDegrees away from it. */
	void TurnInSteps(USceneComponent& Component, const FRotator& Target, float StepDegrees)
	{
		// After a jump in the clock (a new day, a loaded save) a light is usually far behind, so it follows on the next frame.
		const double DegreesBehind = FMath::RadiansToDegrees(Component.GetComponentQuat().AngularDistance(Target.Quaternion()));
		if (DegreesBehind >= StepDegrees)
		{
			Component.SetWorldRotation(Target);
		}
	}
}

AVestigeSkyLighting::AVestigeSkyLighting()
{
	// Ticks to follow the clock: brightness, colour and exposure change every frame, the lights turn in steps.
	PrimaryActorTick.bCanEverTick = true;

	NightPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("NightPostProcess"));
	RootComponent = NightPostProcess;
	NightPostProcess->bUnbound = true;
	NightPostProcess->Settings.bOverride_AutoExposureBias = true;
	NightPostProcess->Settings.AutoExposureBias = 0.f;

	SkyDome = CreateDefaultSubobject<UVestigeSkyDomeComponent>(TEXT("SkyDome"));
	SkyDome->SetupAttachment(RootComponent);

	// The moon is the sky atmosphere's second light, and the forward light while it casts the shadows (priority above the sun's).
	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
	MoonLight->SetupAttachment(RootComponent);
	MoonLight->SetUsingAbsoluteRotation(true);
	MoonLight->SetMobility(EComponentMobility::Movable);
	MoonLight->SetAtmosphereSunLight(true);
	MoonLight->SetAtmosphereSunLightIndex(VestigeSkyLighting::MoonAtmosphereLightIndex);
	MoonLight->SetForwardShadingPriority(VestigeSkyLighting::MoonForwardShadingPriority);
	MoonLight->SetIntensity(0.f);
	MoonLight->SetCastShadows(true);
	MoonLight->SetVisibility(false);

	// The dome is 2,000 km across; it must not stretch the level's bounds or the editor's focus.
	bRelevantForLevelBounds = false;
}

void AVestigeSkyLighting::BeginPlay()
{
	Super::BeginPlay();

	Clock = UVestigeClockSubsystem::Get(GetWorld());
	FindLights();
	FindWorldParameters();
	UpdateLighting();
}

void AVestigeSkyLighting::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateLighting();
}

void AVestigeSkyLighting::FindLights()
{
	if (!Sun)
	{
		TActorIterator<ADirectionalLight> It(GetWorld());
		Sun = It ? *It : nullptr;
	}
	if (!SkyLight)
	{
		TActorIterator<ASkyLight> It(GetWorld());
		SkyLight = It ? *It : nullptr;
	}

	if (Sun)
	{
		// Static or stationary lights can't be turned at runtime. Setting the light to Movable in the level avoids this.
		ULightComponent* SunLight = Sun->GetLightComponent();
		if (SunLight->Mobility != EComponentMobility::Movable)
		{
			SunLight->SetMobility(EComponentMobility::Movable);
		}
		SunYaw = Sun->GetActorRotation().Yaw;
		DaySunIntensity = SunLight->Intensity;
		DaySunColor = SunLight->GetLightColor();
		CheckSunSetsInAtmosphere();
		CopySunSettingsToMoon();
	}
	if (SkyLight)
	{
		DaySkyIntensity = SkyLight->GetLightComponent()->Intensity;
	}
}

void AVestigeSkyLighting::CheckSunSetsInAtmosphere()
{
	const UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
	const bool bIsAtmosphereSun =
		SunLight && SunLight->bAtmosphereSunLight && SunLight->AtmosphereSunLightIndex == VestigeSkyLighting::SunAtmosphereLightIndex;
	const bool bHasAtmosphere = bool(TActorIterator<ASkyAtmosphere>(GetWorld()));

	bSunSetsInAtmosphere = bIsAtmosphereSun && bHasAtmosphere;
	if (!bSunSetsInAtmosphere)
	{
		VESTIGE_LOG(this, LogVestigeTime, Warning,
			"The sun can't set through an atmosphere (atmosphere sun light 0: {IsAtmosphereSun}, sky atmosphere in the level: "
			"{HasAtmosphere}), so it is hidden at the shadow hand-over.",
			bIsAtmosphereSun, bHasAtmosphere);
	}
}

void AVestigeSkyLighting::CopySunSettingsToMoon()
{
	const UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
	if (!SunLight)
	{
		return;
	}

	MoonLight->SetLightColor(MoonColor);
	MoonLight->SetLightSourceAngle(SunLight->LightSourceAngle);
	MoonLight->SetLightSourceSoftAngle(SunLight->LightSourceSoftAngle);
	MoonLight->SetTemperature(SunLight->Temperature);
	MoonLight->SetUseTemperature(SunLight->bUseTemperature);
	MoonLight->SetIndirectLightingIntensity(SunLight->IndirectLightingIntensity);
	MoonLight->SetVolumetricScatteringIntensity(SunLight->VolumetricScatteringIntensity);
	MoonLight->SetSpecularScale(SunLight->SpecularScale);
	MoonLight->SetShadowBias(SunLight->ShadowBias);
	MoonLight->SetShadowSlopeBias(SunLight->ShadowSlopeBias);
	MoonLight->SetDynamicShadowDistanceMovableLight(SunLight->DynamicShadowDistanceMovableLight);
	MoonLight->SetDynamicShadowCascades(SunLight->DynamicShadowCascades);

	// The engine has no setter for the contact shadow.
	MoonLight->ContactShadowLength = SunLight->ContactShadowLength;
	MoonLight->ContactShadowLengthInWS = SunLight->ContactShadowLengthInWS;
	MoonLight->MarkRenderStateDirty();
}

void AVestigeSkyLighting::FindWorldParameters()
{
	if (!WorldParameters || !WorldParameters->GetScalarParameterByName(VestigeSkyLighting::NightFadeParameter))
	{
		VESTIGE_LOG(this, LogVestigeTime, Warning,
			"The world parameters ({Collection}) are unset or have no scalar {Parameter}, so materials can't learn the night.",
			GetNameSafe(WorldParameters), VestigeSkyLighting::NightFadeParameter.ToString());
		return;
	}
	WorldParameterInstance = GetWorld()->GetParameterCollectionInstance(WorldParameters);
}

void AVestigeSkyLighting::UpdateLighting()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(VestigeSkyLighting_UpdateLighting);
	using namespace VestigeSkyLightingMath;

	// Everything follows the sun's elevation in degrees, negative below the horizon.
	const float Elevation = GetSunPath(Clock.Get(), MaxSunElevation).Elevation;
	const float Depth = -Elevation;

	// The stars follow the clock even in a level without a sun.
	SkyDome->SetStarFade(FMath::Clamp(Depth / TwilightDepthDegrees, 0.f, 1.f));

	const float Daylight = FMath::Clamp((Elevation + TwilightDepthDegrees) / (DaylightFullElevation + TwilightDepthDegrees), 0.f, 1.f);

	// Materials learn the night from the same curve, even in a level without a sun.
	if (UMaterialParameterCollectionInstance* WorldInstance = WorldParameterInstance.Get())
	{
		WorldInstance->SetScalarParameterValue(VestigeSkyLighting::NightFadeParameter, 1.f - Daylight);
	}

	if (!Sun)
	{
		return;
	}

	UpdateSun(Elevation);
	UpdateMoon(Elevation);

	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetIntensity(DaySkyIntensity * FMath::Lerp(NightLightFraction, 1.f, Daylight));
	}

	// Darken the exposure through dusk and ease it off again toward sunrise, so daytime keeps the normal exposure.
	NightPostProcess->Settings.AutoExposureBias = NightExposureBias * FMath::Clamp(Depth / NightExposureFullDepthDegrees, 0.f, 1.f);
}

void AVestigeSkyLighting::UpdateSun(float Elevation)
{
	using namespace VestigeSkyLightingMath;

	TurnInSteps(*Sun->GetRootComponent(), GetSunRotation(), SunStepDegrees);

	// The atmosphere dims the sun's light on the ground and makes the dusk from it, so its intensity is never faded.
	ULightComponent* SunLight = Sun->GetLightComponent();
	const bool bShadowing = Elevation > -VestigeSkyLighting::ShadowHandoverDepthDegrees;
	const bool bShown = bSunSetsInAtmosphere ? Elevation > -SunHiddenDepthDegrees : bShadowing;
	SunLight->SetCastShadows(bShadowing);
	SunLight->SetVisibility(bShown);
	SunLight->SetLightColor(FMath::Lerp(SunriseColor, DaySunColor, FMath::Clamp(Elevation / WarmColorFullElevation, 0.f, 1.f)));
}

void AVestigeSkyLighting::UpdateMoon(float Elevation)
{
	using namespace VestigeSkyLightingMath;

	TurnInSteps(*MoonLight, GetMoonRotation(), SunStepDegrees);

	const float HandoverDepth = VestigeSkyLighting::ShadowHandoverDepthDegrees;
	const float Strength = FMath::Clamp((-Elevation - HandoverDepth) / (TwilightDepthDegrees - HandoverDepth), 0.f, 1.f);
	MoonLight->SetVisibility(Elevation <= -HandoverDepth);
	MoonLight->SetIntensity(DaySunIntensity * NightLightFraction * Strength);
}

FRotator AVestigeSkyLighting::GetSunRotation() const
{
	using namespace VestigeSkyLightingMath;

	const FSunPath Path = GetSunPath(Clock.Get(), MaxSunElevation);
	return FRotator(-Path.Elevation, SunYaw + Path.Yaw, 0.f);
}

FRotator AVestigeSkyLighting::GetMoonRotation() const
{
	using namespace VestigeSkyLightingMath;

	// The sun's direction reversed: the same elevation below the horizon as the sun's above it.
	const FSunPath Path = GetSunPath(Clock.Get(), MaxSunElevation);
	return FRotator(Path.Elevation, SunYaw + Path.Yaw + HalfTurnYaw, 0.f);
}
