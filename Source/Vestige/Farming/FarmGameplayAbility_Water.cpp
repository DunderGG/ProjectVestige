// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Farming/FarmGameplayAbility_Water.h"

#include "AbilitySystem/VestigeGameplayTags.h"
#include "Farming/FarmField.h"
#include "Farming/FarmLog.h"
#include "Farming/FarmTileState.h"
#include "Farming/FarmWateringCan.h"
#include "Inventory/VestigeInventoryComponent.h"

bool UFarmGameplayAbility_Water::CanUseToolNow(FVestigeFeedbackReport* OutFailure) const
{
	const UVestigeInventoryComponent* Inventory = GetInventory();
	const int32 Slot = GetCanSlot();
	const int32 Water = Inventory ? FarmWateringCan::GetWater(*Inventory, Slot) : INDEX_NONE;
	// At the impact a missing can is a dropped hit (the locked slot changed), not bad data.
	if (Inventory && Water == INDEX_NONE && !IsAtImpact() && !bWarnedAboutMissingContainer)
	{
		bWarnedAboutMissingContainer = true;
		// A water container requires the fragment on a non-stacking item.
		VESTIGE_LOG(this, LogFarm, Warning, "The item in hand needs a water container fragment and a maximum stack size of one.");
	}
	return Water >= FarmWateringCan::WaterPerWatering || FailBecause(OutFailure, VestigeGameplayTags::Feedback_Water_CanEmpty);
}

bool UFarmGameplayAbility_Water::CanUseOn(const FIntPoint& Tile, FVestigeFeedbackReport* OutFailure) const
{
	const UFarmField* Field = GetField();
	const FFarmTileState* State = Field ? Field->GetTile(Tile) : nullptr;
	if (!State)
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Tool_NoTarget);
	}
	if (State->GetState() == EFarmTileState::Grass)
	{
		return FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_CantWater);
	}
	const bool bCanAddWater = State->CanAddWater(Field->GetWaterRules().MaxLevel) && !TilesWateredThisPress.Contains(Tile);
	return bCanAddWater || FailBecause(OutFailure, VestigeGameplayTags::Feedback_Farm_Soaked);
}

bool UFarmGameplayAbility_Water::UseOn(const FIntPoint& Tile)
{
	UFarmField* Field = GetField();
	UVestigeInventoryComponent* Inventory = GetInventory();
	if (!Field || !Inventory)
	{
		return false;
	}
	const int32 Slot = GetCanSlot();
	const EFarmWaterQuality Quality = FarmWateringCan::GetWaterQuality(*Inventory, Slot);
	if (!Field->Water(Tile, Quality,
			[Inventory, Slot]
			{
				return FarmWateringCan::Pour(*Inventory, Slot);
			}))
	{
		return false;
	}
	if (IsActive())
	{
		TilesWateredThisPress.Add(Tile);
	}
	ExecuteCueAtTile(VestigeGameplayTags::GameplayCue_Farm_Water, Tile);
	return true;
}

void UFarmGameplayAbility_Water::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	TilesWateredThisPress.Reset();
	LockedSlot = INDEX_NONE;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UFarmGameplayAbility_Water::LockUse(const FIntPoint& Tile)
{
	const UVestigeInventoryComponent* Inventory = GetInventory();
	LockedSlot = Inventory ? Inventory->GetSelectedHotbarSlot() : INDEX_NONE;
}

int32 UFarmGameplayAbility_Water::GetCanSlot() const
{
	if (IsAtImpact())
	{
		return LockedSlot;
	}
	const UVestigeInventoryComponent* Inventory = GetInventory();
	return Inventory ? Inventory->GetSelectedHotbarSlot() : INDEX_NONE;
}
