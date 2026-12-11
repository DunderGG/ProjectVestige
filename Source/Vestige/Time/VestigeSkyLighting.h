// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VestigeSkyLighting.generated.h"

class ADirectionalLight;
class ASkyLight;
class UDirectionalLightComponent;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;
class UPostProcessComponent;
class UVestigeClockSubsystem;
class UVestigeSkyDomeComponent;

namespace VestigeSkyLighting
{
	/** The scalar parameter of MPC_World that is 0 in daylight and 1 at night. Only the sky lighting writes it. */
	inline const FName NightFadeParameter(TEXT("NightFade"));

	/** How far below the horizon the sun is, in degrees, when the shadows pass from the sun to the moon (and back at dawn). */
	inline constexpr float ShadowHandoverDepthDegrees = 2.f;

	/** The sky atmosphere's lights: the sun is the first, the moon the second. */
	inline constexpr int32 SunAtmosphereLightIndex = 0;
	inline constexpr int32 MoonAtmosphereLightIndex = 1;

	/** The moon's forward shading priority; the sun keeps the engine's 0. The light that casts shadows has the higher one. */
	inline constexpr int32 MoonForwardShadingPriority = 1;
}

/**
 * The lighting of a level whose sky follows the time of day: turns the sun, which sets below the horizon, and the moon
 * opposite it, dims the sky light and darkens the exposure at night, to match the game's clock (UVestigeClockSubsystem)
 * and its hours of sunrise and sunset. Presentation only: it reads the clock and never changes it. Place one in each such
 * level; a level without one (an interior) keeps its lights as placed. The sky atmosphere and clouds are ordinary placed
 * actors that follow the sun on their own.
 */
UCLASS()
class AVestigeSkyLighting : public AActor
{
	GENERATED_BODY()

public:
	AVestigeSkyLighting();

	/** Where the clock puts the sun now. The sun itself turns to it in steps of SunStepDegrees, so it can be up to a step behind. */
	FRotator GetSunRotation() const;

	/** Where the clock puts the moon now: the sun's direction reversed. The moon turns to it in steps too. */
	FRotator GetMoonRotation() const;

	/** The moon, a light of this actor. */
	const UDirectionalLightComponent* GetMoonLight() const { return MoonLight; }

	/** Smallest turn of the sun, in degrees. */
	float GetSunStepDegrees() const { return SunStepDegrees; }

	/** The sky dome that shows the stars at the strength this sets in UpdateLighting. */
	const UVestigeSkyDomeComponent* GetSkyDome() const { return SkyDome; }

	/** The material parameter collection (MPC_World) that gets NightFade, or nullptr if none is set. */
	const UMaterialParameterCollection* GetWorldParameters() const { return WorldParameters; }

#if WITH_DEV_AUTOMATION_TESTS
	/** Sets the collection for a test, which has no placed actor to set it on. Call before the actor begins play. */
	void SetWorldParametersForTests(UMaterialParameterCollection* InWorldParameters) { WorldParameters = InWorldParameters; }
#endif

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void FindLights();

	/** Finds the world's instance of WorldParameters and warns when the collection is unset or has no NightFade scalar. */
	void FindWorldParameters();
	void UpdateLighting();

	/** Logs a warning and sets bSunSetsInAtmosphere false when the sun isn't atmosphere light 0 or the level has no sky atmosphere. */
	void CheckSunSetsInAtmosphere();

	/** Gives the moon the placed sun's light settings (the size of its disk, shadow settings and so on) and MoonColor. */
	void CopySunSettingsToMoon();

	/** Turns the sun, sets its colour, and says whether it casts shadows and shows, for the sun at Elevation degrees. */
	void UpdateSun(float Elevation);

	/** Turns the moon and sets its strength and visibility, for the sun at Elevation degrees. */
	void UpdateMoon(float Elevation);

	/** Light moved with the time of day. Left empty, the first DirectionalLight in the level is used. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ADirectionalLight> Sun;

	/** Dimmed at night. Left empty, the first SkyLight in the level is used. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ASkyLight> SkyLight;

	/** Highest angle of the sun above the horizon at midday, in degrees. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true", ClampMin = 10, ClampMax = 90))
	float MaxSunElevation = 65.f;

	/**
	 * Smallest turn of the sun or moon, in degrees: it waits until the clock has moved it this far. Virtual shadow maps
	 * keep the sun's shadows cached until its direction changes, then draw them all again, so a sun that turns every
	 * frame redraws them every frame. Brightness, color and exposure still change smoothly. 0 turns it every frame.
	 * 0.05 was tuned by eye at 40 real seconds per game hour: 0.1 and 0.25 show as small jumps of the shadows.
	 */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 5))
	float SunStepDegrees = 0.05f;

	/** The moon's strength as a share of the sun's placed intensity. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 1))
	float NightLightFraction = 0.03f;

	/**
	 * Exposure change at night, in stops. Auto-exposure brightens dark scenes back up,
	 * so this pulls it down again. More negative is darker; 0 turns it off.
	 * Measured with the level look's exposure floor (BP_LevelLook), 2026-12-11: with the floor in place
	 * -1.0 gives the outdoor night the brightness the old -2.5 gave it without a floor. A lit room reads
	 * about 1.5 stops brighter at night than before.
	 */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true", ClampMin = -8, ClampMax = 0))
	float NightExposureBias = -1.0f;

	/** Sun color near the horizon. It blends to the sun's color as placed in the level as the sun rises. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true"))
	FLinearColor SunriseColor = FLinearColor(1.f, 0.55f, 0.3f);

	/** Color of the moon's light. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true"))
	FLinearColor MoonColor = FLinearColor(0.5f, 0.6f, 1.f);

	/**
	 * MPC_World: gets NightFade (0 by day to 1 at night) for materials that need to know the night, such as the ripe crop glow.
	 * Left empty, no material learns the night.
	 */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialParameterCollection> WorldParameters;

	/** Covers the whole level and darkens the exposure at night. */
	UPROPERTY(VisibleAnywhere, Category = "Lighting")
	TObjectPtr<UPostProcessComponent> NightPostProcess;

	/** The moon: the sky atmosphere's second light, lit only while the sun's shadows have passed to it. Set up in BeginPlay from the sun. */
	UPROPERTY(VisibleAnywhere, Category = "Lighting")
	TObjectPtr<UDirectionalLightComponent> MoonLight;

	/** Draws the sky, with the stars. Its material is set on the placed actor (slot 0). */
	UPROPERTY(VisibleAnywhere, Category = "Lighting")
	TObjectPtr<UVestigeSkyDomeComponent> SkyDome;

	/** The clock the lighting follows, found at BeginPlay. */
	TWeakObjectPtr<const UVestigeClockSubsystem> Clock;

	/** The world's instance of WorldParameters, found at BeginPlay before the first UpdateLighting. */
	TWeakObjectPtr<UMaterialParameterCollectionInstance> WorldParameterInstance;

	// The lights' settings as placed in the level, used as the daytime values.
	float SunYaw = 0.f;
	float DaySunIntensity = 0.f;
	FLinearColor DaySunColor = FLinearColor::White;
	float DaySkyIntensity = 0.f;

	/** False when the sun can't set through a sky atmosphere; it is then hidden at the shadow hand-over. */
	bool bSunSetsInAtmosphere = true;
};
