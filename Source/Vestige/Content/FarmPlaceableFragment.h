// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Content/VestigeItemData.h"
#include "FarmPlaceableFragment.generated.h"

class UStaticMesh;

/** The loaded mesh, optional coverage and dawn watering of a one-tile placeable item. */
UCLASS()
class UFarmPlaceableFragment : public UVestigeItemFragment
{
	GENERATED_BODY()

public:
	/** The footprint width in cm at grid scale 1. */
	static constexpr double UnscaledFootprintSize = 100.0;

	/** Simple collision can touch the supporting ground below this local height in cm at grid scale 1. */
	static constexpr double SoilClearance = 2.0;
	static constexpr int32 MaxCoverageRadius = 2;

	UStaticMesh* GetLoadedMesh() const;
	int32 GetCoverageRadius() const { return FMath::Clamp(CoverageRadius, 0, MaxCoverageRadius); }
	bool WatersAtDawn() const { return bWatersAtDawn; }

	/** The simple body must fit the footprint and reach above the soil clearance. Empty if unusable. */
	TOptional<FBox> GetSimpleCollisionBounds() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	/** Preloaded with the item's Visuals bundle for placement and map entry. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Placement", meta = (AllowPrivateAccess = "true", AssetBundles = "Visuals"))
	TSoftObjectPtr<UStaticMesh> PlacedMesh;

	/** The number of neighboring tiles to preview in every direction and to water if enabled. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Placement", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 2))
	int32 CoverageRadius = 0;

	/** Spend one unit of the shared clean water per eligible tile in coverage at dawn. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Placement", meta = (AllowPrivateAccess = "true"))
	bool bWatersAtDawn = false;
};
