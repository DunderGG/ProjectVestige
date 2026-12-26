// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FarmTargetingComponent.generated.h"

class AFarmGrid;
class USceneComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnFarmTargetTileChanged, const TOptional<FIntPoint>& /* Tile */);

/**
 * The tile its owner, a pawn, aims at: the neighbour of the owner's tile in the aimed direction, snapped to the eight grid
 * directions. Finds the level's farm grid at BeginPlay and follows the owner from tile to tile through its root component's
 * transform updates, never ticking. Tool abilities and the target highlight read the target and listen for changes.
 * Systems.md, section 8.
 */
UCLASS(ClassGroup = (Farming), meta = (BlueprintSpawnableComponent))
class UFarmTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFarmTargetingComponent();

	/**
	 * Aims at the neighbouring tile in WorldDirection, snapped to one of the eight grid directions (diagonals included).
	 * The owner's input calls it with the movement direction every frame it is held. A zero direction keeps the current aim,
	 * so the target stays put when the farmer stops. Broadcasts OnTargetTileChanged when the target changes. The view aims
	 * through AimAtView.
	 */
	void AimAt(const FVector& WorldDirection);

	/**
	 * Aims along ViewDirection as AimAt does, but keeps the current step until the direction is ViewKeepDegrees past its border,
	 * so the target doesn't flicker there. Returns whether the aim changed.
	 */
	bool AimAtView(const FVector& ViewDirection);

	/** The aim as a world direction on the ground, of length 1, for turning the owner to face it. Zero without a grid. */
	FVector GetAimDirection() const;

	/** The ground direction, of length 1, from the owner's tile to Tile, or zero when Tile isn't one of its eight neighbours. */
	FVector GetDirectionToNeighbour(const FIntPoint& Tile) const;

	/**
	 * The target tile's coordinates in the grid's field: the neighbour of the owner's tile in the aimed direction, never the
	 * tile the owner stands on. Unset when that neighbour is outside the field.
	 */
	const TOptional<FIntPoint>& GetTargetTile() const { return TargetTile; }

	/** The level's farm grid, found at BeginPlay, or nullptr if the level has none. */
	const AFarmGrid* GetGrid() const { return Grid; }

	/** The level's farm grid, for binding to its events (OnFieldReady), or nullptr if the level has none. */
	AFarmGrid* GetGrid() { return Grid; }

	/** Broadcast when the target tile changes, unset when there stops being one. */
	FOnFarmTargetTileChanged OnTargetTileChanged;

protected:
	/** Finds the grid, aims where the owner faces and starts following the owner. */
	virtual void BeginPlay() override;

	/** Stops following the grid and the owner. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Takes Step as the aim and finds the target again. Returns false for no step or the current one. */
	bool SetAimStep(const FIntPoint& Step);

	/** The neighbour of the owner's tile one AimStep away, or unset if it is outside the field. */
	TOptional<FIntPoint> FindTargetTile() const;

	/** Finds the target tile again and broadcasts OnTargetTileChanged if it changed. */
	void UpdateTargetTile();

	/** Bound to the owner's root component, so the target follows the owner from tile to tile without ticking. */
	void FollowOwnerTransform(USceneComponent* UpdatedComponent, EUpdateTransformFlags UpdateTransformFlags, ETeleportType Teleport);

	/** How far past the border of the aimed direction the view must turn to change it, in degrees. Movement has no such margin. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming", meta = (AllowPrivateAccess = "true", ClampMin = 0, ClampMax = 20))
	float ViewKeepDegrees = 5.f;

	UPROPERTY()
	TObjectPtr<AFarmGrid> Grid;

	TOptional<FIntPoint> TargetTile;

	/** The grid step from the owner's tile to the target: X and Y each -1, 0 or 1, never both 0. */
	FIntPoint AimStep = FIntPoint(1, 0);

	/** The owner's tile when the target was last found, so moving within a tile does no work. */
	FIntPoint OwnerCoordinates = FIntPoint::ZeroValue;
};
