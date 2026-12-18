// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmPlacementComponent.generated.h"

class AController;
class AFarmGrid;
class APawn;
class UFarmField;
class UFarmPlaceableFragment;
class UFarmTargetingComponent;
class UStaticMesh;
class UVestigeInventoryComponent;

DECLARE_MULTICAST_DELEGATE(FOnFarmPlacementPreviewChanged);

/** Persistent eligibility for the tile under the placement preview. World blockers are checked on confirmation. */
struct FFarmPlacementPreview
{
	TWeakObjectPtr<UStaticMesh> PreviewMesh;
	TOptional<FIntPoint> Coordinates;
	FIntPoint FieldSize = FIntPoint::ZeroValue;
	int32 CoverageRadius = 0;
	bool bSelected = false;
	bool bCanPlace = false;

	bool operator==(const FFarmPlacementPreview&) const = default;
};

/** Coordinates placement of the selected hotbar item and follows the field state for its preview. */
UCLASS(ClassGroup = (Farming))
class UFarmPlacementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmPlacementComponent();

	/** Handles the use press for a placeable, even if placement is refused. False leaves the press to farming. */
	bool UsePlaceableInHand();

	/** Whether the item in hand has a placeable fragment, so the use press is handled here (UsePlaceableInHand). */
	bool HasPlaceableInHand() const;

	const FFarmPlacementPreview& GetPreview() const { return Preview; }
	FOnFarmPlacementPreviewChanged OnPreviewChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void FollowController(APawn* Pawn, AController* OldController, AController* NewController);

	/** The placeable fragment of the item in hand, or null when there is none. */
	const UFarmPlaceableFragment* FindPlaceableInHand() const;

	void FollowInventory();
	void FollowGrid();
	void FollowField();
	void StopFollowingField();
	void RefreshTarget(const TOptional<FIntPoint>& Tile);
	void RefreshTile(const FIntPoint& Coordinates);
	void RefreshPreview();

	/** Keeps the placed body's profile and leaves a thin gap for the supporting soil. */
	bool HasWorldBlocker(const FTransform& TileTransform, const FBox& SimpleBounds) const;

	TWeakObjectPtr<UVestigeInventoryComponent> Inventory;
	TWeakObjectPtr<UFarmTargetingComponent> Targeting;
	TWeakObjectPtr<AFarmGrid> Grid;
	TWeakObjectPtr<UFarmField> Field;
	FFarmPlacementPreview Preview;
	bool bConfirmingPlacement = false;
};
