// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Time/VestigeSkyDomeComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Time/VestigeTimeLog.h"
#include "UObject/ConstructorHelpers.h"

namespace VestigeSkyDome
{
	/** The engine sphere is 100 units across. */
	constexpr float SphereDiameter = 100.f;
}

UVestigeSkyDomeComponent::UVestigeSkyDomeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// An engine placeholder, which ConstructorHelpers may load. The sky material is our own asset, set on the placed actor.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SetStaticMesh(SphereMesh.Object);

	// The sky doesn't depend on where the actor stands or turns: the material reads only the view direction.
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetWorldScale3D(FVector(2.f * VestigeSkyDome::Radius / VestigeSkyDome::SphereDiameter));

	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCastShadow(false);
	bAffectDistanceFieldLighting = false;
	bAffectDynamicIndirectLighting = false;
	bVisibleInRayTracing = false;

	// The stars stay out of the captures: the sky light and the reflections are lit by the atmosphere alone, and an additive
	// dome in a capture would add a second sky. A translucent sphere also has nothing to receive decals.
	bVisibleInRealTimeSkyCaptures = false;
	bVisibleInReflectionCaptures = false;
	bReceivesDecals = false;
	SetTranslucentSortPriority(VestigeSkyDome::TranslucencySortPriority);

	// Not Nanite: one draw that casts no shadow, so it buys nothing (an exception to the content rule for static meshes).
}

void UVestigeSkyDomeComponent::OnRegister()
{
	Super::OnRegister();

	UpdateVisibility();
}

void UVestigeSkyDomeComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!HasStarMaterial())
	{
		const UMaterialInterface* Material = GetMaterial(0);
		VESTIGE_LOG(this, LogVestigeTime, Warning,
			"The material in the sky dome's slot 0 ({Material}) isn't an additive star material, so the sky has no stars.",
			Material ? Material->GetName() : FString(TEXT("none")));
		return;
	}

	SkyMaterialInstance = CreateDynamicMaterialInstance(0);
	if (SkyMaterialInstance)
	{
		SkyMaterialInstance->SetScalarParameterValue(VestigeSkyDome::StarFadeParameter, StarFade);
	}
}

void UVestigeSkyDomeComponent::SetStarFade(float Fade)
{
	const float Clamped = FMath::Clamp(Fade, 0.f, 1.f);
	if (Clamped == StarFade)
	{
		return;
	}

	StarFade = Clamped;
	if (SkyMaterialInstance)
	{
		SkyMaterialInstance->SetScalarParameterValue(VestigeSkyDome::StarFadeParameter, StarFade);
	}
	UpdateVisibility();
}

bool UVestigeSkyDomeComponent::HasStarMaterial() const
{
	const UMaterialInterface* Material = GetMaterial(0);
	return Material && Material->GetBlendMode() == BLEND_Additive;
}

void UVestigeSkyDomeComponent::UpdateVisibility()
{
	SetVisibility(HasStarMaterial() && StarFade > 0.f);
}
