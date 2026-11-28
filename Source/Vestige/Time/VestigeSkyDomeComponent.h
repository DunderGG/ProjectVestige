// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "VestigeSkyDomeComponent.generated.h"

class UMaterialInstanceDynamic;

namespace VestigeSkyDome
{
	/** Radius of the dome in cm (1,000 km): beyond any level geometry, which the sky pass still depth-tests against. */
	constexpr float Radius = 1.e8f;

	/** Scalar parameter of the sky material that sets how strongly the stars show, 0 to 1. */
	inline const FName StarFadeParameter(TEXT("StarFade"));
}

/**
 * The sky around the level: the engine sphere, seen from inside through a Two Sided Is Sky material (the atmosphere's colour, the sun's or
 * moon's disk and the stars), in this component's material slot 0. Set the material on the placed actor; without an
 * Is Sky material the dome stays hidden and the sky is the atmosphere's own, with no stars. Presentation only: it knows
 * no clock, and its owner (AVestigeSkyLighting) tells it how strongly the stars show.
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

	/** True when the material in slot 0 is an Is Sky material, so the dome replaces the atmosphere's own sky pixels. */
	bool IsDrawingSky() const;

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;

private:
	/** The material in slot 0 with its parameters writable, made once at BeginPlay. Null when the dome isn't drawing sky. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SkyMaterialInstance;

	float StarFade = 0.f;
};
