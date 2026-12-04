// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Content/FarmPlaceableFragment.h"

#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/PhysicsSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "FarmPlaceableFragment"

UStaticMesh* UFarmPlaceableFragment::GetLoadedMesh() const
{
	return PlacedMesh.Get();
}

TOptional<FBox> UFarmPlaceableFragment::GetSimpleCollisionBounds() const
{
	UStaticMesh* LoadedMesh = GetLoadedMesh();
	const UBodySetup* BodySetup = LoadedMesh ? LoadedMesh->GetBodySetup() : nullptr;
	if (!BodySetup)
	{
		return {};
	}
	const ECollisionTraceFlag TraceFlag = BodySetup->CollisionTraceFlag == CTF_UseDefault
		? UPhysicsSettings::Get()->DefaultShapeComplexity.GetValue()
		: BodySetup->CollisionTraceFlag.GetValue();
	if (TraceFlag == CTF_UseComplexAsSimple)
	{
		return {};
	}

	const FBox SimpleBounds = BodySetup->AggGeom.CalcAABB(FTransform::Identity);
	const FVector Extent = SimpleBounds.GetExtent();
	constexpr double HalfWidth = UnscaledFootprintSize * 0.5;
	if (!SimpleBounds.IsValid || Extent.GetMin() <= 0.0 || SimpleBounds.Min.X < -HalfWidth || SimpleBounds.Min.Y < -HalfWidth
		|| SimpleBounds.Max.X > HalfWidth || SimpleBounds.Max.Y > HalfWidth || SimpleBounds.Max.Z <= SoilClearance)
	{
		return {};
	}
	return SimpleBounds;
}

#if WITH_EDITOR
EDataValidationResult UFarmPlaceableFragment::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (!PlacedMesh.LoadSynchronous() || !GetSimpleCollisionBounds())
	{
		Context.AddError(
			LOCTEXT("InvalidMesh", "Set a placeable mesh with simple collision that fits one tile and reaches above the soil clearance."));
		Result = EDataValidationResult::Invalid;
	}
	if (CoverageRadius < 0 || CoverageRadius > MaxCoverageRadius)
	{
		Context.AddError(LOCTEXT("BadRadius", "The coverage radius must be between zero and two tiles."));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
