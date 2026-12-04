// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmTargetHighlightComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmLog.h"
#include "Farming/FarmPlacementComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace FarmTargetHighlight
{
	/** The engine cube is 100 units on each side and centered on its origin. */
	constexpr float CubeSize = 100.f;

	/** How tall each bar is, in cm. Thin, so it reads as a line on the ground. */
	constexpr float BarHeight = 1.f;
	constexpr float CoverageWidthScale = 0.55f;
	constexpr float BlockedMarkLengthScale = 0.55f;
	const FLinearColor GhostTint(0.06f, 0.28f, 0.32f);

	/** Vector parameter that sets the frame's color in HighlightMaterial. */
	const FName ColorParameter(TEXT("Color"));
}

UFarmTargetHighlightComponent::UFarmTargetHighlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// An engine placeholder, which ConstructorHelpers may load. HighlightMaterial is our own asset, so the Blueprint sets it.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetStaticMesh(CubeMesh.Object);

	// The frame sits on a tile in the world, not on the farmer, and moves only when the target changes.
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCastShadow(false);
	SetHiddenInGame(true);
}

void UFarmTargetHighlightComponent::BeginPlay()
{
	Super::BeginPlay();

	ApplyHighlightMaterial();
	CreateGhost();

	Targeting = GetOwner() ? GetOwner()->FindComponentByClass<UFarmTargetingComponent>() : nullptr;
	Placement = GetOwner() ? GetOwner()->FindComponentByClass<UFarmPlacementComponent>() : nullptr;
	if (UFarmPlacementComponent* OwnerPlacement = Placement.Get())
	{
		OwnerPlacement->OnPreviewChanged.AddUObject(this, &UFarmTargetHighlightComponent::RefreshPlacement);
	}
	if (UFarmTargetingComponent* OwnerTargeting = Targeting.Get())
	{
		OwnerTargeting->OnTargetTileChanged.AddUObject(this, &UFarmTargetHighlightComponent::ShowTarget);
		ShowOn(OwnerTargeting->GetTargetTile());
	}
}

void UFarmTargetHighlightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UFarmPlacementComponent* OwnerPlacement = Placement.Get())
	{
		OwnerPlacement->OnPreviewChanged.RemoveAll(this);
	}
	if (UFarmTargetingComponent* OwnerTargeting = Targeting.Get())
	{
		OwnerTargeting->OnTargetTileChanged.RemoveAll(this);
	}
	if (PlacementGhost)
	{
		PlacementGhost->DestroyComponent();
		PlacementGhost = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UFarmTargetHighlightComponent::ApplyHighlightMaterial()
{
	if (!HighlightMaterial)
	{
		VESTIGE_LOG(this, LogFarm, Warning, "No Highlight Material is set, so the frame draws with the mesh's own material.");
		return;
	}
	if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(HighlightMaterial, this))
	{
		Material->SetVectorParameterValue(FarmTargetHighlight::ColorParameter, HighlightColor);
		SetMaterial(0, Material);
	}
}

void UFarmTargetHighlightComponent::BuildFrame(const FVector2D& Min, const FVector2D& Max, float Width)
{
	using namespace FarmTargetHighlight;
	const FVector2D Center = (Max + Min) * 0.5;
	const FVector2D Size = Max - Min;
	const double HalfWidth = Width * 0.5;
	const FVector AlongX(Size.X / CubeSize, Width / CubeSize, BarHeight / CubeSize);
	const FVector AlongY(Width / CubeSize, (Size.Y - 2.f * Width) / CubeSize, BarHeight / CubeSize);
	AddInstance(FTransform(FRotator::ZeroRotator, FVector(Center.X, Max.Y - HalfWidth, FrameHeight), AlongX));
	AddInstance(FTransform(FRotator::ZeroRotator, FVector(Center.X, Min.Y + HalfWidth, FrameHeight), AlongX));
	AddInstance(FTransform(FRotator::ZeroRotator, FVector(Max.X - HalfWidth, Center.Y, FrameHeight), AlongY));
	AddInstance(FTransform(FRotator::ZeroRotator, FVector(Min.X + HalfWidth, Center.Y, FrameHeight), AlongY));
}

void UFarmTargetHighlightComponent::BuildBlockedMark()
{
	using namespace FarmTargetHighlight;
	constexpr double DiagonalDegrees = 45.0;
	const FVector Location(0.0, 0.0, FrameHeight);
	const FVector Scale(AFarmGrid::UnscaledTileSize * BlockedMarkLengthScale / CubeSize, BarWidth / CubeSize, BarHeight / CubeSize);
	AddInstance(FTransform(FRotator(0.0, DiagonalDegrees, 0.0), Location, Scale));
	AddInstance(FTransform(FRotator(0.0, -DiagonalDegrees, 0.0), Location, Scale));
}

