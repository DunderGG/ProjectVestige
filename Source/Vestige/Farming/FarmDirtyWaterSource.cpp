// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmDirtyWaterSource.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/VestigeFeedbackSubsystem.h"
#include "Farming/FarmWateringCan.h"
#include "Inventory/VestigeInventoryComponent.h"

#define LOCTEXT_NAMESPACE "FarmDirtyWaterSource"

namespace FarmDirtyWaterInteraction
{
	// Covers the blockout basin and a 10 cm margin on its sides, short of the farmer's capsule centre at contact.
	const FVector Extent(70.f, 52.f, 65.f);
	const FVector Location(0.f, 0.f, 65.f);
}

const FName AFarmDirtyWaterSource::FillAction(TEXT("Fill"));

AFarmDirtyWaterSource::AFarmDirtyWaterSource()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SourceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SourceMesh"));
	SourceMesh->SetupAttachment(RootComponent);
	SourceMesh->SetGenerateOverlapEvents(false);

	InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionVolume"));
	InteractionVolume->SetupAttachment(RootComponent);
	InteractionVolume->SetBoxExtent(FarmDirtyWaterInteraction::Extent);
	InteractionVolume->SetRelativeLocation(FarmDirtyWaterInteraction::Location);
	InteractionVolume->SetCollisionProfileName(VestigeInteraction::CollisionProfile);
	InteractionVolume->SetGenerateOverlapEvents(false);

	// For translators: a spring of water, not the season. "Dirty" means contaminated, as in "dirty water".
	DisplayName = LOCTEXT("SpringName", "Dirty spring");
}

void AFarmDirtyWaterSource::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FVestigeInteractionOption>& OutOptions) const
{
	const UVestigeInventoryComponent* Inventory = UVestigeInventoryComponent::FindForPawn(Interactor);
	const int32 Slot = Inventory ? FarmWateringCan::FindCanToFill(*Inventory, EFarmWaterQuality::Dirty) : INDEX_NONE;
	if (Slot == INDEX_NONE)
	{
		return;
	}

	static const FText FillText = LOCTEXT("Fill", "Fill with dirty water (contaminates soil)");
	static const FText HoldsCleanText = LOCTEXT("HoldsClean", "Can holds clean water: use it first");
	FVestigeInteractionOption& FillOption = OutOptions.AddDefaulted_GetRef();
	FillOption.bIsReason = FarmWateringCan::HoldsCleanWater(*Inventory, Slot);
	FillOption.Text = FillOption.bIsReason ? HoldsCleanText : FillText;
	FillOption.Action = FillAction;
}

void AFarmDirtyWaterSource::Interact_Implementation(AActor* Interactor, const FVestigeInteractionOption& Option)
{
	if (Option.Action != FillAction)
	{
		return;
	}

	UVestigeInventoryComponent* Inventory = UVestigeInventoryComponent::FindForPawn(Interactor);
	const int32 Slot = Inventory ? FarmWateringCan::FindCanToFill(*Inventory, EFarmWaterQuality::Dirty) : INDEX_NONE;
	if (Slot == INDEX_NONE)
	{
		return;
	}

	if (FarmWateringCan::HoldsCleanWater(*Inventory, Slot))
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Water_CanHoldsClean);
		return;
	}

	const int32 Room = FarmWateringCan::GetFillRoom(*Inventory, Slot, EFarmWaterQuality::Dirty);
	if (Room == 0)
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Water_CanFull);
		return;
	}
	if (FarmWateringCan::Fill(*Inventory, Slot, Room, EFarmWaterQuality::Dirty) > 0)
	{
		UVestigeFeedbackSubsystem::Report(GetWorld(), VestigeGameplayTags::Feedback_Water_DirtyCanFilled);
	}
}

void AFarmDirtyWaterSource::GetTargetCardInfo_Implementation(
	AActor* Interactor, const FVestigeInteractionOption& Option, FText& OutName, FText& OutDetails) const
{
	OutName = DisplayName;
	OutDetails = LOCTEXT("SpringDetails", "Its water contaminates soil.");
}

#undef LOCTEXT_NAMESPACE
