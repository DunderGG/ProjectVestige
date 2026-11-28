// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "VestigeSkyDomeComponent.generated.h"

class UMaterialInstanceDynamic;

namespace VestigeSkyDome
{
	/**
	 * Radius of the dome in cm (1,000 km): farther than any level geometry and any cloud front, because cloud fogging
	 * dims only what is behind the front of the cloud.
	 */
	constexpr float Radius = 1.e8f;

	/** Translucency sort priority: the dome draws before other translucent objects, so they sit over the stars. */
	constexpr int32 TranslucencySortPriority = -100;

	/** Scalar parameter of the sky material that sets how strongly the stars show, 0 to 1. */
	inline const FName StarFadeParameter(TEXT("StarFade"));
}

/**
 * The stars over the atmosphere's sky: the engine sphere, seen from inside through a Two Sided additive unlit material
 * (the stars only), in this component's material slot 0. Set the material on the placed actor; without an additive
 * material the dome stays hidden and the sky has no stars. The dome is shown only while the stars are (star fade above 0).
 * Presentation only: it knows no clock, and its owner (AVestigeSkyLighting) tells it how strongly the stars show.
 */
UCLASS(ClassGroup = (Time))
class UVestigeSkyDomeComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UVestigeSkyDomeComponent();

	/** Sets how strongly the stars show, clamped to 0 (none) to 1 (full). */
	void SetStarFade(float Fade);

	float GetStarFade() const { return StarFade; }

	/** True when the material in slot 0 is an additive material, the star material the dome needs. */
	bool HasStarMaterial() const;

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;

private:
	/** Shows the dome only with a star material and a star fade above 0, so it costs nothing by day. */
	void UpdateVisibility();

	/** The material in slot 0 with its parameters writable, made once at BeginPlay. Null when the dome has no star material. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SkyMaterialInstance;

	float StarFade = 0.f;
};
