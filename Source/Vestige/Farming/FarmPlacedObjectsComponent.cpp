// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmPlacedObjectsComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Content/FarmPlaceableFragment.h"
#include "Content/VestigeContentCatalog.h"
#include "Content/VestigeItemData.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

const FName UFarmPlacedObjectsComponent::BlockingProfile(TEXT("BlockAllDynamic"));

static_assert(UFarmPlaceableFragment::UnscaledFootprintSize == AFarmGrid::UnscaledTileSize);

UFarmPlacedObjectsComponent::UFarmPlacedObjectsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFarmPlacedObjectsComponent::ShowField(UFarmField& InField)
{
	StopShowingField();
	Field = &InField;
	Catalog = UVestigeContentCatalog::Get(GetWorld());
	InField.OnObjectPlaced.AddUObject(this, &UFarmPlacedObjectsComponent::ShowPlacement);
	InField.OnPlacementsReset.AddUObject(this, &UFarmPlacedObjectsComponent::RebuildMeshes);
	RebuildMeshes();
}

void UFarmPlacedObjectsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopShowingField();
	Super::EndPlay(EndPlayReason);
}

void UFarmPlacedObjectsComponent::StopShowingField()
{
	if (UFarmField* OldField = Field.Get())
	{
		OldField->OnObjectPlaced.RemoveAll(this);
		OldField->OnPlacementsReset.RemoveAll(this);
	}
	Field.Reset();
	Catalog.Reset();
	ClearMeshes();
}

void UFarmPlacedObjectsComponent::ClearMeshes()
{
	for (const TPair<FIntPoint, TObjectPtr<UStaticMeshComponent>>& Entry : PlacedMeshes)
	{
		Entry.Value->DestroyComponent();
	}
	PlacedMeshes.Reset();
}

void UFarmPlacedObjectsComponent::RebuildMeshes()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UFarmPlacedObjectsComponent::RebuildMeshes);
	ClearMeshes();
	if (const UFarmField* ShownField = Field.Get())
	{
		for (const TPair<FIntPoint, FName>& Entry : ShownField->GetPlacements())
		{
			ShowPlacement(Entry.Key);
		}
	}
}

void UFarmPlacedObjectsComponent::ShowPlacement(const FIntPoint& Coordinates)
{
	AFarmGrid* Grid = Cast<AFarmGrid>(GetOwner());
	const UFarmField* ShownField = Field.Get();
	const UVestigeContentCatalog* Content = Catalog.Get();
	if (!Grid || !ShownField || !Content || PlacedMeshes.Contains(Coordinates))
	{
		return;
	}

	const FName ItemId = ShownField->GetPlacements().FindRef(Coordinates);
	const UVestigeItemData* Item = Content->Find<UVestigeItemData>(FPrimaryAssetId(UVestigeItemData::AssetType, ItemId));
	const UFarmPlaceableFragment* Definition = Item ? Item->FindFragment<UFarmPlaceableFragment>() : nullptr;
	if (!Definition || !Definition->GetSimpleCollisionBounds())
	{
		return;
	}

	UStaticMeshComponent* PlacedMesh = NewObject<UStaticMeshComponent>(Grid);
	PlacedMesh->SetMobility(EComponentMobility::Movable);
	PlacedMesh->SetStaticMesh(Definition->GetLoadedMesh());
	PlacedMesh->SetCollisionProfileName(BlockingProfile);
	PlacedMesh->SetGenerateOverlapEvents(false);
	PlacedMesh->SetupAttachment(Grid->GetRootComponent());
	PlacedMesh->SetWorldTransform(Grid->GetTileTransform(Coordinates));
	PlacedMesh->RegisterComponent();
	PlacedMeshes.Add(Coordinates, PlacedMesh);
}
