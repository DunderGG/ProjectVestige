// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmPlacementComponent.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "CollisionShape.h"
#include "Content/FarmPlaceableFragment.h"
#include "Content/VestigeItemData.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Farming/FarmField.h"
#include "Farming/FarmGrid.h"
#include "Farming/FarmLog.h"
#include "Farming/FarmPlacedObjectsComponent.h"
#include "Farming/FarmTargetingComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/VestigeInventory.h"
#include "Inventory/VestigeInventoryComponent.h"
#include "Templates/UnrealTemplate.h"

UFarmPlacementComponent::UFarmPlacementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFarmPlacementComponent::BeginPlay()
{
	Super::BeginPlay();
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.AddDynamic(this, &UFarmPlacementComponent::FollowController);
		Targeting = Pawn->FindComponentByClass<UFarmTargetingComponent>();
	}
	if (UFarmTargetingComponent* OwnerTargeting = Targeting.Get())
	{
		OwnerTargeting->OnTargetTileChanged.AddUObject(this, &UFarmPlacementComponent::RefreshTarget);
	}
	FollowInventory();
}

void UFarmPlacementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UFarmPlacementComponent::FollowController);
	}
	if (UVestigeInventoryComponent* OldInventory = Inventory.Get())
	{
		OldInventory->OnItemInHandChanged.RemoveAll(this);
	}
	if (UFarmTargetingComponent* OldTargeting = Targeting.Get())
	{
		OldTargeting->OnTargetTileChanged.RemoveAll(this);
	}
	if (AFarmGrid* OldGrid = Grid.Get())
	{
		OldGrid->OnFieldReady.RemoveAll(this);
	}
	StopFollowingField();
	Super::EndPlay(EndPlayReason);
}

void UFarmPlacementComponent::FollowController(APawn* Pawn, AController* OldController, AController* NewController)
{
	FollowInventory();
}

void UFarmPlacementComponent::FollowInventory()
{
	UVestigeInventoryComponent* NewInventory = UVestigeInventoryComponent::FindForPawn(GetOwner());
	if (NewInventory != Inventory.Get())
	{
		if (UVestigeInventoryComponent* OldInventory = Inventory.Get())
		{
			OldInventory->OnItemInHandChanged.RemoveAll(this);
		}
		Inventory = NewInventory;
		if (NewInventory)
		{
			NewInventory->OnItemInHandChanged.AddUObject(this, &UFarmPlacementComponent::RefreshPreview);
		}
	}
	RefreshPreview();
}

void UFarmPlacementComponent::FollowGrid()
{
	UFarmTargetingComponent* OwnerTargeting = Targeting.Get();
	AFarmGrid* NewGrid = OwnerTargeting ? OwnerTargeting->GetGrid() : nullptr;
	if (NewGrid != Grid.Get())
	{
		if (AFarmGrid* OldGrid = Grid.Get())
		{
			OldGrid->OnFieldReady.RemoveAll(this);
		}
		Grid = NewGrid;
		if (NewGrid && !NewGrid->IsFieldReady())
		{
			NewGrid->OnFieldReady.AddUObject(this, &UFarmPlacementComponent::RefreshPreview);
		}
	}
	FollowField();
}

void UFarmPlacementComponent::FollowField()
{
	const AFarmGrid* OwnerGrid = Grid.Get();
	UFarmField* NewField = OwnerGrid ? OwnerGrid->GetField() : nullptr;
	if (NewField == Field.Get())
	{
		return;
	}
	StopFollowingField();
	Field = NewField;
	if (NewField)
	{
		NewField->OnTileChanged.AddUObject(this, &UFarmPlacementComponent::RefreshTile);
		NewField->OnTilesChanged.AddUObject(this, &UFarmPlacementComponent::RefreshPreview);
		NewField->OnObjectPlaced.AddUObject(this, &UFarmPlacementComponent::RefreshTile);
		NewField->OnPlacementsReset.AddUObject(this, &UFarmPlacementComponent::RefreshPreview);
	}
}

void UFarmPlacementComponent::StopFollowingField()
{
	if (UFarmField* OldField = Field.Get())
	{
		OldField->OnTileChanged.RemoveAll(this);
		OldField->OnTilesChanged.RemoveAll(this);
		OldField->OnObjectPlaced.RemoveAll(this);
		OldField->OnPlacementsReset.RemoveAll(this);
	}
	Field.Reset();
}

void UFarmPlacementComponent::RefreshTarget(const TOptional<FIntPoint>& Tile)
{
	RefreshPreview();
}

void UFarmPlacementComponent::RefreshTile(const FIntPoint& Coordinates)
{
	if (Preview.Coordinates.IsSet() && *Preview.Coordinates == Coordinates)
	{
		RefreshPreview();
	}
}

