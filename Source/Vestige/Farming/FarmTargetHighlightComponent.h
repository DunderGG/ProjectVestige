// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "FarmTargetHighlightComponent.generated.h"

class UFarmPlacementComponent;
class UFarmTargetingComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Draws the targeted tile and the selected placeable's ghost and coverage. It follows targeting and
 * placement events, using instanced bars in the tile's own space so the outline scales with the grid.
 */
UCLASS(ClassGroup = (Farming), meta = (BlueprintSpawnableComponent))
class UFarmTargetHighlightComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UFarmTargetHighlightComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Puts HighlightMaterial, tinted with HighlightColor, on the frame. Warns when no material is set. */
	void ApplyHighlightMaterial();

	void BuildFrame(const FVector2D& Min, const FVector2D& Max, float Width);
	void BuildBlockedMark();
	void CreateGhost();
	void UpdateFrame(bool bBlocked, const FIntRect& Coverage);
	void SetGhostMesh(UStaticMesh* PreviewMesh, const FTransform& TileTransform);

	/** Follows ordinary targeting. Placement already follows its target through the preview event. */
	void ShowTarget(const TOptional<FIntPoint>& Tile);
	void ShowOn(const TOptional<FIntPoint>& Tile);
	void RefreshPlacement();

	/**
	 * Material for the frame: unlit, so the frame stays visible at night, with a vector parameter called Color.
	 * It must have Used with Instanced Static Meshes set and saved, or the game draws the engine's default material instead.
	 * Set on the player character Blueprint's highlight component (M_TileHighlight), not in C++, so code never names our
	 * content by path.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Visuals", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> HighlightMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Farming|Visuals", meta = (AllowPrivateAccess = "true"))
	FLinearColor HighlightColor = FLinearColor(1.f, 0.85f, 0.1f);

	/** Width of each bar of the frame, in cm on a tile of unscaled size. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Visuals", meta = (AllowPrivateAccess = "true", ClampMin = 0.5))
	float BarWidth = 3.f;

	/** Height of the frame above the tile's origin, in cm. Above the soil and the bottom of the crops. */
	UPROPERTY(EditDefaultsOnly, Category = "Farming|Visuals", meta = (AllowPrivateAccess = "true", ClampMin = 0))
	float FrameHeight = 8.f;

	UPROPERTY()
	TWeakObjectPtr<UFarmTargetingComponent> Targeting;

	TWeakObjectPtr<UFarmPlacementComponent> Placement;
	FIntRect ShownCoverage;
	bool bShowingBlockedMark = false;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PlacementGhost;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;
};