void UFarmTargetHighlightComponent::CreateGhost()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}
	PlacementGhost = NewObject<UStaticMeshComponent>(OwnerActor);
	PlacementGhost->SetMobility(EComponentMobility::Movable);
	PlacementGhost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlacementGhost->SetGenerateOverlapEvents(false);
	PlacementGhost->SetCastShadow(false);
	PlacementGhost->SetCanEverAffectNavigation(false);
	// The highlight material uses the mesh's non-Nanite fallback.
	PlacementGhost->SetForceDisableNanite(true);
	PlacementGhost->SetHiddenInGame(true);
	PlacementGhost->RegisterComponent();
	if (HighlightMaterial)
	{
		GhostMaterial = UMaterialInstanceDynamic::Create(HighlightMaterial, this);
		if (GhostMaterial)
		{
			GhostMaterial->SetVectorParameterValue(FarmTargetHighlight::ColorParameter, FarmTargetHighlight::GhostTint);
		}
	}
}

void UFarmTargetHighlightComponent::UpdateFrame(bool bBlocked, const FIntRect& Coverage)
{
	if (GetInstanceCount() > 0 && bBlocked == bShowingBlockedMark && Coverage == ShownCoverage)
	{
		return;
	}
	ShownCoverage = Coverage;
	bShowingBlockedMark = bBlocked;
	ClearInstances();
	const double TileWidth = AFarmGrid::UnscaledTileSize;
	const double HalfTile = TileWidth * 0.5;
	BuildFrame(FVector2D(-HalfTile), FVector2D(HalfTile), BarWidth);
	if (bBlocked)
	{
		BuildBlockedMark();
	}
	if (Coverage.Area() > 0)
	{
		const FVector2D Min((Coverage.Min.X - 0.5) * TileWidth, (Coverage.Min.Y - 0.5) * TileWidth);
		const FVector2D Max((Coverage.Max.X - 0.5) * TileWidth, (Coverage.Max.Y - 0.5) * TileWidth);
		BuildFrame(Min, Max, BarWidth * FarmTargetHighlight::CoverageWidthScale);
	}
}

void UFarmTargetHighlightComponent::SetGhostMesh(UStaticMesh* PreviewMesh, const FTransform& TileTransform)
{
	if (!PlacementGhost)
	{
		return;
	}
	PlacementGhost->SetHiddenInGame(!PreviewMesh);
	if (!PreviewMesh)
	{
		return;
	}
	if (PlacementGhost->GetStaticMesh() != PreviewMesh)
	{
		PlacementGhost->SetStaticMesh(PreviewMesh);
		const int32 MaterialCount = PlacementGhost->GetNumMaterials();
		for (int32 Index = 0; Index < MaterialCount; ++Index)
		{
			PlacementGhost->SetMaterial(Index, GhostMaterial);
		}
	}
	PlacementGhost->SetWorldTransform(TileTransform);
}

void UFarmTargetHighlightComponent::RefreshPlacement()
{
	const UFarmTargetingComponent* OwnerTargeting = Targeting.Get();
	ShowOn(OwnerTargeting ? OwnerTargeting->GetTargetTile() : TOptional<FIntPoint>());
}

void UFarmTargetHighlightComponent::ShowTarget(const TOptional<FIntPoint>& Tile)
{
	const UFarmPlacementComponent* OwnerPlacement = Placement.Get();
	if (!OwnerPlacement || !OwnerPlacement->GetPreview().bSelected)
	{
		ShowOn(Tile);
	}
}

void UFarmTargetHighlightComponent::ShowOn(const TOptional<FIntPoint>& Tile)
{
	const UFarmTargetingComponent* OwnerTargeting = Targeting.Get();
	const AFarmGrid* Grid = OwnerTargeting ? OwnerTargeting->GetGrid() : nullptr;
	const UFarmField* Field = Grid ? Grid->GetField() : nullptr;
	const bool bShown = Tile.IsSet() && Field && Field->Contains(*Tile);
	SetHiddenInGame(!bShown);
	if (!bShown)
	{
		SetGhostMesh(nullptr, FTransform::Identity);
		return;
	}

	const FTransform TileTransform = Grid->GetTileTransform(*Tile);
	SetWorldTransform(TileTransform);
	const UFarmPlacementComponent* OwnerPlacement = Placement.Get();
	const FFarmPlacementPreview* Preview = OwnerPlacement ? &OwnerPlacement->GetPreview() : nullptr;
	if (!Preview || !Preview->bSelected || Preview->Coordinates != Tile)
	{
		UpdateFrame(false, FIntRect());
		SetGhostMesh(nullptr, TileTransform);
		return;
	}

	FIntRect Coverage;
	if (Preview->bCanPlace && Preview->CoverageRadius > 0)
	{
		const FIntPoint Radius(Preview->CoverageRadius, Preview->CoverageRadius);
		const FIntPoint First = (*Tile - Radius).ComponentMax(FIntPoint::ZeroValue);
		const FIntPoint End = (*Tile + Radius + FIntPoint(1, 1)).ComponentMin(Preview->FieldSize);
		Coverage = FIntRect(First - *Tile, End - *Tile);
	}
	UpdateFrame(!Preview->bCanPlace, Coverage);
	SetGhostMesh(Preview->bCanPlace ? Preview->PreviewMesh.Get() : nullptr, TileTransform);
}