void UFarmPlacementComponent::RefreshPreview()
{
	FollowGrid();
	FFarmPlacementPreview NewPreview;
	const UVestigeInventoryComponent* OwnerInventory = Inventory.Get();
	const UVestigeItemData* Item = OwnerInventory ? OwnerInventory->GetItemInHand() : nullptr;
	if (const UFarmPlaceableFragment* Definition = Item ? Item->FindFragment<UFarmPlaceableFragment>() : nullptr)
	{
		const UFarmTargetingComponent* OwnerTargeting = Targeting.Get();
		const UFarmField* TargetField = Field.Get();
		NewPreview.bSelected = true;
		NewPreview.Coordinates = OwnerTargeting ? OwnerTargeting->GetTargetTile() : TOptional<FIntPoint>();
		NewPreview.FieldSize = TargetField ? TargetField->GetSize() : FIntPoint::ZeroValue;
		NewPreview.PreviewMesh = Definition->GetLoadedMesh();
		NewPreview.CoverageRadius = Definition->GetCoverageRadius();
		NewPreview.bCanPlace = TargetField && NewPreview.Coordinates && TargetField->CanPlaceObject(*NewPreview.Coordinates)
			&& Definition->GetSimpleCollisionBounds().IsSet();
	}
	if (NewPreview != Preview)
	{
		Preview = NewPreview;
		OnPreviewChanged.Broadcast();
	}
}

const UFarmPlaceableFragment* UFarmPlacementComponent::FindPlaceableInHand() const
{
	const UVestigeInventoryComponent* OwnerInventory = UVestigeInventoryComponent::FindForPawn(GetOwner());
	const UVestigeItemData* Item = OwnerInventory ? OwnerInventory->GetItemInHand() : nullptr;
	return Item ? Item->FindFragment<UFarmPlaceableFragment>() : nullptr;
}

bool UFarmPlacementComponent::HasPlaceableInHand() const
{
	return FindPlaceableInHand() != nullptr;
}

bool UFarmPlacementComponent::UsePlaceableInHand()
{
	if (bConfirmingPlacement)
	{
		return true;
	}
	const UFarmPlaceableFragment* Definition = FindPlaceableInHand();
	if (!Definition)
	{
		return false;
	}
	// A placeable in hand means the pawn has an inventory with an item in hand.
	UVestigeInventoryComponent* OwnerInventory = UVestigeInventoryComponent::FindForPawn(GetOwner());
	const UVestigeItemData* Item = OwnerInventory->GetItemInHand();

	TGuardValue<bool> ConfirmingPlacement(bConfirmingPlacement, true);
	const int32 Slot = OwnerInventory->GetSelectedHotbarSlot();
	const FName ItemId = Item->GetContentId();
	const UFarmTargetingComponent* OwnerTargeting = Targeting.Get();
	const AFarmGrid* OwnerGrid = OwnerTargeting ? OwnerTargeting->GetGrid() : nullptr;
	UFarmField* TargetField = OwnerGrid ? OwnerGrid->GetField() : nullptr;
	const TOptional<FIntPoint> Target = OwnerTargeting ? OwnerTargeting->GetTargetTile() : TOptional<FIntPoint>();
	if (!TargetField || !Target)
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Farm_PlacementNoTarget);
		return true;
	}
	const TOptional<FBox> SimpleBounds = Definition->GetSimpleCollisionBounds();
	if (!SimpleBounds)
	{
		VESTIGE_LOG(this, LogFarm, Warning, "{ItemId} has no usable loaded placement mesh.", ItemId);
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Farm_PlacementBlocked);
		return true;
	}
	if (!TargetField->CanPlaceObject(*Target) || HasWorldBlocker(OwnerGrid->GetTileTransform(*Target), *SimpleBounds)
		|| !TargetField->PlaceObject(*Target, ItemId,
			[OwnerInventory, Slot, ItemId]()
			{
				const TArray<FVestigeInventorySlot>& Slots = OwnerInventory->GetSlots();
				const UVestigeItemData* SlotItem = Slots.IsValidIndex(Slot) ? Slots[Slot].Item.Get() : nullptr;
				return SlotItem && SlotItem->GetContentId() == ItemId && OwnerInventory->RemoveItemFromSlot(Slot, 1);
			}))
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Farm_PlacementBlocked);
	}
	return true;
}

bool UFarmPlacementComponent::HasWorldBlocker(const FTransform& TileTransform, const FBox& SimpleBounds) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}
	FBox Probe = SimpleBounds;
	Probe.Min.Z = FMath::Max(Probe.Min.Z, UFarmPlaceableFragment::SoilClearance);
	const FVector Center = TileTransform.TransformPosition(Probe.GetCenter());
	const FVector HalfExtent = Probe.GetExtent() * TileTransform.GetScale3D().GetAbs();
	return World->OverlapBlockingTestByProfile(
		Center, TileTransform.GetRotation(), UFarmPlacedObjectsComponent::BlockingProfile, FCollisionShape::MakeBox(HalfExtent));
}
